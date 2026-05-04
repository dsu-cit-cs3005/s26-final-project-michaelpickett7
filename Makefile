# Compiler
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pedantic -I.
PICFLAGS = -fPIC

# Files
MAIN = test_robot

# Robot sources
ROBOT_SRCS = $(wildcard robots/Robot_*.cpp)
ROBOT_LIBS = $(ROBOT_SRCS:.cpp=.so)

# Default target
all: $(MAIN) robots

RobotBase.o: RobotBase.cpp RobotBase.h
	$(CXX) $(CXXFLAGS) $(PICFLAGS) -c RobotBase.cpp

$(MAIN): test_robot.cpp RobotBase.o
	$(CXX) $(CXXFLAGS) test_robot.cpp RobotBase.o -ldl -o $(MAIN)

robots: $(ROBOT_LIBS)

robots/%.so: robots/%.cpp RobotBase.o
	$(CXX) $(CXXFLAGS) $(PICFLAGS) -shared $< RobotBase.o -o $@

clean:
	rm -f *.o $(MAIN) robots/*.so
	