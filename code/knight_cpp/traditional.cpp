/**
 * 传统朴素实现 — 马踏棋盘 (教材 2.4④)
 *
 * 特点:
 *   - 非递归: 使用显式栈管理回溯状态
 *   - 数据结构: int board[N][N] 二维数组
 *   - 方向数组: HTry1[8] / HTry2[8] (教材规定)
 *   - 两种算法:
 *       1. trad_solve()      — 纯回溯, 按 HTry1/HTry2 顺序依次试探
 *       2. trad_solve_h1b()  — Warnsdorff 启发式, 选度数最小的候选
 *
 * 参考: 严蔚敏《数据结构》2.4④ 马踏棋盘
 */
#include "traditional.h"
#include "timer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// ============================================================
// 辅助宏
// ============================================================

// 位置索引 ↔ 坐标
#define POS(x, y, N)    ((y) * (N) + (x))
#define POS_X(p, N)     ((p) % (N))
#define POS_Y(p, N)     ((p) / (N))

// 边界检查
#define INSIDE(x, y, N) ((unsigned int)(x) < (unsigned int)(N) && \
                          (unsigned int)(y) < (unsigned int)(N))

// Warnsdorff 回溯上限 (防止死循环)
#define MAX_BACKTRACKS 100000


// ============================================================
// 棋盘生命周期
// ============================================================

TradBoard* trad_create(int N) {
    TradBoard *tb = (TradBoard*)malloc(sizeof(TradBoard));
    if (!tb) return NULL;

    tb->N = N;
    tb->total_squares = N * N;
    tb->stack_capacity = tb->total_squares;

    // 分配二维数组 board[y][x]
    tb->board = (int**)malloc(N * sizeof(int*));
    if (!tb->board) { free(tb); return NULL; }
    for (int y = 0; y < N; y++) {
        tb->board[y] = (int*)calloc(N, sizeof(int));
        if (!tb->board[y]) {
            for (int j = 0; j < y; j++) free(tb->board[j]);
            free(tb->board); free(tb); return NULL;
        }
    }

    // 分配路径数组
    tb->path = (int*)malloc(tb->total_squares * sizeof(int));
    if (!tb->path) {
        for (int y = 0; y < N; y++) free(tb->board[y]);
        free(tb->board); free(tb); return NULL;
    }

    // 分配回溯栈 (取两种栈帧的较大者, 确保足够容纳)
    size_t stack_size = tb->total_squares *
        (sizeof(TradWFrame) > sizeof(TradStackFrame) ?
         sizeof(TradWFrame) : sizeof(TradStackFrame));
    tb->stack = malloc(stack_size);
    if (!tb->stack) {
        for (int y = 0; y < N; y++) free(tb->board[y]);
        free(tb->board); free(tb->path); free(tb); return NULL;
    }
    tb->stack_top = 0;

    trad_reset(tb, 0, 0);
    return tb;
}

void trad_free(TradBoard *tb) {
    if (tb) {
        if (tb->board) {
            for (int y = 0; y < tb->N; y++) free(tb->board[y]);
            free(tb->board);
        }
        free(tb->path);
        free(tb->stack);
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
    tb->step = 0;                          // 0-based step
    tb->start_x = start_x;
    tb->start_y = start_y;
    tb->stack_top = 0;

    int pos = POS(start_x, start_y, N);
    tb->board[start_y][start_x] = 1;       // 第1步 (1-based)
    tb->path[0] = pos;
}


// ============================================================
// trad_solve — 纯回溯法 (教材原始算法)
//
// 算法:
//   栈中每一帧记录 (x, y, try_idx)
//   try_idx 表示下一次从 HTry1/HTry2 的哪个索引开始试探
//   每次从 try_idx 遍历到 7, 找到第一个合法走法即前进一步
//   若 8 个方向均不可走, 则回溯 (弹栈, 清标记, 步数-1)
//
// 注意: 8×8 棋盘无启发式剪枝, 搜索空间极大, 可能无法在
//        合理时间内完成。建议 N<=6 测试, 或使用 trad_solve_h1b
// ============================================================

SolveStats trad_solve(TradBoard *tb) {
    SolveStats stats;
    memset(&stats, 0, sizeof(stats));
    stats.result = RESULT_FAIL_DEAD_END;

    double t0 = timer_ms();
    int N = tb->N;
    int total = tb->total_squares;

    // 确保栈已分配
    if (!tb->stack) {
        stats.time_ms = timer_ms() - t0;
        return stats;
    }

    TradStackFrame *stack = (TradStackFrame*)tb->stack;

    // 压入起点
    tb->stack_top = 0;
    stack[0].x = tb->start_x;
    stack[0].y = tb->start_y;
    stack[0].try_idx = 0;
    tb->board[tb->start_y][tb->start_x] = 1;
    tb->path[0] = POS(tb->start_x, tb->start_y, N);
    tb->step = 0;
    tb->cur_x = tb->start_x;
    tb->cur_y = tb->start_y;

    // 主循环: 还需走 total-1 步
    while (tb->step < total - 1) {
        TradStackFrame *top = &stack[tb->stack_top];
        int found = 0;

        // 从上次中断的方向继续试探
        for (int h = top->try_idx; h < 8; h++) {
            int nx = top->x + HTry1[h];
            int ny = top->y + HTry2[h];

            if (INSIDE(nx, ny, N) && tb->board[ny][nx] == 0) {
                // ★ 更新当前栈帧的试探进度
                top->try_idx = h + 1;

                // ★ 压入新位置
                tb->stack_top++;
                stack[tb->stack_top].x = nx;
                stack[tb->stack_top].y = ny;
                stack[tb->stack_top].try_idx = 0;

                tb->step++;
                tb->board[ny][nx] = tb->step + 1;   // 1-based 显示
                tb->path[tb->step] = POS(nx, ny, N);
                tb->cur_x = nx;
                tb->cur_y = ny;
                stats.nodes_visited++;
                found = 1;
                break;
            }
        }

        if (!found) {
            // ★ 死胡同 — 回溯
            stats.backtracks++;

            if (tb->stack_top == 0) {
                // 退回起点仍无路可走 — 此起点无解
                stats.path_length = tb->step + 1;
                stats.time_ms = timer_ms() - t0;
                return stats;
            }

            // 取消当前标记, 弹栈
            tb->board[top->y][top->x] = 0;
            tb->stack_top--;
            tb->step--;

            // 恢复 cur_x, cur_y 到新的栈顶
            if (tb->stack_top >= 0) {
                tb->cur_x = stack[tb->stack_top].x;
                tb->cur_y = stack[tb->stack_top].y;
            }
        }
    }

    // ★ 成功!
    stats.result = RESULT_SUCCESS;
    stats.path_length = total;
    stats.time_ms = timer_ms() - t0;

    // path 已在循环中填充完毕
    return stats;
}


// ============================================================
// trad_solve_h1b — Warnsdorff 启发式 (实用高效)
//
// 算法:
//   1. 从当前位置生成所有合法候选走法
//   2. 对每个候选, 计算其度数 (从该位置还能走多少步)
//   3. 按度数升序排列 (Warnsdorff 规则: 选最少选项者)
//   4. 将排序后的候选列表存入栈帧, 取第一个试探
//   5. 若死胡同, 回溯到上一帧, 尝试下一个候选
//
// 特点: 8×8 棋盘几乎全起点秒解, 回溯极少
// ============================================================

// 计算 (x,y) 处未访问邻居的数量 (度数)
static int trad_degree(const TradBoard *tb, int x, int y) {
    int deg = 0;
    int N = tb->N;
    for (int h = 0; h < 8; h++) {
        int nx = x + HTry1[h];
        int ny = y + HTry2[h];
        if (INSIDE(nx, ny, N) && tb->board[ny][nx] == 0)
            deg++;
    }
    return deg;
}

// 生成候选并按度数排序 (插入排序, 候选数 <= 8)
static int trad_gen_sorted_moves(const TradBoard *tb, int cands[8]) {
    int count = 0;
    int cx = tb->cur_x, cy = tb->cur_y;
    int N = tb->N;

    // 收集合法候选
    for (int h = 0; h < 8; h++) {
        int nx = cx + HTry1[h];
        int ny = cy + HTry2[h];
        if (INSIDE(nx, ny, N) && tb->board[ny][nx] == 0) {
            cands[count] = POS(nx, ny, N);
            count++;
        }
    }

    // 插入排序: 按度数升序
    for (int i = 1; i < count; i++) {
        int key = cands[i];
        int key_deg = trad_degree(tb, POS_X(key, N), POS_Y(key, N));
        int j = i - 1;
        while (j >= 0) {
            int cur = cands[j];
            int cur_deg = trad_degree(tb, POS_X(cur, N), POS_Y(cur, N));
            if (cur_deg > key_deg) {
                cands[j + 1] = cands[j];
                j--;
            } else {
                break;
            }
        }
        cands[j + 1] = key;
    }

    return count;
}


SolveStats trad_solve_h1b(TradBoard *tb) {
    SolveStats stats;
    memset(&stats, 0, sizeof(stats));
    stats.result = RESULT_FAIL_DEAD_END;

    double t0 = timer_ms();
    int N = tb->N;
    int total = tb->total_squares;

    if (!tb->stack) {
        stats.time_ms = timer_ms() - t0;
        return stats;
    }

    TradWFrame *stack = (TradWFrame*)tb->stack;
    int cands[8];
    tb->stack_top = 0;

    // 主循环: 不断前进/回溯, 直到走遍所有格子
    // 不变式: stack_top 等于已做的决策数
    //         stack[0..stack_top-1] 存储每一步的候选列表
    while (tb->step < total - 1) {
        int cnt = trad_gen_sorted_moves(tb, cands);

        if (cnt == 0) {
            // ★ 死胡同 — 回溯
            if (stats.backtracks >= MAX_BACKTRACKS) {
                stats.result = RESULT_FAIL_TIMEOUT;
                stats.path_length = tb->step + 1;
                stats.time_ms = timer_ms() - t0;
                return stats;
            }
            stats.backtracks++;

            int backtracked = 0;
            while (tb->stack_top > 0 && !backtracked) {
                tb->stack_top--;
                TradWFrame *f = &stack[tb->stack_top];

                // 撤销当前步: 清标记, 回退到该帧记录的位置
                tb->board[tb->cur_y][tb->cur_x] = 0;
                tb->cur_x = f->prev_x;
                tb->cur_y = f->prev_y;
                tb->step--;
                stats.nodes_visited--;

                // 尝试该帧的下一个候选
                f->tried_idx++;
                if (f->tried_idx < f->cand_count) {
                    if (stats.backtracks >= MAX_BACKTRACKS) {
                        stats.result = RESULT_FAIL_TIMEOUT;
                        stats.path_length = tb->step + 1;
                        stats.time_ms = timer_ms() - t0;
                        return stats;
                    }
                    int p = f->cands[f->tried_idx];
                    int nx = POS_X(p, N), ny = POS_Y(p, N);
                    tb->step++;
                    tb->cur_x = nx;
                    tb->cur_y = ny;
                    tb->board[ny][nx] = tb->step + 1;
                    tb->path[tb->step] = p;
                    stats.nodes_visited++;
                    stats.backtracks++;
                    backtracked = 1;
                    tb->stack_top++;  // 恢复栈顶 (对应新决策)
                }
            }

            if (!backtracked) {
                // 所有帧均穷尽 — 此起点无解
                stats.path_length = tb->step + 1;
                stats.time_ms = timer_ms() - t0;
                return stats;
            }
        } else {
            // ★ 前进: 记录当前帧, 执行度数最小的候选
            TradWFrame *f = &stack[tb->stack_top];
            f->x = tb->cur_x;
            f->y = tb->cur_y;
            memcpy(f->cands, cands, cnt * sizeof(int));
            f->cand_count = cnt;
            f->tried_idx = 0;
            f->prev_x = tb->cur_x;
            f->prev_y = tb->cur_y;
            tb->stack_top++;  // 决策数 +1

            // 执行最优候选 (cands[0])
            int p = cands[0];
            int nx = POS_X(p, N), ny = POS_Y(p, N);
            tb->step++;
            tb->cur_x = nx;
            tb->cur_y = ny;
            tb->board[ny][nx] = tb->step + 1;
            tb->path[tb->step] = p;
            stats.nodes_visited++;
        }
    }

    // ★ 成功
    stats.result = RESULT_SUCCESS;
    stats.path_length = total;
    stats.time_ms = timer_ms() - t0;
    return stats;
}


// ============================================================
// trad_print_board — 输出 1~N*N 数字方阵
// ============================================================

void trad_print_board(const TradBoard *tb) {
    int N = tb->N;
    printf("\n  ★ 马踏棋盘 (%d×%d) 行走路线:\n\n", N, N);

    // 列标
    printf("     ");
    for (int x = 0; x < N; x++) {
        printf("%4d", x);
    }
    printf("\n");

    // 顶边框
    printf("    ┌");
    for (int x = 0; x < N; x++) {
        printf("────");
        if (x < N - 1) printf("┬");
    }
    printf("┐\n");

    // 每一行
    for (int y = 0; y < N; y++) {
        printf("  %2d │", y);
        for (int x = 0; x < N; x++) {
            int val = tb->board[y][x];
            if (val == 1) {
                // 起点用特殊标记
                printf("\x1b[1;35m  S \x1b[0m");
            } else if (val > 0) {
                printf("%3d ", val);
            } else {
                printf("  · ");
            }
            if (x < N - 1) printf("│");
        }
        printf("│\n");

        // 行分隔线
        if (y < N - 1) {
            printf("     ├");
            for (int x = 0; x < N; x++) {
                printf("────");
                if (x < N - 1) printf("┼");
            }
            printf("┤\n");
        }
    }

    // 底边框
    printf("    └");
    for (int x = 0; x < N; x++) {
        printf("────");
        if (x < N - 1) printf("┴");
    }
    printf("┘\n");

    printf("\n  图例: S=起点(第1步), 数字=步序号 (2~%d)\n\n", tb->total_squares);
}


// ============================================================
// trad_verify — 解验证
// ============================================================

int trad_verify(const TradBoard *tb) {
    int N = tb->N, total = tb->total_squares;

    // 1. 步数检查
    if (tb->step + 1 != total) return 1;

    // 2. 每个位置恰好访问一次
    int *cnt = (int*)calloc(total, sizeof(int));
    if (!cnt) return 2;
    for (int s = 0; s < total; s++) {
        int pos = tb->path[s];
        if (pos < 0 || pos >= total) { free(cnt); return 3; }
        if (++cnt[pos] > 1) { free(cnt); return 4; }
    }
    for (int i = 0; i < total; i++)
        if (cnt[i] != 1) { free(cnt); return 5; }
    free(cnt);

    // 3. 连续步之间为合法骑士走法
    for (int s = 0; s < total - 1; s++) {
        int p1 = tb->path[s], p2 = tb->path[s + 1];
        int x1 = POS_X(p1, N), y1 = POS_Y(p1, N);
        int x2 = POS_X(p2, N), y2 = POS_Y(p2, N);
        int dx = (x1 > x2) ? x1 - x2 : x2 - x1;
        int dy = (y1 > y2) ? y1 - y2 : y2 - y1;
        if (!((dx == 1 && dy == 2) || (dx == 2 && dy == 1)))
            return 6;
    }

    return 0;  // 正确
}
