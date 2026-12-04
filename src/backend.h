#pragma once

#include <QDate>
#include <QNetworkAccessManager>
#include <QObject>
#include <QVector>

#include "booklet.h"

class QPainter;

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(int panel READ panel WRITE setPanel NOTIFY panelChanged)
    Q_PROPERTY(QString editorText READ editorText NOTIFY editorTextChanged)
    Q_PROPERTY(QString paperApp READ paperApp NOTIFY changed)
    Q_PROPERTY(QString paperAppTitle READ paperAppTitle NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool weatherBusy READ weatherBusy NOTIFY weatherChanged)
    Q_PROPERTY(QString weatherNote READ weatherNote NOTIFY weatherChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(bool protectedBook READ isProtected NOTIFY errorChanged)

public:
    explicit Backend(const QString &path = {}, QObject *parent = nullptr);

    int revision() const { return m_revision; }
    int panel() const { return m_panel; }
    void setPanel(int panel);
    QString editorText() const;
    QString paperApp() const { return m_book.paperApp; }
    QString paperAppTitle() const;
    QString error() const { return m_error; }
    QString status() const { return m_status; }
    bool weatherBusy() const { return m_weatherBusy; }
    QString weatherNote() const { return m_weatherNote; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    bool isProtected() const { return m_protect; }

    Q_INVOKABLE void setEditorText(const QString &text);
    Q_INVOKABLE void cyclePaperApp(int delta);
    Q_INVOKABLE int lineCount(int panel) const;
    Q_INVOKABLE QString panelName(int panel) const;
    Q_INVOKABLE QString panelText(int panel) const;
    Q_INVOKABLE void appendLine(int panel, const QString &line);
    Q_INVOKABLE void removeLine(int panel, int index);
    Q_INVOKABLE void fetchWeather();
    Q_INVOKABLE QString exportPdf(const QString &path);
    Q_INVOKABLE void reveal(const QString &path);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE bool installSkill(const QString &home);

    void paint(QPainter *painter, const QRectF &target, const QColor &accent, bool chrome) const;
    void retranslate();

    void setToday(const QDate &date);

signals:
    void changed();
    void panelChanged();
    void editorTextChanged();
    void errorChanged();
    void statusChanged();
    void historyChanged();
    void weatherChanged();

private:
    bool save();
    void load();
    void touch();
    void writePanel(int panel, const QString &text, bool coalesce);
    void setError(const QString &error);
    void setStatus(const QString &status);
    void pushUndo(const QJsonObject &before, bool coalesce);
    void applyWeather(const QString &line, double latitude, double longitude, bool hasOrigin);
    void measureRoute();
    QString exportPath(const QString &path) const;

    QString m_path;
    Booklet m_book;
    QDate m_today;
    int m_panel = 7;
    int m_revision = 0;
    bool m_protect = false;
    QString m_error;
    QString m_status;
    QVector<QJsonObject> m_undo;
    QVector<QJsonObject> m_redo;
    int m_coalescePanel = -1;
    qint64 m_coalesceAt = 0;
    QNetworkAccessManager m_network;
    int m_weatherToken = 0;
    int m_routeToken = 0;
    bool m_weatherBusy = false;
    QString m_weatherNote;
};
