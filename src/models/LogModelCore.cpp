#include "LogModelCore.h"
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
#include <memory>
#include "../utils/LogParser.h"
#include "../utils/FileReader.h"

#undef min
#undef max

using namespace Qt::StringLiterals;

LogModelCore::LogModelCore(QObject* parent)
    : QObject(parent)
    , data_(new ParsedLogData(this))
    , color_scheme_(std::make_unique<ColorScheme>())
    , is_loading_(false)
    , is_cancelling_(false)
    , is_buffering_(false)
    , file_load_watcher_(new QFutureWatcher<void>(this))
    , buffer_watcher_(new QFutureWatcher<void>(this))
    , uninit_watcher_(new QFutureWatcher<void>(this))
    , cancel_requested_(0)
{
    // Connect async load watcher
    connect(file_load_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                is_loading_.store(false);
                is_cancelling_.store(false);
            }, Qt::AutoConnection);

    // Connect async buffer watcher
    connect(buffer_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                is_buffering_.store(false);
                emit bufferingStateChanged(false);
                emit resetModelAsync();
            }, Qt::AutoConnection);

    // Connect uninit watcher
    connect(uninit_watcher_, &QFutureWatcher<void>::finished,
            this, [this]() {
                emit uninitCompleted();
            }, Qt::QueuedConnection);

    // Connect updateVisibleData signal
    // Note: This signal is now only used for replacement mode (filter changes)
    connect(this, &LogModelCore::updateVisibleData, this, [this]() {
        bufferVisibleDataAsync(false); // Default to replace mode
    }, Qt::QueuedConnection);
}

LogModelCore::~LogModelCore() {
    // Destructor should be lightweight
}

void LogModelCore::cleanupResources() {
    // Main thread only, lightweight cleanup
    color_scheme_.reset();
}

int LogModelCore::totalEntryCount() const {
    return static_cast<int>(data_->entryCount());
}

const LogEntry& LogModelCore::entryAt(int row) const {
    if (row < 0 || row >= totalEntryCount()) {
        static LogEntry invalid_entry;
        return invalid_entry;
    }

    // Inline hasActiveFilter check
    bool has_filter = current_filter_.level_filter_enabled ||
                      current_filter_.tag_filter_enabled ||
                      current_filter_.regex_filter_enabled;

    if (has_filter) {
        // Get filtered index
        const std::vector<size_t>& filtered = data_->getFilteredIndices();
        if (row < static_cast<int>(filtered.size())) {
            size_t data_index = filtered[row];
            const LogEntry* entry_ptr = data_->entryAt(data_index);
            if (entry_ptr) {
                return *entry_ptr;
            }
        }
    } else {
        // Get from visible_rows_ (main thread only, no lock needed)
        if (row < visible_rows_.size()) {
            int data_index = visible_rows_[row].data_index;
            const LogEntry* entry_ptr = data_->entryAt(data_index);
            if (entry_ptr) {
                return *entry_ptr;
            }
        }
    }

    static LogEntry invalid_entry;
    return invalid_entry;
}

const QVector<LogModelCore::BufferedRow>& LogModelCore::visibleRows() const {
    // Main thread only, no lock needed
    return visible_rows_;
}

int LogModelCore::filteredEntryCount() const {
    if (hasActiveFilter()) {
        return static_cast<int>(data_->getFilteredCount());
    }
    return totalEntryCount();
}

void LogModelCore::clear() {
    visible_rows_.clear();  // Main thread only, no lock needed
    current_filter_ = LogFilterCriteria();  // Main thread only, no lock needed
    data_->clear();
    current_file_path_.clear();
}

void LogModelCore::loadFile(const QString& filePath) {
    bool expected = false;
    while (!is_loading_.compare_exchange_weak(expected, true)) {
        if (expected) {
            return;
        }
        expected = false;
    }

    // Clear previous data
    visible_rows_.clear();  // Main thread only, no lock needed
    current_filter_ = LogFilterCriteria();  // Main thread only, no lock needed

    data_->clear();
    cancel_requested_.storeRelaxed(0);
    current_file_path_ = filePath;
    is_loading_.store(true);

    // Start async loading
    QFuture<void> future = QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
    });

    file_load_watcher_->setFuture(future);
}

void LogModelCore::loadFileAsync(const QString& filePath) {
    FileReader reader(filePath);
    if (!reader.open()) {
        emit fileLoaded(false, filePath, "Failed to open file");
        return;
    }

    if (!parseLogFileContent(reader)) {
        return;
    }

    reader.close();

    if (cancel_requested_.loadRelaxed()) {
        emit fileLoaded(false, filePath, "Loading cancelled");
        return;
    }

    // Copy filter on main thread before calling async function
    LogFilterCriteria filter_copy = current_filter_;
    bufferLoadedDataAndNotify(filePath, std::move(filter_copy));
}

bool LogModelCore::parseLogFileContent(FileReader& reader) {
    int line_number = 0;
    LogParser parser;

    while (!reader.atEnd() && !cancel_requested_.loadRelaxed()) {
        QString line = reader.readLine();
        line_number++;

        LogParser::ParseResult result = parser.parseLine(line, line_number);
        if (result.success) {
            data_->addEntry(result.entry);
        }
    }

    return !cancel_requested_.loadRelaxed();
}

void LogModelCore::bufferLoadedDataAndNotify(const QString& filePath, LogFilterCriteria&& filter) {
    // Always use replace mode for initial load (append_mode = false)
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));

    auto temp_buffer = QSharedPointer<QVector<BufferedRow>>::create();
    temp_buffer->reserve(fetch_count);

    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(i);
        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, i, filter);
            temp_buffer->append(row);
        }
    }

    QPointer<LogModelCore> safe_this(this);
    QMetaObject::invokeMethod(safe_this, [safe_this, temp_buffer, filePath]() {
        if (!safe_this) {
            return;
        }

        safe_this->visible_rows_.swap(*temp_buffer);  // Main thread only, no lock needed

        emit safe_this->resetModelAsync();

        bool success = safe_this->data_->entryCount() > 0;
        QString error_message = success ? "" : "No valid entries found in file";
        emit safe_this->fileLoaded(success, filePath, error_message);
    }, Qt::QueuedConnection);
}

void LogModelCore::cancelLoading() {
    if (!is_loading_.load() || is_cancelling_.exchange(true)) {
        return;
    }

    cancel_requested_.storeRelaxed(1);
}

bool LogModelCore::isLoading() const {
    return is_loading_.load();
}

bool LogModelCore::isCancelling() const {
    return is_cancelling_.load();
}

bool LogModelCore::isBuffering() const {
    return is_buffering_.load();
}

void LogModelCore::uninit() {
    uninitAsync();
}

void LogModelCore::uninitAsync() {
    if (uninit_watcher_ && uninit_watcher_->isRunning()) {
        return;
    }

    QPointer<LogModelCore> safe_this(this);
    cancel_requested_.storeRelaxed(1);

    QFuture<void> future = QtConcurrent::run([safe_this]() {
        if (!safe_this) {
            return;
        }

        if (safe_this->file_load_watcher_ && safe_this->file_load_watcher_->isRunning()) {
            safe_this->file_load_watcher_->waitForFinished();
        }

        if (safe_this->buffer_watcher_ && safe_this->buffer_watcher_->isRunning()) {
            safe_this->buffer_watcher_->waitForFinished();
        }

        safe_this->data_->clear();
        safe_this->current_file_path_.clear();  // Main thread only, no lock needed
        safe_this->is_loading_.store(false);
        safe_this->is_cancelling_.store(false);
        safe_this->is_buffering_.store(false);
        safe_this->cancel_requested_.storeRelaxed(0);
    });

    uninit_watcher_->setFuture(future);
}

void LogModelCore::applyFilter(const LogFilterCriteria& filter) {
    // Update current filter (main thread only, no lock needed)
    current_filter_ = filter;

    // Clear buffered data when filter changes
    visible_rows_.clear();

    // Apply filter in background
    applyFilterAsync(filter);
}

void LogModelCore::applyFilterAsync(const LogFilterCriteria& filter) {
    QFuture<void> future = QtConcurrent::run([this, filter]() {
        data_->applyFilter(filter);
        emit updateVisibleData();
    });

    buffer_watcher_->setFuture(future);
}

void LogModelCore::clearFilter() {
    LogFilterCriteria empty_filter;
    applyFilter(empty_filter);
}

bool LogModelCore::hasActiveFilter() const {
    return current_filter_.level_filter_enabled ||
           current_filter_.tag_filter_enabled ||
           current_filter_.regex_filter_enabled;
}

void LogModelCore::bufferVisibleDataAsync(bool append_mode) {
    if (is_buffering_.exchange(true)) {
        return;
    }

    emit bufferingStateChanged(true);

    // Copy filter on main thread (no lock needed, current_filter_ is main thread only)
    LogFilterCriteria filter_copy = current_filter_;
    int start_offset = append_mode ? visible_rows_.size() : 0;

    QPointer<LogModelCore> safe_this(this);
    QFuture<void> future = QtConcurrent::run([this, safe_this, filter = std::move(filter_copy), start_offset, append_mode]() {
        auto buffer = QSharedPointer<QVector<BufferedRow>>::create();
        buffer->reserve(BUFFER_SIZE);

        if (filter.level_filter_enabled ||
            filter.tag_filter_enabled ||
            filter.regex_filter_enabled) {
            bufferFilteredData(buffer, filter, start_offset);
        } else {
            bufferUnfilteredData(buffer, filter, start_offset);
        }

        // Schedule update on main thread
        if (safe_this) {
            QMetaObject::invokeMethod(safe_this, [safe_this, buffer, append_mode]() {
                if (append_mode) {
                    safe_this->visible_rows_.append(*buffer);
                } else {
                    safe_this->visible_rows_.swap(*buffer);
                }
            }, Qt::QueuedConnection);
        }
    });

    buffer_watcher_->setFuture(future);
}


void LogModelCore::bufferFilteredData(QSharedPointer<QVector<BufferedRow>> buffer,
                                        const LogFilterCriteria& filter, int start_offset) {
    const std::vector<size_t>& filtered_indices = data_->getFilteredIndices();
    int total_count = static_cast<int>(filtered_indices.size());
    int fetch_count = std::min(BUFFER_SIZE, total_count - start_offset);
    buffer->reserve(fetch_count);

    for (int i = 0; i < fetch_count; ++i) {
        size_t data_index = filtered_indices[start_offset + i];
        const LogEntry* entry_ptr = data_->entryAt(data_index);

        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, static_cast<int>(data_index), filter);
            buffer->append(row);
        }
    }
}

void LogModelCore::bufferUnfilteredData(QSharedPointer<QVector<BufferedRow>> buffer,
                                         const LogFilterCriteria& filter, int start_offset) {
    int total_count = static_cast<int>(data_->entryCount());
    int fetch_count = std::min(BUFFER_SIZE, total_count - start_offset);
    buffer->reserve(fetch_count);

    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(start_offset + i);

        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, start_offset + i, filter);
            buffer->append(row);
        }
    }
}

LogModelCore::BufferedRow LogModelCore::createBufferedRow(const LogEntry& entry,
                                                          int data_index,
                                                          const LogFilterCriteria& filter) {
    BufferedRow row;
    row.data_index = data_index;
    row.level = QString::fromStdString(entry.level);
    row.timestamp = QString::fromStdString(entry.timestamp);
    row.process_id = QString::number(entry.process_id);
    row.thread_id = QString::number(entry.thread_id);
    row.tag = QString::fromStdString(entry.tag);

    if (filter.regex_filter_enabled) {
        row.content = generateHighlightedContentForEntry(entry, filter);
    } else {
        row.content = QString::fromStdString(entry.content);
    }

    return row;
}

QString LogModelCore::generateHighlightedContentForEntry(const LogEntry& entry,
                                                           const LogFilterCriteria& filter) const {
    const QRegularExpression& regex = filter.getCompiledRegex();

    if (!regex.isValid()) {
        return QString::fromStdString(entry.content);
    }

    QString content_text = QString::fromStdString(entry.content);
    QString highlighted_text = content_text;
    const QString& color_name = filter.regex_highlight_color.name();

    QVector<QPair<size_t, size_t>> matches;
    QRegularExpressionMatchIterator it = regex.globalMatch(content_text);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        size_t start = match.capturedStart();
        size_t end = match.capturedEnd();

        if (end <= content_text.length()) {
            matches.append({start, end});
        }
    }

    if (matches.isEmpty()) {
        return content_text;
    }

    std::sort(matches.begin(), matches.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    for (const auto& match : matches) {
        QString before = content_text.left(match.first);
        QString matched = content_text.mid(match.first, match.second - match.first);
        QString after = content_text.mid(match.second);

        matched = matched.toHtmlEscaped();
        QString highlighted_part = u"<span style=\"background-color: \""_s
                                         % color_name
                                         % u";\">"_s % matched % u"</span>"_s;

        highlighted_text = before % highlighted_part % after;
        content_text = highlighted_text;
    }

    return highlighted_text;
}

QString LogModelCore::applyHighlightToString(const QString& text, size_t start, size_t end,
                                         const QString& color) const {
    if (start >= static_cast<size_t>(text.length()) || end > static_cast<size_t>(text.length())) {
        return text;
    }

    QString before = text.left(static_cast<int>(start));
    QString matched = text.mid(static_cast<int>(start), static_cast<int>(end - start));
    QString after = text.mid(static_cast<int>(end));

    matched = matched.toHtmlEscaped();
    QString highlighted = u"<span style=\"background-color: \""_s
                          % color
                          % u";\">"_s % matched % u"</span>"_s;

    return before % highlighted % after;
}

QStringList LogModelCore::detectedLevels() const {
    const std::unordered_set<std::string>& levels = data_->getDetectedLevels();
    QStringList result;
    result.reserve(static_cast<int>(levels.size()));

    for (const auto& level : levels) {
        result.append(QString::fromStdString(level));
    }

    return result;
}

QStringList LogModelCore::detectedTags() const {
    const std::unordered_set<std::string>& tags = data_->getDetectedTags();
    QStringList result;
    result.reserve(static_cast<int>(tags.size()));

    for (const auto& tag : tags) {
        result.append(QString::fromStdString(tag));
    }

    return result;
}

void LogModelCore::setColorScheme(const ColorScheme& scheme) {
    color_scheme_ = std::make_unique<ColorScheme>(scheme);
    // Rebuffer visible data with new colors
    emit updateVisibleData();
}

const ColorScheme* LogModelCore::colorScheme() const {
    return color_scheme_.get();
}

void LogModelCore::fetchMoreData() {
    // Explicitly use append mode for fetchMore
    bufferVisibleDataAsync(true);
}
