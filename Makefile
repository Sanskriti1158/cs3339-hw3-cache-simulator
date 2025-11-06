CXX = g++
CXXFLAGS = -Wall -std=c++11

all: cache_sim

cache_sim: cache_sim.cpp
	$(CXX) $(CXXFLAGS) -o cache_sim cache_sim.cpp

clean:
	rm -f cache_sim cache_sim_output
