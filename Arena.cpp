#include "Arena.h"
#include <random>
#include <ctime>
#include <filesystem>
#include <dlfcn.h>

Arena::Arena(int h, int w) : height(h), width(w) {
    initializeGrid();
}
void Arena::initializeGrid() {
    cells.resize(height, std::vector<Cell>(width));

    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++) {
            cells[r][c].type = CellType::EMPTY;
            cells[r][c].robot = nullptr;
        }
    }
}
void Arena::printArena() const{
    std::cout << "   ";
    for (int c = 0; c < width; c++)
    {
        std::cout << c;
        if (c < 10) std::cout << "  ";
        else std::cout << " ";
    }
    std::cout << "\n";

    for (int r = 0; r < height; r++)
    {
        std::cout << r;
        if (r < 10) std::cout << "  ";
        else std::cout << " ";

        for (int c = 0; c < width; c++)
        {
            if (cells[r][c].robot != nullptr)
            {
                char sym = '?';

                for (const auto& rob : robots)
                {
                    if (rob.robot == cells[r][c].robot)
                    {
                        sym = rob.alive ? rob.symbol : 'X';
                        break;
                    }
                }

                std::cout << "R" << sym << " ";
                continue;
            }

            switch (cells[r][c].type)
            {
                case CellType::EMPTY: std::cout << ".  "; break;
                case CellType::MOUND: std::cout << "M  "; break;
                case CellType::PIT:   std::cout << "P  "; break;
                case CellType::FLAME: std::cout << "F  "; break;
            }
        }
        std::cout << "\n";
    }
}
void Arena::placeObstacles(int numMounds, int numPits, int numFlames) {
    int totalCells = width * height;
    int totalObstacles = numMounds + numPits + numFlames;

    if (totalObstacles > totalCells) {
        std::cerr << "Too many obstacles!\n";
        return;
    }
    placeObstacle(CellType::MOUND, numMounds);
    placeObstacle(CellType::PIT, numPits);
    placeObstacle(CellType::FLAME, numFlames);
}
void Arena::placeObstacle(CellType type, int count) {
    int placed = 0;

    while (placed < count) {
        int r = rand()%(height-1);
        int c = rand()%(width-1);
        if (cells[r][c].type == CellType::EMPTY && cells[r][c].robot == nullptr) {
            cells[r][c].type = type;
            placed++;
        }
    }
}
void Arena::placeRobots() {
    char symbol = 'A';

    for (auto& r : robots) {
        bool placed = false;

        while (!placed) {
            int row = rand()%(height);
            int col = rand()%(width);

            if (cells[row][col].type == CellType::EMPTY &&
                cells[row][col].robot == nullptr) {

                r.row = row;
                r.col = col;
                r.symbol = symbol++;

                cells[row][col].robot = r.robot;

                placed = true;
            }
        }
    }
}

void Arena::run(int maxRounds)
{
    for (int round = 1; round <= maxRounds; round++)
    {
        int aliveBefore = aliveRobotCount();
        if (aliveBefore <= 1) break;

        std::cout << "\n=========== starting round " << round << " ===========\n\n";
        printArena();

        for (auto &r : robots)
        {
            if (!r.robot || !r.alive)
                continue;

            std::cout << "Robot " << r.symbol << "'s turn\n";

            int radarDir = 0;
            r.robot->get_radar_direction(radarDir);

            auto radarResults = scan(r.row, r.col, radarDir);
            r.robot->process_radar_results(radarResults);

            std::cout << "  Radar dir: " << radarDir << "\n";

            int targetR = 0, targetC = 0;
            bool willShoot = r.robot->get_shot_location(targetR, targetC);

            if (willShoot)
            {
                handleShot(r, targetR, targetC);
                std::cout << "  Shooting at (" << targetR << "," << targetC << ")\n";
            }
            else
            {
                int moveDir = 0, moveSpeed = 0;
                r.robot->get_move_direction(moveDir, moveSpeed);

                std::cout << "  Moving dir " << moveDir
                          << " speed " << moveSpeed << "\n";

                handleMove(r, moveDir, moveSpeed);
            }
        }

        if (aliveRobotCount() <= 1)
            break;
    }

    std::cout << "\n=========== GAME OVER ===========\n";

    RobotInfo* winner = getWinner();

    if (winner)
    {
        std::cout << "Winner is Robot " << winner->symbol << "!\n";
    }
    else
    {
        std::cout << "Its a Draw :(.\n";
    }

    printArena();
}

bool Arena::inBounds(int r, int c) const {
    return r >= 0 && r < height && c >= 0 && c < width;
}
std::vector<RadarObj> Arena::scan(int row, int col, int dir) {
    std::vector<RadarObj> results;

    if (dir == 0) {
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;

                int r = row + dr;
                int c = col + dc;

                if (!inBounds(r, c)) continue;
                RadarObj obj = makeRadarObj(r, c);
                    results.push_back(obj);
            }
        }
        return results;
    }


    int dr = directions[dir].first;
    int dc = directions[dir].second;

    for (int dist = 1; ; dist++) {

        int baseR = row + dr * dist;
        int baseC = col + dc * dist;

        if (!inBounds(baseR, baseC)) break;

        int perpR = -dc;
        int perpC = dr;

        for (int offset = -1; offset <= 1; offset++) {
            int r = baseR + perpR * offset;
            int c = baseC + perpC * offset;

            if (!inBounds(r, c)) continue;

                RadarObj obj = makeRadarObj(r, c);
                    results.push_back(obj);
        }
    }

    return results;
}
RadarObj Arena::makeRadarObj(int r, int c) {
    char type = '.';

    if (cells[r][c].robot != nullptr) {
        type = 'R';
    } else {
        switch (cells[r][c].type) {
            case CellType::MOUND: type = 'M'; break;
            case CellType::PIT: type = 'P'; break;
            case CellType::FLAME: type = 'F'; break;
            default: type = '.'; break;
        }
    }

    return RadarObj(type, r, c);
}
void Arena::handleMove(RobotInfo& r, int dir, int speed) {

    int dr = directions[dir].first;
    int dc = directions[dir].second;

    int maxSpeed = r.robot->get_move_speed();
    if (speed > maxSpeed) speed = maxSpeed;

    for (int step = 0; step < speed; step++) {

        int nextR = r.row + dr;
        int nextC = r.col + dc;


        if (!inBounds(nextR, nextC)) break;

        Cell& nextCell = cells[nextR][nextC];


        if (nextCell.type == CellType::MOUND || nextCell.robot != nullptr) {
            break;
        }


        cells[r.row][r.col].robot = nullptr;

        r.row = nextR;
        r.col = nextC;

        cells[r.row][r.col].robot = r.robot;


        if (nextCell.type == CellType::PIT) {
            r.robot->disable_movement();
            break;
        }

        if (nextCell.type == CellType::FLAME) {
            int damage = 50 - (rand()%20);
            r.robot->take_damage(damage);

            if (r.robot->get_health() <= 0) {
                r.alive = false;
                nextCell.type = CellType::EMPTY;
                break;
            }
        }
    }
}
void Arena::handleShot(RobotInfo& shooter, int tr, int tc)
{
    WeaponType w = shooter.robot->get_weapon();

    switch (w)
    {
        case WeaponType::railgun:
            handleRailgun(shooter, tr, tc);
            break;

        case WeaponType::hammer:
            handleHammer(shooter);
            break;

        case WeaponType::grenade:
            handleGrenade(shooter, tr, tc);
            break;

        case WeaponType::flamethrower:
            handleFlame(shooter);
            break;
    }
}
void Arena::handleRailgun(RobotInfo& shooter, int tr, int tc)
{
    int sr = shooter.row;
    int sc = shooter.col;

    int dr = (tr > sr) ? 1 : (tr < sr ? -1 : 0);
    int dc = (tc > sc) ? 1 : (tc < sc ? -1 : 0);

    int r = sr + dr;
    int c = sc + dc;

    while (inBounds(r, c))
    {
        applyDamageAtCell(r, c, 20-(rand()%10));

        r += dr;
        c += dc;
    }
}
void Arena::handleFlame(RobotInfo& shooter)
{
    int sr = shooter.row;
    int sc = shooter.col;

    for (int i = 1; i <= 4; i++)
    {
        for (int offset = -1; offset <= 1; offset++)
        {
            int r = sr - i;
            int c = sc + offset;

            if (!inBounds(r, c)) continue;

            applyDamageAtCell(r, c, 50-(rand()%20));
        }
    }
}
void Arena::handleGrenade(RobotInfo& shooter, int tr, int tc)
{
    if (shooter.robot->get_grenades() <= 0) return;
    shooter.robot->decrement_grenades();

    for (int dr = -1; dr <= 1; dr++)
    {
        for (int dc = -1; dc <= 1; dc++)
        {
            int r = tr + dr;
            int c = tc + dc;

            if (!inBounds(r, c)) continue;

            applyDamageAtCell(r, c, 40-(rand()%30));
        }
    }
}
void Arena::handleHammer(RobotInfo& shooter)
{
    for (int dr = -1; dr <= 1; dr++)
    {
        for (int dc = -1; dc <= 1; dc++)
        {
            if (dr == 0 && dc == 0) continue;

            int r = shooter.row + dr;
            int c = shooter.col + dc;

            if (!inBounds(r, c)) continue;

            applyDamageAtCell(r, c, 60-(rand()%10));
        }
    }
}
void Arena::applyDamageAtCell(int r, int c, int damage)
{
    RobotBase* target = cells[r][c].robot;

    if (!target) return;

    int armor = target->get_armor();
    double reduction = armor * 0.10;
    damage = (int)(damage * (1.0 - reduction));

    target->reduce_armor(1);
    target->take_damage(damage);

    std::cout << "    Hit robot! Damage: " << damage << "\n";

    if (target->get_health() <= 0)
    {
        std::cout << "    Robot died!\n";

        for (auto& rinfo : robots)
        {
            if (rinfo.robot == target)
            {
                rinfo.alive = false;
                break;
            }
        }

        cells[r][c].robot = nullptr;
    }
}
int Arena::aliveRobotCount() const {
    int count = 0;

    for (const auto& r : robots) {
        if (r.alive) {
            count++;
        }
    }

    return count;
}
void Arena::loadRobots()
{
    std::string robotDir = "./robots";
    char symbol = 'A';

    for (const auto& entry : std::filesystem::directory_iterator(robotDir))
    {
        std::string filename = entry.path().string();


        if (filename.find("Robot_") == std::string::npos || filename.find(".cpp") == std::string::npos)
            continue;


        std::string shared_lib = filename.substr(0, filename.size() - 4) + ".so";


        std::string cmd = "g++ -shared -fPIC -o " + shared_lib + " " + filename + " RobotBase.o -I. -std=c++20";

        std::cout << "Compiling " << filename << "...\n";

        if (std::system(cmd.c_str()) != 0)
        {
            std::cerr << "Compilation failed: " << filename << "\n";
            continue;
        }


        void* handle = dlopen(shared_lib.c_str(), RTLD_LAZY);
        if (!handle)
        {
            std::cerr << "dlopen failed: " << dlerror() << "\n";
            continue;
        }


        RobotFactory create_robot = (RobotFactory)dlsym(handle, "create_robot");
        if (!create_robot)
        {
            std::cerr << "dlsym failed: " << dlerror() << "\n";
            dlclose(handle);
            continue;
        }

        RobotBase* robot = create_robot();

        if (!robot)
        {
            std::cerr << "Failed to create robot\n";
            dlclose(handle);
            continue;
        }

        RobotInfo info;
        info.robot = robot;
        info.symbol = symbol++;
        info.alive = true;
        info.handle = handle;

        robots.push_back(info);
    }
}
RobotInfo* Arena::getWinner()
{
    RobotInfo* lastAlive = nullptr;

    for (auto &r : robots)
    {
        if (r.alive)
        {
            if (lastAlive != nullptr)
                return nullptr; // more than one alive
            lastAlive = &r;
        }
    }

    return lastAlive;
}
