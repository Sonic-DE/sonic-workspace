/*
    SPDX-FileCopyrightText: 2021 David Edmundson <davidedmundson@kde.org>
    SPDX-FileCopyrightText: 2021 Alexander Lohnau <alexander.lohnau@gmx.de>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "interactiveconsole.h"
#include <KShell>
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>

#include <Sonic/Logging/Log>
#include <Sonic/Logging/Logging>

SONIC_LOGGING_COMPONENT("org.sonicde.workspace.interactiveconsole")

int main(int argc, char **argv)
{
    Sonic::Logging::install();
    QApplication::setDesktopFileName(QStringLiteral("org.kde.plasma-interactiveconsole"));
    QApplication app(argc, argv);
    InteractiveConsole::ConsoleMode mode = InteractiveConsole::PlasmaConsole;

    QCommandLineParser parser;
    QCommandLineOption plasmaOpt(QStringLiteral("plasma"));
    QCommandLineOption kwinOpt(QStringLiteral("kwin"));
    parser.addOption(plasmaOpt);
    parser.addOption(kwinOpt);
    parser.addPositionalArgument(QStringLiteral("file"), QStringLiteral("A script to open in the console"), QStringLiteral("[file]"));
    parser.addHelpOption();
    parser.process(app);
    if (parser.isSet(plasmaOpt) && parser.isSet(kwinOpt)) {
        sonicWarning() << "Only one mode can be specified when launching the interactive console";
        exit(1);
    } else if (parser.isSet(kwinOpt)) {
        mode = InteractiveConsole::KWinConsole;
    } else if (parser.isSet(plasmaOpt)) {
        mode = InteractiveConsole::PlasmaConsole;
    }
    // set to delete on close
    auto console = new InteractiveConsole(mode);
    if (!parser.positionalArguments().isEmpty()) {
        console->loadScript(QDir::current().absoluteFilePath(KShell::tildeExpand(parser.positionalArguments().constFirst())));
    }
    console->show();
    return app.exec();
}
