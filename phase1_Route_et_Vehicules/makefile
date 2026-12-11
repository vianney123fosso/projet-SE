CC      := gcc
CFLAGS  := -Wall -Wextra -Werror -pedantic -std=c11 -Iinclude
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined

TARGET  := sim
SRC_DIR := src
INC_DIR := include
OBJ_DIR := build
TEST_DIR := tests

HDRS := $(INC_DIR)/sim.h $(INC_DIR)/render.h $(INC_DIR)/alea.h $(INC_DIR)/output.h
LIB_OBJS := $(OBJ_DIR)/sim.o $(OBJ_DIR)/render.o $(OBJ_DIR)/alea.o $(OBJ_DIR)/output.o
OBJS := $(OBJ_DIR)/main.o $(LIB_OBJS)

TESTS := $(OBJ_DIR)/test_tirage $(OBJ_DIR)/test_v5 $(OBJ_DIR)/test_v6 $(OBJ_DIR)/test_v7 \
         $(OBJ_DIR)/test_v8 $(OBJ_DIR)/test_v9 $(OBJ_DIR)/test_v10

.PHONY: all run clean debug verifs test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/test_%: $(TEST_DIR)/test_%.c $(TEST_DIR)/check.h $(LIB_OBJS) $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) $< $(LIB_OBJS) -lm -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: all
	./$(TARGET)

# Tests de scénario (V5 à V7) et du tirage (D27). Échoue si un test échoue.
test: $(TESTS)
	@status=0; for t in $(TESTS); do ./$$t || status=1; done; exit $$status

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(DEBUG_FLAGS)" LDFLAGS="$(LDFLAGS) $(DEBUG_FLAGS)" all

verifs:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) -DVERIFS" all

clean:
	rm -rf $(OBJ_DIR) $(TARGET)
