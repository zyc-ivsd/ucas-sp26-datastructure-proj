#ifndef BITBOARD_H
#define BITBOARD_H

#include "types.h"

// ============================================================
// 函数声明
// ============================================================

// 初始化/释放棋盘
KnightBoard* board_create(int N);
void board_free(KnightBoard *board);

// 重置棋盘到指定起始位置
void board_reset(KnightBoard *board, int start_x, int start_y);

// 走法操作 (借鉴Gomoku的make/undo模式)
// 前进: 标记位置为已访问, 更新骑士位置
void board_make_move(KnightBoard *board, int x, int y);

// 撤销: 取消标记, 恢复之前状态
// backup_mask: 用于备份visited_rows[y] (简化版undo, 备份整个行)
void board_undo_move(KnightBoard *board, int x, int y, int prev_x, int prev_y);

// 快速检查: (x,y)是否在棋盘内且未访问?
static inline int board_is_valid_unvisited(const KnightBoard *board, int x, int y) {
    // 借鉴Gomoku: 位运算边界检查+visited检查
    return (unsigned int)x < (unsigned int)board->N &&
           (unsigned int)y < (unsigned int)board->N &&
           !((board->visited_rows[y] >> x) & 1ULL);
}

// 生成候选走法到candidates数组
// 返回候选数量
int board_generate_moves(const KnightBoard *board, Candidate *candidates);

// 计算某位置的度数 (后续可能移动数)
// 借鉴Gomoku: 使用__builtin_popcountll快速统计
static inline int board_get_degree(const KnightBoard *board, int x, int y) {
    int deg = 0;
    for (int i = 0; i < KNIGHT_MOVES; i++) {
        int nx = x + knight_dx[i];
        int ny = y + knight_dy[i];
        if (board_is_valid_unvisited(board, nx, ny)) {
            deg++;
        }
    }
    return deg;
}

// ============================================================
// 预计算走法表 (借鉴Gomoku的bit_move_set查表思想)
// ============================================================
MoveTable* movetable_create(int N);
void movetable_free(MoveTable *mt);

#endif // BITBOARD_H
