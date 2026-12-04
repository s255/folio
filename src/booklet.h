#pragma once

#include <QColor>
#include <QDate>
#include <QHash>
#include <QImage>
#include <QJsonObject>
#include <QRectF>
#include <QString>

class QPainter;

// One landscape A4 sheet, eight panels. The top row is drawn upside down so it
// reads after the top half is folded away, the same fold as a pocket booklet.
struct Booklet {
    QString name;
    QString day;
    QString contacts;
    QString tasks;
    QString weather;
    QString route;
    QString notes;
    QString paperApp = QStringLiteral("lines");
    double originLat = 0;
    double originLon = 0;
    bool originKnown = false;
    QHash<QString, double> distances;

    static Booklet fresh();
    static bool fromJson(const QJsonObject &object, Booklet *booklet);
    QJsonObject toJson() const;

    QString textForPanel(int panel) const;
    void setTextForPanel(int panel, const QString &text);

    static QRectF pageRect();
    static QRectF fitted(const QRectF &target);
    static QRectF panelRect(int index);
    static int panelAt(const QRectF &target, const QPointF &pos);

    static QImage raster(const Booklet &booklet, const QDate &date, int selected, const QColor &accent, bool chrome);
    static bool writePdf(const QString &path, const Booklet &booklet, const QDate &date, QString *errorMessage);

    static QString forecastLine(const QByteArray &json, QString *errorMessage);
    static QString forecastPlace(const QByteArray &json);
    static QString forecastSpan(const QByteArray &json);
    static bool forecastCoord(const QByteArray &json, double *latitude, double *longitude);
    static double distanceKm(double lat1, double lon1, double lat2, double lon2);
    static QString stopName(const QString &line);
};
