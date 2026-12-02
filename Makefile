CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
BUILD_DIR = build
SOURCES = $(addprefix src/,main.cpp Console.cpp Explorer.cpp Text.cpp History.cpp SearchGraph.cpp Filters.cpp Diagnostics.cpp)
HEADERS = src/PaperTrail.h $(wildcard src/DataStructures/*.h)

.PHONY: all papertrail test clean
all: papertrail
papertrail: $(BUILD_DIR)/papertrail

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/papertrail: $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

$(BUILD_DIR)/structure-tests: src/Tests/Structures.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) src/Tests/Structures.cpp -o $@

test: $(BUILD_DIR)/papertrail $(BUILD_DIR)/structure-tests
	"$(abspath $(BUILD_DIR)/structure-tests)"
	sh src/Tests/Rubric.sh "$(abspath $(BUILD_DIR)/papertrail)"

clean:
	rm -f $(BUILD_DIR)/papertrail $(BUILD_DIR)/structure-tests
