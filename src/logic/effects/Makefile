CC = gcc
CFLAGS = -Wall -Wextra -I./API -I./src
LDFLAGS =

SRC_DIRS = src src/core src/characters src/logic src/ai src/ui src/network src/logic/actions src/logic/phases src/logic/effects
TEST_DIR = tests
API_DIR = API

# Find all source files
SRCS = $(shell find $(SRC_DIRS) -name '*.c')
# Exclude turn_manager.c from compilation
SRCS := $(filter-out src/core/turn_manager.c, $(SRCS))
TEST_SRCS = $(shell find $(TEST_DIR) -name '*.c')
API_SRCS = $(shell find $(API_DIR) -name '*.c')

# Object files
OBJS = $(SRCS:.c=.o)
TEST_OBJS = $(TEST_SRCS:.c=.o)
API_OBJS = $(API_SRCS:.c=.o)

# Main target
TARGET = twisted_fables
TEST_TARGET = run_tests

all: test

$(TARGET): $(OBJS) $(API_OBJS)
	$(CC) $(OBJS) $(API_OBJS) $(LDFLAGS) -o $@

# Test target
test: $(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS) $(filter-out src/main.o,$(OBJS)) $(API_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

# Clean target
clean:
	rm -f $(TARGET) $(TEST_TARGET) $(OBJS) $(TEST_OBJS) $(API_OBJS)

.PHONY: all test clean