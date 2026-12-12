CC     := gcc
CFLAGS := -Wall -Wextra -Werror -pedantic -std=c11 -Iinclude
LDLIBS := -pthread -lm

# Un dossier par mode, objets et exécutables ensemble : changer de mode ne mélange rien.
#   normal (défaut) ; verifs : contrôles V1 à V4 complets ; debug : ASan et UBSan.
MODE ?= normal
ifeq ($(MODE),normal)
MODE_CFLAGS  :=
MODE_LDFLAGS :=
else ifeq ($(MODE),verifs)
MODE_CFLAGS  := -DVERIFS
MODE_LDFLAGS :=
else ifeq ($(MODE),debug)
MODE_CFLAGS  := -g -O0 -fsanitize=address,undefined
MODE_LDFLAGS := -fsanitize=address,undefined
else
$(error MODE inconnu : $(MODE) ; valeurs : normal, verifs, debug)
endif

SRC_DIR  := src
TOOL_DIR := tools
INC_DIR  := include
TEST_DIR := tests
BUILD    := build/$(MODE)

# Build de test k1 : OBS_SLOTS=1 sur la ligne de commande, tampon d'une seule observation.
ifdef OBS_SLOTS
MODE_CFLAGS += -DOBS_SLOTS=$(OBS_SLOTS)
endif
K1 := build/k1/$(MODE)

COMPILE := $(CC) $(CFLAGS) $(MODE_CFLAGS)
LINK    := $(CC) $(LDFLAGS) $(MODE_LDFLAGS)

HDRS     := $(wildcard $(INC_DIR)/*.h)
LIB_OBJS := $(addprefix $(BUILD)/,sim.o render.o alea.o output.o proc.o interrupt.o \
              observ.o topo.o feed.o obsbus.o)
PROGS    := $(addprefix $(BUILD)/,sim sim_proc obs_dump)
TESTS    := $(addprefix $(BUILD)/,test_tirage test_v5 test_v6 test_v7 test_v8 test_v9 test_v10 \
              test_proc test_anneau test_observ)

# Scripts de make check, dans l'ordre. echecs_fork.sh reste manuel (R28).
CHECK_SCRIPTS := ./compare_phases.sh tests/mort_vehicule.sh tests/mort_parent.sh \
                 tests/v14_interruption.sh tests/interruption_sim.sh \
                 tests/interruption_obs.sh tests/ressource_observable.sh

# À la racine de la phase : liens vers build/normal, pour l'usage habituel (./sim).
LINKS := sim sim_proc obs_dump

.PHONY: all progs k1 run clean debug verifs test check

# sim : version séquentielle (tâche 2, référence). sim_proc : un processus par véhicule (tâche 3).
all: $(PROGS)
ifeq ($(MODE),normal)
all: $(LINKS)

$(LINKS): %: $(BUILD)/%
	ln -sfn $< $@
endif

$(BUILD)/sim: $(BUILD)/main.o $(BUILD)/cli.o $(LIB_OBJS)
	$(LINK) $^ $(LDLIBS) -o $@

$(BUILD)/sim_proc: $(BUILD)/main_proc.o $(BUILD)/cli.o $(LIB_OBJS)
	$(LINK) $^ $(LDLIBS) -o $@

progs: $(PROGS)

k1:
	$(MAKE) --no-print-directory MODE=$(MODE) BUILD=$(K1) OBS_SLOTS=1 progs

# Lecteur de fichiers .obs et consommateur de test (tâche 5), sans bibliothèque graphique.
$(BUILD)/obs_dump: $(addprefix $(BUILD)/,obs_dump.o observ.o obsbus.o interrupt.o)
	$(LINK) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: $(TOOL_DIR)/%.c $(HDRS) | $(BUILD)
	$(COMPILE) -c $< -o $@

$(BUILD)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(BUILD)
	$(COMPILE) -c $< -o $@

$(BUILD)/test_%: $(TEST_DIR)/test_%.c $(TEST_DIR)/check.h $(LIB_OBJS) $(HDRS) | $(BUILD)
	$(COMPILE) $< $(LIB_OBJS) $(MODE_LDFLAGS) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD):
	mkdir -p $@

run: all
	$(BUILD)/sim

# Tests en C : scénarios V5 à V10, tirage (D27), processus (V11 en mémoire, V12), anneau (D29),
# observations (D35 ; lance obs_dump).
test: $(TESTS) $(BUILD)/obs_dump
	@for t in $(TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done

# Régression complète du mode courant ; s'arrête au premier échec et le nomme.
check: all k1
	@$(MAKE) --no-print-directory MODE=$(MODE) test || \
	    { echo "make check ($(MODE)) : ÉCHEC dans make test" >&2; exit 1; }
	@for s in $(CHECK_SCRIPTS); do \
	    echo "== $$s"; \
	    BIN=$(BUILD) K1=$(K1) $$s || { echo "make check ($(MODE)) : ÉCHEC dans $$s" >&2; exit 1; }; \
	done
	@echo "make check ($(MODE)) : OK"

# Raccourcis : exécutables dans build/debug et build/verifs.
debug verifs:
	$(MAKE) MODE=$@ all

clean:
	rm -rf build $(LINKS)
