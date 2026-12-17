CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

grafos: src_cpp/main.cpp src_cpp/algoritmos.hpp src_cpp/grafo.hpp
	$(CXX) $(CXXFLAGS) -o grafos src_cpp/main.cpp

clean:
	rm -f grafos