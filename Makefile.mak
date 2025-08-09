CXX = g++
CXXFLAGS = -std=c++11 -O2
LIBS = -lGL -lGLEW -lglfw

black_hole: black_hole.cpp
	$(CXX) $(CXXFLAGS) black_hole.cpp -o black_hole $(LIBS)

clean:
	rm -f black_hole
