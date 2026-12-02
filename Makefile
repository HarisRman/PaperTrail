CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
SOURCES = main.cpp Console.cpp Explorer.cpp Text.cpp History.cpp SearchGraph.cpp Filters.cpp Diagnostics.cpp
HEADERS = PaperTrail.h DataStructures/Basics.h DataStructures/LineTree.h DataStructures/Index.h

papertrail: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

.PHONY: clean
clean:
	rm -f papertrail structure-tests

.PHONY: test
test: papertrail structure-tests
	./structure-tests

structure-tests: Tests/Structures.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) Tests/Structures.cpp -o $@
