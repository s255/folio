#include "booklet.h"

#include <cmath>

#include <QCoreApplication>
#include <QFont>
#include <QFontMetricsF>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTemporaryFile>

namespace {

const char *kApps[] = {"lines", "convert", "table", "riddle"};

QString trText(const char *source) {
    return QCoreApplication::translate("Booklet", source);
}

QFont inkFont(int pixelSize, bool bold = false) {
    QFont font;
    font.setFamilies({QStringLiteral("Noto Sans"), QStringLiteral("sans-serif")});
    font.setPixelSize(pixelSize);
    font.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    return font;
}

QStringList nonempty(const QString &text) {
    QStringList lines;
    for (const QString &line : text.split('\n')) {
        if (!line.trimmed().isEmpty())
            lines.append(line.trimmed());
    }
    return lines;
}

void drawRules(QPainter *painter, const QRectF &body, int skip) {
    painter->save();
    QPen pen(QColor("#c8c8c8"));
    pen.setWidthF(0.6);
    painter->setPen(pen);
    for (qreal y = body.top() + skip; y < body.bottom() - 2; y += 18)
        painter->drawLine(QPointF(body.left(), y), QPointF(body.right(), y));
    painter->restore();
}

void drawWrapped(QPainter *painter, const QRectF &rect, const QString &text, const QFont &font, const QColor &color) {
    painter->setFont(font);
    painter->setPen(color);
    painter->drawText(rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, text);
}

} // namespace

Booklet Booklet::fresh() {
    return {};
}

bool Booklet::fromJson(const QJsonObject &object, Booklet *booklet) {
    if (object.value(QStringLiteral("version")).toInt() != 1)
        return false;
    const QStringList keys{QStringLiteral("name"), QStringLiteral("day"), QStringLiteral("contacts"),
                           QStringLiteral("tasks"), QStringLiteral("weather"), QStringLiteral("route"),
                           QStringLiteral("notes"), QStringLiteral("paperApp")};
    for (const QString &key : keys) {
        if (object.contains(key) && !object.value(key).isString())
            return false;
    }
    Booklet next = fresh();
    next.name = object.value(QStringLiteral("name")).toString();
    next.day = object.value(QStringLiteral("day")).toString();
    next.contacts = object.value(QStringLiteral("contacts")).toString();
    next.tasks = object.value(QStringLiteral("tasks")).toString();
    next.weather = object.value(QStringLiteral("weather")).toString();
    next.route = object.value(QStringLiteral("route")).toString();
    next.notes = object.value(QStringLiteral("notes")).toString();
    const QString app = object.value(QStringLiteral("paperApp")).toString(QStringLiteral("lines"));
    bool known = false;
    for (const char *id : kApps)
        known = known || app == QLatin1String(id);
    if (!known)
        return false;
    next.paperApp = app;
    const QJsonArray origin = object.value(QStringLiteral("origin")).toArray();
    if (origin.size() == 2 && origin.at(0).isDouble() && origin.at(1).isDouble()) {
        next.originLat = origin.at(0).toDouble();
        next.originLon = origin.at(1).toDouble();
        next.originKnown = true;
    }
    const QJsonObject distances = object.value(QStringLiteral("distances")).toObject();
    for (auto it = distances.begin(); it != distances.end(); ++it) {
        if (it.value().isDouble())
            next.distances.insert(it.key(), it.value().toDouble());
    }
    *booklet = next;
    return true;
}

QJsonObject Booklet::toJson() const {
    QJsonObject distances;
    for (auto it = this->distances.cbegin(); it != this->distances.cend(); ++it)
        distances.insert(it.key(), it.value());
    QJsonObject object{{QStringLiteral("version"), 1},
                       {QStringLiteral("name"), name},
                       {QStringLiteral("day"), day},
                       {QStringLiteral("contacts"), contacts},
                       {QStringLiteral("tasks"), tasks},
                       {QStringLiteral("weather"), weather},
                       {QStringLiteral("route"), route},
                       {QStringLiteral("notes"), notes},
                       {QStringLiteral("paperApp"), paperApp},
                       {QStringLiteral("distances"), distances}};
    if (originKnown)
        object.insert(QStringLiteral("origin"), QJsonArray{originLat, originLon});
    return object;
}

QString Booklet::textForPanel(int panel) const {
    switch (panel) {
    case 0: return weather;
    case 1: return tasks;
    case 2: return route;
    case 4: return notes;
    case 5: return contacts;
    case 6: return day;
    case 7: return name;
    default: return {};
    }
}

void Booklet::setTextForPanel(int panel, const QString &text) {
    switch (panel) {
    case 0: weather = text; break;
    case 1: tasks = text; break;
    case 2: route = text; break;
    case 4: notes = text; break;
    case 5: contacts = text; break;
    case 6: day = text; break;
    case 7: name = text.simplified(); break;
    default: break;
    }
}

QRectF Booklet::pageRect() {
    return QRectF(0, 0, 841.89, 595.28);
}

QRectF Booklet::fitted(const QRectF &target) {
    const QRectF page = pageRect();
    const qreal aspect = page.width() / page.height();
    qreal width = target.width();
    qreal height = width / aspect;
    if (height > target.height()) {
        height = target.height();
        width = height * aspect;
    }
    return QRectF(target.x() + (target.width() - width) / 2, target.y() + (target.height() - height) / 2, width, height);
}

QRectF Booklet::panelRect(int index) {
    const QRectF page = pageRect();
    const qreal margin = 20;
    const qreal gap = 8;
    const qreal width = (page.width() - 2 * margin - 3 * gap) / 4.0;
    const qreal height = (page.height() - 2 * margin - gap) / 2.0;
    const int column = index % 4;
    const int row = index / 4;
    return QRectF(margin + column * (width + gap), margin + row * (height + gap), width, height);
}

int Booklet::panelAt(const QRectF &target, const QPointF &pos) {
    const QRectF box = fitted(target);
    if (!box.contains(pos))
        return -1;
    const QRectF page = pageRect();
    const QPointF onPage((pos.x() - box.x()) / box.width() * page.width(),
                         (pos.y() - box.y()) / box.height() * page.height());
    for (int i = 0; i < 8; ++i)
        if (panelRect(i).contains(onPage))
            return i;
    return -1;
}

QString Booklet::forecastLine(const QByteArray &json, QString *errorMessage) {
    const QJsonObject current = QJsonDocument::fromJson(json).object()
                                    .value(QStringLiteral("current_condition")).toArray().at(0).toObject();
    const QString temp = current.value(QStringLiteral("temp_C")).toString();
    const QString desc = current.value(QStringLiteral("weatherDesc")).toArray().at(0).toObject()
                             .value(QStringLiteral("value")).toString();
    bool ok = false;
    temp.toInt(&ok);
    if (!ok) {
        if (errorMessage)
            *errorMessage = trText("Could not fetch the weather.");
        return {};
    }
    return desc.isEmpty() ? temp + QChar(0x00B0) : temp + QChar(0x00B0) + QLatin1Char(' ') + desc;
}

QString Booklet::forecastPlace(const QByteArray &json) {
    const QJsonArray areas = QJsonDocument::fromJson(json).object().value(QStringLiteral("nearest_area")).toArray();
    if (areas.isEmpty())
        return {};
    return areas.at(0).toObject().value(QStringLiteral("areaName")).toArray().at(0).toObject()
        .value(QStringLiteral("value")).toString();
}

QString Booklet::forecastSpan(const QByteArray &json) {
    const QJsonObject day = QJsonDocument::fromJson(json).object().value(QStringLiteral("weather")).toArray().at(0).toObject();
    const QString low = day.value(QStringLiteral("mintempC")).toString();
    const QString high = day.value(QStringLiteral("maxtempC")).toString();
    bool lowOk = false;
    bool highOk = false;
    low.toInt(&lowOk);
    high.toInt(&highOk);
    if (!lowOk || !highOk)
        return {};
    return low + QChar(0x00B0) + QStringLiteral("–") + high + QChar(0x00B0);
}

bool Booklet::forecastCoord(const QByteArray &json, double *latitude, double *longitude) {
    const QJsonArray areas = QJsonDocument::fromJson(json).object().value(QStringLiteral("nearest_area")).toArray();
    if (areas.isEmpty() || latitude == nullptr || longitude == nullptr)
        return false;
    const QJsonObject area = areas.at(0).toObject();
    bool latOk = false;
    bool lonOk = false;
    const double lat = area.value(QStringLiteral("latitude")).toString().toDouble(&latOk);
    const double lon = area.value(QStringLiteral("longitude")).toString().toDouble(&lonOk);
    if (!latOk || !lonOk)
        return false;
    *latitude = lat;
    *longitude = lon;
    return true;
}

double Booklet::distanceKm(double lat1, double lon1, double lat2, double lon2) {
    const double radius = 6371.0;
    const double toRad = 0.017453292519943295;
    const double dLat = (lat2 - lat1) * toRad;
    const double dLon = (lon2 - lon1) * toRad;
    const double a = std::sin(dLat / 2) * std::sin(dLat / 2)
                     + std::cos(lat1 * toRad) * std::cos(lat2 * toRad) * std::sin(dLon / 2) * std::sin(dLon / 2);
    return radius * 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
}

QString Booklet::stopName(const QString &line) {
    const int arrow = line.indexOf(QChar(0x2192));
    if (arrow >= 0)
        return line.mid(arrow + 1).trimmed();
    const int ascii = line.indexOf(QStringLiteral("->"));
    if (ascii >= 0)
        return line.mid(ascii + 2).trimmed();
    return line.trimmed();
}

namespace {

QString panelTitle(int index) {
    switch (index) {
    case 0: return trText("Weather");
    case 1: return trText("Tasks");
    case 2: return trText("Route");
    case 3: return trText("Ruled lines");
    case 4: return trText("Notes");
    case 5: return trText("Contacts");
    case 6: return trText("Day");
    default: return {};
    }
}

QString panelSubtitle(int index) {
    switch (index) {
    case 0: return trText("Right now");
    case 1: return trText("To do");
    case 2: return trText("Distance");
    case 3: return trText("For a pen");
    case 4: return trText("To keep");
    case 5: return trText("To write in");
    case 6: return trText("Appointments");
    default: return {};
    }
}

void drawTitle(QPainter *painter, const QRectF &rect, const QString &title, const QString &subtitle) {
    QFont font = inkFont(11, true);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 0.8);
    painter->setFont(font);
    painter->setPen(QColor("#222222"));
    painter->drawText(rect.adjusted(0, 0, 0, -rect.height() + 14), Qt::AlignLeft | Qt::AlignVCenter, title.toUpper());
    QFont sub = inkFont(9);
    painter->setFont(sub);
    painter->setPen(QColor("#666666"));
    painter->drawText(rect.adjusted(0, 15, 0, -rect.height() + 28), Qt::AlignLeft | Qt::AlignVCenter, subtitle);
}

void drawWeather(QPainter *painter, const QRectF &body, const QString &text) {
    const QRegularExpression temp(QStringLiteral("^(-?\\d+)°\\s*(.*)$"));
    QRegularExpressionMatch match;
    for (const QString &line : nonempty(text)) {
        const auto candidate = temp.match(line);
        if (candidate.hasMatch()) {
            match = candidate;
            break;
        }
    }
    if (match.hasMatch()) {
        painter->setPen(Qt::black);
        painter->setFont(inkFont(42, true));
        painter->drawText(body.adjusted(0, 0, 0, 0), Qt::AlignLeft | Qt::AlignTop, match.captured(1) + QChar(0x00B0));
        painter->setFont(inkFont(13));
        painter->drawText(body.adjusted(0, 52, 0, 0), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, match.captured(2));
        return;
    }
    painter->setFont(inkFont(28, true));
    painter->setPen(QColor("#888888"));
    painter->drawText(body.adjusted(0, 8, 0, 0), Qt::AlignLeft | Qt::AlignTop, QStringLiteral("—°"));
}

void drawTasks(QPainter *painter, const QRectF &body, const QString &text) {
    const QStringList lines = nonempty(text);
    const int rows = lines.isEmpty() ? 7 : qMin(lines.size(), 8);
    painter->setFont(inkFont(12));
    for (int i = 0; i < rows; ++i) {
        const qreal y = body.top() + i * 22;
        const QRectF box(body.left(), y + 2, 11, 11);
        painter->setPen(Qt::black);
        painter->drawRect(box);
        QString label;
        bool done = false;
        if (i < lines.size()) {
            const QRegularExpression mark(QStringLiteral("^\\[([xX ])\\]\\s*(.*)$"));
            const auto match = mark.match(lines.at(i));
            if (match.hasMatch()) {
                done = match.captured(1).toLower() == QLatin1Char('x');
                label = match.captured(2);
            } else {
                label = lines.at(i);
            }
        }
        if (done) {
            painter->drawLine(box.topLeft() + QPointF(2, 6), box.center() + QPointF(-1, 3));
            painter->drawLine(box.center() + QPointF(-1, 3), box.topRight() + QPointF(-2, 2));
        }
        painter->drawText(QRectF(body.left() + 18, y, body.width() - 18, 16), Qt::AlignLeft | Qt::AlignVCenter, label);
    }
}

QString formatKm(double km) {
    const int digits = km < 10 ? 1 : 0;
    return QLocale().toString(km, 'f', digits) + QStringLiteral(" km");
}

void drawRoute(QPainter *painter, const QRectF &body, const QString &text, const QHash<QString, double> &distances) {
    QStringList stops;
    for (const QString &line : nonempty(text)) {
        const QString stop = Booklet::stopName(line);
        if (!stop.isEmpty())
            stops << stop;
    }
    painter->setPen(Qt::black);
    if (stops.isEmpty()) {
        painter->setFont(inkFont(13));
        painter->drawText(QRectF(body.left(), body.top(), body.width(), 18), Qt::AlignLeft | Qt::AlignVCenter,
                          trText("To") + QStringLiteral("  →"));
        return;
    }
    qreal y = body.top();
    int n = 1;
    for (const QString &stop : stops.mid(0, 5)) {
        painter->setFont(inkFont(13, true));
        painter->setPen(Qt::black);
        painter->drawText(QRectF(body.left(), y, body.width(), 18), Qt::AlignLeft | Qt::AlignVCenter,
                          QString::number(n++) + QStringLiteral(".  ") + stop);
        y += 18;
        if (distances.contains(stop)) {
            painter->setFont(inkFont(12));
            painter->setPen(QColor("#444444"));
            painter->drawText(QRectF(body.left(), y, body.width(), 16), Qt::AlignLeft | Qt::AlignVCenter, formatKm(distances.value(stop)));
            y += 18;
        }
        y += 6;
    }
}

void drawNotes(QPainter *painter, const QRectF &body, const QString &text) {
    drawRules(painter, body, 16);
    if (!text.trimmed().isEmpty())
        drawWrapped(painter, body, text.trimmed(), inkFont(12), Qt::black);
}

void drawContacts(QPainter *painter, const QRectF &body, const QString &text) {
    drawRules(painter, body, 16);
    if (!text.trimmed().isEmpty())
        drawWrapped(painter, body, text.trimmed(), inkFont(12), Qt::black);
}

void drawDay(QPainter *painter, const QRectF &body, const QString &text) {
    const QStringList lines = nonempty(text);
    const int rows = lines.isEmpty() ? 6 : qMin(lines.size(), 8);
    painter->setFont(inkFont(12));
    for (int i = 0; i < rows; ++i) {
        const qreal y = body.top() + 4 + i * 26;
        QString time = QStringLiteral("__:__");
        QString label;
        if (i < lines.size()) {
            const QRegularExpression clock(QStringLiteral("^(\\d{1,2}:\\d{2})\\s+(.+)$"));
            const auto match = clock.match(lines.at(i));
            if (match.hasMatch()) {
                time = match.captured(1);
                label = match.captured(2);
            } else {
                time.clear();
                label = lines.at(i);
            }
        }
        painter->setPen(Qt::black);
        if (!time.isEmpty())
            painter->drawText(QRectF(body.left(), y, 48, 16), Qt::AlignLeft | Qt::AlignVCenter, time);
        painter->drawText(QRectF(body.left() + (time.isEmpty() ? 0 : 52), y, body.width() - 52, 16),
                          Qt::AlignLeft | Qt::AlignVCenter, label);
        painter->setPen(QColor("#cccccc"));
        painter->drawLine(QPointF(body.left(), y + 18), QPointF(body.right(), y + 18));
    }
}

void drawCover(QPainter *painter, const QRectF &rect, const Booklet &booklet, const QDate &date) {
    painter->setPen(Qt::black);
    painter->setFont(inkFont(28, true));
    painter->drawText(rect.adjusted(0, 8, 0, 0), Qt::AlignLeft | Qt::AlignTop, QStringLiteral("FOLIO"));
    painter->setFont(inkFont(11));
    painter->setPen(QColor("#666666"));
    painter->drawText(rect.adjusted(0, 42, 0, 0), Qt::AlignLeft | Qt::AlignTop, trText("A day on one sheet."));
    painter->setPen(Qt::black);
    if (!booklet.name.trimmed().isEmpty()) {
        painter->setFont(inkFont(14));
        painter->drawText(rect.adjusted(0, 62, 0, 0), Qt::AlignLeft | Qt::AlignTop, trText("for %1").arg(booklet.name.trimmed()));
    }
    painter->setFont(inkFont(11));
    painter->drawText(rect.adjusted(0, 0, 0, -4), Qt::AlignLeft | Qt::AlignBottom,
                      QLocale().toString(date, QLocale::LongFormat));
}

void paintPage(QPainter *painter, const Booklet &booklet, const QDate &date, int selected, const QColor &accent, bool chrome) {
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    const QRectF page = Booklet::pageRect();
    painter->fillRect(page, Qt::white);

    for (int i = 0; i < 8; ++i) {
        const QRectF rect = Booklet::panelRect(i);
        const bool turned = i < 4;
        painter->save();
        painter->setClipRect(rect);
        painter->setPen(QPen(QColor("#d0d0d0"), 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(rect.adjusted(0.5, 0.5, -0.5, -0.5));
        if (turned) {
            painter->translate(rect.center());
            painter->rotate(180);
            painter->translate(-rect.center());
        }
        const QRectF inner = rect.adjusted(10, 10, -10, -10);
        if (i == 7) {
            drawCover(painter, inner, booklet, date);
        } else {
            drawTitle(painter, inner, panelTitle(i), panelSubtitle(i));
            const QRectF body = inner.adjusted(0, 34, 0, 0);
            switch (i) {
            case 0: drawWeather(painter, body, booklet.weather); break;
            case 1: drawTasks(painter, body, booklet.tasks); break;
            case 2: drawRoute(painter, body, booklet.route, booklet.distances); break;
            case 3: drawRules(painter, body, 4); break;
            case 4: drawNotes(painter, body, booklet.notes); break;
            case 5: drawContacts(painter, body, booklet.contacts); break;
            case 6: drawDay(painter, body, booklet.day); break;
            default: break;
            }
        }
        painter->restore();
        if (chrome && i == selected) {
            painter->setPen(QPen(accent, 2));
            painter->setBrush(Qt::NoBrush);
            painter->drawRect(rect.adjusted(1, 1, -1, -1));
        }
    }

    painter->setPen(Qt::black);
    painter->setFont(inkFont(8));
    const QRectF foot(page.left() + 20, page.bottom() - 16, page.width() - 40, 12);
    painter->drawText(foot, Qt::AlignLeft | Qt::AlignVCenter,
                      trText("Fold the top half away from you, then bring the cover to the front."));
}

} // namespace

QImage Booklet::raster(const Booklet &booklet, const QDate &date, int selected, const QColor &accent, bool chrome) {
    const qreal dpr = 2;
    const QRectF page = pageRect();
    QImage image(qRound(page.width() * dpr), qRound(page.height() * dpr), QImage::Format_RGB32);
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::white);
    QPainter painter(&image);
    paintPage(&painter, booklet, date, selected, accent, chrome);
    painter.end();
    return image;
}

bool Booklet::writePdf(const QString &path, const Booklet &booklet, const QDate &date, QString *errorMessage) {
    QTemporaryFile temp;
    temp.setAutoRemove(true);
    if (!temp.open()) {
        if (errorMessage)
            *errorMessage = trText("Could not write the sheet.");
        return false;
    }
    QPdfWriter writer(&temp);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setResolution(144);
    writer.setTitle(QStringLiteral("Folio"));
    writer.setCreator(QStringLiteral("folio"));
    QPainter painter(&writer);
    if (!painter.isActive()) {
        if (errorMessage)
            *errorMessage = trText("Could not write the sheet.");
        return false;
    }
    const QImage image = raster(booklet, date, -1, Qt::black, false);
    painter.drawImage(QRectF(0, 0, writer.width(), writer.height()), image);
    painter.end();
    temp.seek(0);
    const QByteArray bytes = temp.readAll();
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit()) {
        if (errorMessage)
            *errorMessage = trText("Could not write the sheet.");
        return false;
    }
    return true;
}
