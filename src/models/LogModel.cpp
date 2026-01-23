#include "LogModel.h"
#include <QFile>
#include <QTextStream>
#include <QColor>
#include <QStringBuilder>
#include <QByteArray>
#include <QPointer>
#include <QMetaObject>
#include <algorithm>
#include <QtConcurrent/QtConcurrent>
#include <QApplication>
#include "../utils/LogParser.h"
#include "LogFilterCriteria.h"

#undef min
#undef max

using namespace Qt::StringLiterals;

LogModel::LogModel(QObject* parent)
    : QAbstractTableModel(parent)
    , data_(new ParsedLogData(this))
    , is_loading_(false)
    , is_cancelling_(false)
    , is_buffering_(false)
    , file_load_watcher_(new QFutureWatcher<void>(this))
    , buffer_watcher_(new QFutureWatcher<void>(this))
    , uninit_watcher_(new QFutureWatcher<void>(this))
    , cancel_requested_(0)
{
    // Connect async load watcher (use AutoConnection for thread-safety)
    connect(file_load_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                // Loading completed or cancelled
                is_loading_.store(false);
                is_cancelling_.store(false);
            }, Qt::AutoConnection);

    // Connect async buffer watcher (use AutoConnection for thread-safety)
    connect(buffer_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                // Buffering completed
                is_buffering_.store(false);
                emit bufferingStateChanged(false);

                // Emit signal to reset model asynchronously
                emit resetModelAsync();
            }, Qt::AutoConnection);

    // Connect uninit watcher
    connect(uninit_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                // Uninit completed, notify UI that model can be safely destroyed
                emit uninitCompleted();
            }, Qt::QueuedConnection);

    // Connect updateVisibleData signal to handle on main thread
    connect(this, &LogModel::updateVisibleData, this, [this]() {
        // Buffer visible data asynchronously (outside of begin/endResetModel)
        bufferVisibleDataAsync();
    }, Qt::QueuedConnection);

    // Connect resetModelAsync to actually reset model (called via queued connection)
    connect(this, &LogModel::resetModelAsync, this, [this]() {
        // This runs in event loop, not directly from loadFileAsync
        beginResetModel();
        endResetModel();
    }, Qt::QueuedConnection);
}

LogModel::~LogModel() {
    // Destructor should be lightweight; use uninit() before destruction
    // If uninit() was not called, do minimal cleanup here
}

void LogModel::cleanupResources() {
    // Main thread only, lightweight cleanup
    // Heavy cleanup is done in uninitAsync()

    // Reset color scheme
    color_scheme_.reset();
}

int LogModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }

    // current_filter_ is only accessed from main thread, no lock needed
    bool has_filter = current_filter_.level_filter_enabled ||
                       current_filter_.tag_filter_enabled ||
                       current_filter_.regex_filter_enabled;

    if (has_filter) {
        return static_cast<int>(data_->getFilteredCount());
    }

    // visible_rows_ is only accessed from main thread, no lock needed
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

    // In filter mode, check against filtered count; otherwise check against visible_rows_
    bool has_filter = current_filter_.level_filter_enabled ||
                       current_filter_.tag_filter_enabled ||
                       current_filter_.regex_filter_enabled;

    if (has_filter) {
        if (index.row() >= static_cast<int>(data_->getFilteredCount())) {
            return QVariant();
        }
    } else {
        if (index.row() >= visible_rows_.size()) {
            return QVariant();
        }
    }

    // No lock needed - all accessed data is main-thread only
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

bool LogModel::checkCanFetchMoreInternal() const {
    // Check if any filter is enabled
    bool any_filter_enabled = current_filter_.level_filter_enabled ||
                               current_filter_.tag_filter_enabled ||
                               current_filter_.regex_filter_enabled;

    // Can fetch more if:
    // - Not loading
    // - Not buffering
    // - Have more data in model
    // - Not using any filter (filter shows all matches at once)
    return !is_loading_.load()
           && !is_buffering_.load()
           && data_->entryCount() > visible_rows_.size()
           && !any_filter_enabled;
}

bool LogModel::canFetchMore(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return false;
    }

    return checkCanFetchMoreInternal();
}

void LogModel::fetchMore(const QModelIndex& parent) {
    // Validate parent
    if (parent.isValid()) {
        return;
    }

    // Check if we can fetch more
    if (!checkCanFetchMoreInternal()) {
        return;
    }

    // Set loading flag (atomic, no lock needed)
    is_loading_.store(true);

    // Fetch next chunk of data
    int current_size = visible_rows_.size();
    size_t remaining_size_t = data_->entryCount() - current_size;
    int remaining_entries = (remaining_size_t > static_cast<size_t>(INT_MAX)) ?
        INT_MAX : static_cast<int>(remaining_size_t);

    int fetch_count = std::min(BUFFER_SIZE, remaining_entries);

    if (fetch_count <= 0) {
        is_loading_.store(false);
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
        is_loading_.store(false);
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

    // Clear previous data and setup for loading (main thread only, no lock needed)
    visible_rows_.clear();
    data_->clear();
    cancel_requested_.storeRelaxed(0);
    current_file_path_ = filePath;
    is_loading_.store(true);

    // Clear current filter when loading a new file
    current_filter_ = LogFilterCriteria();

    // Start async loading
    QFuture<void> future = QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
    });

    file_load_watcher_->setFuture(future);
}

void LogModel::loadFileAsync(const QString& filePath) {
    // Step 1: Open file
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit fileLoaded(false, filePath, "Failed to open file");
        return;
    }

    // Step 2: Parse file content
    QTextStream in(&file);
    in.setAutoDetectUnicode(true);

    if (!parseLogFileContent(in)) {
        return;  // Error or cancellation already handled
    }

    file.close();

    // Step 3: Check for cancellation
    if (cancel_requested_.loadRelaxed()) {
       // data_->clear();
        emit fileLoaded(false, filePath, "Loading cancelled");
        return;
    }

    // Step 4: Buffer data and notify completion
    bufferLoadedDataAndNotify(filePath);
}

bool LogModel::parseLogFileContent(QTextStream& in) {
    int line_number = 0;
    LogParser parser;

    while (!in.atEnd() && !cancel_requested_.loadRelaxed()) {
        QString line = in.readLine();
        line_number++;

        LogParser::ParseResult result = parser.parseLine(line, line_number);
        if (result.success) {
            data_->addEntry(result.entry);
        }
    }

    return true;  // Parsing completed
}

void LogModel::bufferLoadedDataAndNotify(const QString& filePath) {
    // Calculate how many entries to buffer
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));

    // Create temporary buffer
    auto temp_buffer = QSharedPointer<QVector<BufferedRow>>::create();
    temp_buffer->reserve(fetch_count);

    // Buffer entries
    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(i);
        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, i);
            temp_buffer->append(row);
        }
    }

    // Use QPointer to safely access this in queued lambda
    QPointer<LogModel> safe_this(this);

    // Swap buffers on main thread, reset model, and emit fileLoaded
    // This ensures fileLoaded is emitted after visible_rows_ is updated and model is reset
    QMetaObject::invokeMethod(this, [safe_this, temp_buffer, filePath]() {
        if (!safe_this) {
            return;  // Model already destroyed
        }

        safe_this->visible_rows_.swap(*temp_buffer);

        // Reset model to notify view that data has changed
        safe_this->beginResetModel();
        safe_this->endResetModel();

        // Notify completion
        bool success = safe_this->data_->entryCount() > 0;
        QString error_message = success ? "" : "No valid entries found in file";
        emit safe_this->fileLoaded(success, filePath, error_message);
    }, Qt::QueuedConnection);
}

void LogModel::uninit() {
    // Start async uninit to avoid blocking UI
    uninitAsync();
}

void LogModel::uninitAsync() {
    // Check if already uniniting
    if (uninit_watcher_ && uninit_watcher_->isRunning()) {
        return;
    }

    // Use QPointer to safely access this in async lambda
    QPointer<LogModel> safe_this(this);

    // Set cancel flag immediately to signal all async tasks
    cancel_requested_.storeRelaxed(1);

    // Start async uninit
    QFuture<void> future = QtConcurrent::run([safe_this]() {
        if (!safe_this) {
            return;  // Model already destroyed
        }

        // Wait for async tasks to finish in background thread
        if (safe_this->file_load_watcher_ && safe_this->file_load_watcher_->isRunning()) {
            safe_this->file_load_watcher_->waitForFinished();
        }

        if (safe_this->buffer_watcher_ && safe_this->buffer_watcher_->isRunning()) {
            safe_this->buffer_watcher_->waitForFinished();
        }

        // Clear partial data (in background thread)
        safe_this->data_->clear();
        safe_this->current_file_path_.clear();
        safe_this->is_loading_.store(false);
        safe_this->is_cancelling_.store(false);
        safe_this->is_buffering_.store(false);
        safe_this->cancel_requested_.storeRelaxed(0);
    });

    uninit_watcher_->setFuture(future);
}

void LogModel::cancelLoading() {
    if (!is_loading_.load() || is_cancelling_.exchange(true)) {
        return; // Not loading or already cancelling
    }

    cancel_requested_.storeRelaxed(1);

    // Just set the flag, don't wait - let tasks complete naturally
    // Use uninit() for proper cleanup before destruction
}

bool LogModel::isCancelling() const {
    return is_cancelling_.load();
}

bool LogModel::isLoading() const {
    return is_loading_.load();
}

void LogModel::clear() {
    if (is_loading_.load() || is_buffering_.load()) {
        return;  // Don't clear while loading or buffering
    }

    // Clear data (main thread only, no lock needed)
    visible_rows_.clear();
    data_->clear();
    is_cancelling_.store(false);
    cancel_requested_.storeRelaxed(0);

    // Emit signal to reset model asynchronously
    emit resetModelAsync();
}

const LogEntry& LogModel::entryAt(int row) const {
    return entryAtInternal(row);
}

// Internal helper: main thread only
const LogEntry& LogModel::entryAtInternal(int row) const {
    if (row < 0) {
        static LogEntry empty_entry;
        return empty_entry;
    }

    // Check if we're in filter mode
    bool has_filter = current_filter_.level_filter_enabled ||
                       current_filter_.tag_filter_enabled ||
                       current_filter_.regex_filter_enabled;

    int data_index;
    if (has_filter) {
        // Filter mode: get data_index from filtered_indices
        if (row >= static_cast<int>(data_->getFilteredCount())) {
            static LogEntry empty_entry;
            return empty_entry;
        }
        data_index = static_cast<int>(data_->getFilteredIndices()[row]);
    } else {
        // Normal mode: use buffered rows
        if (row >= visible_rows_.size()) {
            static LogEntry empty_entry;
            return empty_entry;
        }
        data_index = visible_rows_[row].data_index;
    }

    const LogEntry* ptr = data_->entryAt(data_index);
    if (ptr) {
        return *ptr;
    } else {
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

    // Allow filter application even if buffering is in progress
    // The new filter will replace the current one

    // Save current filter (main thread only, no lock needed)
    current_filter_ = filter;

    // Apply filter asynchronously to avoid blocking UI
    applyFilterAsync(filter);
}

void LogModel::clearFilter() {
    if (isLoading()) {
        return;
    }

    // Clear filter asynchronously
    LogFilterCriteria empty_filter;
    empty_filter.level_filter_enabled = false;
    empty_filter.tag_filter_enabled = false;
    empty_filter.regex_filter_enabled = false;

    // Save current filter (main thread only, no lock needed)
    current_filter_ = empty_filter;

    applyFilterAsync(empty_filter);
}

void LogModel::setColorScheme(const ColorScheme& scheme) {
    // Main thread only, no lock needed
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

    // Generate highlighted content if regex filter is enabled, otherwise use original content
    if (current_filter_.regex_filter_enabled && entry.hasHighlights()) {
        row.content = generateHighlightedContent(entry);
    } else {
        row.content = QString::fromStdString(entry.content);
    }

    visible_rows_.append(row);
}

void LogModel::applyFilterAsync(const LogFilterCriteria& filter) {
    // Apply filter to data in background thread and then buffer visible data
    QtConcurrent::run([this, filter]() {
        // Apply filter to data
        data_->applyFilter(filter);

        // After filter is applied, start buffering visible data on main thread
        emit updateVisibleData();
    });
}

void LogModel::bufferVisibleDataAsync() {
    // Check if already buffering using atomic operation
    bool expected = false;
    while (!is_buffering_.compare_exchange_weak(expected, true)) {
        if (expected) {
            return;  // Already buffering
        }
        expected = false;
    }

    emit bufferingStateChanged(true);

    // Start async buffering
    QFuture<void> future = QtConcurrent::run([this]() {
        bufferDataInBackground();
    });

    buffer_watcher_->setFuture(future);
}

void LogModel::bufferDataInBackground() {
    // Prepare a temporary buffer on heap using QSharedPointer for automatic cleanup
    auto temp_buffer = QSharedPointer<QVector<BufferedRow>>::create();

    if (hasActiveFilter() && !data_->getFilteredIndices().empty()) {
        bufferFilteredData(temp_buffer);
    } else if (!hasActiveFilter()) {
        bufferUnfilteredData(temp_buffer);
    }

    swapBuffersOnMainThread(temp_buffer);
}

void LogModel::bufferFilteredData(QSharedPointer<QVector<BufferedRow>> buffer) {
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->getFilteredCount()));
    buffer->reserve(fetch_count);

    for (int i = 0; i < fetch_count; ++i) {
        int data_index = static_cast<int>(data_->getFilteredIndices()[i]);
        const LogEntry* entry_ptr = data_->entryAt(data_index);

        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, data_index);
            buffer->append(row);
        }
    }
}

void LogModel::bufferUnfilteredData(QSharedPointer<QVector<BufferedRow>> buffer) {
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));
    buffer->reserve(fetch_count);

    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(i);

        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, i);
            buffer->append(row);
        }
    }
}

LogModel::BufferedRow LogModel::createBufferedRow(const LogEntry& entry, int data_index) {
    BufferedRow row;
    row.data_index = data_index;
    row.level = QString::fromStdString(entry.level);
    row.timestamp = QString::fromStdString(entry.timestamp);
    row.process_id = QString::number(entry.process_id);
    row.thread_id = QString::number(entry.thread_id);
    row.tag = QString::fromStdString(entry.tag);

    if (current_filter_.regex_filter_enabled) {
        row.content = generateHighlightedContentForEntry(entry);
    } else {
        row.content = QString::fromStdString(entry.content);
    }

    return row;
}

QString LogModel::generateHighlightedContentForEntry(const LogEntry& entry) const {
    const QRegularExpression& regex = current_filter_.getCompiledRegex();

    if (!regex.isValid()) {
        return QString::fromStdString(entry.content);
    }

    QString content_text = QString::fromStdString(entry.content);
    QString highlighted_text = content_text;
    const QString& color_name = current_filter_.regex_highlight_color.name();

    // Collect all matches in reverse order directly to avoid sorting overhead
    QVector<QPair<size_t, size_t>> matches;
    QRegularExpressionMatchIterator it = regex.globalMatch(content_text);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        size_t start_pos = static_cast<size_t>(match.capturedStart());
        size_t end_pos = static_cast<size_t>(match.capturedEnd());

        if (start_pos < content_text.length() && end_pos <= content_text.length()) {
            // Insert at beginning to maintain reverse order without sorting
            matches.prepend(qMakePair(start_pos, end_pos));
        }
    }

    // Apply highlights (already in reverse order)
    for (const auto& match : matches) {
        highlighted_text = applyHighlightToString(highlighted_text, match.first, match.second, color_name);
    }

    return highlighted_text;
}

QString LogModel::applyHighlightToString(const QString& text, size_t start, size_t end,
                                       const QString& color) const {
    // Use QStringBuilder for efficient string concatenation
    // Extract parts
    QString before = text.left(start);
    QString matched = text.mid(start, end - start);
    QString after = text.mid(end);

    // Escape HTML special characters and wrap with highlight
    matched = matched.toHtmlEscaped();
    QString highlighted_part = u"<span style=\"background-color: \""_s % color % u";\">"_s % matched % u"</span>"_s;

    // Use QStringBuilder for efficient concatenation
    return before % highlighted_part % after;
}

bool LogModel::hasActiveFilter() const {
    return current_filter_.level_filter_enabled ||
           current_filter_.tag_filter_enabled ||
           current_filter_.regex_filter_enabled;
}

void LogModel::swapBuffersOnMainThread(QSharedPointer<QVector<BufferedRow>> new_buffer) {
    // QSharedPointer ensures automatic cleanup even if invoke fails
    QMetaObject::invokeMethod(this, [this, new_buffer]() {
        visible_rows_.swap(*new_buffer);
        // new_buffer reference count decreases automatically
    }, Qt::QueuedConnection);
}

QString LogModel::formatDisplayRole(const QModelIndex& index) const {
    if (!index.isValid() || index.row() < 0) {
        return QString();
    }

    // Check if we're in filter mode
    bool has_filter = current_filter_.level_filter_enabled ||
                       current_filter_.tag_filter_enabled ||
                       current_filter_.regex_filter_enabled;

    // Get the LogEntry
    const LogEntry* entry_ptr = nullptr;
    const BufferedRow* row_ptr = nullptr;

    if (has_filter) {
        // Filter mode: get entry from filtered_indices
        if (index.row() >= static_cast<int>(data_->getFilteredCount())) {
            return QString();
        }
        int data_index = static_cast<int>(data_->getFilteredIndices()[index.row()]);
        entry_ptr = data_->entryAt(data_index);
    } else {
        // Normal mode: use buffered rows
        if (index.row() >= visible_rows_.size()) {
            return QString();
        }
        row_ptr = &visible_rows_[index.row()];
        int data_index = row_ptr->data_index;
        entry_ptr = data_->entryAt(data_index);
    }

    if (!entry_ptr) {
        return QString();
    }

    const LogEntry& entry = *entry_ptr;
    int column = index.column();

    // Prepare content (with highlights if needed)
    QString content;

    switch (column) {
        case ColumnLevel:
            return QString::fromStdString(entry.level).toUpper();
        case ColumnTime:
            return QString::fromStdString(entry.timestamp);
        case ColumnProcessId:
            return QString::number(entry.process_id);
        case ColumnThreadId:
            return QString::number(entry.thread_id);
        case ColumnTag:
            return QString::fromStdString(entry.tag);
        case ColumnContent:
            // Generate highlighted content if regex filter is enabled
            if (has_filter && current_filter_.regex_filter_enabled) {
                content = generateHighlightedContentForEntry(entry);
            } else {
                content = QString::fromStdString(entry.content);
            }
            return content;
        default:
            return QString();
    }
}

QString LogModel::formatTooltipRole(const QModelIndex& index) const {
    if (!index.isValid() || index.row() < 0) {
        return QString();
    }

    // Check if we're in filter mode
    bool has_filter = current_filter_.level_filter_enabled ||
                       current_filter_.tag_filter_enabled ||
                       current_filter_.regex_filter_enabled;

    // Get the LogEntry
    const LogEntry* entry_ptr = nullptr;

    if (has_filter) {
        // Filter mode: get entry from filtered_indices
        if (index.row() >= static_cast<int>(data_->getFilteredCount())) {
            return QString();
        }
        int data_index = static_cast<int>(data_->getFilteredIndices()[index.row()]);
        entry_ptr = data_->entryAt(data_index);
    } else {
        // Normal mode: use buffered rows
        if (index.row() >= visible_rows_.size()) {
            return QString();
        }
        const BufferedRow& row = visible_rows_[index.row()];
        int data_index = row.data_index;
        entry_ptr = data_->entryAt(data_index);
    }

    if (!entry_ptr) {
        return QString();
    }

    // Return original raw line as tooltip
    return QString::fromStdString(entry_ptr->raw_line);
}

QString LogModel::generateHighlightedContent(const LogEntry& entry) const {
    // Note: This function is currently not used as highlights are computed
    // dynamically in generateHighlightedContentForEntry()
    if (!entry.hasHighlights()) {
        return QString();
    }

    QString content_text = QString::fromStdString(entry.content);
    QString highlighted_text = content_text;

    // Apply highlights (assumes entry.highlights is already sorted in reverse order)
    for (const auto& highlight : entry.highlights) {
        if (highlight.start_pos < content_text.length() &&
            highlight.end_pos <= content_text.length()) {
            QString before = content_text.left(highlight.start_pos);
            QString matched = content_text.mid(highlight.start_pos,
                                              highlight.end_pos - highlight.start_pos);
            QString after = content_text.mid(highlight.end_pos);

            // Escape HTML special characters
            matched = matched.toHtmlEscaped();
            QString highlighted_part = u"<span style=\"background-color: \""_s
                                     % highlight.color.name()
                                     % u";\">"_s % matched % u"</span>"_s;

            // Use QStringBuilder for efficient concatenation
            highlighted_text = before % highlighted_part % after;
        }
    }

    return highlighted_text;
}

QVariant LogModel::formatForegroundRole(const QModelIndex& index) const {
    if (!index.isValid() || !color_scheme_ || index.row() < 0) {
        return QVariant();
    }

    // Check if we're in filter mode
    bool has_filter = current_filter_.level_filter_enabled ||
                       current_filter_.tag_filter_enabled ||
                       current_filter_.regex_filter_enabled;

    // Get the LogEntry
    const LogEntry* entry_ptr = nullptr;

    if (has_filter) {
        // Filter mode: get entry from filtered_indices
        if (index.row() >= static_cast<int>(data_->getFilteredCount())) {
            return QVariant();
        }
        int data_index = static_cast<int>(data_->getFilteredIndices()[index.row()]);
        entry_ptr = data_->entryAt(data_index);
    } else {
        // Normal mode: use buffered rows
        if (index.row() >= visible_rows_.size()) {
            return QVariant();
        }
        const BufferedRow& row = visible_rows_[index.row()];
        int data_index = row.data_index;
        entry_ptr = data_->entryAt(data_index);
    }

    if (!entry_ptr) {
        return QVariant();
    }

    // Apply color scheme based on log level
    QColor color;
    QString level_lower = QString::fromStdString(entry_ptr->level).toLower();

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
    // data_ has its own thread safety, no lock needed
    QStringList levels;
    const auto& detected_levels = data_->getDetectedLevels();

    for (const auto& level : detected_levels) {
        levels.append(QString::fromStdString(level).toUpper());
    }

    return levels;
}

QStringList LogModel::detectedTags() const {
    // data_ has its own thread safety, no lock needed
    QStringList tags;
    const auto& detected_tags = data_->getDetectedTags();

    for (const auto& tag : detected_tags) {
        tags.append(QString::fromStdString(tag));
    }

    return tags;
}
