CXX = g++
CXXFLAGS_RELEASE = -DNDEBUG -O2
CXXFLAGS_DEBUG   = -g -O0 -DDEBUG                   \
                   -Wall -Wextra                    \
                   -Wpedantic                       \
                   -Wshadow                         \
                   -Wcast-align                     \
                   -Wunused                         \
                   -Wconversion                     \
                   -Wsign-conversion                \
                   -Wnull-dereference               \
                   -Wformat=2                       \
                   -Werror=return-type              \
                   -Werror=uninitialized            \
                   -fsanitize=address,undefined

.PHONY: run

SRC_DIR = src
BIN_DIR = bin

run: main.c $(SRC_DIR)/in_memory_list.c $(SRC_DIR)/in_memory_list_private.c $(SRC_DIR)/in_memory_list_debug.c
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS_DEBUG) -o $(BIN_DIR)/$@ $^