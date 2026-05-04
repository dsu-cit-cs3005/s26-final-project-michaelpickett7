#include "Arena.h"
#include <random>
#include <ctime>

extern "C" RobotBase* create_ratbot();
extern "C" RobotBase* create_flameo();

int main() {
    std::srand(std::time(0));

    Arena arena(10,10);

    arena.placeObstacles(5, 5, 5);

    arena.loadRobots();

    arena.placeRobots();
    arena.run(1000);
    arena.printArena();
}