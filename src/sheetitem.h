#pragma once

#include <QColor>
#include <QQuickPaintedItem>

class SheetItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QObject *source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY accentChanged)

public:
    explicit SheetItem(QQuickItem *parent = nullptr);

    QObject *source() const { return m_source; }
    void setSource(QObject *source);
    QColor accent() const { return m_accent; }
    void setAccent(const QColor &accent);

    void paint(QPainter *painter) override;

signals:
    void sourceChanged();
    void accentChanged();
    void panelPressed(int index);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QObject *m_source = nullptr;
    QColor m_accent = QColor("#FFD60A");
};
