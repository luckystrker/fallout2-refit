// SPDX-License-Identifier: GPL-3.0-or-later
#include "../engine/Refit.cpp"
#include "Checks.h"
#include "BookChecks.h"
#include "MapChecks.h"
#include "SavedTown.h"
#include "WorldChecks.h"
#include "SaveChecks.h"
#include "CheckpointChecks.h"

int main(int argc,char** argv) {
    try {
        if(argc!=3) throw std::runtime_error("Pass locally generated art and game directory");
        preview::path=argv[2];
        preview::read(argv[1]);
        scene::setup();
        scene::inventory();
        scene::exchange();
        scene::book();
        scene::location();
        scene::savedTown();
        scene::worldMap();
        scene::records();
        scene::checkpoints();
        std::cout<<"OK  "<<preview::images<<" renders, "<<preview::checks<<" checks, "
                 <<preview::spriteReads<<" sprite reads\n";
    } catch(const std::exception& e) {
        std::cerr<<"FAIL  "<<e.what()<<"\n";
        return 1;
    }
}
