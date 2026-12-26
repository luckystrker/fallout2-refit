// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
void install();
void worldInput();
bool pricingForHero();
bool captureMouse();
bool wheel(int delta);
bool key(unsigned scanCode, bool down);
}

namespace sfall {
void RefitPrice(long& pc, long& npc);
bool RefitQuestFailed(long globalVarNum,long value);
}
