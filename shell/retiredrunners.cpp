/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "retiredrunners.h"

#include <KConfig>
#include <KConfigGroup>

#include <QStringList>

#include <utility>

using namespace Qt::StringLiterals;

namespace RetiredRunners {
bool rename(KConfig &layout)
{
    static const std::pair<QString, QString> renamed[] = {
        {u"baloosearch"_s, u"filesearch"_s},
    };
    bool changed = false;
    // Groups opened from a const group are read-only, so these aren't const.
    KConfigGroup containments(&layout, u"Containments"_s);
    for (const QString &containmentId : containments.groupList()) {
        KConfigGroup applets = containments.group(containmentId).group(u"Applets"_s);
        for (const QString &appletId : applets.groupList()) {
            KConfigGroup general = applets.group(appletId).group(u"Configuration"_s).group(u"General"_s);
            if (!general.hasKey("extraRunners")) {
                continue;
            }
            QStringList runners = general.readEntry("extraRunners", QStringList());
            bool renamedHere = false;
            for (const auto &[from, to] : renamed) {
                const qsizetype at = runners.indexOf(from);
                if (at < 0) {
                    continue;
                }
                // The new ID takes the old one's place; other copies of either are dropped.
                runners[at] = to;
                for (qsizetype i = runners.size() - 1; i > at; --i) {
                    if (runners.at(i) == to || runners.at(i) == from) {
                        runners.removeAt(i);
                    }
                }
                for (qsizetype i = at - 1; i >= 0; --i) {
                    if (runners.at(i) == to || runners.at(i) == from) {
                        runners.removeAt(i);
                    }
                }
                renamedHere = true;
            }
            if (renamedHere) {
                general.writeEntry("extraRunners", runners);
                changed = true;
            }
        }
    }
    return changed;
}
}
