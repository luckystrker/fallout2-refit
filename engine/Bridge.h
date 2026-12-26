// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#ifndef REFIT_PREVIEW
// Fallout's Watcom get_input leaves ECX and EDX untouched. MSVC __stdcall
// can clobber both. In particular, the aiming loop keeps zero in ECX across
// polls and compares it with game_user_wants_to_quit before the next poll.
#define REFIT_INPUT_POLL(name, handler)          \
    static __declspec(naked) void name(){       \
        __asm push ecx                          \
        __asm push edx                          \
        __asm call handler                      \
        __asm pop edx                           \
        __asm pop ecx                           \
        __asm retn                              \
    }
#endif

namespace refit {
void install();
void windowActivation(bool focused);
bool showFieldGuide();
void screenCursor(long& x,long& y);
void mapClip(long& left,long& top,long& right,long& bottom);
bool fieldMotion(long dx,long dy,bool middle);
unsigned char* fieldPixels(long id,unsigned char* surface,long& pitch,long x,long y,long w,long h);
long __stdcall worldInput(long native=-1);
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
