#ifndef LOGTABLEMODEL_H
#define LOGTABLEMODEL_H

#include <QAbstractTableModel>
#include <QModelIndex>
#include <QVariant>
#include "LogModelCore.h"

/**
 * @brief Qt Table Model adapter for LogModelCore
 *
 * @details Bridges between LogModelCore (business logic) and Qt's
 * QAbstractTableModel (UI framework). Implements Qt model interface
 * while delegating data operations to LogModelCore.
 *
 * @pattern Adapter (Design Pattern)
 * @author SimpleLogView Team
 * @date 2026-01-23
 */
class LogTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    // Column indices (must match LogModelCore::BufferedRow)
    enum Column {
        ColumnLevel = 0,
        ColumnTime = 1,
        ColumnProcessId = 2,
        ColumnThreadId = 3,
        ColumnTag = 4,
        ColumnContent = 5,
        ColumnCount = 6
    };

    explicit LogTableModel(QObject* parent = nullptr);
    ~LogTableModel() override;

    // Set the core model
    void setCoreModel(LogModelCore* core);
    LogModelCore* coreModel() const;

    // QAbstractTableModel overrides
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                       int role = Qt::DisplayRole) const override;

    // Lazy loading
    bool canFetchMore(const QModelIndex& parent = QModelIndex()) const override;
    void fetchMore(const QModelIndex& parent = QModelIndex()) override;

    // Forward to core model
    void loadFile(const QString& filePath);
    void uninit();
    void cancelLoading();
    bool isLoading() const;
    bool isCancelling() const;
    bool isBuffering() const;
    void clear();

    const LogEntry& entryAt(int row) const;
    int totalEntryCount() const;

    void applyFilter(const LogFilterCriteria& filter);
    void clearFilter();
    bool hasActiveFilter() const;

    QStringList detectedLevels() const;
    QStringList detectedTags() const;

    void setColorScheme(const ColorScheme& scheme);
    const ColorScheme* colorScheme() const;

signals:
    // Forward signals from core model
    void fileLoaded(bool success, const QString& filePath, const QString& error_message);
    void bufferingStateChanged(bool buffering);
    void uninitCompleted();

private slots:
    // Handle signals from core model
    void onCoreFileLoaded(bool success, const QString& filePath, const QString& error_message);
    void onCoreResetModel();
    void onCoreBufferingStateChanged(bool buffering);
    void onCoreUninitCompleted();

private:
    LogModelCore* core_model_;

    QString formatDisplayRole(const QModelIndex& index) const;
    QString formatTooltipRole(const QModelIndex& index) const;
    QVariant formatForegroundRole(const QModelIndex& index) const;
};

#endif // LOGTABLEMODEL_H
