CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

CORE_SRC := src/order_book.cpp src/engine.cpp
CORE_OBJ := $(CORE_SRC:.cpp=.o)
MAIN_OBJ := src/main.o
TEST_SRC := $(wildcard tests/*.cpp)
TEST_OBJ := $(TEST_SRC:.cpp=.o)

TARGET := bin/lob
TEST_TARGET := bin/lob_tests

all: $(TARGET)

$(TARGET): $(CORE_OBJ) $(MAIN_OBJ) | bin
	$(CXX) $(CXXFLAGS) -o $@ $(CORE_OBJ) $(MAIN_OBJ)

$(TEST_TARGET): $(CORE_OBJ) $(TEST_OBJ) | bin
	$(CXX) $(CXXFLAGS) -o $@ $(CORE_OBJ) $(TEST_OBJ)

bin:
	mkdir -p bin

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

tests/%.o: tests/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf src/*.o tests/*.o bin

.PHONY: all clean test
