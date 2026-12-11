#define _POSIX_C_SOURCE 200809L /* getopt avec -std=c11 */

#include "output.h"
#include "render.h"
#include "sim.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void usage(const char *prog) {
    fprintf(stderr,
            "usage : %s [-L cases] [-m v_max] [-p p] [-a alpha] [-i v_inj] [-q Q_max]\n"
            "          [-T pas] [-s graine] [-o dossier]\n"
            "  défauts provisoires : -L 30 -m 5 -p 0 -a 0.3 -i 0 -q 10 -T 50 -s 1 -o ../donnees\n",
            prog);
}

/* Lecture stricte : tout le texte doit être un nombre, sinon message et fin avec code 1. */
static long parse_long(const char *text, char option) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0') {
        fprintf(stderr, "erreur : -%c attend un entier, reçu « %s »\n", option, text);
        exit(1);
    }
    return value;
}

static double parse_double(const char *text, char option) {
    char *end;
    errno = 0;
    double value = strtod(text, &end);
    if (errno != 0 || end == text || *end != '\0') {
        fprintf(stderr, "erreur : -%c attend un nombre, reçu « %s »\n", option, text);
        exit(1);
    }
    return value;
}

static uint64_t parse_seed(const char *text) {
    char *end;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 10);
    /* strtoull accepte « -1 » en le ramenant modulo 2^64 : on le refuse. */
    if (errno != 0 || end == text || *end != '\0' || text[0] == '-') {
        fprintf(stderr, "erreur : -s attend un entier positif, reçu « %s »\n", text);
        exit(1);
    }
    return (uint64_t)value;
}

static void require(int ok, const char *message) {
    if (!ok) {
        fprintf(stderr, "erreur : %s\n", message);
        exit(1);
    }
}

/* Contrôles du §4 de la tâche 2, avec message et code 1 (params_check garde les assert). */
static void check_ranges(const Params *params) {
    require(params->road_length >= 1 && params->road_length <= ROAD_LENGTH_MAX, "-L doit être entre 1 et 512");
    require(params->v_max >= 1 && params->v_max <= 9, "-m doit être entre 1 et 9");
    require(params->p >= 0.0 && params->p <= 1.0, "-p doit être entre 0 et 1");
    require(params->alpha >= 0.0 && params->alpha <= 1.0, "-a doit être entre 0 et 1");
    require(params->v_inj >= 0 && params->v_inj <= params->v_max, "-i doit être entre 0 et v_max");
    require(params->queue_max >= 0, "-q doit être positif ou nul");
    require(params->steps >= 0, "-T doit être positif ou nul");
}

static int to_int(long value, char option) {
    if (value < -1000000 || value > 1000000) {
        fprintf(stderr, "erreur : -%c hors limites : %ld\n", option, value);
        exit(1);
    }
    return (int)value;
}

int main(int argc, char **argv) {
    Params params;
    params_default(&params);
    const char *dir = "../donnees";

    int opt;
    while ((opt = getopt(argc, argv, "L:m:p:a:i:q:T:s:o:h")) != -1) {
        switch (opt) {
        case 'L': params.road_length = to_int(parse_long(optarg, 'L'), 'L'); break;
        case 'm': params.v_max = to_int(parse_long(optarg, 'm'), 'm'); break;
        case 'p': params.p = parse_double(optarg, 'p'); break;
        case 'a': params.alpha = parse_double(optarg, 'a'); break;
        case 'i': params.v_inj = to_int(parse_long(optarg, 'i'), 'i'); break;
        case 'q': params.queue_max = to_int(parse_long(optarg, 'q'), 'q'); break;
        case 'T': params.steps = parse_long(optarg, 'T'); break;
        case 's': params.seed = parse_seed(optarg); break;
        case 'o': dir = optarg; break;
        case 'h': usage(argv[0]); return 0;
        default: usage(argv[0]); return 1;
        }
    }
    if (optind < argc) {
        fprintf(stderr, "erreur : argument inattendu « %s »\n", argv[optind]);
        usage(argv[0]);
        return 1;
    }
    check_ranges(&params);

    Output out;
    if (output_open(&out, dir, &params) != 0) {
        return 1;
    }

    State state;
    state_init(&state, &params);

    render_line(&state);
    output_write(&out, &state);
    while (state.t < params.steps) {
        sim_step(&state);
        render_line(&state);
        output_write(&out, &state);
    }

    state_free(&state);
    return output_close(&out) == 0 ? 0 : 1;
}
