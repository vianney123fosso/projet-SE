CC      := gcc
CFLAGS  := -Wall -Wextra -Werror -pedantic -std=c11 -Iinclude
LDLIBS  := -pthread -lm
DEBUG_FLAGS := -g -O0 -fsanitize=address,undefined

SRC_DIR := src
INC_DIR := include
OBJ_DIR := build
TEST_DIR := tests

HDRS := $(wildcard $(INC_DIR)/*.h)
LIB_OBJS := $(OBJ_DIR)/sim.o $(OBJ_DIR)/render.o $(OBJ_DIR)/alea.o $(OBJ_DIR)/output.o $(OBJ_DIR)/proc.o

TESTS := $(OBJ_DIR)/test_tirage $(OBJ_DIR)/test_v5 $(OBJ_DIR)/test_v6 $(OBJ_DIR)/test_v7 \
         $(OBJ_DIR)/test_v8 $(OBJ_DIR)/test_v9 $(OBJ_DIR)/test_v10 $(OBJ_DIR)/test_proc \
         $(OBJ_DIR)/test_anneau

.PHONY: all run clean debug verifs test

# sim : version séquentielle (tâche 2, référence). sim_proc : un processus par véhicule (phase 3).
all: sim sim_proc

sim: $(OBJ_DIR)/main.o $(OBJ_DIR)/cli.o $(LIB_OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

sim_proc: $(OBJ_DIR)/main_proc.o $(OBJ_DIR)/cli.o $(LIB_OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/test_%: $(TEST_DIR)/test_%.c $(TEST_DIR)/check.h $(LIB_OBJS) $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) $< $(LIB_OBJS) $(LDLIBS) -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: all
	./sim

# Tests de scénario (V5 à V10), du tirage (D27) et de la phase 3 (V11 en mémoire, V12).
test: $(TESTS)
	@status=0; for t in $(TESTS); do ./$$t || status=1; done; exit $$status

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(DEBUG_FLAGS)" LDFLAGS="$(LDFLAGS) $(DEBUG_FLAGS)" all

verifs:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) -DVERIFS" all

clean:
	rm -rf $(OBJ_DIR) sim sim_proc
