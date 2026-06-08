#ifndef SOLVER_H
#define SOLVER_H

#define BOARD_SIZE  8
#define DIR_COUNT   8
#define DIR_THRESHOLD 100

#if defined(_WIN32) || defined(_WIN64)
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

typedef struct Neuron {
    int frm, to;
    struct Neuron **neighbours;
    int  nb_count;
    int  output;
    int  state;
    int  output_cache;
    int  state_cache;
} Neuron;

extern int  successor[BOARD_SIZE * BOARD_SIZE];
extern int  solver_converged_iter;
extern int  solver_init_seed;

void solver_init(void);
void solver_free(void);
int  solver_solve(void);
int  solver_verify(int *out_order);

const char* id2name(int id);

#endif
