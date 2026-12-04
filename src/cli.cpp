#include "cli.h"

#include "backend.h"

#include <QDir>
#include <QFile>
#include <QTextStream>

namespace {

bool flag(const QStringList &arguments, const QString &name) {
    return arguments.contains(name);
}

QString option(const QStringList &arguments, const QString &name) {
    const int index = arguments.indexOf(name);
    if (index < 0 || index + 1 >= arguments.size())
        return {};
    return arguments.at(index + 1);
}

void printUsage(QTextStream &out) {
    out << "Usage: folio\n"
        << "       folio export [--out FILE] [--json]\n"
        << "       folio skill install [--json]\n"
        << "       folio help\n";
}

} // namespace

int runCli(const QStringList &arguments, Backend &backend) {
    QTextStream out(stdout);
    QTextStream err(stderr);
    const QString command = arguments.value(0);
    const bool json = flag(arguments, QStringLiteral("--json"));
    if (command == QLatin1String("help") || command == QLatin1String("--help") || command == QLatin1String("-h")) {
        printUsage(out);
        return 0;
    }
    if (command == QLatin1String("export")) {
        const QString path = backend.exportPdf(option(arguments, QStringLiteral("--out")));
        if (path.isEmpty()) {
            err << backend.error() << "\n";
            return 1;
        }
        if (json)
            out << "{\"path\":\"" << path << "\"}\n";
        else
            out << path << "\n";
        return 0;
    }
    if (command == QLatin1String("skill")) {
        if (arguments.value(1) != QLatin1String("install") && arguments.value(1) != QLatin1String("")) {
            if (arguments.value(1).isEmpty()) {
                QFile skill(QStringLiteral(":/skill.md"));
                if (!skill.open(QIODevice::ReadOnly))
                    return 1;
                out << skill.readAll();
                return 0;
            }
        }
        if (arguments.value(1) == QLatin1String("install")) {
            const QString home = option(arguments, QStringLiteral("--home"));
            if (!backend.installSkill(home.isEmpty() ? QDir::homePath() : home)) {
                err << backend.error() << "\n";
                return 1;
            }
            if (json)
                out << "{\"installed\":true}\n";
            else
                out << backend.status() << "\n";
            return 0;
        }
        QFile skill(QStringLiteral(":/skill.md"));
        if (!skill.open(QIODevice::ReadOnly))
            return 1;
        out << skill.readAll();
        return 0;
    }
    err << "Use folio skill or folio skill install.\n";
    printUsage(err);
    return 1;
}
