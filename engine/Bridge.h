// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
void install();
bool captureMouse();
bool wheel(int delta);
bool key(unsigned scanCode, bool down);
}
