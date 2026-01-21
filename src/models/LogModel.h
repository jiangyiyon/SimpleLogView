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
        QString content;
    };
    QVector<BufferedRow> visible_rows_;

    // Current filter (to distinguish "no filter" from "filter with 0 results")
    LogFilterCriteria current_filter_;

    // Loading state
    std::atomic_bool is_loading_ = false;
    std::atomic_bool is_cancelling_ = false;
    std::atomic_bool is_buffering_ = false;
    int total_lines_;
    QString current_file_path_;

    // Threading
    QFutureWatcher<void>* file_load_watcher_;
    QFutureWatcher<void>* buffer_watcher_;
    QAtomicInt cancel_requested_;

    // Helper methods
    void bufferRow(int data_index);
    QString formatDisplayRole(const QModelIndex& index) const;
    QString formatTooltipRole(const QModelIndex& index) const;
    QVariant formatForegroundRole(const QModelIndex& index) const;
    void bufferVisibleData();

    // Internal helper: check if we can fetch more
    bool checkCanFetchMoreInternal() const;

    // Async loading helper
    void loadFileAsync(const QString& filePath);
    void bufferVisibleDataAsync();
    void cleanupResources();

    // Internal helper: get entry at row (main thread only)
    const LogEntry& entryAtInternal(int row) const;

    // Buffer size for lazy loading (number of rows to keep in memory)
    static constexpr int BUFFER_SIZE = 500;
};

#endif // LOGMODEL_H
