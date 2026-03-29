CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude
LDFLAGS  := -lpthread

SRC      := src/kvstore.cpp src/server.cpp src/main.cpp
OBJ      := $(SRC:.cpp=.o)
TARGET   := kvstore-server

TEST_SRC := tests/test_kvstore.cpp src/kvstore.cpp
TEST_BIN := run_tests

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

test:
	$(CXX) $(CXXFLAGS) -o $(TEST_BIN) $(TEST_SRC) $(LDFLAGS)
	./$(TEST_BIN)

clean:
	rm -f $(OBJ) $(TARGET) $(TEST_BIN)
