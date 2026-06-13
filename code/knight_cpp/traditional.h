#ifndef TRADITIONAL_H
#define TRADITIONAL_H

#include "types.h"


/**
 * 传统实现 — 马踏棋盘 (教材 2.4④)
 *
 * 数据结构:
 *   - 使用 int board[N][N] 二维数组表示棋盘
 *   - 使用显式栈管理回溯状态 (非递归)
 *   - 使用教材规定的 HTry1[8] / HTry2[8] 方向数组
 *
 * 提供两种算法:
 *   1. trad_solve()      — 纯回溯法: 严格按 HTry1/HTry2 顺序试探
 *   2. trad_solve_h1b()  — Warnsdorff 启发式: 每次选度数最小的候选 (实用高效)
 */


// ---- 栈帧: 纯回溯法 ----
// 每个栈帧记录当前棋盘位置及下一次要试探的方向索引
typedef struct {
    int x, y;        // 马的位置 (列, 行)
    int try_idx;     // 下一次试探的方向 h (0~7), 对应 HTry1[h], HTry2[h]
} TradStackFrame;


// ---- 栈帧: Warnsdorff 启发式 ----
// 每个栈帧记录候选走法列表 (已排序) 及当前试探进度
typedef struct {
    int x, y;              // 试探前的位置
    int cands[8];          // 排序后的候选位置索引 (pos = y*N + x)
    int cand_count;        // 候选数量
    int tried_idx;         // 已试探到的索引 (0..cand_count-1)
    int prev_x, prev_y;    // 上一步的位置 (用于撤销)
} TradWFrame;


// ---- 传统棋盘 ----
typedef struct {
    int N;
    int **board;          // board[y][x]: 0=未访问, >0=第几步访问 (1-based)
    int *path;            // path[step] = 位置索引 (0-based step)
    int cur_x, cur_y;     // 当前位置
    int step;             // 当前步数 (0-based, 即已走步数-1)
    int start_x, start_y;
    int total_squares;
    // 回溯栈 (两种算法共用同一块内存, 按需使用)
    void  *stack;         // 实际类型: TradStackFrame* 或 TradWFrame*
    int    stack_top;     // 栈顶索引
    int    stack_capacity; // 栈容量 (= total_squares)
} TradBoard;


// ---- 生命周期 ----
TradBoard* trad_create(int N);
void trad_free(TradBoard *tb);
void trad_reset(TradBoard *tb, int start_x, int start_y);


// ---- 算法 ----

// 纯回溯法: 严格按 HTry1/HTry2 顺序试探, 无启发式排序
// 优点: 与教材描述完全一致, 适合教学演示
// 缺点: 8×8 棋盘可能极慢, 建议 N<=6 使用
SolveStats trad_solve(TradBoard *tb);

// Warnsdorff 启发式: 每次选度数(后续可走位置数)最小的候选
// 优点: 实用高效, 8×8 棋盘秒解, 几乎所有起点均成功
// (兼容 test_all.cpp 旧接口)
SolveStats trad_solve_h1b(TradBoard *tb);


// ---- 输出 & 验证 ----

// 打印棋盘: 输出 1~N*N 数字方阵
void trad_print_board(const TradBoard *tb);

// 验证解的正确性
int trad_verify(const TradBoard *tb);

#endif // TRADITIONAL_H
