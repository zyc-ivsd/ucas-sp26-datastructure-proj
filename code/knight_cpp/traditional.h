#ifndef TRADITIONAL_H
#define TRADITIONAL_H

#include "types.h"

// ============================================================
// 传统实现: 不使用任何位棋盘/预计算表优化
// 目的: 对比证明五子棋位棋盘优化的实际效果
//
// 特点:
//   - 使用朴素 int board[N][N] 二维数组
//   - 每次度数计算都重新遍历8个方向, 重新检查边界
//   - 无预计算邻接表, 无硬件 popcount/ctz
//   - 走法生成每次都动态计算
// ============================================================

typedef struct {
    int N;
    int **board;          // board[y][x]: 0=未访问, >0=第几步访问
    int *path;            // path[step] = 位置索引
    int cur_x, cur_y;
    int step;
    int start_x, start_y;
    int total_squares;
} TradBoard;

// 创建/释放传统棋盘
TradBoard* trad_create(int N);
void trad_free(TradBoard *tb);
void trad_reset(TradBoard *tb, int start_x, int start_y);

// 传统 H1b (Warnsdorff) — 非递归贪心+有限回溯
// 使用朴素2D数组, 无任何位棋盘优化
SolveStats trad_solve_h1b(TradBoard *tb);

// 解验证
int trad_verify(const TradBoard *tb);

#endif // TRADITIONAL_H
