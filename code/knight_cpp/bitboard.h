#ifndef BITBOARD_H
#define BITBOARD_H

#include "types.h"

KnightBoard* board_create(int N);
void board_free(KnightBoard *board);
void board_reset(KnightBoard *board, int start_x, int start_y);


// 走法操作优化 — 宏展开避免函数调用开销


// 前进: 标记位置, 更新路径
#define BOARD_MAKE_MOVE(b, x, y) do { \
    int _pos = POS_IDX(x, y, (b)->N); \
    (b)->step++; \
    (b)->cur_x = (x); \
    (b)->cur_y = (y); \
    BB_SET(b, y, x); \
    (b)->path[(b)->step] = _pos; \
    (b)->step_at[_pos] = (b)->step; \
} while(0)

// 撤销: 清除标记, 回退位置
#define BOARD_UNDO_MOVE(b, x, y, px, py) do { \
    BB_CLEAR(b, y, x); \
    (b)->step_at[POS_IDX(x, y, (b)->N)] = -1; \
    (b)->step--; \
    (b)->cur_x = (px); \
    (b)->cur_y = (py); \
} while(0)



// 走法生成 — 展开8方向, 仅填pos (degree/corner_dist由调用方填充)
#define BOARD_GEN_MOVES(b, cands, count) do { \
    int _cx = (b)->cur_x, _cy = (b)->cur_y, _N = (b)->N; \
    int _cnt = 0; \
    int _nx, _ny; \
    /* (+1,+2) */ _nx = _cx + 1; _ny = _cy + 2; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (+2,+1) */ _nx = _cx + 2; _ny = _cy + 1; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (+2,-1) */ _nx = _cx + 2; _ny = _cy - 1; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (+1,-2) */ _nx = _cx + 1; _ny = _cy - 2; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (-1,-2) */ _nx = _cx - 1; _ny = _cy - 2; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (-2,-1) */ _nx = _cx - 2; _ny = _cy - 1; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (-2,+1) */ _nx = _cx - 2; _ny = _cy + 1; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    /* (-1,+2) */ _nx = _cx - 1; _ny = _cy + 2; \
    if (IN_BOUNDS(_nx, _ny, _N) && !BB_VISITED(b, _ny, _nx)) \
        { (cands)[_cnt].pos = POS_IDX(_nx, _ny, _N); _cnt++; } \
    (count) = _cnt; \
} while(0)

// 兼容旧接口的函数声明
int board_generate_moves(const KnightBoard *board, Candidate *candidates);


// 度数计算 — 使用预拆分的 (row, mask) 邻接数据
//   避免 % 和 / 运算, 每条邻居检查仅一次位与

#define FAST_DEGREE(b, mt, p) ({ \
    int _d = 0; \
    int _c = (mt)->neighbor_count[p]; \
    const uint64_t *_m = (mt)->neighbor_mask[p]; \
    const int *_r = (mt)->neighbor_row[p]; \
    for (int _i = 0; _i < _c; _i++) \
        if (NEIGHBOR_FREE(b, _r[_i], _m[_i])) _d++; \
    _d; \
})


// 兼容函数 (供外部调用)

static inline int board_is_valid_unvisited(const KnightBoard *board, int x, int y) {
    return IN_BOUNDS(x, y, board->N) && !BB_VISITED(board, y, x);
}
static inline int board_get_degree(const KnightBoard *board, int x, int y) {
    int deg = 0;
    for (int i = 0; i < KNIGHT_MOVES; i++)
        if (board_is_valid_unvisited(board, x + knight_dx[i], y + knight_dy[i]))
            deg++;
    return deg;
}


// 预计算走法表

MoveTable* movetable_create(int N);
void movetable_free(MoveTable *mt);

#endif // BITBOARD_H
