// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace refit {
void install();
void windowActivation(bool focused);
bool showFieldGuide();
bool fieldMotion(long dx,long dy,bool middle);
unsigned char* fieldPixels(long id,unsigned char* surface,long& pitch,long x,long y,long w,long h);
void worldInput();
long __stdcall editorInput();
long __stdcall fieldInput(long native);
long __stdcall titleInput();
long __stdcall barterInput();
long __stdcall skillResult(long original);
long __stdcall vaultSave(long mode);
long __stdcall vaultLoad(long mode);
void beforeTravel();
void saveComplete();
void saveFailure();
bool customTitle(char* text);
bool nativeSlots();
bool pricingForHero();
bool captureMouse();
bool wheel(int delta);
bool key(unsigned scanCode, bool down);
}

namespace sfall {
unsigned long RefitMenuHook();
long RefitSaveNow();
void RefitSpeed(int percent);
double RefitTravelTime();
int RefitXP(int level,int vanilla);
const void* RefitPerkInfo(int id);
using AwardVisitor=void(*)(void*,bool,int,int,const char*,const char*);
void RefitAwards(void* object,AwardVisitor visit);
void RefitPrice(long& pc, long& npc);
bool RefitQuestFailed(long globalVarNum,long value);
}
