/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "retiredrunners.h"

#include <KConfig>
#include <KConfigGroup>

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class RetiredRunnersTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testRename();
};

static KConfigGroup general(KConfig &layout, const QString &containment, const QString &applet)
{
    return KConfigGroup(&layout, u"Containments"_s).group(containment).group(u"Applets"_s).group(applet).group(u"Configuration"_s).group(u"General"_s);
}

void RetiredRunnersTest::testRename()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(u"sonic-org.sonicde.desktop-appletsrc"_s);
    {
        KConfig layout(path, KConfig::SimpleConfig);
        general(layout, u"1"_s, u"3"_s).writeEntry("extraRunners", QStringList{u"krunner_shell"_s, u"baloosearch"_s, u"locations"_s});
        general(layout, u"2"_s, u"7"_s).writeEntry("extraRunners", QStringList{u"filesearch"_s, u"baloosearch"_s});
        general(layout, u"2"_s, u"8"_s).writeEntry("extraRunners", QStringList{u"krunner_shell"_s, u"krunner_shell"_s});
        general(layout, u"2"_s, u"9"_s).writeEntry("favorites", u"baloosearch"_s);
        layout.sync();
    }

    {
        KConfig layout(path, KConfig::SimpleConfig);
        QVERIFY(RetiredRunners::rename(layout));
        layout.sync();
    }

    KConfig layout(path, KConfig::SimpleConfig);
    // The new runner takes the old one's place.
    QCOMPARE(general(layout, u"1"_s, u"3"_s).readEntry("extraRunners", QStringList()), (QStringList{u"krunner_shell"_s, u"filesearch"_s, u"locations"_s}));
    QCOMPARE(general(layout, u"2"_s, u"7"_s).readEntry("extraRunners", QStringList()), QStringList{u"filesearch"_s});
    // Lists without a retired runner, and other settings, are left as they were.
    QCOMPARE(general(layout, u"2"_s, u"8"_s).readEntry("extraRunners", QStringList()), (QStringList{u"krunner_shell"_s, u"krunner_shell"_s}));
    QCOMPARE(general(layout, u"2"_s, u"9"_s).readEntry("favorites", QString()), u"baloosearch"_s);
    QVERIFY(!general(layout, u"2"_s, u"9"_s).hasKey("extraRunners"));
    // A second run finds nothing to do.
    QVERIFY(!RetiredRunners::rename(layout));
}

QTEST_GUILESS_MAIN(RetiredRunnersTest)

#include "retiredrunnerstest.moc"
