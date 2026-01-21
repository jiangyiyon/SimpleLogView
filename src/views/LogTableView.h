#ifndef LOGTABLEVIEW_H
#define LOGTABLEVIEW_H

#include <QTableView>
#include <QAbstractTableModel>

/**
 * @brief Custom QTableView for log entries
 *
 * @details Extends QTableView for 6-column log display
 * with optimizations for large datasets (100k+ rows).
 *
 * Performance optimizations:
 * - Fixed row heights (24px) for dramatically faster rendering
 * - ScrollPerPixel for smooth scrolling
 * - Word wrap disabled for content column
 * - stretchLastSection for automatic column adjustment (avoids expensive resizeColumnsToContents on resize)
 * - Sorting disabled (LogModel doesn't support it)
 * - Column width customization
 * - resizeColumnsToContents only called once after data load
 *
 * @pattern None (View component)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class LogTableView : public QTableView {
    Q_OBJECT

public:
    // Constructor
    explicit LogTableView(QWidget* parent = nullptr);

    // Destructor
    ~LogTableView() override;

    // Set model
    void setModel(QAbstractTableModel* model);

    // Column configuration
    void setColumnWidth(int column, int width);
    int getColumnWidth(int column) const;

    // Auto-resize columns
    void resizeColumnsToContents();

    // Selection handling
    void selectAllRows();
    void copySelectedRowsToClipboard();
    int selectedRowCount() const;

protected:
    // Override context menu event
    void contextMenuEvent(QContextMenuEvent* event) override;

    // Override key press events for shortcuts
    void keyPressEvent(QKeyEvent* event) override;

private:
    // Helper methods
    void setupContextMenu();
    void setupHighlightDelegate();
    void copySelectedRows();
    QString getSelectedRowsAsText() const;
    int getRowIndex(const QModelIndex& index);

    // Context menu actions
    QAction* copy_action_;
    QAction* select_all_action_;
};

#endif // LOGTABLEVIEW_H
