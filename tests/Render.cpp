// SPDX-License-Identifier: GPL-3.0-or-later
#include "../engine/Refit.cpp"
#include "Checks.h"
#include "BookChecks.h"
#include "JournalChecks.h"
#include "InputChecks.h"
#include "MapChecks.h"
#include "SavedTown.h"
#include "WorldChecks.h"
#include "SaveChecks.h"
#include "CheckpointChecks.h"
#include "MenuChecks.h"
#include "SettingsChecks.h"
#include "ArmsChecks.h"
#include "DashChecks.h"
#include "ShortcutChecks.h"
#include "CrewChecks.h"
#include "CameraChecks.h"
#include "TurnChecks.h"
#include "ObjectChecks.h"
#include "AimChecks.h"
#include "DialogChecks.h"
#include "RecordChecks.h"
#include "TargetChecks.h"
#include "FlowChecks.h"
#include "HandoffChecks.h"
#include "StackChecks.h"
#include "ViewportChecks.h"
#include "LanguageChecks.h"

int main(int argc,char** argv) {
    try {
        if(argc<3) throw std::runtime_error("Pass locally generated art and game directory");
        preview::path=argv[2];
        preview::read(argv[1]);
        if(argc>3){
            for(int i=3;i<argc;++i){
                auto id=std::atoi(argv[i]);
                auto& frame=refit::sprites.get(refit::artBase+id);
                if(frame.width>0 && frame.height>0)
                    preview::dump("asset-"+refit::num(id),frame.data,frame.width,frame.height);
                std::cout<<id<<"  "<<frame.width<<" x "<<frame.height<<"\n";
            }
            preview::writeFrames("inspect.tsv");
            return 0;
        }
        scene::TestPreferences settingsFile;
        scene::setup();
        scene::inventory();
        scene::exchange();
        scene::book();
        scene::journalChecks();
        scene::location();
        scene::savedTown();
        scene::worldMap();
        scene::records();
        scene::checkpoints();
        scene::menus();
        scene::prefs();
        scene::hotkeys();
        scene::gunTests();
        scene::dashboards();
        scene::barActions();
        scene::squad();
        scene::optics();
        scene::tacticsChecks();
        scene::contextChecks();
        scene::aimed();
        scene::dialogue();
        scene::record();
        scene::onTarget();
        scene::flows();
        scene::handoffs();
        scene::stacks();
        scene::distribution();
        scene::combatBags();
        scene::inputChecks();
        scene::screens();
        scene::languages();
        preview::writeFrames();
        std::cout<<"OK  "<<preview::images<<" renders, "<<preview::checks<<" checks, "
                 <<preview::spriteReads<<" sprite reads\n";
    } catch(const std::exception& e) {
        std::cerr<<"FAIL  "<<e.what()<<"\n";
        return 1;
    }
}
