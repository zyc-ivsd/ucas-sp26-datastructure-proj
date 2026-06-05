#ifndef VISUAL_H
#define VISUAL_H

#include "types.h"
#include "knight.h"

// ============================================================
// 可视化系统
//   棋盘显示、算法对比、统计信息输出
// ============================================================

// 以字符画形式打印单个求解结果
// title: 显示标题 (如 "H1b - Warnsdorff")
void visual_print_board(const KnightBoard *board, const SolveStats *stats,
                        const char *title);

// 并排对比两个算法的结果
// 小棋盘 (N <= 10): 显示完整棋盘对比
// 大棋盘: 显示摘要统计对比
void visual_compare(const KnightBoard *board_h1b, const SolveStats *stats_h1b,
                    const KnightBoard *board_h2,  const SolveStats *stats_h2,
                    int N);

// 打印算法对比总结表
void visual_print_summary(const SolveStats *stats_h1b,
                          const SolveStats *stats_h2, int N);

// 批量测试多个棋盘尺寸
void visual_batch_benchmark(int min_N, int max_N, int step);

#endif // VISUAL_H
