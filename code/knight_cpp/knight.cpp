#include "knight.h"
#include "timer.h"
#include <stdlib.h>
#include <string.h>


// 初始化/清理

MoveTable* knight_init(int N) { return movetable_create(N); }
void knight_cleanup(MoveTable *mt) { movetable_free(mt); }


// 比较函数

static int cmp_h1b(const void *a, const void *b) {
    const Candidate *ca = (const Candidate *)a;
    const Candidate *cb = (const Candidate *)b;
    return (ca->degree != cb->degree)
        ? ca->degree - cb->degree
        : ca->pos - cb->pos;
}

static int cmp_h2(const void *a, const void *b) {
    const Candidate *ca = (const Candidate *)a;
    const Candidate *cb = (const Candidate *)b;
    if (ca->degree != cb->degree)      return ca->degree - cb->degree;
    if (ca->corner_dist != cb->corner_dist) return ca->corner_dist - cb->corner_dist;
    return ca->pos - cb->pos;
}


// 回溯帧

typedef struct {
    Candidate cands[KNIGHT_MOVES];
    int cand_count;
    int tried_idx;
    int prev_x, prev_y;
} BtFrame;

#define MAX_BT 5000

// ============================================================
// 非递归贪心+有限回溯求解
// 优化点:
//   - BOARD_GEN_MOVES 宏展开8方向 (无循环开销)
//   - FAST_DEGREE 宏使用预拆分(row,mask)数据 (无 % / /)
//   - use_corner 分支外提, 消除循环内条件判断
//   - BOARD_MAKE_MOVE/BOARD_UNDO_MOVE 宏展开
// ============================================================
static SolveStats knight_solve_with_backtrack(
    KnightBoard *b, const MoveTable *mt, int use_corner)
{
    SolveStats s;
    memset(&s, 0, sizeof(s));
    s.result = RESULT_FAIL_DEAD_END;

    double t0 = timer_ms();
    int N = b->N, total = b->total_squares;

    Candidate cands[KNIGHT_MOVES];
    BtFrame *bt = (BtFrame*)malloc(total * sizeof(BtFrame));
    if (!bt) { s.time_ms = timer_ms() - t0; return s; }
    int d = 0; // bt_depth

    while (b->step < total - 1) {
        int cnt;
        BOARD_GEN_MOVES(b, cands, cnt);

        if (cnt == 0) {
            // 死胡同: 回溯
            if (s.backtracks >= MAX_BT) {
                s.result = RESULT_FAIL_TIMEOUT;
                s.path_length = b->step + 1;
                s.time_ms = timer_ms() - t0;
                free(bt); return s;
            }
            s.backtracks++;
            int ok = 0;
            while (d > 0 && !ok) {
                d--;
                BtFrame *f = &bt[d];
                int cx = b->cur_x, cy = b->cur_y;
                BOARD_UNDO_MOVE(b, cx, cy, f->prev_x, f->prev_y);
                s.nodes_visited--;

                f->tried_idx++;
                if (f->tried_idx < f->cand_count) {
                    if (s.backtracks >= MAX_BT) {
                        s.result = RESULT_FAIL_TIMEOUT;
                        s.path_length = b->step + 1;
                        s.time_ms = timer_ms() - t0;
                        free(bt); return s;
                    }
                    Candidate *nx = &f->cands[f->tried_idx];
                    int nx_x = POS_X(nx->pos, N);
                    int nx_y = POS_Y(nx->pos, N);
                    BOARD_MAKE_MOVE(b, nx_x, nx_y);
                    s.nodes_visited++;
                    s.backtracks++;
                    ok = 1;
                    d++;
                }
            }
            if (!ok) {
                s.path_length = b->step + 1;
                s.time_ms = timer_ms() - t0;
                free(bt); return s;
            }
        } else {
            // --- 评估候选 (分支外提, 避免循环内条件判断) ---
            if (use_corner) {
                for (int i = 0; i < cnt; i++) {
                    cands[i].degree = FAST_DEGREE(b, mt, cands[i].pos);
                    cands[i].corner_dist = mt->corner_dist[cands[i].pos];
                }
                qsort(cands, cnt, sizeof(Candidate), cmp_h2);
            } else {
                for (int i = 0; i < cnt; i++) {
                    cands[i].degree = FAST_DEGREE(b, mt, cands[i].pos);
                }
                qsort(cands, cnt, sizeof(Candidate), cmp_h1b);
            }

            // --- 保存回溯帧 ---
            BtFrame *f = &bt[d];
            memcpy(f->cands, cands, cnt * sizeof(Candidate));
            f->cand_count = cnt;
            f->tried_idx = 0;
            f->prev_x = b->cur_x;
            f->prev_y = b->cur_y;
            d++;

            // --- 执行最优走法 ---
            int bp = cands[0].pos;
            BOARD_MAKE_MOVE(b, POS_X(bp, N), POS_Y(bp, N));
            s.nodes_visited++;
        }
    }

    s.result = RESULT_SUCCESS;
    s.path_length = total;
    s.time_ms = timer_ms() - t0;
    free(bt);
    return s;
}


// 公共接口

SolveStats knight_solve_h1b(KnightBoard *b, const MoveTable *mt) {
    return knight_solve_with_backtrack(b, mt, 0);
}
SolveStats knight_solve_h2(KnightBoard *b, const MoveTable *mt) {
    return knight_solve_with_backtrack(b, mt, 1);
}
SolveStats knight_solve(KnightBoard *b, const MoveTable *mt, Algorithm algo) {
    return knight_solve_with_backtrack(b, mt, (algo == ALGO_H2));
}


// 解验证

int knight_verify(const KnightBoard *b) {
    int N = b->N, total = b->total_squares;
    if (b->step + 1 != total) return 1;

    int *vc = (int*)calloc(total, sizeof(int));
    if (!vc) return 2;

    for (int s = 0; s < total; s++) {
        int p = b->path[s];
        if (p < 0 || p >= total) { free(vc); return 3; }
        if (++vc[p] > 1) { free(vc); return 4; }
    }
    for (int i = 0; i < total; i++)
        if (vc[i] != 1) { free(vc); return 5; }
    free(vc);

    for (int s = 0; s < total - 1; s++) {
        int p1 = b->path[s], p2 = b->path[s+1];
        int dx = POS_X(p1, N) - POS_X(p2, N);
        int dy = POS_Y(p1, N) - POS_Y(p2, N);
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        if (!((dx == 1 && dy == 2) || (dx == 2 && dy == 1))) return 6;
    }
    return 0;
}
