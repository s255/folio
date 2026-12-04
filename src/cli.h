#pragma once

#include <QStringList>

class Backend;

// Returns the process exit code. Commands need no display.
int runCli(const QStringList &arguments, Backend &backend);
