// SPDX-License-Identifier: GPL-3.0-or-later
// Refit module, built with the sfall 4.5.2 source. Game data is loaded through the engine.
#include <map>
#include <memory>
#include "Bridge.h"
#include "FalloutEngine/Fallout2.h"
#include "Modules/LoadGameHook.h"
#include "Modules/ScriptExtender.h"
#include "InputFuncs.h"
#include "Modules/Interface.h"
#undef min
#undef max
#include <array>
#include <deque>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <unordered_set>
#include <unordered_map>
#include <limits>
#include <cmath>
#include <sstream>
#include <fstream>
#include <functional>
#include <algorithm>
#ifdef REFIT_PREVIEW
#include "Preview.h"
#endif
#include "Canvas.h"
#include "InterfaceCore.h"
#include "Items.h"
#include "InventoryScreen.h"
#include "ItemActions.h"
#include "Exchange.h"
#include "ExchangeScreen.h"
#include "Compact.h"
#include "Runtime.h"
