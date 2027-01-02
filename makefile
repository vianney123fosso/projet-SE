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

HDRS     := $(wildcard $(INC_DIR)/*.h $(INC_DIR)/*/*.h)
vpath %.c $(SRC_DIR) $(SRC_DIR)/modele $(SRC_DIR)/se $(SRC_DIR)/obs $(SRC_DIR)/io $(TOOL_DIR)
LIB_OBJS := $(addprefix $(BUILD)/,sim.o graphe.o topo_route.o topo_giratoire.o giratoire.o pietons.o alea.o render.o output.o \
              proc.o interrupt.o cmdbus.o conflit.o observ.o feed.o obsbus.o)
PROGS    := $(addprefix $(BUILD)/,sim sim_proc obs_dump)
TESTS    := $(addprefix $(BUILD)/,test_tirage test_v5 test_v6 test_v7 test_v8 test_v9 test_v10 \
              test_proc test_anneau test_observ test_visu test_graphe \
              test_conflit test_deux_voies test_giratoire test_cmdbus test_tache10)

# Scripts de make check, dans l'ordre. echecs_fork.sh reste manuel (R28).
CHECK_SCRIPTS := tools/compare_phases.sh tests/mort_vehicule.sh tests/mort_parent.sh \
                 tests/v14_interruption.sh tests/interruption_sim.sh \
                 tests/interruption_obs.sh tests/ressource_observable.sh \
                 tests/source_directe.sh tests/continu.sh tests/verrouillage.sh

# À la racine du dépôt : liens vers build/normal, pour l'usage habituel (./sim).
LINKS := sim sim_proc obs_dump

# Affichage (D33, D41). Seuls main.c et render/ incluent raylib ; les autres modules sont testés
# par make test, sans elle.
VISU        := visu
VISU_HDRS   := $(wildcard $(VISU)/*.h $(VISU)/render/*.h)
VISU_LOGIC  := $(addprefix $(BUILD)/visu/,source.o timeline.o layout.o dashboard.o)
VISU_WINDOW := $(addprefix $(BUILD)/visu/,main.o render/draw.o render/scene.o render/prim.o)

.PHONY: all progs k1 visu run clean debug verifs test check check-tache6 check-tache7 check-tache8 check-tache9 check-tache10 check-tache11 campagne demo-soutenance demo-tache6 demo-tache8 demo-live demo-route2-amb mesure-ambulance

# sim : version séquentielle (tâche 2, référence). sim_proc : un processus par véhicule (tâche 3).
all: $(PROGS)
ifeq ($(MODE),normal)
all: $(LINKS)

$(LINKS): %: $(BUILD)/%
	ln -sfn $< $@
endif

$(BUILD)/sim: $(BUILD)/main_seq.o $(BUILD)/cli.o $(LIB_OBJS)
	$(LINK) $^ $(LDLIBS) -o $@

$(BUILD)/sim_proc: $(BUILD)/main_proc.o $(BUILD)/cli.o $(LIB_OBJS)
	$(LINK) $^ $(LDLIBS) -o $@

# Avec le consommateur de test de source.c (G4), dans les deux valeurs de OBS_SLOTS.
progs: $(PROGS) $(BUILD)/lecteur_visu

k1:
	$(MAKE) --no-print-directory MODE=$(MODE) BUILD=$(K1) OBS_SLOTS=1 progs

# Lecteur de fichiers .obs et consommateur de test (tâche 5), sans bibliothèque graphique.
$(BUILD)/obs_dump: $(addprefix $(BUILD)/,obs_dump.o cmdbus.o observ.o obsbus.o interrupt.o graphe.o topo_route.o topo_giratoire.o)
	$(LINK) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: %.c $(HDRS) | $(BUILD)
	$(COMPILE) -c $< -o $@

$(BUILD)/test_%: $(TEST_DIR)/test_%.c $(TEST_DIR)/check.h $(LIB_OBJS) $(HDRS) | $(BUILD)
	$(COMPILE) $< $(LIB_OBJS) $(MODE_LDFLAGS) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/test_visu: $(TEST_DIR)/test_visu.c $(TEST_DIR)/check.h $(LIB_OBJS) $(VISU_LOGIC) $(HDRS) $(VISU_HDRS)
	$(COMPILE) -I$(VISU) $< $(VISU_LOGIC) $(LIB_OBJS) $(MODE_LDFLAGS) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/lecteur_visu: $(TEST_DIR)/lecteur_visu.c $(LIB_OBJS) $(BUILD)/visu/source.o $(HDRS) $(VISU_HDRS)
	$(COMPILE) -I$(VISU) $< $(BUILD)/visu/source.o $(LIB_OBJS) $(MODE_LDFLAGS) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/visu/%.o: $(VISU)/%.c $(HDRS) $(VISU_HDRS) | $(BUILD)
	mkdir -p $(@D)
	$(COMPILE) $(WINDOW_FLAGS) -c $< -o $@

# raylib, compilée une fois pour les trois modes, options de son propre makefile (X11). Les
# modules audio et 3D ne servent pas. SUPPORT_SCREEN_CAPTURE=0 : sinon raylib écrit aussi, à
# chaque F12, un screenshot000.png dans le dossier courant.
RAYLIB      := $(VISU)/raylib/src
RAYLIB_OBJS := $(addprefix build/raylib/,rcore.o rshapes.o rtextures.o rtext.o rglfw.o)
RAYLIB_FLAGS := -std=c99 -O1 -fno-strict-aliasing -D_DEFAULT_SOURCE -DPLATFORM_DESKTOP_GLFW \
                -DGRAPHICS_API_OPENGL_33 -D_GLFW_X11 -DSUPPORT_SCREEN_CAPTURE=0 \
                -I$(RAYLIB)/external/glfw/include
WINDOW_LIBS := -lGL -lX11 -ldl -lrt

# Dépendance au makefile : un changement d'option doit recompiler raylib (B17).
build/raylib/%.o: $(RAYLIB)/%.c $(MAKEFILE_LIST)
	mkdir -p build/raylib
	$(CC) $(RAYLIB_FLAGS) -c $< -o $@

# Police liée dans l'exécutable ; le nom des symboles vient du nom du fichier.
build/raylib/police.o: $(VISU)/police/DejaVuSans.ttf $(MAKEFILE_LIST)
	mkdir -p build/raylib
	cd $(VISU)/police && ld -r -b binary -z noexecstack -o $(CURDIR)/$@ DejaVuSans.ttf

# -isystem : les en-têtes de raylib ne sont pas soumis à nos avertissements.
$(VISU_WINDOW): WINDOW_FLAGS := -isystem $(RAYLIB)

$(BUILD)/visu/visu: $(VISU_WINDOW) $(VISU_LOGIC) $(addprefix $(BUILD)/,observ.o obsbus.o cmdbus.o interrupt.o graphe.o topo_route.o topo_giratoire.o) \
                      $(RAYLIB_OBJS) build/raylib/police.o
	$(LINK) $^ $(WINDOW_LIBS) $(LDLIBS) -o $@

# Hors de all, test et check (D33). Mode normal : lien visu/visu.
visu: $(BUILD)/visu/visu
ifeq ($(MODE),normal)
	ln -sfn ../$< $(VISU)/visu
endif

$(BUILD):
	mkdir -p $@

run: all
	$(BUILD)/sim

# Tests en C : scénarios V5 à V10, tirage (D27), processus (V11 en mémoire, V12), anneau (D29),
# observations (D35 ; lance obs_dump).
test: $(TESTS) $(BUILD)/obs_dump
	@for t in $(TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done

# Régression complète du mode courant ; s'arrête au premier échec et le nomme.
check: all progs k1
	@$(MAKE) --no-print-directory MODE=$(MODE) test || \
	    { echo "make check ($(MODE)) : ÉCHEC dans make test" >&2; exit 1; }
	@for s in $(CHECK_SCRIPTS); do \
	    echo "== $$s"; \
	    BIN=$(BUILD) K1=$(K1) $$s || { echo "make check ($(MODE)) : ÉCHEC dans $$s" >&2; exit 1; }; \
	done
	@echo "make check ($(MODE)) : OK"

# Tâche 6 : graphe, observations, affichage sans fenêtre, sim identique à sim_proc.
TACHE6_TESTS := $(addprefix $(BUILD)/,test_graphe test_visu test_observ)

check-tache6: $(PROGS) $(TACHE6_TESTS)
	@for t in $(TACHE6_TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done
	BIN=$(BUILD) tools/compare_phases.sh -L 60 -a 0.6 -p 0.3 -T 500
	BIN=$(BUILD) tools/compare_phases.sh -A -L 60 -N 20 -p 0.3 -T 500 -w 100
	@echo "make check-tache6 ($(MODE)) : OK"

demo-tache6:
	demos/demo_tache6.sh

# Tâche 7 : arbitrage, route à deux voies et ambulance, sim identique à sim_proc.
TACHE7_TESTS := $(addprefix $(BUILD)/,test_conflit test_deux_voies test_visu test_observ)

check-tache7: $(PROGS) $(TACHE7_TESTS)
	@for t in $(TACHE7_TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done
	BIN=$(BUILD) tools/compare_phases.sh -k 2 -L 60 -a 0.6 -G 0 -T 500
	BIN=$(BUILD) tools/compare_phases.sh -k 2 -L 60 -a 0.6 -G 0.05 -T 500
	BIN=$(BUILD) tools/compare_phases.sh -k 2 -L 60 -a 1 -i 5 -p 0.3 -I 100:1 -T 500
	BIN=$(BUILD) tools/compare_phases.sh -k 2 -A -L 60 -N 40 -T 500 -w 100
	@echo "make check-tache7 ($(MODE)) : OK"

# Tâche 8 : giratoire, sim identique à sim_proc au témoin et avec les interrupteurs.
TACHE8_TESTS := $(addprefix $(BUILD)/,test_giratoire test_conflit test_visu test_observ)

check-tache8: $(PROGS) $(TACHE8_TESTS)
	@for t in $(TACHE8_TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done
	@for s in 1 2 3; do \
	    BIN=$(BUILD) tools/compare_phases.sh --giratoire --temoin -a 0.3 -T 500 -s $$s && \
	    BIN=$(BUILD) tools/compare_phases.sh --giratoire --priorite-anneau 1 -a 0.3 -T 500 -s $$s || \
	    exit 1; done
	BIN=$(BUILD) tools/compare_phases.sh --giratoire --priorite-anneau 1 --sortie tour \
	    --rabattement 1 -a 0.8 -T 1000
	@echo "make check-tache8 ($(MODE)) : OK"

# Giratoire en direct dans visu (mode normal ; fichiers CSV dans build/demo-tache8).
demo-tache8: all visu
	mkdir -p build/demo-tache8
	./sim_proc --giratoire --priorite-anneau 1 --sortie tour --rabattement 1 -a 0.2 \
	    -T 500 -o build/demo-tache8 -g visu/visu

# Tâche 9 : commandes en direct, mode continu, giratoire et affichage sans fenêtre.
TACHE9_TESTS := $(addprefix $(BUILD)/,test_cmdbus test_giratoire test_visu test_observ)

check-tache9: $(PROGS) $(TACHE9_TESTS)
	@for t in $(TACHE9_TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done
	BIN=$(BUILD) tests/continu.sh
	@echo "make check-tache9 ($(MODE)) : OK"

# Démonstrations continues (mode normal) : arrêt par le bouton, Ctrl-C ou fermeture de la fenêtre.
demo-live: all visu
	mkdir -p build/demo-live
	./sim_proc --giratoire -T 0 -a 0.3 -o build/demo-live -g visu/visu > /dev/null

demo-route2-amb: all visu
	mkdir -p build/demo-route2
	./sim_proc -k 2 -L 35 -a 1 -i 5 -p 0.3 --gamma 0.08 -T 0 -o build/demo-route2 -g visu/visu > /dev/null

# Tâche 10 : piétons et politiques, sim identique à sim_proc.
TACHE10_TESTS := $(addprefix $(BUILD)/,test_tache10 test_giratoire test_cmdbus test_visu test_observ)

check-tache10: $(PROGS) $(TACHE10_TESTS)
	@for t in $(TACHE10_TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done
	@for o in "" "--garantie 1" "--tolerante 1" "--antifamine 1" "--regle-c3 1" \
	    "--garantie 1 --antifamine 1 --regle-c3 1 --sortie tour --rabattement 1"; do \
	    BIN=$(BUILD) tools/compare_phases.sh --giratoire --priorite-anneau 1 -a 0.6 -b 0.15 \
	        -T 500 $$o || exit 1; done
	@echo "make check-tache10 ($(MODE)) : OK"

demo-soutenance: all visu
	mkdir -p build/demo-soutenance
	./sim_proc --giratoire -T 0 --garantie 1 --priorite-anneau 1 --antifamine 1 --sortie tour \
	    --rabattement 1 -a 0.7 -p 0 -b 0.15 \
	    -o build/demo-soutenance -g visu/visu > /dev/null

# Tâche 11 : verrou des politiques, états d'attente, équivalence, campagne rapide (hors donnees/,
# pour ne pas écraser une campagne complète).
TACHE11_TESTS := $(addprefix $(BUILD)/,test_cmdbus test_observ test_visu test_tache10)
CAMPAGNE_BINS := $(addprefix $(BUILD)/,sim sim_proc campagne mesure_ambulance)

$(BUILD)/campagne: $(BUILD)/campagne.o $(BUILD)/cli.o $(LIB_OBJS)
	$(LINK) $^ $(LDLIBS) -o $@

check-tache11: $(PROGS) $(TACHE11_TESTS) $(CAMPAGNE_BINS)
	@for t in $(TACHE11_TESTS); do ./$$t || { echo "ÉCHEC : $$t" >&2; exit 1; }; done
	BIN=$(BUILD) tests/verrouillage.sh
	BIN=$(BUILD) SORTIE=build/check-tache11 scripts/campagne_mesures.sh --rapide
	@test -s build/check-tache11/resume_campagne.csv
	@echo "make check-tache11 ($(MODE)) : OK"

# Campagne complète (30 graines, R77) ; CAMPAGNE_OPT=--rapide pour 5 graines.
campagne: $(CAMPAGNE_BINS)
	BIN=$(BUILD) scripts/campagne_mesures.sh $(CAMPAGNE_OPT)

# Temps de parcours de l'ambulance (CSV sur la sortie standard).
$(BUILD)/mesure_ambulance: $(BUILD)/mesure_ambulance.o $(LIB_OBJS)
	$(LINK) $^ $(LDLIBS) -o $@

mesure-ambulance: $(BUILD)/mesure_ambulance
	$(BUILD)/mesure_ambulance

# Raccourcis : exécutables dans build/debug et build/verifs.
debug verifs:
	$(MAKE) MODE=$@ all

clean:
	rm -rf build $(LINKS) $(VISU)/visu
