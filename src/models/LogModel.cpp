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
    // Connect data signals
    connect(data_.data(), &ParsedLogData::dataChanged,
            this, [this]() {
                // Model data changed, refresh view
                beginResetModel();
                // Re-buffer visible rows
                bufferVisibleData();
                endResetModel();
            });

    connect(data_.data(), &ParsedLogData::filterApplied,
            this, [this](size_t count) {
                // Filter applied, update view
                beginResetModel();
                bufferVisibleData();
                endResetModel();
            });

    connect(data_.data(), &ParsedLogData::fileLoaded,
            this, [this](bool success, const QString& error) {
                emit fileLoaded(success, current_file_path_, error);
                is_loading_ = false;
            });

    // Connect async load watcher
    connect(file_load_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                // Loading completed or cancelled
                is_loading_ = false;
                is_cancelling_ = false;
            });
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

    QMutexLocker locker(&mutex_);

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

    // Can fetch more if:
    // - Not loading
    // - Have more data in model
    // - Not using filter (filter shows all matches at once)
    return !is_loading_
           && data_->entryCount() > visible_rows_.size()
           && data_->getFilteredIndices().empty();
}

void LogModel::fetchMore(const QModelIndex& parent) {
    if (parent.isValid() || !canFetchMore(parent)) {
        return;
    }

    QMutexLocker locker(&mutex_);
    is_loading_ = true;

    // Fetch next chunk of data
    int current_size = visible_rows_.size();

    // Ensure both arguments to std::min have the same type
    size_t remaining_size_t = data_->entryCount() - current_size;
    int remaining_entries = (remaining_size_t > static_cast<size_t>(INT_MAX)) ?
        INT_MAX : static_cast<int>(remaining_size_t);

    int fetch_count = std::min(BUFFER_SIZE, remaining_entries);

    if (fetch_count <= 0) {
        is_loading_ = false;
        return;
    }

    beginInsertRows(parent, current_size, current_size + fetch_count - 1);

    for (int i = 0; i < fetch_count; ++i) {
        int data_index = current_size + i;
        bufferRow(data_index);
    }

    endInsertRows();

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

    // Clear previous data
    clear();

    QMutexLocker locker(&mutex_);

    current_file_path_ = filePath;
    is_loading_ = true;
    cancel_requested_.storeRelaxed(0);

    // Start async loading - ensure proper syntax for QtConcurrent::run
    QFuture<void> future = QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
        });

    file_load_watcher_->setFuture(future);;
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
        // Success - buffer initial data and emit completion
        QMutexLocker locker(&mutex_);
        bufferVisibleData();
        bool success = data_->entryCount() > 0;
        QString error_message = success ? "" : "No valid entries found in file";
        emit fileLoaded(success, filePath, error_message);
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
    QMutexLocker locker(&mutex_);

    beginResetModel();
    visible_rows_.clear();
    data_->clear();
    is_loading_ = false;
    is_cancelling_ = false;
    total_lines_ = 0;
    cancel_requested_.storeRelaxed(0);
    endResetModel();
}

const LogEntry& LogModel::entryAt(int row) const {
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

    QMutexLocker locker(&mutex_);

    // Apply filter to data
    data_->applyFilter(filter);

    // Refresh visible data
    beginResetModel();
    bufferVisibleData();
    endResetModel();
}

void LogModel::clearFilter() {
    if (isLoading()) {
        return;
    }

    QMutexLocker locker(&mutex_);

    // Clear filter
    LogFilterCriteria empty_filter;
    empty_filter.level_filter_enabled = false;
    empty_filter.tag_filter_enabled = false;
    empty_filter.regex_filter_enabled = false;
    data_->applyFilter(empty_filter);

    // Refresh visible data
    beginResetModel();
    bufferVisibleData();
    endResetModel();
}

void LogModel::setColorScheme(const ColorScheme& scheme) {
    QMutexLocker locker(&mutex_);

    color_scheme_ = std::make_unique<ColorScheme>(scheme);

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
    visible_rows_.clear();

    if (!data_->getFilteredIndices().empty()) {
        // Use filtered data
        int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->getFilteredCount()));

        for (int i = 0; i < fetch_count; ++i) {
            int data_index = static_cast<int>(data_->getFilteredIndices()[i]);
            bufferRow(data_index);
        }
    } else {
        // Use all data
        int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));

        for (int i = 0; i < fetch_count; ++i) {
            bufferRow(i);
        }
    }
}

QString LogModel::formatDisplayRole(const QModelIndex& index) const {
    if (!index.isValid() || index.row() >= visible_rows_.size()) {
        return QString();
    }

    const BufferedRow& row = visible_rows_[index.row()];
    int column = index.column();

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

    const LogEntry& entry = entryAt(index.row());

    // Return original raw line as tooltip
    return QString::fromStdString(entry.raw_line);
}

QVariant LogModel::formatForegroundRole(const QModelIndex& index) const {
    if (!index.isValid() || !color_scheme_) {
        return QVariant();
    }

    const BufferedRow& row = visible_rows_[index.row()];

    // Apply color scheme based on log level
    QColor color;
    QString level_lower = row.level.toLower();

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
