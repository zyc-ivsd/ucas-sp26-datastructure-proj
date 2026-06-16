#ifndef KNIGHT_H
#define KNIGHT_H

#include "types.h"
#include "bitboard.h"

// ============================================================
// 骑士周游算法 — H2: Warnsdorff + 角落优先平局打破
//   - 预计算走法表 (MoveTable) 加速走法生成与评估
//   - 非递归贪心最佳优先搜索 + 有限回溯
//   - 论文表明: 对 5 <= N <= 300 始终成功
// ============================================================

// 初始化/释放 MoveTable
MoveTable* knight_init(int N);
void knight_cleanup(MoveTable *mt);

// H2 求解
SolveStats knight_solve_h2(KnightBoard *board, const MoveTable *mt);

// 解验证: 检查骑士周游的正确性
//   1. 所有方格被访问恰好一次
//   2. 每步都是合法的骑士移动
//   3. 路径长度 = N*N
//   返回 0=正确, 非0=错误码
int knight_verify(const KnightBoard *board);

#endif // KNIGHT_H
