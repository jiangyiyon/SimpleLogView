#include "HighlightDelegate.h"
#include <QTextDocument>
#include <QTextCursor>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QStyle>

HighlightDelegate::HighlightDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {
}

void HighlightDelegate::paint(QPainter* painter,
                            const QStyleOptionViewItem& option,
                            const QModelIndex& index) const {
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    // Check if the display text contains HTML (our highlight markup)
    QString text = opt.text;

    // If text doesn't contain HTML, use default rendering
    if (!text.contains("<span")) {
        QStyledItemDelegate::paint(painter, opt, index);
        return;
    }

    painter->save();

    // Draw background
    if (opt.backgroundBrush.style() != Qt::NoBrush) {
        painter->fillRect(opt.rect, opt.backgroundBrush);
    }

    // Use QTextDocument to render HTML
    QTextDocument doc;
    doc.setHtml(text);
    doc.setTextWidth(opt.rect.width());

    // Calculate vertical alignment
    int margin = 2;
    int content_height = static_cast<int>(doc.documentLayout()->documentSize().height());
    int vertical_offset = (opt.rect.height() - content_height) / 2;

    painter->translate(opt.rect.left() + margin, opt.rect.top() + vertical_offset);
    doc.drawContents(painter);

    painter->restore();
}

QSize HighlightDelegate::sizeHint(const QStyleOptionViewItem& option,
                                 const QModelIndex& index) const {
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    QString text = opt.text;

    // If text contains HTML, calculate size based on rendered HTML
    if (text.contains("<span")) {
        QTextDocument doc;
        doc.setHtml(text);
        doc.setTextWidth(opt.rect.width());
        QSize size(static_cast<int>(doc.documentLayout()->documentSize().width()),
                  static_cast<int>(doc.documentLayout()->documentSize().height()));

        return size;
    }

    // Otherwise use default size hint
    return QStyledItemDelegate::sizeHint(option, index);
}
