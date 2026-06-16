#ifndef VISUAL_H
#define VISUAL_H

#include "types.h"
#include "knight.h"
#include "traditional.h"

// 打印位棋盘求解结果
void visual_print_board(const KnightBoard *board, const SolveStats *stats,
                        const char *title);

// 打印传统棋盘求解结果
void visual_print_trad(const TradBoard *tb, const SolveStats *stats,
                       const char *title);

// 传统H1b vs 位棋盘H2 统计对比
void visual_compare_summary(const SolveStats *stats_trad,
                            const SolveStats *stats_bb, int N);

// 批量测试
void visual_batch_benchmark(int min_N, int max_N, int step);

#endif // VISUAL_H
