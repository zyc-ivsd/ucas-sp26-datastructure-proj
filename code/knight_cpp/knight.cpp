#include "knight.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
// 高精度计时器
static double get_time_ms() {
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
}
#else
#include <time.h>
static double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}
#endif

// ============================================================
// 初始化/清理
// ============================================================
MoveTable* knight_init(int N) {
    return movetable_create(N);
}

void knight_cleanup(MoveTable *mt) {
    movetable_free(mt);
}

// ============================================================
// 候选走法排序 (插入排序, 借鉴Gomoku的sortMoves)
//   用于在少量候选(最多8个)中高效排序
// ============================================================

// H1b比较: 按度数升序, 度数相同按位置索引 (稳定)
static int cmp_h1b(const void *a, const void *b) {
    const Candidate *ca = (const Candidate *)a;
    const Candidate *cb = (const Candidate *)b;
    if (ca->degree != cb->degree) {
        return ca->degree - cb->degree;
    }
    return ca->pos - cb->pos;  // 任意但确定性的平局
}

// H2比较: 先按度数升序, 度数相同按角距离升序, 再相同按位置索引
static int cmp_h2(const void *a, const void *b) {
    const Candidate *ca = (const Candidate *)a;
    const Candidate *cb = (const Candidate *)b;
    if (ca->degree != cb->degree) {
        return ca->degree - cb->degree;         // 最小度数优先
    }
    if (ca->corner_dist != cb->corner_dist) {
        return ca->corner_dist - cb->corner_dist; // 最近角落优先
    }
    return ca->pos - cb->pos;  // 确定性平局
}

// ============================================================
// 使用预计算表快速计算度数
//   借鉴Gomoku: 预计算邻接表避免重复运算
//   度数 = 从邻接表中检查每个邻居是否未访问
// ============================================================
static inline int fast_degree(const KnightBoard *board, const MoveTable *mt, int pos) {
    int deg = 0;
    int cnt = mt->neighbor_count[pos];
    const int *neighbors = mt->neighbors[pos];
    int N = board->N;

    for (int i = 0; i < cnt; i++) {
        int np = neighbors[i];
        int nx = np % N;
        int ny = np / N;
        // 位检查: visited_rows[ny]的第nx位是否为0
        if (!((board->visited_rows[ny] >> nx) & 1ULL)) {
            deg++;
        }
    }
    return deg;
}

// ============================================================
// 非递归贪心+有限回溯求解核心
//   借鉴Gomoku的搜索框架:
//   如果纯贪心失败, 回溯到上一选择点尝试次优候选
//   "尽量少的回溯" — 回溯总次数受限, 防止指数爆炸
// ============================================================
#define MAX_BACKTRACKS 5000   // 最大回溯尝试次数 (每次回溯=退回一步+重选)

static SolveStats knight_solve_with_backtrack(
    KnightBoard *board, const MoveTable *mt, int use_corner_tiebreak)
{
    SolveStats stats;
    memset(&stats, 0, sizeof(stats));
    stats.result = RESULT_FAIL_DEAD_END;

    double start_time = get_time_ms();
    int N = board->N;
    int total = board->total_squares;

    Candidate candidates[KNIGHT_MOVES];

    // 回溯栈: 记录每一步选择的所有候选和已尝试的索引
    // 非递归: 使用显式栈
    typedef struct {
        Candidate cands[KNIGHT_MOVES];
        int cand_count;
        int tried_idx;  // 已经尝试到第几个候选 (0-based)
        int prev_x, prev_y; // 上一步位置 (用于undo)
    } BacktrackFrame;

    BacktrackFrame *bt_stack = (BacktrackFrame*)malloc(
        total * sizeof(BacktrackFrame));
    if (!bt_stack) {
        stats.time_ms = get_time_ms() - start_time;
        return stats;
    }
    int bt_depth = 0;  // 回溯栈深度

    while (board->step < total - 1) {
        // 生成候选走法
        int count = board_generate_moves(board, candidates);

        if (count == 0) {
            // 死胡同: 需要回溯
            // 回溯次数超限则放弃 (防止指数爆炸)
            if (stats.backtracks >= MAX_BACKTRACKS) {
                stats.result = RESULT_FAIL_TIMEOUT;
                stats.path_length = board->step + 1;
                stats.time_ms = get_time_ms() - start_time;
                free(bt_stack);
                return stats;
            }
            stats.backtracks++;
            int backtracked = 0;

            while (bt_depth > 0 && !backtracked) {
                // 撤销当前步骤, 回到上一帧
                bt_depth--;
                BacktrackFrame *frame = &bt_stack[bt_depth];

                // 回退走法: cur_x/cur_y 在循环内重新获取
                int cur_x = board->cur_x;
                int cur_y = board->cur_y;
                board_undo_move(board, cur_x, cur_y, frame->prev_x, frame->prev_y);
                stats.nodes_visited--;

                // 尝试下一个候选
                frame->tried_idx++;
                if (frame->tried_idx < frame->cand_count) {
                    // 回溯超限检查
                    if (stats.backtracks >= MAX_BACKTRACKS) {
                        stats.result = RESULT_FAIL_TIMEOUT;
                        stats.path_length = board->step + 1;
                        stats.time_ms = get_time_ms() - start_time;
                        free(bt_stack);
                        return stats;
                    }
                    // 有可用的次优候选
                    Candidate *next = &frame->cands[frame->tried_idx];
                    int nx = next->pos % N;
                    int ny = next->pos / N;
                    board_make_move(board, nx, ny);
                    stats.nodes_visited++;
                    stats.backtracks++;
                    backtracked = 1;
                    // 恢复bt_depth到新步数级别, 保持不变量 bt_depth == board->step
                    bt_depth++;
                }
                // 否则继续向上回溯 (bt_depth已减, 下一轮继续)
            }

            if (!backtracked) {
                // 回溯栈耗尽, 无解
                stats.path_length = board->step + 1;
                stats.time_ms = get_time_ms() - start_time;
                free(bt_stack);
                return stats;
            }
        } else {
            // 有候选: 评估并排序
            for (int i = 0; i < count; i++) {
                int pos = candidates[i].pos;
                candidates[i].degree = fast_degree(board, mt, pos);
                if (use_corner_tiebreak) {
                    candidates[i].corner_dist = mt->corner_dist[pos];
                }
            }
            qsort(candidates, count, sizeof(Candidate),
                  use_corner_tiebreak ? cmp_h2 : cmp_h1b);

            // 保存回溯帧
            BacktrackFrame *frame = &bt_stack[bt_depth];
            memcpy(frame->cands, candidates, count * sizeof(Candidate));
            frame->cand_count = count;
            frame->tried_idx = 0;
            frame->prev_x = board->cur_x;
            frame->prev_y = board->cur_y;
            bt_depth++;

            // 执行最优走法
            int best_pos = candidates[0].pos;
            int best_x = best_pos % N;
            int best_y = best_pos / N;
            board_make_move(board, best_x, best_y);
            stats.nodes_visited++;
        }
    }

    stats.result = RESULT_SUCCESS;
    stats.path_length = total;
    stats.time_ms = get_time_ms() - start_time;
    free(bt_stack);
    return stats;
}

// ============================================================
// 公共接口
// ============================================================
SolveStats knight_solve_h1b(KnightBoard *board, const MoveTable *mt) {
    return knight_solve_with_backtrack(board, mt, 0);
}

SolveStats knight_solve_h2(KnightBoard *board, const MoveTable *mt) {
    return knight_solve_with_backtrack(board, mt, 1);
}

SolveStats knight_solve(KnightBoard *board, const MoveTable *mt, Algorithm algo) {
    if (algo == ALGO_H1B) {
        return knight_solve_h1b(board, mt);
    } else {
        return knight_solve_h2(board, mt);
    }
}

// ============================================================
// 解验证: 检查骑士周游的正确性
//   借鉴Gomoku的checkValidMove: 逐项验证合法性
// ============================================================
int knight_verify(const KnightBoard *board) {
    int N = board->N;
    int total = board->total_squares;

    // 1. 检查路径长度
    if (board->step + 1 != total) {
        return 1; // 路径不完整
    }

    // 2. 检查所有方格被访问恰好一次
    int *visit_count = (int*)calloc(total, sizeof(int));
    if (!visit_count) return 2;

    for (int s = 0; s < total; s++) {
        int pos = board->path[s];
        if (pos < 0 || pos >= total) {
            free(visit_count);
            return 3; // 位置越界
        }
        visit_count[pos]++;
        if (visit_count[pos] > 1) {
            free(visit_count);
            return 4; // 重复访问
        }
    }

    for (int i = 0; i < total; i++) {
        if (visit_count[i] != 1) {
            free(visit_count);
            return 5; // 有未访问的方格
        }
    }
    free(visit_count);

    // 3. 检查每步都是合法的骑士移动
    for (int s = 0; s < total - 1; s++) {
        int p1 = board->path[s];
        int p2 = board->path[s + 1];
        int x1 = p1 % N, y1 = p1 / N;
        int x2 = p2 % N, y2 = p2 / N;

        int dx = (x1 > x2) ? (x1 - x2) : (x2 - x1);
        int dy = (y1 > y2) ? (y1 - y2) : (y2 - y1);

        if (!((dx == 1 && dy == 2) || (dx == 2 && dy == 1))) {
            return 6; // 不是合法骑士移动
        }
    }

    return 0; // 验证通过
}
