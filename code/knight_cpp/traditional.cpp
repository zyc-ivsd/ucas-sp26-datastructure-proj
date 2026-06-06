/**
 * 传统朴素实现 — 无位棋盘、无预计算、无硬件加速
 * 用于对比五子棋优化思想带来的性能提升
 */
#include "traditional.h"
#include "timer.h"
#include <stdlib.h>
#include <string.h>

#define MAX_BACKTRACKS 5000

// ============================================================
// 传统棋盘操作
// ============================================================
TradBoard* trad_create(int N) {
    TradBoard *tb = (TradBoard*)malloc(sizeof(TradBoard));
    tb->N = N;
    tb->total_squares = N * N;
    tb->board = (int**)malloc(N * sizeof(int*));
    for (int i = 0; i < N; i++) {
        tb->board[i] = (int*)calloc(N, sizeof(int));
    }
    tb->path = (int*)malloc(tb->total_squares * sizeof(int));
    trad_reset(tb, 0, 0);
    return tb;
}

void trad_free(TradBoard *tb) {
    if (tb) {
        for (int i = 0; i < tb->N; i++) free(tb->board[i]);
        free(tb->board);
        free(tb->path);
        free(tb);
    }
}

void trad_reset(TradBoard *tb, int start_x, int start_y) {
    int N = tb->N;
    for (int y = 0; y < N; y++)
        memset(tb->board[y], 0, N * sizeof(int));
    memset(tb->path, 0, tb->total_squares * sizeof(int));
    tb->cur_x = start_x;
    tb->cur_y = start_y;
    tb->step = 0;
    tb->start_x = start_x;
    tb->start_y = start_y;
    int pos = start_y * N + start_x;
    tb->board[start_y][start_x] = 1;  // 第1步
    tb->path[0] = pos;
}

// ============================================================
// 传统度数计算 — 每次遍历8个方向, 检查2D数组
// (对比位棋盘版本: 无popcount, 无预计算邻接表)
// ============================================================
static int trad_get_degree(const TradBoard *tb, int x, int y) {
    int deg = 0;
    int N = tb->N;
    for (int k = 0; k < KNIGHT_MOVES; k++) {
        int nx = x + knight_dx[k];
        int ny = y + knight_dy[k];
        // 动态边界检查 (位棋盘版本用预计算表跳过了此步骤)
        if (nx >= 0 && nx < N && ny >= 0 && ny < N) {
            // 2D数组访问 (位棋盘版本用位运算)
            if (tb->board[ny][nx] == 0) {
                deg++;
            }
        }
    }
    return deg;
}

// ============================================================
// 传统走法生成 — 动态计算, 无预计算表
// ============================================================
typedef struct {
    int x, y, pos;
    int degree;
} TradCandidate;

static int trad_gen_moves(const TradBoard *tb, TradCandidate *cands) {
    int count = 0;
    int cx = tb->cur_x, cy = tb->cur_y;
    int N = tb->N;
    for (int k = 0; k < KNIGHT_MOVES; k++) {
        int nx = cx + knight_dx[k];
        int ny = cy + knight_dy[k];
        if (nx >= 0 && nx < N && ny >= 0 && ny < N && tb->board[ny][nx] == 0) {
            cands[count].x = nx;
            cands[count].y = ny;
            cands[count].pos = ny * N + nx;
            cands[count].degree = 0;
            count++;
        }
    }
    return count;
}

// ============================================================
// 传统 H1b 求解 (Warnsdorff, 非递归贪心+有限回溯)
// 与位棋盘版本算法相同, 但数据结构完全不同
// ============================================================
static int cmp_trad(const void *a, const void *b) {
    const TradCandidate *ca = (const TradCandidate *)a;
    const TradCandidate *cb = (const TradCandidate *)b;
    if (ca->degree != cb->degree) return ca->degree - cb->degree;
    return ca->pos - cb->pos;
}

typedef struct {
    TradCandidate cands[8];
    int cand_count;
    int tried_idx;
    int prev_x, prev_y;
} TradBFrame;

SolveStats trad_solve_h1b(TradBoard *tb) {
    SolveStats stats;
    memset(&stats, 0, sizeof(stats));
    stats.result = RESULT_FAIL_DEAD_END;

    double start = timer_ms();
    int total = tb->total_squares;

    TradCandidate cands[8];
    TradBFrame *bt = (TradBFrame*)malloc(total * sizeof(TradBFrame));
    int bt_depth = 0;

    while (tb->step < total - 1) {
        int count = trad_gen_moves(tb, cands);

        if (count == 0) {
            if (stats.backtracks >= MAX_BACKTRACKS) {
                stats.result = RESULT_FAIL_TIMEOUT;
                stats.path_length = tb->step + 1;
                stats.time_ms = timer_ms() - start;
                free(bt); return stats;
            }
            stats.backtracks++;
            int backtracked = 0;
            while (bt_depth > 0 && !backtracked) {
                bt_depth--;
                TradBFrame *f = &bt[bt_depth];
                // 传统undo: 写回0 (位棋盘版用位操作撤销)
                tb->board[tb->cur_y][tb->cur_x] = 0;
                tb->cur_x = f->prev_x;
                tb->cur_y = f->prev_y;
                tb->step--;
                stats.nodes_visited--;

                f->tried_idx++;
                if (f->tried_idx < f->cand_count) {
                    if (stats.backtracks >= MAX_BACKTRACKS) {
                        stats.result = RESULT_FAIL_TIMEOUT;
                        stats.path_length = tb->step + 1;
                        stats.time_ms = timer_ms() - start;
                        free(bt); return stats;
                    }
                    TradCandidate *nxt = &f->cands[f->tried_idx];
                    tb->step++;
                    tb->cur_x = nxt->x;
                    tb->cur_y = nxt->y;
                    tb->board[nxt->y][nxt->x] = tb->step + 1;
                    tb->path[tb->step] = nxt->pos;
                    stats.nodes_visited++;
                    stats.backtracks++;
                    backtracked = 1;
                    bt_depth++;
                }
            }
            if (!backtracked) {
                stats.path_length = tb->step + 1;
                stats.time_ms = timer_ms() - start;
                free(bt); return stats;
            }
        } else {
            // 计算度数 (每次重新遍历, 无预计算缓存)
            for (int i = 0; i < count; i++)
                cands[i].degree = trad_get_degree(tb, cands[i].x, cands[i].y);

            qsort(cands, count, sizeof(TradCandidate), cmp_trad);

            TradBFrame *f = &bt[bt_depth];
            memcpy(f->cands, cands, count * sizeof(TradCandidate));
            f->cand_count = count;
            f->tried_idx = 0;
            f->prev_x = tb->cur_x;
            f->prev_y = tb->cur_y;
            bt_depth++;

            // 传统make: 写整数 (位棋盘版用位或运算)
            tb->step++;
            tb->cur_x = cands[0].x;
            tb->cur_y = cands[0].y;
            tb->board[cands[0].y][cands[0].x] = tb->step + 1;
            tb->path[tb->step] = cands[0].pos;
            stats.nodes_visited++;
        }
    }

    stats.result = RESULT_SUCCESS;
    stats.path_length = total;
    stats.time_ms = timer_ms() - start;
    free(bt);
    return stats;
}


// 传统解验证

int trad_verify(const TradBoard *tb) {
    int N = tb->N, total = tb->total_squares;
    if (tb->step + 1 != total) return 1;

    int *cnt = (int*)calloc(total, sizeof(int));
    for (int s = 0; s < total; s++) {
        int pos = tb->path[s];
        if (pos < 0 || pos >= total) { free(cnt); return 2; }
        if (++cnt[pos] > 1) { free(cnt); return 3; }
    }
    for (int i = 0; i < total; i++)
        if (cnt[i] != 1) { free(cnt); return 4; }
    free(cnt);

    for (int s = 0; s < total - 1; s++) {
        int p1 = tb->path[s], p2 = tb->path[s+1];
        int x1 = p1 % N, y1 = p1 / N, x2 = p2 % N, y2 = p2 / N;
        int dx = (x1 > x2) ? x1 - x2 : x2 - x1;
        int dy = (y1 > y2) ? y1 - y2 : y2 - y1;
        if (!((dx == 1 && dy == 2) || (dx == 2 && dy == 1))) return 5;
    }
    return 0;
}
