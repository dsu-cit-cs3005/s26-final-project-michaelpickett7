#pragma once
#include <vector>
#include <iostream>
#include "RobotBase.h"
#include <cstdlib>

enum class CellType {
    EMPTY,
    MOUND,
    PIT,
    FLAME
};

struct Cell {
    CellType type;
    RobotBase* robot;
};

struct RobotInfo {
    RobotBase* robot;
    int row;
    int col;
    bool alive;
    char symbol;
    void* handle;
};

class Arena {
private:
    int width;
    int height;

    std::vector<std::vector<Cell>> cells;
    std::vector<RobotInfo> robots;

public:
    Arena(int h, int w);

    void initializeGrid();
    void placeObstacles(int numMounds, int numPits, int numFlames);
    void placeObstacle(CellType type, int count);
    void placeRobots();

    void printArena() const;
    void run(int maxRounds);
    bool inBounds(int r, int c) const;
    std::vector<RadarObj> scan(int row, int col, int dir);
    RadarObj makeRadarObj(int r, int c);
    void handleMove(RobotInfo& r, int dir, int speed);
    void handleShot(RobotInfo& shooter, int targetR, int targetC);
    void applyDamageAtCell(int r, int c, int damage);
    void handleRailgun(RobotInfo& shooter, int tr, int tc);
    void handleGrenade(RobotInfo& shooter, int tr, int tc);
    void handleFlame(RobotInfo& shooter);
    void handleHammer(RobotInfo& shooter);
    int aliveRobotCount() const;
    void loadRobots();
    RobotInfo* getWinner();
};
