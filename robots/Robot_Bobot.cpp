#include "RobotBase.h"

class Robot_Bobot : public RobotBase {
    private:
        std::vector<RadarObj> last_scan;
        int radar_dir = 1;
        int move_dir = 1;
    public:
        Robot_Bobot() : RobotBase(2, 5, railgun) {
        }
        virtual void get_radar_direction(int& radar_direction) override {
            radar_direction = radar_dir;
            radar_dir++;
            if (radar_dir > 8)
                radar_dir = 1;
            }
        virtual void process_radar_results(const std::vector<RadarObj>& radar_results) override {
            last_scan = radar_results;
        }
        virtual bool get_shot_location(int& shot_row, int& shot_col) override {
            for (const auto& obj : last_scan)
        {
            if (obj.m_type == 'R')
            {
                shot_row = obj.m_row;
                shot_col = obj.m_col;
                return true;
            }
        }

        return false;
        }
        void get_move_direction(int& move_direction, int& move_distance) override {
            move_distance = 1;
            move_direction = move_dir;

            move_dir++;
            if (move_dir > 8)
                move_dir = 1;
            }

};

extern "C" RobotBase* create_robot() {
    return new Robot_Bobot();
}
extern "C" const char* robot_summary()
{
    return "Circles the arena and shoots if it finds someone";
}
