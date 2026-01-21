#include "LogModel.h"
#include <QFile>
#include <QTextStream>
#include <QColor>
#include <algorithm>
#include <QtConcurrent/QtConcurrent>
#include <QApplication>
#include "../utils/LogParser.h"
#include "LogFilterCriteria.h"  

#undef min
#undef max

LogModel::LogModel(QObject* parent)
    : QAbstractTableModel(parent)
    , data_(new ParsedLogData(this))
    , is_loading_(false)
    , is_cancelling_(false)
    , total_lines_(0)
    , file_load_watcher_(new QFutureWatcher<void>(this))
    , cancel_requested_(0)
{
    // Note: dataChanged and filterApplied signals are NOT connected
    // - dataChanged: to avoid conflicts with beginResetModel/endResetModel in loadFileAsync
    // - filterApplied: caller (applyFilter/clearFilter) handles model updates

    // Connect async load watcher
    connect(file_load_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                // Loading completed or cancelled
                is_loading_ = false;
                is_cancelling_ = false;
            });

    // Connect updateVisibleData signal to handle on main thread
    connect(this, &LogModel::updateVisibleData, this, [this]() {
        // Buffer visible data first (outside of begin/endResetModel)
        {
            bufferVisibleData();
        }

        // Emit signal to reset model asynchronously (avoiding recursive lock)
        emit resetModelAsync();
    }, Qt::QueuedConnection);

    // Connect resetModelAsync to actually reset the model (called via queued connection)
    connect(this, &LogModel::resetModelAsync, this, [this]() {
        // This runs in the event loop, not directly from any method holding mutex_
        beginResetModel();
        endResetModel();
    }, Qt::QueuedConnection);
}

LogModel::~LogModel() {
    cancelLoading(); 
    cleanupResources();
}

void LogModel::cleanupResources() {
    if (file_load_watcher_ && file_load_watcher_->isRunning()) {
        cancel_requested_.storeRelaxed(1);
        file_load_watcher_->waitForFinished();
    }

    {
        QMutexLocker locker(&mutex_);
        data_.clear();  
        color_scheme_.reset(); 
    }
}

int LogModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }

    QMutexLocker locker(&mutex_);

    // If filter is active, show filtered count
    if (!data_->getFilteredIndices().empty()) {
        return static_cast<int>(data_->getFilteredCount());
    }

    // Otherwise, show buffered visible rows
    return visible_rows_.size();
}

int LogModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return ColumnCount;
}

QVariant LogModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0) {
        return QVariant();
    }

    if (role == Qt::DisplayRole) {
        return formatDisplayRole(index);
    } else if (role == Qt::ToolTipRole) {
        return formatTooltipRole(index);
    } else if (role == Qt::ForegroundRole) {
        return formatForegroundRole(index);
    } else if (role == Qt::BackgroundRole) {
        return QVariant(QColor(255, 255, 255)); // White background
    } else if (role == Qt::TextAlignmentRole) {
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    }

    return QVariant();
}

QVariant LogModel::headerData(int section, Qt::Orientation orientation,
                                int role) const {
    if (role != Qt::DisplayRole) {
        return QVariant();
    }

    if (orientation == Qt::Horizontal) {
        switch (section) {
            case ColumnLevel: return "Level";
            case ColumnTime: return "Time";
            case ColumnProcessId: return "Process ID";
            case ColumnThreadId: return "Thread ID";
            case ColumnTag: return "Tag";
            case ColumnContent: return "Content";
            default: return QVariant();
        }
    }

    return QVariant();
}

bool LogModel::canFetchMore(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return false;
    }

    QMutexLocker locker(&mutex_);

    // Check if any filter is enabled
    bool any_filter_enabled = current_filter_.level_filter_enabled ||
                               current_filter_.tag_filter_enabled ||
                               current_filter_.regex_filter_enabled;

    // Can fetch more if:
    // - Not loading
    // - Have more data in model
    // - Not using any filter (filter shows all matches at once)
    return !is_loading_
           && data_->entryCount() > visible_rows_.size()
           && !any_filter_enabled;
}

void LogModel::fetchMore(const QModelIndex& parent) {
    // Validate parent
    if (parent.isValid()) {
        return;
    }

    // Check if we can fetch more (inline logic to avoid double locking)
    bool can_fetch = false;
    {
        QMutexLocker locker(&mutex_);

        // Check if any filter is enabled
        bool any_filter_enabled = current_filter_.level_filter_enabled ||
                                   current_filter_.tag_filter_enabled ||
                                   current_filter_.regex_filter_enabled;

        // Can fetch more if:
        // - Not loading
        // - Have more data in model
        // - Not using any filter (filter shows all matches at once)
        can_fetch = !is_loading_
                    && data_->entryCount() > visible_rows_.size()
                    && !any_filter_enabled;
    }

    if (!can_fetch) {
        return;
    }

    int current_size = 0;
    size_t remaining_size_t = 0;
    int remaining_entries = 0;
    int fetch_count = 0;

    {
        QMutexLocker locker(&mutex_);
        is_loading_ = true;

        // Fetch next chunk of data
        current_size = visible_rows_.size();

        // Ensure both arguments to std::min have the same type
        remaining_size_t = data_->entryCount() - current_size;
        remaining_entries = (remaining_size_t > static_cast<size_t>(INT_MAX)) ?
            INT_MAX : static_cast<int>(remaining_size_t);

        fetch_count = std::min(BUFFER_SIZE, remaining_entries);

        if (fetch_count <= 0) {
            is_loading_ = false;
            return;
        }
    }


    beginInsertRows(parent, current_size, current_size + fetch_count - 1);
    
    {
        QMutexLocker locker(&mutex_);

        for (int i = 0; i < fetch_count; ++i) {
            int data_index = current_size + i;
            bufferRow(data_index);
        }
    }

    endInsertRows();
    
    QMutexLocker locker(&mutex_);
    // Check if we've loaded everything
    if (visible_rows_.size() >= data_->entryCount()) {
        is_loading_ = false;
    }
}

void LogModel::loadFile(const QString& filePath) {
    bool expected = false;
    while (!is_loading_.compare_exchange_weak(expected, true)) {
        if (expected) {
            return;
        }
        expected = false;
    }

    // Clear previous data and setup for loading
    {
        QMutexLocker locker(&mutex_);
        visible_rows_.clear();
        data_->clear();
        total_lines_ = 0;
        cancel_requested_.storeRelaxed(0);
        current_file_path_ = filePath;
        is_loading_ = true;
    }

    // Start async loading
    QFuture<void> future = QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
    });

    file_load_watcher_->setFuture(future);
}

void LogModel::loadFileAsync(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit fileLoaded(false, filePath, "Failed to open file");
        return;
    }

    QTextStream in(&file);
    in.setAutoDetectUnicode(true);

    int line_number = 0;

    while (!in.atEnd() && !cancel_requested_.loadRelaxed()) {
        QString line = in.readLine();
        line_number++;

        // Parse line
        LogParser parser;
        LogParser::ParseResult result = parser.parseLine(line, line_number);

        if (result.success) {
            // Add entry (thread-safe)
            data_->addEntry(result.entry);
        }
    }

    file.close();

    // Check if cancelled
    if (cancel_requested_.loadRelaxed()) {
        // Cancelled - clear partial data
        data_->clear();
        emit fileLoaded(false, filePath, "Loading cancelled");
    } else {
        // Success - emit completion
        bool success = data_->entryCount() > 0;
        QString error_message = success ? "" : "No valid entries found in file";
        emit fileLoaded(success, filePath, error_message);

        // Emit signal to update visible data on main thread
        // (avoiding direct modification of visible_rows_ from worker thread)
        emit updateVisibleData();
    }
}

void LogModel::cancelLoading() {
if (!is_loading_ || is_cancelling_.exchange(true)) {
        return; // Not loading or already cancelling
    }

    cancel_requested_.storeRelaxed(1);

    // Wait for async task to finish
    if (file_load_watcher_ && file_load_watcher_->isRunning()) {
        file_load_watcher_->waitForFinished();
    }

    // Clear partial data
    QMutexLocker locker(&mutex_);
    data_->clear();
    current_file_path_.clear();
    is_loading_ = false;
    is_cancelling_ = false;
    cancel_requested_.storeRelaxed(0);
}

bool LogModel::isCancelling() const {
    return is_cancelling_;
}

bool LogModel::isLoading() const {
    return is_loading_;
}

void LogModel::clear() {
    if (is_loading_) {
        return;  // Don't clear while loading
    }

    // Clear data first
    {
        QMutexLocker locker(&mutex_);
        visible_rows_.clear();
        data_->clear();
        is_cancelling_ = false;
        total_lines_ = 0;
        cancel_requested_.storeRelaxed(0);
    }

    // Emit signal to reset model asynchronously
    emit resetModelAsync();
}

const LogEntry& LogModel::entryAt(int row) const {
    return entryAtInternal(row);
}

// Internal helper: caller must hold mutex_
const LogEntry& LogModel::entryAtInternal(int row) const {
    QMutexLocker locker(&mutex_);

    if (row < 0 || row >= visible_rows_.size()) {
        static LogEntry empty_entry;
        return empty_entry;
    }

    int data_index = visible_rows_[row].data_index;
    const LogEntry* ptr = data_->entryAt(data_index);
    if (ptr) {
        return *ptr;
    }
    else {
        static LogEntry empty_entry;
        return empty_entry;
    }
}

int LogModel::totalEntryCount() const {
    return data_->entryCount();
}

void LogModel::applyFilter(const LogFilterCriteria& filter) {
    if (isLoading()) {
        return;
    }

    // Save current filter
    {
        QMutexLocker locker(&mutex_);
        current_filter_ = filter;
    }

    // Apply filter to data (this will emit filterApplied signal)
    data_->applyFilter(filter);

    // Buffer visible data first
    {
        bufferVisibleData();
    }

    // Emit signal to reset model asynchronously
    emit resetModelAsync();
}

void LogModel::clearFilter() {
    if (isLoading()) {
        return;
    }

    // Clear filter (this will emit filterApplied signal)
    LogFilterCriteria empty_filter;
    empty_filter.level_filter_enabled = false;
    empty_filter.tag_filter_enabled = false;
    empty_filter.regex_filter_enabled = false;
    data_->applyFilter(empty_filter);

    // Save current filter
    {
        QMutexLocker locker(&mutex_);
        current_filter_ = empty_filter;
    }

    // Buffer visible data first
    {
        bufferVisibleData();
    }

    // Emit signal to reset model asynchronously
    emit resetModelAsync();
}

void LogModel::setColorScheme(const ColorScheme& scheme) {
    {
        QMutexLocker locker(&mutex_);

        color_scheme_ = std::make_unique<ColorScheme>(scheme);
    }


    // Emit data changed to refresh display
    emit dataChanged(QModelIndex(), QModelIndex());
}

const ColorScheme* LogModel::colorScheme() const {
    return color_scheme_.get();
}

void LogModel::bufferRow(int data_index) {
    if (data_index < 0 || data_index >= data_->entryCount()) {
        return;
    }

    const LogEntry* ptr = data_->entryAt(data_index);
    if (!ptr) {
        return;
    }

    const LogEntry& entry = *ptr;  

    BufferedRow row;
    row.data_index = data_index;
    row.level = QString::fromStdString(entry.level).toUpper();
    row.timestamp = QString::fromStdString(entry.timestamp);
    row.process_id = QString::number(entry.process_id);
    row.thread_id = QString::number(entry.thread_id);
    row.tag = QString::fromStdString(entry.tag);
    row.content = QString::fromStdString(entry.content);

    visible_rows_.append(row);
}

void LogModel::bufferVisibleData() {
    QMutexLocker locker(&mutex_);

    visible_rows_.clear();

    // Check if any filter is enabled
    bool any_filter_enabled = current_filter_.level_filter_enabled ||
                           current_filter_.tag_filter_enabled ||
                           current_filter_.regex_filter_enabled;

    if (!data_->getFilteredIndices().empty()) {
        // Use filtered data
        int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->getFilteredCount()));

        for (int i = 0; i < fetch_count; ++i) {
            int data_index = static_cast<int>(data_->getFilteredIndices()[i]);
            bufferRow(data_index);
        }
    } else {
        // No filtered indices
        if (any_filter_enabled) {
            // Filter is applied but has 0 matches - show empty table
            // Do not buffer any rows
        } else {
            // No filter applied - show all data
            int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));

            for (int i = 0; i < fetch_count; ++i) {
                bufferRow(i);
            }
        }
    }
}

QString LogModel::formatDisplayRole(const QModelIndex& index) const {
    QMutexLocker locker(&mutex_);

    if (!index.isValid() || index.row() >= visible_rows_.size()) {
        return QString();
    }

    const BufferedRow& row = visible_rows_[index.row()];
    int column = index.column();

    // For content column, apply highlighting if available
    if (column == ColumnContent && row.data_index >= 0) {
        const LogEntry* ptr = data_->entryAt(row.data_index);
        if (ptr && ptr->hasHighlights()) {
            QString content_text = row.content;
            QString highlighted_text = content_text;

            // Apply highlights (in reverse order to maintain correct positions)
            auto highlights = ptr->highlights;
            std::sort(highlights.begin(), highlights.end(),
                      [](const HighlightMatch& a, const HighlightMatch& b) {
                          return a.start_pos > b.start_pos;
                      });

            for (const auto& highlight : highlights) {
                if (highlight.start_pos < content_text.length() &&
                    highlight.end_pos <= content_text.length()) {
                    QString before = content_text.mid(0, highlight.start_pos);
                    QString matched = content_text.mid(highlight.start_pos,
                                                      highlight.end_pos - highlight.start_pos);
                    QString after = content_text.mid(highlight.end_pos);

                    // Escape HTML special characters
                    matched = matched.toHtmlEscaped();
                    matched = QString("<span style=\"background-color: %1;\">%2</span>")
                                  .arg(highlight.color.name())
                                  .arg(matched);

                    highlighted_text = before + matched + after;
                }
            }

            return highlighted_text;
        }
    }

    switch (column) {
        case ColumnLevel: return row.level;
        case ColumnTime: return row.timestamp;
        case ColumnProcessId: return row.process_id;
        case ColumnThreadId: return row.thread_id;
        case ColumnTag: return row.tag;
        case ColumnContent: return row.content;
        default: return QString();
    }
}

QString LogModel::formatTooltipRole(const QModelIndex& index) const {
    if (!index.isValid()) {
        return QString();
    }

    // Caller (data()) already holds mutex_, use internal version
    const LogEntry& entry = entryAtInternal(index.row());

    // Return original raw line as tooltip
    return QString::fromStdString(entry.raw_line);
}

QVariant LogModel::formatForegroundRole(const QModelIndex& index) const {
    if (!index.isValid() || !color_scheme_) {
        return QVariant();
    }

    // Apply color scheme based on log level
    QColor color;
    QString level_lower;

    {
        QMutexLocker locker(&mutex_);

        const BufferedRow& row = visible_rows_[index.row()];
        level_lower = row.level.toLower();
    }

    if (level_lower == "info") {
        color = color_scheme_->info_color;
    } else if (level_lower == "debug") {
        color = color_scheme_->debug_color;
    } else if (level_lower == "warning" || level_lower == "warn") {
        color = color_scheme_->warning_color;
    } else if (level_lower == "error" || level_lower == "fatal") {
        color = color_scheme_->error_color;
    } else {
        color = color_scheme_->custom_level_color;
    }

    return QVariant(color);
}

QStringList LogModel::detectedLevels() const {
    QMutexLocker locker(&mutex_);

    QStringList levels;
    const auto& detected_levels = data_->getDetectedLevels();

    for (const auto& level : detected_levels) {
        levels.append(QString::fromStdString(level).toUpper());
    }

    return levels;
}

QStringList LogModel::detectedTags() const {
    QMutexLocker locker(&mutex_);

    QStringList tags;
    const auto& detected_tags = data_->getDetectedTags();

    for (const auto& tag : detected_tags) {
        tags.append(QString::fromStdString(tag));
    }

    return tags;
}
