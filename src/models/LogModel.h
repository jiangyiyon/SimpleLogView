#ifndef LOGMODEL_H
#define LOGMODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include <QAtomicInt>
#include <QFutureWatcher>  // Add this include which might be missing
#include <QColor>
#include <QFuture>
#include <QPointer>

#include "ParsedLogData.h"
#include "ColorScheme.h"
#include "LogFilterCriteria.h"

/**
 * @brief Log data model with lazy loading and Observer pattern
 *
 * @details Implements QAbstractTableModel for efficient display of log entries.
 * Uses lazy loading with chunked file reading for performance.
 *
 * Performance optimizations:
 * - Lazy loading with canFetchMore() and fetchMore()
 * - Circular buffer for visible rows
 * - Batch updates with beginInsertRows()/endInsertRows()
 *
 * @pattern Observer (Design Pattern)
 * @role ConcreteSubject (Observer pattern participant)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class LogModel : public QAbstractTableModel {
    Q_OBJECT

public:
    // Column indices
    enum Column {
        ColumnLevel = 0,
        ColumnTime = 1,
        ColumnProcessId = 2,
        ColumnThreadId = 3,
        ColumnTag = 4,
        ColumnContent = 5,
        ColumnCount = 6
    };

    // Constructor
    explicit LogModel(QObject* parent = nullptr);

    // Destructor
    ~LogModel() override;

    // QAbstractTableModel overrides
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                       int role = Qt::DisplayRole) const override;

    // Lazy loading
    bool canFetchMore(const QModelIndex& parent = QModelIndex()) const override;
    void fetchMore(const QModelIndex& parent = QModelIndex()) override;

    // File operations
    void loadFile(const QString& filePath);
    void uninit();  // Async cleanup before destruction
    void cancelLoading();
    bool isLoading() const;
    bool isCancelling() const;
    void clear();

    // Data access
    const LogEntry& entryAt(int row) const;
    int totalEntryCount() const;

    // Filtered data
    void applyFilter(const LogFilterCriteria& filter);
    void clearFilter();

    // Get detected levels/tags from parsed data
    QStringList detectedLevels() const;
    QStringList detectedTags() const;

    // Colors
    void setColorScheme(const ColorScheme& scheme);
    const ColorScheme* colorScheme() const;

signals:
    /**
     * @brief File loaded signal
     *
     * @param success True if file loaded successfully
     * @param filePath Path to loaded file
     * @param error_message Error message if success is false
     *
     * Observer pattern: Notifies observers (Presenter) of load completion
     */
    void fileLoaded(bool success, const QString& filePath, const QString& error_message);

    /**
     * @brief Signal to update visible data on main thread
     *
     * This signal is emitted from worker thread and handled on main thread
     * to safely update visible_rows_ and reset the model
     */
    void updateVisibleData();

    /**
     * @brief Signal to reset model asynchronously
     *
     * Emitted to avoid calling beginResetModel() directly from loadFileAsync,
     * preventing potential issues with Qt's model callbacks
     */
    void resetModelAsync();

    /**
     * @brief Signal emitted when buffering starts
     *
     * @param loading True if buffering is in progress
     *
     * Observer pattern: Notifies observers (Presenter) of buffering state
     */
    void bufferingStateChanged(bool buffering);

    /**
     * @brief Signal emitted when uninit completes
     *
     * Called after async cleanup is done, UI can then safely destroy the model
     */
    void uninitCompleted();

private:
    // Data
    QPointer<ParsedLogData> data_;
    std::unique_ptr<ColorScheme> color_scheme_;

    // Lazy loading buffer
    struct BufferedRow {
        int data_index;  // Index in data_->entries_
        QString level;
        QString timestamp;
        QString process_id;
        QString thread_id;
        QString tag;
        QString content;  // Original content or highlighted content (HTML) if regex filter enabled
    };
    QVector<BufferedRow> visible_rows_;

    // Current filter (to distinguish "no filter" from "filter with 0 results")
    LogFilterCriteria current_filter_;

    // Loading state
    std::atomic_bool is_loading_ = false;
    std::atomic_bool is_cancelling_ = false;
    std::atomic_bool is_buffering_ = false;
    QString current_file_path_;

    // Threading
    QFutureWatcher<void>* file_load_watcher_;
    QFutureWatcher<void>* buffer_watcher_;
    QFutureWatcher<void>* uninit_watcher_;
    QAtomicInt cancel_requested_;

    // Helper methods
    void bufferRow(int data_index);
    QString formatDisplayRole(const QModelIndex& index) const;
    QString formatTooltipRole(const QModelIndex& index) const;
    QVariant formatForegroundRole(const QModelIndex& index) const;
    QString generateHighlightedContent(const LogEntry& entry) const;

    // Internal helper: check if we can fetch more
    bool checkCanFetchMoreInternal() const;

    // Async loading helper
    void loadFileAsync(const QString& filePath);
    void applyFilterAsync(const LogFilterCriteria& filter);
    void bufferVisibleDataAsync();
    void uninitAsync();
    void cleanupResources();

    // Buffering helper methods (worker thread)
    void bufferDataInBackground();
    void bufferFilteredData(QSharedPointer<QVector<BufferedRow>> buffer);
    void bufferUnfilteredData(QSharedPointer<QVector<BufferedRow>> buffer);
    BufferedRow createBufferedRow(const LogEntry& entry, int data_index);
    QString generateHighlightedContentForEntry(const LogEntry& entry) const;
    QString applyHighlightToString(const QString& text, size_t start, size_t end,
                                const QString& color) const;
    bool hasActiveFilter() const;
    void swapBuffersOnMainThread(QSharedPointer<QVector<BufferedRow>> new_buffer);

    // Internal helper: get entry at row (main thread only)
    const LogEntry& entryAtInternal(int row) const;

    // File loading helpers
    bool parseLogFileContent(QTextStream& in);
    void bufferLoadedDataAndNotify(const QString& filePath);

    // Buffer size for lazy loading (number of rows to keep in memory)
    static constexpr int BUFFER_SIZE = 100;
};

#endif // LOGMODEL_H
