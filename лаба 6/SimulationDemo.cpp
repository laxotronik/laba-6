#include "StationSimulation.h"
#include <iostream>
#include <string>

int runLab4(int argc, char** argv) {
    const std::string mode = argc > 2 ? argv[2] : "science1";
    try {
        if (mode == "science1") {
            auto& game = StationSimulation<ScienceMissionRules, 1>::getInstance(ScienceMissionRules{});
            game.run();
            std::string line; while (std::getline(std::cin,line) && line!="end") game.submit(line);
        } else if (mode == "science2") {
            auto& game = StationSimulation<ScienceMissionRules, 2>::getInstance(ScienceMissionRules{});
            game.run();
            std::string line; while (std::getline(std::cin,line) && line!="end") game.submit(line);
        } else if (mode == "survival") {
            auto& game = StationSimulation<SurvivalRules, 1>::getInstance(SurvivalRules{});
            game.run();
            std::string line; while (std::getline(std::cin,line) && line!="end") game.submit(line);
        } else {
            std::cerr << "Режим: science1 | science2 | survival\n"; return 2;
        }
    } catch (const std::exception& e) { std::cerr << "Ошибка симуляции: " << e.what() << "\n"; return 1; }
    return 0;
}
