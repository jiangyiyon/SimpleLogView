#ifndef LOGMODELCORE_H
#define LOGMODELCORE_H

#include <QObject>
#include <QVector>
#include <QAtomicInt>
#include <QFutureWatcher>
#include <QFuture>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <memory>

#include "ParsedLogData.h"
#include "ColorScheme.h"
#include "LogFilterCriteria.h"
#include "../utils/FileReader.h"

/**
 * @brief Core log data model without Qt UI dependencies
 *
 * @details Contains all business logic for log data management,
 * file loading, filtering, and buffering without QAbstractTableModel.
 *
 * This separation allows:
 * - Independent testing without Qt framework
 * - Clear separation of concerns
 * - Potential for different UI framework adapters
 *
 * @author SimpleLogView Team
 * @date 2026-01-23
 */
class LogModelCore : public QObject {
    Q_OBJECT

public:
    // Buffer structure for visible rows
    struct BufferedRow {
        int data_index;  // Index in data_->entries_
        QString level;
        QString timestamp;
        QString process_id;
        QString thread_id;
        QString tag;
        QString content;  // Original content or highlighted content (HTML) if regex filter enabled
    };

    explicit LogModelCore(QObject* parent = nullptr);
    ~LogModelCore();

    // Data access
    int totalEntryCount() const;
    const LogEntry& entryAt(int row) const;
    const QVector<BufferedRow>& visibleRows() const;

    // File operations
    void loadFile(const QString& filePath);
    void uninit();
    void cancelLoading();
    bool isLoading() const;
    bool isCancelling() const;
    bool isBuffering() const;
    void clear();

    // Filter operations
    void applyFilter(const LogFilterCriteria& filter);
    void fetchMoreData();
    void clearFilter();
    bool hasActiveFilter() const;
    int filteredEntryCount() const;

    // Get detected levels/tags from parsed data
    QStringList detectedLevels() const;
    QStringList detectedTags() const;

    // Colors
    void setColorScheme(const ColorScheme& scheme);
    const ColorScheme* colorScheme() const;

signals:
    void fileLoaded(bool success, const QString& filePath, const QString& error_message);
    void updateVisibleData();
    void resetModelAsync();
    void bufferingStateChanged(bool buffering);
    void uninitCompleted();

private:
    // Data
    QPointer<ParsedLogData> data_;
    std::unique_ptr<ColorScheme> color_scheme_;
    QVector<BufferedRow> visible_rows_;  // Main thread only
    LogFilterCriteria current_filter_;  // Main thread only, no lock needed

    // Loading state
    std::atomic_bool is_loading_;
    std::atomic_bool is_cancelling_;
    std::atomic_bool is_buffering_;
    QString current_file_path_;

    // Threading
    QFutureWatcher<void>* file_load_watcher_;
    QFutureWatcher<void>* buffer_watcher_;
    QFutureWatcher<void>* uninit_watcher_;
    QAtomicInt cancel_requested_;

    // Helper methods
    QString applyHighlightToString(const QString& text, size_t start, size_t end,
                                const QString& color) const;

    // Async operations
    void loadFileAsync(const QString& filePath);
    void applyFilterAsync(const LogFilterCriteria& filter);
    void bufferVisibleDataAsync(bool append_mode = false);
    void uninitAsync();
    void cleanupResources();

    // Buffering helper methods (worker thread)
    void bufferFilteredData(QSharedPointer<QVector<BufferedRow>> buffer, const LogFilterCriteria& filter, int start_offset = 0);
    void bufferUnfilteredData(QSharedPointer<QVector<BufferedRow>> buffer, const LogFilterCriteria& filter, int start_offset = 0);
    BufferedRow createBufferedRow(const LogEntry& entry, int data_index, const LogFilterCriteria& filter);
    QString generateHighlightedContentForEntry(const LogEntry& entry, const LogFilterCriteria& filter) const;

    // File loading helpers
    bool parseLogFileContent(FileReader& reader);
    void bufferLoadedDataAndNotify(const QString& filePath, LogFilterCriteria&& filter);

    // Buffer size for lazy loading
    static constexpr int BUFFER_SIZE = 100;
};

#endif // LOGMODELCORE_H
