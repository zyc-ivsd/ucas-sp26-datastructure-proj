#include "bitboard.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ============================================================
// 棋盘创建/释放
// ============================================================
KnightBoard* board_create(int N) {
    if (N < MIN_BOARD_SIZE || N > MAX_BOARD_SIZE) {
        return NULL;
    }

    KnightBoard *board = (KnightBoard*)malloc(sizeof(KnightBoard));
    if (!board) return NULL;

    board->N = N;
    board->total_squares = N * N;
    board->visited_rows = (uint64_t*)calloc(N, sizeof(uint64_t));
    board->path = (int*)malloc(board->total_squares * sizeof(int));
    board->step_at = (int*)malloc(board->total_squares * sizeof(int));

    if (!board->visited_rows || !board->path || !board->step_at) {
        board_free(board);
        return NULL;
    }

    board_reset(board, 0, 0);
    return board;
}

void board_free(KnightBoard *board) {
    if (board) {
        free(board->visited_rows);
        free(board->path);
        free(board->step_at);
        free(board);
    }
}

void board_reset(KnightBoard *board, int start_x, int start_y) {
    int N = board->N;
    // 清空visited_rows (借鉴Gomoku: 使用memset高效清零)
    memset(board->visited_rows, 0, N * sizeof(uint64_t));
    memset(board->step_at, -1, board->total_squares * sizeof(int));
    memset(board->path, 0, board->total_squares * sizeof(int));

    board->cur_x = start_x;
    board->cur_y = start_y;
    board->step = 0;
    board->start_x = start_x;
    board->start_y = start_y;

    // 标记起始位置 (借鉴Gomoku: 位操作设置)
    int pos = start_y * N + start_x;
    board->visited_rows[start_y] |= (1ULL << start_x);
    board->path[0] = pos;
    board->step_at[pos] = 0;
}

// ============================================================
// 走法操作 (借鉴Gomoku的aiMakeMove/aiUnmakeMove模式)
// ============================================================
void board_make_move(KnightBoard *board, int x, int y) {
    board->step++;
    int pos = y * board->N + x;
    board->cur_x = x;
    board->cur_y = y;
    // 位操作设置visited位 (借鉴Gomoku: updateBitBoard)
    board->visited_rows[y] |= (1ULL << x);
    board->path[board->step] = pos;
    board->step_at[pos] = board->step;
}

void board_undo_move(KnightBoard *board, int x, int y, int prev_x, int prev_y) {
    // 位操作清除visited位 (借鉴Gomoku: undoBitBoard)
    board->visited_rows[y] &= ~(1ULL << x);
    board->step_at[y * board->N + x] = -1;
    board->step--;
    board->cur_x = prev_x;
    board->cur_y = prev_y;
}

// ============================================================
// 生成候选走法 (借鉴Gomoku: generateMoves + sortMoves模式)
//   使用__builtin_popcountll/ctzll加速
// ============================================================
int board_generate_moves(const KnightBoard *board, Candidate *candidates) {
    int count = 0;
    int cx = board->cur_x;
    int cy = board->cur_y;
    int N = board->N;

    for (int i = 0; i < KNIGHT_MOVES; i++) {
        int nx = cx + knight_dx[i];
        int ny = cy + knight_dy[i];
        if (board_is_valid_unvisited(board, nx, ny)) {
            candidates[count].pos = ny * N + nx;
            // 度数将在调用处填充 (避免重复计算board_get_degree的开销)
            candidates[count].degree = 0;
            candidates[count].corner_dist = 0;
            count++;
        }
    }
    return count;
}

// ============================================================
// 预计算走法表
//   借鉴Gomoku的bit_move_set: 预计算所有位置的邻接信息
//   这样运行时只需要查表，无需重复计算边界条件
// ============================================================
MoveTable* movetable_create(int N) {
    MoveTable *mt = (MoveTable*)malloc(sizeof(MoveTable));
    if (!mt) return NULL;

    mt->N = N;
    int total = N * N;

    mt->neighbors = (int**)malloc(total * sizeof(int*));
    mt->neighbor_count = (int*)malloc(total * sizeof(int));
    mt->corner_dist = (int*)malloc(total * sizeof(int));

    if (!mt->neighbors || !mt->neighbor_count || !mt->corner_dist) {
        movetable_free(mt);
        return NULL;
    }

    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            int pos = y * N + x;

            // 计算角距离 (h2平局打破用)
            int dist_x = (x < N - 1 - x) ? x : (N - 1 - x);
            int dist_y = (y < N - 1 - y) ? y : (N - 1 - y);
            mt->corner_dist[pos] = dist_x + dist_y;

            // 预计算此位置的所有合法邻接走法
            int cnt = 0;
            // 先统计数量
            for (int k = 0; k < KNIGHT_MOVES; k++) {
                int nx = x + knight_dx[k];
                int ny = y + knight_dy[k];
                if ((unsigned int)nx < (unsigned int)N &&
                    (unsigned int)ny < (unsigned int)N) {
                    cnt++;
                }
            }

            mt->neighbor_count[pos] = cnt;
            mt->neighbors[pos] = (int*)malloc(cnt * sizeof(int));

            // 填充邻接表
            int idx = 0;
            for (int k = 0; k < KNIGHT_MOVES; k++) {
                int nx = x + knight_dx[k];
                int ny = y + knight_dy[k];
                if ((unsigned int)nx < (unsigned int)N &&
                    (unsigned int)ny < (unsigned int)N) {
                    mt->neighbors[pos][idx++] = ny * N + nx;
                }
            }
        }
    }

    return mt;
}

void movetable_free(MoveTable *mt) {
    if (mt) {
        if (mt->neighbors) {
            int total = mt->N * mt->N;
            for (int i = 0; i < total; i++) {
                free(mt->neighbors[i]);
            }
            free(mt->neighbors);
        }
        free(mt->neighbor_count);
        free(mt->corner_dist);
        free(mt);
    }
}
