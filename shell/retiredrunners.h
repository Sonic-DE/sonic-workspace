/*
    SPDX-FileCopyrightText: 2026 SonicDE contributors

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

class KConfig;

namespace RetiredRunners {
/*
 * Replaces the IDs of launcher runners SonicDE no longer ships (baloosearch became filesearch) in the
 * extra runner lists of every widget in a shell layout. Returns whether anything changed; the caller
 * syncs. Lists without retired IDs are left alone, so running it on every start is harmless.
 */
bool rename(KConfig &layout);
}
