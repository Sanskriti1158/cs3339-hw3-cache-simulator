CXX = g++
CXXFLAGS = -Wall -std=c++11

all: cache_sim cache_sim_extra

cache_sim: cache_sim.cpp
	$(CXX) $(CXXFLAGS) -o cache_sim cache_sim.cpp

cache_sim_extra: cache_sim_extra.cpp
	$(CXX) $(CXXFLAGS) -o cache_sim_extra cache_sim_extra.cpp

clean:
	rm -f cache_sim cache_sim_extra cache_sim_output
