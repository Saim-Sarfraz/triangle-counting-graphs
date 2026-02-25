CXX = g++
CXXFLAGS = -O3 -mavx2 -march=native -fopenmp
SRC_DIR = src

TARGETS = task1_v1 task1_v2 task1_v3 task1_v4 task1_v5

all: $(TARGETS)

task1_v1: $(SRC_DIR)/23i-0840-E-TASK1-V1.cpp
	$(CXX) $(CXXFLAGS) $(SRC_DIR)/23i-0840-E-TASK1-V1.cpp -o task1_v1

task1_v2: $(SRC_DIR)/23i-0840-E-TASK1-V2.cpp
	$(CXX) $(CXXFLAGS) $(SRC_DIR)/23i-0840-E-TASK1-V2.cpp -o task1_v2

task1_v3: $(SRC_DIR)/23i-0840-E-TASK1-V3.cpp
	$(CXX) $(CXXFLAGS) $(SRC_DIR)/23i-0840-E-TASK1-V3.cpp -o task1_v3

task1_v4: $(SRC_DIR)/23i-0840-E-TASK1-V4.cpp
	$(CXX) $(CXXFLAGS) $(SRC_DIR)/23i-0840-E-TASK1-V4.cpp -o task1_v4

task1_v5: $(SRC_DIR)/23i-0840-E-TASK1-V5.cpp
	$(CXX) $(CXXFLAGS) $(SRC_DIR)/23i-0840-E-TASK1-V5.cpp -o task1_v5

clean:
	rm -f $(TARGETS)
