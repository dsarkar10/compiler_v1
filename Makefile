CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra
SRC_DIR = src
OBJ_DIR = obj
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

calc: $(OBJS)
	$(CXX) $(OBJS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

test: calc
	./calc test.calc

check: test
	./out

clean:
	rm -rf $(OBJ_DIR) calc out.s out

.PHONY: clean test check
