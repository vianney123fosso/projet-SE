/* Rôle : analyse de la ligne de commande et contrôle des options.
 * Décisions : D29, D33, D35.
 * Invariants : valeur invalide : message et code 1.
 * Fonctions clés : cli_parse.
 */
#define _GNU_SOURCE /* getopt_long avec -std=c11 */

#include "io/cli.h"
#include <errno.h>
#include <getopt.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void usage(const char *prog) {
    fprintf(stderr,
            "usage : %s [-L cases] [-m v_max] [-p p] [-a alpha] [-i v_inj] [-q Q_max]\n"
            "          [-T pas] [-s graine] [-o dossier] [-c depart] [-N n] [-A] [-w T0]\n"
            "          [-r fichier] [-g programme] [-k 1|2] [-G gamma] [-I t:voie] [-P 0|1]\n"
            "  défauts provisoires : -L 30 -m 5 -p 0 -a 0.3 -i 0 -q 10 -T 50 -s 1 -o donnees\n"
            "  -c vide|pleine|aleatoire|bouchon : configuration de départ, à l'arrêt (défaut :\n"
            "     vide ; aleatoire en anneau) ; -N : nombre de véhicules pour aleatoire et bouchon\n"
            "  -A : anneau (D29), sans arrivée : -a, -i et -q refusés, -N obligatoire\n"
            "  -w T0 : pas t < T0 non écrits dans les fichiers (défaut 0)\n"
            "  -r fichier : enregistrer une observation par pas (format .obs, à lire avec ./obs_dump)\n"
            "  -g programme : lancer « programme --fd N --dossier D » pour lire les observations en direct\n"
            "  -k 1|2 (--voies) : nombre de voies, k * L <= 1024 ; -a et -q valent par voie\n"
            "     à 2 voies, défauts : p = 0.2, gamma = 0.02 (0 en anneau)\n"
            "  à 2 voies : -G gamma : probabilité d'ambulance par entrant ; -I t:voie : injecter\n"
            "     une ambulance à l'instant t ; -P 0 : sans priorité (défaut 1)\n"
            "  --giratoire : anneau à 2 voies, 4 branches ; -a et -q par branche et par file,\n"
            "     -q <= 64 ; sans -L, -k, -c, -N, -A, -I ; -G et -P admis (gamma = 0 par défaut).\n"
            "     Défaut p = 0.2.\n"
            "     --priorite-anneau 0|1 ; --sortie attente|tour ; --rabattement 0|1\n"
            "     --temoin : protections coupées (défaut : 0, attente, 0)\n"
            "     (--sortie tour_de_plus : alias de tour)\n"
            "     -a : une arrivée au plus par branche et par pas ; -q : borne par file\n"
            "  piétons et politiques (avec --giratoire) : -b beta (arrivée par flux et par pas,\n"
            "     défaut 0) ; --tau-p pas ; --q-p file ; --garantie 0|1 (G1 + G2) ;\n"
            "     --tolerante 0|1 [--epsilon e --horizon H] (exclut --garantie 1) ; --antifamine 0|1 ; --regle-c3 0|1\n"
            "  -T 0 : sans limite de pas (Ctrl-C, fermeture de l'affichage ou commande d'arrêt) ;\n"
            "     avec -g, les CSV ne gardent que la ligne finale, sauf --trace\n",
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

#define TEXT_(x) #x
#define TEXT(x) TEXT_(x)

/* Contrôles du §4 de la tâche 2, avec message et code 1 (params_check garde les assert). */
static void check_ranges(const Params *params) {
    require(params->lanes >= 1 && params->lanes <= MAX_LANES, "-k doit être 1 ou 2");
    require(params->road_length >= 1 && params->road_length <= MAX_CELLS / params->lanes,
            "-L doit être entre 1 et " TEXT(MAX_CELLS) " / k");
    require(params->gamma >= 0.0 && params->gamma <= 1.0, "-G doit être entre 0 et 1");
    require(params->v_max >= 1 && params->v_max <= V_MAX_LIMIT,
            "-m doit être entre 1 et " TEXT(V_MAX_LIMIT));
    require(params->p >= 0.0 && params->p <= 1.0, "-p doit être entre 0 et 1");
    require(params->alpha >= 0.0 && params->alpha <= 1.0, "-a doit être entre 0 et 1");
    require(params->v_inj >= 0 && params->v_inj <= params->v_max, "-i doit être entre 0 et v_max");
    require(params->queue_max >= 0, "-q doit être positif ou nul");
    require(params->steps >= 0, "-T doit être positif ou nul");
}

static int parse_start(const char *text) {
    static const char *const names[] = {"vide", "pleine", "aleatoire", "bouchon"};
    static const int values[] = {START_EMPTY, START_FULL, START_RANDOM, START_JAM};
    for (int k = 0; k < 4; k++) {
        if (strcmp(text, names[k]) == 0) {
            return values[k];
        }
    }
    fprintf(stderr, "erreur : -c attend vide, pleine, aleatoire ou bouchon, reçu « %s »\n", text);
    exit(1);
}

static void parse_injection(const char *text, Params *params) {
    char *end;
    errno = 0;
    long t = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != ':' || t < 1 || (end[1] != '0' && end[1] != '1') ||
        end[2] != '\0') {
        fprintf(stderr, "erreur : -I attend t:voie (t >= 1, voie 0 ou 1), reçu « %s »\n", text);
        exit(1);
    }
    params->inject_t = t;
    params->inject_lane = end[1] - '0';
}

static int to_int(long value, char option) {
    if (value < -1000000 || value > 1000000) {
        fprintf(stderr, "erreur : -%c hors limites : %ld\n", option, value);
        exit(1);
    }
    return (int)value;
}

void cli_parse(int argc, char **argv, Params *params, Options *options) {
    params_default(params);
    options->dir = "donnees";
    options->record = NULL;
    options->consumer = NULL;
    options->full_trace = false;

    bool seen_flow = false;      /* -a, -i ou -q donnés : refusés en anneau */
    bool seen_start = false;
    bool seen_count = false;
    bool seen_p = false, seen_gamma = false, seen_two = false, seen_inject = false;
    bool seen_size = false, seen_switch = false, seen_witness = false;
    enum { OPT_GIR = 256, OPT_PRIORITY, OPT_EXIT, OPT_FOLD, OPT_WITNESS, OPT_TRACE, OPT_GUARANTEE, OPT_TOLERANT,
           OPT_AF, OPT_C3, OPT_TAU, OPT_QP, OPT_EPS, OPT_H };
    static const struct option long_options[] = {{"voies", required_argument, NULL, 'k'},
                                                 {"giratoire", no_argument, NULL, OPT_GIR},
                                                 {"priorite-anneau", required_argument, NULL,
                                                  OPT_PRIORITY},
                                                 {"sortie", required_argument, NULL, OPT_EXIT},
                                                 {"rabattement", required_argument, NULL, OPT_FOLD},
                                                 {"temoin", no_argument, NULL, OPT_WITNESS},
                                                 {"trace", no_argument, NULL, OPT_TRACE},
                                                 {"garantie", required_argument, NULL,
                                                  OPT_GUARANTEE},
                                                 {"tolerante", required_argument, NULL,
                                                  OPT_TOLERANT},
                                                 {"antifamine", required_argument, NULL, OPT_AF},
                                                 {"regle-c3", required_argument, NULL, OPT_C3},
                                                 {"tau-p", required_argument, NULL, OPT_TAU},
                                                 {"q-p", required_argument, NULL, OPT_QP},
                                                 {"epsilon", required_argument, NULL, OPT_EPS},
                                                 {"horizon", required_argument, NULL, OPT_H},
                                                 {NULL, 0, NULL, 0}};
    bool seen_ped = false, seen_policy = false;
    int opt;
    while ((opt = getopt_long(argc, argv, "L:m:p:a:b:i:q:T:s:o:c:N:Aw:r:g:hk:G:I:P:", long_options,
                              NULL)) != -1) {
        if (opt == 'G' || opt == 'I' || opt == 'P') {
            seen_two = true;
        }
        if (opt == 'I') {
            seen_inject = true;
        }
        if (opt == 'a' || opt == 'i' || opt == 'q') {
            seen_flow = true;
        }
        if (opt == 'L' || opt == 'k') {
            seen_size = true;
        }
        switch (opt) {
        case OPT_TRACE: options->full_trace = true; break;
        case OPT_GIR: params->giratoire = true; break;
        case OPT_PRIORITY:
        case OPT_FOLD: {
            require(strcmp(optarg, "0") == 0 || strcmp(optarg, "1") == 0,
                    "--priorite-anneau et --rabattement attendent 0 ou 1");
            *(opt == OPT_PRIORITY ? &params->ring_priority : &params->fold_lap) = optarg[0] == '1';
            seen_switch = true;
            break;
        }
        case OPT_EXIT:
            require(strcmp(optarg, "attente") == 0 || strcmp(optarg, "tour") == 0 ||
                        strcmp(optarg, "tour_de_plus") == 0,
                    "--sortie attend attente ou tour");
            params->exit_lap = optarg[0] == 't';
            seen_switch = true;
            break;
        case OPT_WITNESS: seen_witness = true; break;
        case OPT_GUARANTEE:
        case OPT_TOLERANT:
        case OPT_AF:
        case OPT_C3:
            require(strcmp(optarg, "0") == 0 || strcmp(optarg, "1") == 0,
                    "--garantie, --tolerante, --antifamine et --regle-c3 attendent 0 ou 1");
            *(opt == OPT_GUARANTEE  ? &params->guarantee
              : opt == OPT_TOLERANT ? &params->tolerant
              : opt == OPT_AF       ? &params->antifamine
                                    : &params->rule_c3) = optarg[0] == '1';
            seen_policy = true;
            break;
        case 'b': params->beta = parse_double(optarg, 'b'); seen_ped = true; break;
        case OPT_TAU: params->tau_p = to_int(parse_long(optarg, 't'), 't'); seen_ped = true; break;
        case OPT_QP: params->q_p = to_int(parse_long(optarg, 'q'), 'q'); seen_ped = true; break;
        case OPT_EPS: params->tol_eps = parse_double(optarg, 'e'); seen_ped = true; break;
        case OPT_H: params->tol_horizon = to_int(parse_long(optarg, 'H'), 'H'); seen_ped = true; break;
        case 'L': params->road_length = to_int(parse_long(optarg, 'L'), 'L'); break;
        case 'm': params->v_max = to_int(parse_long(optarg, 'm'), 'm'); break;
        case 'p': params->p = parse_double(optarg, 'p'); seen_p = true; break;
        case 'k': params->lanes = to_int(parse_long(optarg, 'k'), 'k'); break;
        case 'G': params->gamma = parse_double(optarg, 'G'); seen_gamma = true; break;
        case 'I': parse_injection(optarg, params); break;
        case 'P': {
            long value = parse_long(optarg, 'P');
            require(value == 0 || value == 1, "-P doit être 0 ou 1");
            params->priority = value == 1;
            break;
        }
        case 'a': params->alpha = parse_double(optarg, 'a'); break;
        case 'i': params->v_inj = to_int(parse_long(optarg, 'i'), 'i'); break;
        case 'q': params->queue_max = to_int(parse_long(optarg, 'q'), 'q'); break;
        case 'T': params->steps = parse_long(optarg, 'T'); break;
        case 's': params->seed = parse_seed(optarg); break;
        case 'o': options->dir = optarg; break;
        case 'r': options->record = optarg; break;
        case 'g': options->consumer = optarg; break;
        case 'c': params->start = parse_start(optarg); seen_start = true; break;
        case 'N': params->initial_count = to_int(parse_long(optarg, 'N'), 'N'); seen_count = true; break;
        case 'A': params->ring = true; break;
        case 'w': params->warmup = parse_long(optarg, 'w'); break;
        case 'h': usage(argv[0]); exit(0);
        default: usage(argv[0]); exit(1);
        }
    }
    if (optind < argc) {
        fprintf(stderr, "erreur : argument inattendu « %s »\n", argv[optind]);
        usage(argv[0]);
        exit(1);
    }

    /* Décisions C et E : configuration de départ et anneau. Aucune option ignorée en silence. */
    if (params->ring) {
        require(!seen_flow, "-a, -i et -q sont sans objet en anneau (pas d'arrivée, D29)");
        params->alpha = 0.0;
        if (!seen_start) {
            params->start = START_RANDOM;
        }
    }
    bool needs_count = params->start == START_RANDOM || params->start == START_JAM;
    require(!needs_count || seen_count, "-N est obligatoire avec -c aleatoire ou -c bouchon");
    require(needs_count || !seen_count, "-N ne s'emploie qu'avec -c aleatoire ou -c bouchon");
    require(params->giratoire || !seen_two || params->lanes == 2,
            "-G, -I et -P demandent -k 2");
    require(!params->ring || (!seen_gamma && params->inject_t < 0),
            "-G et -I sont sans objet en anneau (pas d'entrée)");
    require(params->giratoire || (!seen_switch && !seen_witness),
            "--priorite-anneau, --sortie, --rabattement et --temoin demandent --giratoire");
    require(!seen_witness || !seen_switch, "--temoin exclut les trois interrupteurs");
    require(params->giratoire || (!seen_ped && !seen_policy),
            "les options des piétons et des politiques demandent --giratoire");
    require(!seen_witness || !seen_policy, "--temoin exclut les politiques");
    require(!(params->guarantee && params->tolerant),
            "--garantie 1 et --tolerante 1 s'excluent : G1 strict (R70) ou tolérante (R71)");
    require(params->beta >= 0.0 && params->beta <= 1.0, "-b doit être entre 0 et 1");
    require(params->tau_p >= 1 && params->tau_p <= PED_STEPS_LIMIT, "--tau-p hors limites");
    require(params->tol_horizon >= 1 && params->tol_horizon <= PED_STEPS_LIMIT,
            "--horizon hors limites");
    require(params->q_p >= 0 && params->q_p <= PED_QUEUE_LIMIT, "--q-p hors limites");
    require(params->tol_eps >= 0.0 && params->tol_eps <= 1.0, "--epsilon doit être entre 0 et 1");
    if (params->giratoire) {
        require(!seen_size && !seen_start && !seen_count && !params->ring && !seen_inject,
                "--giratoire exclut -L, -k, -c, -N, -A et -I");
        require(params->queue_max <= GIR_QUEUE_MAX, "-q au giratoire : au plus 64");
        params->lanes = 2;
        if (!seen_p) {
            params->p = P_BRAKE_DEFAULT;
        }
    }
    if (params->lanes == 2 && !params->giratoire) {
        if (!seen_p) {
            params->p = P_BRAKE_DEFAULT;
        }
        if (!seen_gamma && !params->ring) {
            params->gamma = GAMMA_AMB_DEFAULT;
        }
    }
    check_ranges(params);
    require(params->inject_lane < params->lanes, "voie de -I hors de la route");
    require(params->initial_count >= 0 && params->initial_count <= params_cells(params),
            "-N doit être entre 0 et k * L");
    require(params->warmup >= 0 && (params->steps == 0 || params->warmup <= params->steps), "-w doit être entre 0 et T");
}
