CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
SOURCES = memory.cpp mckusick.cpp power.cpp

allocator: main.cpp bench.cpp $(SOURCES) memory.h output.h
	$(CXX) $(CXXFLAGS) main.cpp bench.cpp $(SOURCES) -o allocator

checks: tests.cpp $(SOURCES) memory.h
	$(CXX) $(CXXFLAGS) tests.cpp $(SOURCES) -o checks

.PHONY: check show clean
check: checks
	./checks

show: allocator check
	./allocator demo 48
	./allocator demo 64
	./allocator demo 9000
	./allocator bench

clean:
	rm -f allocator checks
