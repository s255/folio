#include "backend.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

namespace {

QString defaultPath() {
    const QString override = qEnvironmentVariable("FOLIO_BOOKLET");
    if (!override.isEmpty())
        return override;
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return (base.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/share") : base) + QStringLiteral("/folio/booklet.json");
}

QStringList ids() {
    return {QStringLiteral("lines"), QStringLiteral("convert"), QStringLiteral("table"), QStringLiteral("riddle")};
}

} // namespace

Backend::Backend(const QString &path, QObject *parent)
    : QObject(parent), m_path(path.isEmpty() ? defaultPath() : path), m_book(Booklet::fresh()) {
    const QDate clock = QDate::fromString(qEnvironmentVariable("FOLIO_CLOCK"), Qt::ISODate);
    m_today = clock.isValid() ? clock : QDate::currentDate();
    load();
}

void Backend::setToday(const QDate &date) {
    if (!date.isValid() || date == m_today)
        return;
    m_today = date;
    touch();
}

void Backend::setPanel(int panel) {
    if (panel < 0 || panel > 7 || panel == m_panel)
        return;
    m_panel = panel;
    m_coalescePanel = -1;
    emit panelChanged();
    emit editorTextChanged();
}

QString Backend::editorText() const {
    if (m_panel == 3)
        return {};
    return m_book.textForPanel(m_panel);
}

QString Backend::paperAppTitle() const {
    if (m_book.paperApp == QLatin1String("convert"))
        return tr("Conversions");
    if (m_book.paperApp == QLatin1String("table"))
        return tr("Times table");
    if (m_book.paperApp == QLatin1String("riddle"))
        return tr("Riddle");
    return tr("Ruled lines");
}

QString Backend::panelName(int panel) const {
    switch (panel) {
    case 0: return tr("Weather");
    case 1: return tr("Tasks");
    case 2: return tr("Route");
    case 3: return tr("Paper app");
    case 4: return tr("Notes");
    case 5: return tr("Contacts");
    case 6: return tr("Day");
    case 7: return tr("Cover");
    default: return {};
    }
}

int Backend::lineCount(int panel) const {
    int count = 0;
    for (const QString &line : m_book.textForPanel(panel).split('\n'))
        if (!line.trimmed().isEmpty())
            ++count;
    return count;
}

void Backend::setEditorText(const QString &text) {
    writePanel(m_panel, text, true);
}

QString Backend::panelText(int panel) const {
    if (panel < 0 || panel > 7)
        return {};
    return m_book.textForPanel(panel);
}

void Backend::appendLine(int panel, const QString &line) {
    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty() || m_protect || panel < 0 || panel > 7 || panel == 3)
        return;
    QString next = trimmed;
    if (panel == 1 && !next.startsWith(QLatin1Char('[')))
        next = QStringLiteral("[ ] ") + next;
    if (panel == 7) {
        writePanel(7, next, false);
        return;
    }
    const QString existing = m_book.textForPanel(panel).trimmed();
    writePanel(panel, existing.isEmpty() ? next : existing + QLatin1Char('\n') + next, false);
    if (panel == 2)
        measureRoute();
}

void Backend::removeLine(int panel, int index) {
    if (m_protect || panel < 0 || panel > 7 || panel == 3)
        return;
    QStringList lines;
    for (const QString &line : m_book.textForPanel(panel).split(QLatin1Char('\n'))) {
        if (!line.trimmed().isEmpty())
            lines << line;
    }
    if (lines.isEmpty())
        return;
    if (index < 0 || index >= lines.size())
        index = lines.size() - 1;
    lines.removeAt(index);
    writePanel(panel, lines.join(QLatin1Char('\n')), false);
}

void Backend::writePanel(int panel, const QString &text, bool coalesce) {
    if (m_protect || panel < 0 || panel > 7 || panel == 3)
        return;
    const QJsonObject before = m_book.toJson();
    m_book.setTextForPanel(panel, text);
    if (m_book.toJson() == before)
        return;
    pushUndo(before, coalesce);
    if (!save()) {
        Booklet::fromJson(before, &m_book);
        if (!m_undo.isEmpty() && m_undo.last() == before)
            m_undo.removeLast();
        emit historyChanged();
        return;
    }
    setError({});
    setStatus({});
    if (panel == m_panel)
        emit editorTextChanged();
    touch();
}

void Backend::cyclePaperApp(int delta) {
    if (m_protect || delta == 0)
        return;
    const QStringList apps = ids();
    int index = apps.indexOf(m_book.paperApp);
    if (index < 0)
        index = 0;
    index = (index + (delta > 0 ? 1 : apps.size() - 1)) % apps.size();
    const QJsonObject before = m_book.toJson();
    m_book.paperApp = apps.at(index);
    pushUndo(before, false);
    if (!save())
        return;
    setError({});
    touch();
}

void Backend::fetchWeather() {
    if (m_protect)
        return;
    const int token = ++m_weatherToken;
    m_weatherBusy = true;
    m_weatherNote.clear();
    emit weatherChanged();
    const QString lang = QLocale().name().section(QLatin1Char('_'), 0, 0);
    QUrl url(QStringLiteral("https://wttr.in/?format=j1&lang=") + QString::fromUtf8(QUrl::toPercentEncoding(lang)));
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("folio/0.1"));
    request.setTransferTimeout(8000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, token] {
        reply->deleteLater();
        if (token != m_weatherToken)
            return;
        m_weatherBusy = false;
        const QByteArray body = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            m_weatherNote = tr("Could not fetch the weather.");
            setError(m_weatherNote);
            emit weatherChanged();
            return;
        }
        QString error;
        const QString line = Booklet::forecastLine(body, &error);
        if (line.isEmpty()) {
            m_weatherNote = error.isEmpty() ? tr("Could not fetch the weather.") : error;
            setError(m_weatherNote);
            emit weatherChanged();
            return;
        }
        double latitude = 0;
        double longitude = 0;
        const bool hasOrigin = Booklet::forecastCoord(body, &latitude, &longitude);
        applyWeather(line, latitude, longitude, hasOrigin);
        QStringList parts{line};
        const QString span = Booklet::forecastSpan(body);
        if (!span.isEmpty())
            parts << span;
        m_weatherNote = parts.join(QStringLiteral(", "));
        emit weatherChanged();
    });
}

void Backend::applyWeather(const QString &line, double latitude, double longitude, bool hasOrigin) {
    const QJsonObject before = m_book.toJson();
    m_book.weather = line;
    if (hasOrigin) {
        const bool moved = !m_book.originKnown || qAbs(m_book.originLat - latitude) > 0.02 || qAbs(m_book.originLon - longitude) > 0.02;
        m_book.originLat = latitude;
        m_book.originLon = longitude;
        m_book.originKnown = true;
        if (moved)
            m_book.distances.clear();
    }
    pushUndo(before, false);
    if (!save())
        return;
    setError({});
    if (m_panel == 0)
        emit editorTextChanged();
    touch();
    measureRoute();
}

void Backend::measureRoute() {
    if (m_protect || !m_book.originKnown)
        return;
    const int token = ++m_routeToken;
    const double originLat = m_book.originLat;
    const double originLon = m_book.originLon;
    const QString lang = QLocale().name().section(QLatin1Char('_'), 0, 0);
    for (const QString &line : m_book.route.split(QLatin1Char('\n'))) {
        const QString stop = Booklet::stopName(line);
        if (stop.isEmpty() || m_book.distances.contains(stop))
            continue;
        const QUrl url(QStringLiteral("https://wttr.in/") + QString::fromUtf8(QUrl::toPercentEncoding(stop))
                       + QStringLiteral("?format=j1&lang=") + QString::fromUtf8(QUrl::toPercentEncoding(lang)));
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("folio/0.1"));
        request.setTransferTimeout(8000);
        QNetworkReply *reply = m_network.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, token, stop, originLat, originLon] {
            reply->deleteLater();
            if (token != m_routeToken)
                return;
            double latitude = 0;
            double longitude = 0;
            if (reply->error() != QNetworkReply::NoError || !Booklet::forecastCoord(reply->readAll(), &latitude, &longitude))
                return;
            m_book.distances.insert(stop, Booklet::distanceKm(originLat, originLon, latitude, longitude));
            if (!save())
                return;
            touch();
        });
    }
}

QString Backend::exportPath(const QString &path) const {
    if (!path.isEmpty())
        return path;
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString dir = (documents.isEmpty() ? QDir::homePath() : documents) + QStringLiteral("/folio");
    return dir + QStringLiteral("/folio-") + m_today.toString(Qt::ISODate) + QStringLiteral(".pdf");
}

QString Backend::exportPdf(const QString &path) {
    if (m_protect) {
        setError(tr("The booklet file is not valid, so nothing was written over it."));
        return {};
    }
    const QString target = exportPath(path);
    QDir().mkpath(QFileInfo(target).absolutePath());
    QString error;
    if (!Booklet::writePdf(target, m_book, m_today, &error)) {
        setError(error.isEmpty() ? tr("Could not write the sheet.") : error);
        return {};
    }
    setError({});
    setStatus(tr("Saved %1").arg(target));
    return target;
}

void Backend::reveal(const QString &path) {
    if (!path.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void Backend::undo() {
    if (m_protect || m_undo.isEmpty())
        return;
    const QJsonObject current = m_book.toJson();
    const QJsonObject previous = m_undo.takeLast();
    Booklet restored;
    if (!Booklet::fromJson(previous, &restored)) {
        m_undo.append(previous);
        return;
    }
    m_book = restored;
    if (!save()) {
        m_book = Booklet::fresh();
        Booklet::fromJson(current, &m_book);
        m_undo.append(previous);
        return;
    }
    m_redo.append(current);
    m_coalescePanel = -1;
    setError({});
    emit editorTextChanged();
    emit historyChanged();
    touch();
}

void Backend::redo() {
    if (m_protect || m_redo.isEmpty())
        return;
    const QJsonObject current = m_book.toJson();
    const QJsonObject next = m_redo.takeLast();
    Booklet restored;
    if (!Booklet::fromJson(next, &restored)) {
        m_redo.append(next);
        return;
    }
    m_book = restored;
    if (!save()) {
        Booklet::fromJson(current, &m_book);
        m_redo.append(next);
        return;
    }
    m_undo.append(current);
    m_coalescePanel = -1;
    setError({});
    emit editorTextChanged();
    emit historyChanged();
    touch();
}

bool Backend::installSkill(const QString &home) {
    QFile skill(QStringLiteral(":/skill.md"));
    if (!skill.open(QIODevice::ReadOnly))
        return false;
    const QString dir = home + QStringLiteral("/.agents/skills/folio");
    QDir().mkpath(dir);
    const QString target = dir + QStringLiteral("/SKILL.md");
    QSaveFile file(target);
    const QByteArray body = skill.readAll();
    if (!file.open(QIODevice::WriteOnly) || file.write(body) != body.size() || !file.commit()) {
        setError(tr("Could not write %1.").arg(target));
        return false;
    }
    const QString claude = home + QStringLiteral("/.claude");
    if (QFileInfo::exists(claude)) {
        const QString linkDir = claude + QStringLiteral("/skills");
        QDir().mkpath(linkDir);
        const QString link = linkDir + QStringLiteral("/folio");
        QFile::remove(link);
        QFile::link(dir, link);
    }
    setStatus(tr("Installed %1").arg(target));
    return true;
}

void Backend::paint(QPainter *painter, const QRectF &target, const QColor &accent, bool chrome) const {
    const QImage image = Booklet::raster(m_book, m_today, chrome ? m_panel : -1, accent, chrome);
    const QRectF box = Booklet::fitted(target);
    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawImage(box, image);
    painter->restore();
}

void Backend::retranslate() {
    emit editorTextChanged();
    touch();
}

bool Backend::save() {
    if (m_protect) {
        setError(tr("The booklet file is not valid, so nothing was written over it."));
        return false;
    }
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(tr("Could not write the sheet."));
        return false;
    }
    const QByteArray body = QJsonDocument(m_book.toJson()).toJson(QJsonDocument::Indented);
    if (file.write(body) != body.size() || !file.commit()) {
        setError(tr("Could not write the sheet."));
        return false;
    }
    emit historyChanged();
    return true;
}

void Backend::load() {
    QFile file(m_path);
    if (!file.exists())
        return;
    if (!file.open(QIODevice::ReadOnly)) {
        m_protect = true;
        setError(tr("Could not read the booklet."));
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    Booklet loaded;
    if (!document.isObject() || !Booklet::fromJson(document.object(), &loaded)) {
        m_protect = true;
        setError(tr("The booklet file is not valid, so nothing was written over it."));
        return;
    }
    m_book = loaded;
}

void Backend::touch() {
    ++m_revision;
    emit changed();
}

void Backend::setError(const QString &error) {
    if (m_error == error)
        return;
    m_error = error;
    emit errorChanged();
}

void Backend::setStatus(const QString &status) {
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

void Backend::pushUndo(const QJsonObject &before, bool coalesce) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const bool burst = coalesce && m_coalescePanel == m_panel && now - m_coalesceAt < 700 && !m_undo.isEmpty();
    if (!burst) {
        m_undo.append(before);
        if (m_undo.size() > 50)
            m_undo.removeFirst();
        m_redo.clear();
    }
    m_coalescePanel = coalesce ? m_panel : -1;
    m_coalesceAt = now;
}
