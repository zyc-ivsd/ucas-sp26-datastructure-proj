#include "solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const int DIR[DIR_COUNT][2] = {
    {1,2},{1,-2},{-1,2},{-1,-2},
    {2,1},{2,-1},{-2,1},{-2,-1}
};

static Neuron *g_nn = NULL;
static int    g_neuron_count = 0;
static int    g_succ_seed = -1;
int           successor[BOARD_SIZE * BOARD_SIZE];
int           solver_converged_iter = 0;
int           solver_init_seed = 0;

static const char *FILE_NAMES[BOARD_SIZE] = {"a","b","c","d","e","f","g","h"};

const char* id2name(int id) {
    static char buf[4];
    int x = id / BOARD_SIZE, y = id % BOARD_SIZE;
    sprintf(buf, "%s%d", FILE_NAMES[y], x + 1);
    return buf;
}

static int id2coord_x(int id) { return id / BOARD_SIZE; }
static int id2coord_y(int id) { return id % BOARD_SIZE; }
static int coord2id(int x, int y) { return x * BOARD_SIZE + y; }

void solver_init(void) {
    srand((unsigned)time(NULL));

    int total = BOARD_SIZE * BOARD_SIZE;
    int capacity = total * DIR_COUNT;
    g_nn = (Neuron*)malloc(sizeof(Neuron) * capacity);
    g_neuron_count = 0;

    /* build model */
    for (int f = 0; f < total; f++) {
        int fx = id2coord_x(f), fy = id2coord_y(f);
        for (int i = 0; i < DIR_COUNT; i++) {
            int tx = fx + DIR[i][0], ty = fy + DIR[i][1];
            if (tx < 0 || ty < 0 || tx >= BOARD_SIZE || ty >= BOARD_SIZE) continue;
            int t = coord2id(tx, ty);
            if (t < f) continue;
            Neuron *n = &g_nn[g_neuron_count];
            n->frm = f; n->to = t;
            n->neighbours = NULL;
            n->nb_count = 0;
            n->output = 0;
            n->state = rand() % BOARD_SIZE;
            n->output_cache = 0;
            n->state_cache = 0;
            g_neuron_count++;
        }
    }

    /* connect neighbours */
    for (int i = 0; i < g_neuron_count; i++) {
        int cap = 16, cnt = 0;
        g_nn[i].neighbours = (Neuron**)malloc(sizeof(Neuron*) * cap);
        for (int j = 0; j < g_neuron_count; j++) {
            if (i == j) continue;
            if (g_nn[j].frm == g_nn[i].to || g_nn[j].frm == g_nn[i].frm ||
                g_nn[j].to  == g_nn[i].to || g_nn[j].to  == g_nn[i].frm) {
                if (cnt >= cap) {
                    cap *= 2;
                    g_nn[i].neighbours = (Neuron**)realloc(g_nn[i].neighbours, sizeof(Neuron*) * cap);
                }
                g_nn[i].neighbours[cnt++] = &g_nn[j];
            }
        }
        g_nn[i].nb_count = cnt;
    }
}

void solver_free(void) {
    if (!g_nn) return;
    for (int i = 0; i < g_neuron_count; i++)
        free(g_nn[i].neighbours);
    free(g_nn);
    g_nn = NULL;
    g_neuron_count = 0;
}

static void calc_next_state(void) {
    for (int i = 0; i < g_neuron_count; i++) {
        Neuron *n = &g_nn[i];
        int sum = 0;
        for (int j = 0; j < n->nb_count; j++)
            sum += n->neighbours[j]->output;
        n->state_cache = n->state + 4 - sum - n->output * 2;
        if (n->state_cache > 3)       n->output_cache = 1;
        else if (n->state_cache < 0)  n->output_cache = 0;
        else                          n->output_cache = n->output;
    }
}

static void update(void) {
    for (int i = 0; i < g_neuron_count; i++) {
        g_nn[i].state  = g_nn[i].state_cache;
        g_nn[i].output = g_nn[i].output_cache;
    }
}

static int converged(void) {
    for (int i = 0; i < g_neuron_count; i++)
        if (g_nn[i].state != g_nn[i].state_cache) return 0;
    return 1;
}

static int check_ans(void) {
    int total = BOARD_SIZE * BOARD_SIZE;
    int *edges[total], ec[total];
    for (int i = 0; i < total; i++) {
        edges[i] = (int*)malloc(sizeof(int) * DIR_COUNT);
        ec[i] = 0;
    }
    for (int i = 0; i < g_neuron_count; i++) {
        if (g_nn[i].output == 1) {
            int f = g_nn[i].frm, t = g_nn[i].to;
            edges[f][ec[f]++] = t;
            edges[t][ec[t]++] = f;
        }
    }

    int ok = 1;
    for (int i = 0; i < total; i++) {
        if (ec[i] != 2) { ok = 0; break; }
    }

    if (ok) {
        int *vis = (int*)calloc(total, sizeof(int));
        int p = 0;
        for (int i = 0; i < total - 1; i++) {
            if (vis[p]) { ok = 0; break; }
            vis[p] = 1;
            successor[p] = vis[edges[p][0]] ? edges[p][1] : edges[p][0];
            p = successor[p];
        }
        free(vis);
    }

    for (int i = 0; i < total; i++) free(edges[i]);
    return ok;
}

static void initialize(int attempt) {
    if (g_succ_seed >= 0)
        srand((unsigned)g_succ_seed);
    else
        srand((unsigned)(time(NULL) + attempt * 131 + solver_init_seed));
    for (int i = 0; i < g_neuron_count; i++) {
        g_nn[i].output = 0;
        g_nn[i].state  = rand() % BOARD_SIZE;
    }
}

int solver_solve(void) {
    if (g_neuron_count == 0) return 0;

    g_succ_seed = -1;
    int attempt = 0;
    while (1) {
        initialize(attempt++);
        int t = 0;
        while (1) {
            calc_next_state();
            t++;
            if (converged()) {
                solver_converged_iter = t;
                if (check_ans()) {
                    g_succ_seed = (int)time(NULL);
                    printf("Solved after %d restart(s).\n", attempt - 1);
                    return 1;
                }
                break;
            }
            if (t > DIR_THRESHOLD) break;
            update();
        }
    }
}

int solver_verify(int *out_order) {
    if (!successor[0] && !successor[BOARD_SIZE*BOARD_SIZE-1]) return 0;
    int p = 0;
    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        out_order[i] = p;
        p = successor[p];
    }
    return 1;
}
