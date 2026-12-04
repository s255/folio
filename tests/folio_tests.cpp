#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "booklet.h"
#include "theme.h"
#include "translator.h"

class FolioTests : public QObject {
    Q_OBJECT

private slots:
    void sheetKeepsItsText()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("booklet.json");
        {
            Backend backend(path);
            backend.setPanel(7);
            backend.setEditorText("Ada");
            backend.setPanel(6);
            backend.setEditorText("09:00 Market");
            backend.setPanel(1);
            backend.setEditorText("[ ] Bread\n[x] Tea");
        }
        Backend again(path);
        again.setPanel(7);
        QCOMPARE(again.editorText(), QString("Ada"));
        again.setPanel(6);
        QCOMPARE(again.lineCount(6), 1);
        again.setPanel(1);
        QCOMPARE(again.lineCount(1), 2);
    }

    void undoReturnsToTheEarlierLine()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("booklet.json"));
        backend.setPanel(7);
        backend.setEditorText("Ada");
        QTest::qWait(750);
        backend.setEditorText("Bea");
        QVERIFY(backend.canUndo());
        backend.undo();
        QCOMPARE(backend.editorText(), QString("Ada"));
        backend.redo();
        QCOMPARE(backend.editorText(), QString("Bea"));
    }

    void corruptBookletIsNotOverwritten()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("booklet.json");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{");
        file.close();

        Backend backend(path);
        QVERIFY(backend.isProtected());
        backend.setPanel(7);
        backend.setEditorText("Ada");
        QVERIFY(backend.exportPdf(dir.filePath("sheet.pdf")).isEmpty());

        QFile again(path);
        QVERIFY(again.open(QIODevice::ReadOnly));
        QCOMPARE(again.readAll(), QByteArray("{"));
    }

    void exportWritesAPdf()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("booklet.json"));
        backend.setToday(QDate(2026, 11, 13));
        backend.setPanel(7);
        backend.setEditorText("Ada");
        const QString pdf = dir.filePath("sheet.pdf");
        QCOMPARE(backend.exportPdf(pdf), pdf);
        QFile file(pdf);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.read(5), QByteArray("%PDF-"));
        QVERIFY(file.size() > 1000);
    }

    void panelsSitInTwoRows()
    {
        QVERIFY(Booklet::panelRect(0).bottom() < Booklet::panelRect(4).top());
        QVERIFY(Booklet::panelRect(7).left() > Booklet::panelRect(4).right());
        QVERIFY(!Booklet::panelRect(0).intersects(Booklet::panelRect(1)));
        const QRectF page = Booklet::pageRect();
        for (int i = 0; i < 8; ++i)
            QVERIFY(page.contains(Booklet::panelRect(i)));
    }

    void coverDrawsInk()
    {
        Booklet booklet;
        booklet.name = "Ada";
        const QImage image = Booklet::raster(booklet, QDate(2026, 11, 13), -1, Qt::black, false);
        QCOMPARE(image.pixelColor(2, 2), QColor("#ffffff"));
        bool ink = false;
        for (int y = 0; y < image.height() && !ink; y += 3)
            for (int x = 0; x < image.width(); x += 3)
                if (image.pixelColor(x, y).value() < 80)
                    ink = true;
        QVERIFY(ink);
    }

    void forecastReadsTheTemperature()
    {
        QString error;
        const QByteArray json = R"({"current_condition":[{"temp_C":"8","weatherDesc":[{"value":"Overcast"}]}]})";
        QCOMPARE(Booklet::forecastLine(json, &error), QString("8° Overcast"));
        QVERIFY(Booklet::forecastLine("{}", &error).isEmpty());
        QCOMPARE(error, QString("Could not fetch the weather."));
        const QByteArray placed = R"({"nearest_area":[{"areaName":[{"value":"Berlin"}]}],"weather":[{"mintempC":"4","maxtempC":"10"}],"current_condition":[{"temp_C":"8","weatherDesc":[{"value":"Overcast"}]}]})";
        QCOMPARE(Booklet::forecastPlace(placed), QString("Berlin"));
        QCOMPARE(Booklet::forecastSpan(placed), QString("4°–10°"));
        QVERIFY(Booklet::forecastPlace("{}").isEmpty());
        QVERIFY(Booklet::forecastSpan("{}").isEmpty());
        double latitude = 0;
        double longitude = 0;
        QVERIFY(Booklet::forecastCoord(placed, &latitude, &longitude) == false);
        const QByteArray point = R"({"nearest_area":[{"latitude":"51.4","longitude":"6.9"}]})";
        QVERIFY(Booklet::forecastCoord(point, &latitude, &longitude));
        QVERIFY(qAbs(latitude - 51.4) < 0.001);
        QVERIFY(qAbs(longitude - 6.9) < 0.001);
        QVERIFY(qAbs(Booklet::distanceKm(0, 0, 0, 1) - 111.19) < 1);
        QCOMPARE(Booklet::stopName(QStringLiteral("Home → Market")), QStringLiteral("Market"));
    }

    void appendLineKeepsEarlierLines()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("booklet.json"));
        backend.appendLine(1, "Bread");
        backend.appendLine(1, "[x] Tea");
        QCOMPARE(backend.panelText(1), QString("[ ] Bread\n[x] Tea"));
        backend.appendLine(7, "Ada");
        backend.appendLine(7, "Bea");
        QCOMPARE(backend.panelText(7), QString("Bea"));
        backend.appendLine(1, "Play");
        backend.removeLine(1, 0);
        QCOMPARE(backend.panelText(1), QString("[x] Tea\n[ ] Play"));
        QVERIFY(backend.canUndo());
    }

    void paperAppCycles()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("booklet.json"));
        QCOMPARE(backend.paperApp(), QString("lines"));
        backend.cyclePaperApp(1);
        QCOMPARE(backend.paperApp(), QString("convert"));
        backend.cyclePaperApp(-1);
        QCOMPARE(backend.paperApp(), QString("lines"));
    }

    void skillInstallsIntoAHome()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath(".claude");
        Backend backend(dir.filePath("booklet.json"));
        QVERIFY(backend.installSkill(dir.path()));
        QVERIFY(QFile::exists(dir.filePath(".agents/skills/folio/SKILL.md")));
        QFileInfo link(dir.filePath(".claude/skills/folio"));
        QVERIFY(link.exists());
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.filePath("theme/colors.toml"), "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json");
        const QString command = dir.filePath("hyprctl");
        write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        write(response, "{\"int\":6}");
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.filePath("language"), dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Weather").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.filePath("language"), "pt-BR\n");
        write(dir.filePath("pt.json"), R"({"Weather": "Tempo", "Day": "Dia"})");
        write(dir.filePath("pt-BR.json"), R"({"Weather": "Clima"})");
        Translator translator(dir.filePath("language"), dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Weather"), QString("Clima"));
        QCOMPARE(translator.translate("Main", "Day"), QString("Dia"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.filePath("language"), "ru\n");
        write(dir.filePath("en.json"), R"({"%n lines": {"one": "%n line", "other": "%n lines"}})");
        write(dir.filePath("ru.json"), R"({"%n lines": {"one": "%n строка", "few": "%n строки", "many": "%n строк", "other": "%n строки"}})");
        Translator translator(dir.filePath("language"), dir.path());
        QCOMPARE(translator.translate("Main", "%n lines", nullptr, 21), QString("%n строка"));
        QCOMPARE(translator.translate("Main", "%n lines", nullptr, 22), QString("%n строки"));
        QCOMPARE(translator.translate("Main", "%n lines", nullptr, 25), QString("%n строк"));
        QCOMPARE(Translator::pluralCategory("da", 1), QString("one"));
        QCOMPARE(Translator::pluralCategory("da", 2), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(FolioTests)
#include "folio_tests.moc"
