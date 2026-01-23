#include "LogTableView.h"
#include "HighlightDelegate.h"
#include <QClipboard>
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QHeaderView>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QDebug>
#include <QPointer>

LogTableView::LogTableView(QWidget* parent)
    : QTableView(parent)
{
    // Performance optimizations
    setWordWrap(false); // Disable word wrap for better performance
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setDragEnabled(false); // Disable drag for better performance
    setDragDropMode(QAbstractItemView::NoDragDrop);
    setDropIndicatorShown(false);

    // ScrollPerPixel for smoother scrolling
    setVerticalScrollMode(ScrollPerPixel);
    setHorizontalScrollMode(ScrollPerPixel);

    // Optimize rendering - CRITICAL: uniform row heights dramatically improve performance
    verticalHeader()->setDefaultSectionSize(24); // Set uniform row height
    verticalHeader()->setSectionResizeMode(QHeaderView::Fixed); // Fixed size for all rows

    // Disable sorting - LogModel doesn't support it yet
    setSortingEnabled(false);
    setCornerButtonEnabled(true);
    setAlternatingRowColors(true); // Better readability

    // Performance: defer layout updates until scrolling stops
    setViewportMargins(0, 0, 0, 0);

    // Show grid with light gray color (Qt 6: setGridStyle is deprecated, use showGrid)
    setShowGrid(true);
    setStyleSheet("QTableView::item { border: 1px solid #c8c8c8; }");

    // Set header properties
    QHeaderView* header = horizontalHeader();
    header->setStretchLastSection(true); // Allow last column to stretch
    header->setSortIndicatorShown(false); // Hide sort indicator (sorting disabled)
    header->setSectionsMovable(false); // Prevent column reordering for MVP

    // Optimize header performance
    header->setHighlightSections(false); // Don't highlight section on hover
    header->setSectionsClickable(true);

    // Setup highlight delegate for content column
    setupHighlightDelegate();
}

LogTableView::~LogTableView() {
}

void LogTableView::setModel(QAbstractTableModel* model) {
    QTableView::setModel(model);

    // Set initial column widths (fixed widths for better performance)
    setColumnWidth(0, 80);   // Level
    setColumnWidth(1, 150);  // Time
    setColumnWidth(2, 80);   // Process ID
    setColumnWidth(3, 80);   // Thread ID
    setColumnWidth(4, 100);  // Tag
    setColumnWidth(5, 500);  // Content (largest)

    // Use stretchLastSection to automatically adjust content column to fill remaining space
    // This is much more efficient than calling resizeColumnsToContents on every resize
    horizontalHeader()->setStretchLastSection(true);
}

void LogTableView::setupHighlightDelegate() {
    // Set highlight delegate for content column (column 5)
    HighlightDelegate* content_delegate = new HighlightDelegate(this);
    setItemDelegateForColumn(5, content_delegate);
}

void LogTableView::setColumnWidth(int column, int width) {
    QTableView::setColumnWidth(column, width);
}

int LogTableView::getColumnWidth(int column) const {
    return columnWidth(column);
}

void LogTableView::resizeColumnsToContents() {
    QHeaderView* header = horizontalHeader();

    // Set minimum/maximum section sizes first to constrain auto-sizing
    header->setMinimumSectionSize(80);  // Global minimum width
    header->setMaximumSectionSize(2000); // Global maximum width

    // Only resize columns that don't have explicit widths set
    // This is much more efficient than resizing all columns
    QTableView::resizeColumnsToContents();

    // Ensure specific columns have minimum widths
    if (header->count() > 5) {
        int w = header->sectionSize(0);
        if (w < 80) header->resizeSection(0, 80);   // Level

        w = header->sectionSize(1);
        if (w < 100) header->resizeSection(1, 100);  // Time

        w = header->sectionSize(2);
        if (w < 80) header->resizeSection(2, 80);   // Process ID

        w = header->sectionSize(3);
        if (w < 80) header->resizeSection(3, 80);   // Thread ID

        w = header->sectionSize(4);
        if (w < 100) header->resizeSection(4, 100);  // Tag

        w = header->sectionSize(5);
        if (w < 200) header->resizeSection(5, 200);  // Content
        if (w > 2000) header->resizeSection(5, 2000);
    }

    // Re-enable stretch last section after resize
    header->setStretchLastSection(true);
}

void LogTableView::selectAllRows() {
    if (!model()) {
        return;
    }

    // Select all rows
    QTableView::selectAll();
}

void LogTableView::copySelectedRowsToClipboard() {
    copySelectedRows();

    // Optional: Show feedback
    qDebug() << "Copied" << selectedRowCount() << "rows to clipboard";
}

void LogTableView::copySelectedRows() {
    if (!model()) {
        return;
    }

    QString text = getSelectedRowsAsText();
    if (!text.isEmpty()) {
        QApplication::clipboard()->setText(text);
    }
}

int LogTableView::selectedRowCount() const {
    return selectionModel()->selectedRows().size();
}

void LogTableView::contextMenuEvent(QContextMenuEvent* event) {
    // Show context menu at cursor position
    QMenu menu(this);

    // Use QPointer to ensure safe access in lambda if menu is destroyed
    QPointer<LogTableView> self = this;

    // Add copy action - set menu as parent for automatic cleanup
    QAction* copy_action = menu.addAction("Copy");
    copy_action->setShortcut(QKeySequence::Copy);
    QMetaObject::Connection copy_conn = connect(copy_action, &QAction::triggered, this, [self]() {
        if (self) {
            self->copySelectedRowsToClipboard();
        }
    });

    // Add select all action - set menu as parent for automatic cleanup
    QAction* select_all_action = menu.addAction("Select All");
    select_all_action->setShortcut(QKeySequence::SelectAll);
    QMetaObject::Connection select_all_conn = connect(select_all_action, &QAction::triggered, this, [self]() {
        if (self) {
            self->selectAllRows();
        }
    });

    // Show menu at global position
    menu.exec(event->globalPos());

    // Explicitly disconnect connections after menu closes
    disconnect(copy_conn);
    disconnect(select_all_conn);
}

void LogTableView::keyPressEvent(QKeyEvent* event) {
    // Handle Ctrl+C for copy
    if (event->matches(QKeySequence::Copy)) {
        copySelectedRowsToClipboard();
        event->accept();
        return;
    }

    // Handle Ctrl+A for select all
    if (event->matches(QKeySequence::SelectAll)) {
        selectAllRows();
        event->accept();
        return;
    }

    // Handle Escape to clear selection
    if (event->key() == Qt::Key_Escape) {
        clearSelection();
        event->accept();
        return;
    }

    QTableView::keyPressEvent(event);
}

QString LogTableView::getSelectedRowsAsText() const {
    QString result;
    auto* model = qobject_cast<QAbstractTableModel*>(this->model());

    if (!model) {
        return result;
    }

    QModelIndexList selected_indices = selectionModel()->selectedRows();

    for (const QModelIndex& index : selected_indices) {
        // Get original log format (raw_line) for each row
        int row = index.row();

        QModelIndex level_index = model->index(row, 0); // Level column
        QString level = model->data(level_index, Qt::DisplayRole).toString();

        QModelIndex time_index = model->index(row, 1); // Time column
        QString time = model->data(time_index, Qt::DisplayRole).toString();

        QModelIndex pid_index = model->index(row, 2); // Process ID column
        QString pid = model->data(pid_index, Qt::DisplayRole).toString();

        QModelIndex tid_index = model->index(row, 3); // Thread ID column
        QString tid = model->data(tid_index, Qt::DisplayRole).toString();

        QModelIndex tag_index = model->index(row, 4); // Tag column
        QString tag = model->data(tag_index, Qt::DisplayRole).toString();

        QModelIndex content_index = model->index(row, 5); // Content column
        QString content = model->data(content_index, Qt::DisplayRole).toString();

        // Format as original log format: [LEVEL]TIME[PID,TID] tag:TAG MESSAGE
        QString formatted_line = QString("[%1]%2[%3,%4] tag:%5 %6")
                                     .arg(level)
                                     .arg(time)
                                     .arg(pid)
                                     .arg(tid)
                                     .arg(tag)
                                     .arg(content);

        result += formatted_line + "\n";
    }

    return result;
}

// Helper to get row number from tooltip data
int LogTableView::getRowIndex(const QModelIndex& index) {
    if (!index.isValid()) {
        return -1;
    }

    QVariant tooltip_data = this->model()->data(index, Qt::ToolTipRole);
    if (!tooltip_data.isValid() || !tooltip_data.canConvert<QString>()) {
        return -1;
    }

    QString tooltip = tooltip_data.toString();

    // Extract row number from tooltip (if needed)
    // Format: "[LEVEL]TIME[PID,TID] tag:TAG MESSAGE"
    // Can extract original data to reconstruct

    return index.row();
}
