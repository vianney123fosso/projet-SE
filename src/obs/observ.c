/* Rôle : sérialisation / désérialisation des observations binaires (OBS_VERSION = 6).
 * Décisions : D35, D40.
 * Invariants : structures mises à zéro avant remplissage, aucun padding caché.
 * Fonctions clés : topology_build, obs_build, obs_writer_*, obs_reader_*.
 */
#include "obs/observ.h"
#include "modele/topo.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void topology_from_graph(ObsTopology *topo, const Graph *g, const Params *params) {
    assert(topo != NULL && g != NULL && params != NULL);
    assert(g->cell_count >= 1 && g->cell_count <= MAX_CELLS);

    memset(topo, 0, sizeof *topo);
    topo->magic = OBS_MAGIC;
    topo->version = OBS_VERSION;
    topo->cell_count = g->cell_count;
    topo->v_max = params->v_max;
    topo->ring = g->ring ? 1 : 0;
    topo->lanes = g->lanes;
    topo->branches = g->branches;
    topo->seed = params->seed;

    for (int32_t i = 0; i < g->cell_count; i++) {
        const Cell *src = &g->cells[i];
        ObsCell *dst = &topo->cells[i];
        dst->x = src->x;
        dst->y = src->y;
        dst->angle = src->angle;
        dst->kind = (int32_t)src->type;
        dst->lane = src->lane;
        dst->branch = src->branch;
        dst->next = src->next;
        dst->alt_next = src->alt_next;
    }
}

void topology_build(ObsTopology *topo, const Params *params) {
    assert(topo != NULL && params != NULL);
    Graph g;
    topo_build(&g, params);
    topology_from_graph(topo, &g, params);
}

static int compare_by_id(const void *a, const void *b) {
    const ObsVehicle *va = a;
    const ObsVehicle *vb = b;
    return (va->id > vb->id) - (va->id < vb->id);
}

static VehState dynamic_state(const Vehicle *car) {
    if (car->v >= 2) {
        return VEH_ST_FLUID;
    }
    return car->v == 0 && car->wait_steps >= FAMINE_WAIT_STEPS ? VEH_ST_FAMINE : VEH_ST_SLOW;
}

/* [CODE CRITIQUE SE : Métriques ambulance dans le tampon partagé — R64, R73]
 * Problème : exposer au consommateur l'activité des ambulances sans accès concurrent à l'état
 *   des véhicules.
 * Mécanisme : le parent seul construit une Observation cohérente (compteurs cumulés, temps
 *   moyen, ambulances actives ou bloquées, drapeau de cession par véhicule) avant publication.
 * Invariant garanti : une observation est un instantané complet ; aucune métrique n'est lue
 *   directement dans l'état partagé par l'affichage.
 * Paramètre clé : OBS_VERSION (voir include/obs/observ.h)
 */
void obs_build(Observation *obs, const State *state, int processes) {
    assert(obs != NULL && state != NULL);

    memset(obs, 0, sizeof *obs);
    obs->t = state->t;
    obs->arrivals = state->arrivals;
    obs->entries = state->entries;
    obs->exits = state->exits;
    obs->lost = state->lost;
    obs->passages = state->passages;
    obs->queue = state_queue_total(state);
    obs->processes = processes;
    const Params *params = state->params;
    obs->alpha = params->alpha;
    obs->p = params->p;
    obs->gamma = params->gamma;
    obs->queue_max = params->queue_max;
    obs->switches = (params->ring_priority ? OBS_SW_RING_PRIORITY : 0) |
                    (params->exit_lap ? OBS_SW_EXIT_LAP : 0) |
                    (params->fold_lap ? OBS_SW_FOLD_LAP : 0) |
                    (params->guarantee ? OBS_SW_GUARANTEE : 0) |
                    (params->tolerant ? OBS_SW_TOLERANT : 0) |
                    (params->antifamine ? OBS_SW_ANTIFAMINE : 0) |
                    (params->rule_c3 ? OBS_SW_C3 : 0);
    obs->beta = params->beta;
    for (int f = 0; f < PED_FLOWS; f++) {
        obs->ped_queue[f] = state->ped[f].queue;
        obs->ped_wave[f] = state->ped[f].wave;
        obs->ped_half[f] = state->ped[f].half;
    }
    obs->ped_crossed = state->ped_crossed;
    obs->ped_lost = state->ped_lost;
    obs->amb_arrivals = state->amb_arrivals;
    obs->amb_exits = state->amb_exits;
    obs->amb_avg_time = state->amb_exits > 0
                            ? (double)state->amb_time_sum / (double)state->amb_exits
                            : 0.0;

    int count = 0, on_lane[2] = {0, 0}, moving[2] = {0, 0};
    int amb_active = 0, amb_blocked = 0;
    for (int i = 0; i < params_cells(state->params); i++) {
        const Vehicle *car = &state->vehicles[i];
        if (car->active) {
            obs->vehicles[count].id = car->id;
            obs->vehicles[count].cell = car->x;
            obs->vehicles[count].v = car->v;
            obs->vehicles[count].lane = state->graph.cells[car->x].lane;
            obs->vehicles[count].dest = car->dest;
            obs->vehicles[count].wait_steps = car->wait_steps;
            obs->vehicles[count].flags =
                (car->cls == VEH_CLASS_AMBULANCE ? OBS_VEH_AMBULANCE : 0) |
                (car->displaced || car->yielding ? OBS_VEH_YIELDING : 0) |
                ((int)dynamic_state(car) << OBS_VEH_STATE_SHIFT);
            const Cell *cell = &state->graph.cells[car->x];
            if (car->cls == VEH_CLASS_AMBULANCE) {
                amb_active++;
                int ahead = cell->next >= 0 ? state->occ[cell->next] : CELL_FREE;
                if (!params->priority && car->v <= 1 && ahead != CELL_FREE &&
                    state->vehicles[ahead].active &&
                    state->vehicles[ahead].cls == VEH_CLASS_NORMAL) {
                    amb_blocked++;
                }
            }
            if (params->giratoire && cell->type == CELL_RING) {
                on_lane[cell->lane]++;
                moving[cell->lane] += car->v > 0;
            }
            count++;
        }
    }
    obs->amb_active = amb_active;
    obs->amb_blocked = amb_blocked;
    obs->ring_ext = on_lane[0];
    obs->ring_int = on_lane[1];
    obs->inner_cycle = params->giratoire && on_lane[1] == GIR_RING && moving[1] == 0;
    /* Interblocage : tous les véhicules d'une voie pleine et à l'arrêt. */
    for (int k = 0; k < count && params->giratoire; k++) {
        const Cell *cell = &state->graph.cells[obs->vehicles[k].cell];
        if (cell->type == CELL_RING && on_lane[cell->lane] == GIR_RING && moving[cell->lane] == 0) {
            obs->vehicles[k].flags = (obs->vehicles[k].flags & ~OBS_VEH_STATE_MASK) |
                                     ((int)VEH_ST_DEADLOCK << OBS_VEH_STATE_SHIFT);
        }
    }
    /* L'ordre des emplacements de la réserve n'est pas celui des id. */
    qsort(obs->vehicles, (size_t)count, sizeof obs->vehicles[0], compare_by_id);
    obs->count = count;
    obs->active = count;
}

void obs_build_end(Observation *end, int cause, int64_t t) {
    assert(end != NULL);
    assert(cause >= OBS_END_NORMAL && cause <= OBS_END_FAULT);

    memset(end, 0, sizeof *end);
    end->t = t;
    end->flags = OBS_LAST;
    end->end_cause = cause;
}

static void write_record(FILE *file, const Observation *obs) {
    assert(obs->count >= 0 && obs->count <= MAX_VEHICLES);
    fwrite(obs, OBS_HEADER_SIZE, 1, file);
    fwrite(obs->vehicles, sizeof obs->vehicles[0], (size_t)obs->count, file);
}

int obs_writer_open(ObsWriter *writer, const char *path, const ObsTopology *topo) {
    assert(writer != NULL && path != NULL && topo != NULL);

    writer->path = path;
    writer->last_t = -1;
    writer->file = fopen(path, "wbe");   /* e : O_CLOEXEC (B16) */
    if (writer->file == NULL) {
        perror(path);
        return -1;
    }
    fwrite(topo, sizeof *topo, 1, writer->file);
    return 0;
}

void obs_writer_put(ObsWriter *writer, const Observation *obs) {
    assert(writer != NULL && obs != NULL);
    assert(obs->flags == 0);
    write_record(writer->file, obs);
    writer->last_t = obs->t;
}

int obs_writer_close(ObsWriter *writer, int cause) {
    assert(writer != NULL);

    if (cause != OBS_END_NONE) {
        Observation end;
        obs_build_end(&end, cause, writer->last_t);
        write_record(writer->file, &end);
    }
    int failed = ferror(writer->file);
    if (fclose(writer->file) != 0) {
        failed = 1;
    }
    writer->file = NULL;
    if (failed) {
        fprintf(stderr, "erreur : écriture incomplète de %s\n", writer->path);
        return -1;
    }
    return 0;
}

static int invalid(ObsReader *reader, const char *error) {
    reader->error = error;
    return OBS_READ_INVALID;
}

int obs_reader_open(ObsReader *reader, const char *path) {
    assert(reader != NULL && path != NULL);

    memset(reader, 0, sizeof *reader);
    reader->last_t = -1;
    reader->file = fopen(path, "rb");
    if (reader->file == NULL) {
        return invalid(reader, strerror(errno));
    }

    ObsTopology *topo = &reader->topo;
    size_t size = fread(topo, 1, sizeof *topo, reader->file);
    if (ferror(reader->file)) {
        return invalid(reader, "erreur de lecture");
    }
    if (size >= sizeof topo->magic && topo->magic != OBS_MAGIC) {
        return invalid(reader, "nombre magique inconnu");
    }
    if (size >= offsetof(ObsTopology, cell_count) && topo->version != OBS_VERSION) {
        return invalid(reader, "version inconnue");
    }
    if (size < sizeof *topo) {
        return OBS_READ_TRUNCATED;
    }
    if (topo->cell_count < 1 || topo->cell_count > MAX_CELLS) {
        return invalid(reader, "nombre de cellules hors limites");
    }
    return OBS_READ_OBSERVATION;
}

int obs_reader_next(ObsReader *reader, Observation *obs) {
    assert(reader != NULL && reader->file != NULL && obs != NULL);

    memset(obs, 0, sizeof *obs);
    if (fread(obs, OBS_HEADER_SIZE, 1, reader->file) != 1) {
        return ferror(reader->file) ? invalid(reader, "erreur de lecture") : OBS_READ_TRUNCATED;
    }
    if (obs->count < 0 || obs->count > reader->topo.cell_count || obs->count > MAX_VEHICLES) {
        return invalid(reader, "nombre de véhicules hors limites");
    }

    if (obs->flags == OBS_LAST) {
        if (obs->count != 0 || obs->end_cause < OBS_END_NORMAL || obs->end_cause > OBS_END_FAULT) {
            return invalid(reader, "marqueur de fin invalide");
        }
        if (fgetc(reader->file) != EOF) {
            return invalid(reader, "données après le marqueur de fin");
        }
        return OBS_READ_END;
    }
    if (obs->flags != 0) {
        return invalid(reader, "drapeaux inconnus");
    }

    /* t = 0 après un autre pas : réinitialisation (tâche 12). */
    if (reader->started && obs->t != reader->last_t + 1 && obs->t != 0) {
        return invalid(reader, "t ne croît pas de 1");
    }
    size_t count = (size_t)obs->count;
    if (fread(obs->vehicles, sizeof obs->vehicles[0], count, reader->file) != count) {
        return ferror(reader->file) ? invalid(reader, "erreur de lecture") : OBS_READ_TRUNCATED;
    }
    for (size_t k = 0; k < count; k++) {
        if (obs->vehicles[k].cell < 0 || obs->vehicles[k].cell >= reader->topo.cell_count) {
            return invalid(reader, "véhicule hors de la topologie");
        }
    }
    reader->started = true;
    reader->last_t = obs->t;
    return OBS_READ_OBSERVATION;
}

void obs_reader_close(ObsReader *reader) {
    assert(reader != NULL);
    if (reader->file != NULL) {
        fclose(reader->file);
        reader->file = NULL;
    }
}
