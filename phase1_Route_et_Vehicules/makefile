CC      := gcc
CFLAGS  := -Wall -Wextra -Werror -pedantic -std=c11 -Iinclude
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined

TARGET  := sim
SRC_DIR := src
INC_DIR := include
OBJ_DIR := build

SRCS := $(SRC_DIR)/main.c $(SRC_DIR)/sim.c
HDRS := $(INC_DIR)/sim.h
OBJS := $(OBJ_DIR)/main.o $(OBJ_DIR)/sim.o

.PHONY: all run clean debug

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: all
	./$(TARGET)

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(DEBUG_FLAGS)" LDFLAGS="$(LDFLAGS) $(DEBUG_FLAGS)" all

clean:
	rm -rf $(OBJ_DIR) $(TARGET)
