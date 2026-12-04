#include "sheetitem.h"

#include "backend.h"

#include <QMouseEvent>
#include <QPainter>

SheetItem::SheetItem(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setAcceptedMouseButtons(Qt::LeftButton);
}

void SheetItem::setSource(QObject *source) {
    if (m_source == source)
        return;
    if (m_source)
        disconnect(m_source, nullptr, this, nullptr);
    m_source = source;
    if (auto *backend = qobject_cast<Backend *>(source))
        connect(backend, &Backend::changed, this, &QQuickItem::update);
    emit sourceChanged();
    update();
}

void SheetItem::setAccent(const QColor &accent) {
    if (m_accent == accent)
        return;
    m_accent = accent;
    emit accentChanged();
    update();
}

void SheetItem::paint(QPainter *painter) {
    auto *backend = qobject_cast<Backend *>(m_source);
    if (!backend)
        return;
    backend->paint(painter, QRectF(0, 0, width(), height()), m_accent, true);
}

void SheetItem::mousePressEvent(QMouseEvent *event) {
    const int index = Booklet::panelAt(QRectF(0, 0, width(), height()), event->position());
    if (index >= 0)
        emit panelPressed(index);
    event->accept();
}
