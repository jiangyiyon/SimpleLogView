#ifndef HIGHLIGHTDELEGATE_H
#define HIGHLIGHTDELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>

/**
 * @brief Delegate for rendering text with highlights
 *
 * @details Custom delegate that renders text with highlighted
 * portions using background colors. Supports HTML-style highlighting.
 *
 * @pattern None (Qt Delegate)
 *
 * @author SimpleLogView Team
 * @date 2026-01-21
 */
class HighlightDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit HighlightDelegate(QObject* parent = nullptr);
    ~HighlightDelegate() override = default;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

    QSize sizeHint(const QStyleOptionViewItem& option,
                  const QModelIndex& index) const override;
};

#endif // HIGHLIGHTDELEGATE_H
