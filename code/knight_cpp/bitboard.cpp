#include "bitboard.h"
#include <stdlib.h>
#include <string.h>

// ============================================================
// 棋盘创建/释放
// ============================================================
KnightBoard* board_create(int N) {
    if (N < MIN_BOARD_SIZE || N > MAX_BOARD_SIZE) return NULL;
    KnightBoard *b = (KnightBoard*)malloc(sizeof(KnightBoard));
    if (!b) return NULL;
    b->N = N;
    b->total_squares = N * N;
    b->visited_rows = (uint64_t*)calloc(N, sizeof(uint64_t));
    b->path = (int*)malloc(b->total_squares * sizeof(int));
    b->step_at = (int*)malloc(b->total_squares * sizeof(int));
    if (!b->visited_rows || !b->path || !b->step_at) { board_free(b); return NULL; }
    board_reset(b, 0, 0);
    return b;
}

void board_free(KnightBoard *b) {
    if (b) { free(b->visited_rows); free(b->path); free(b->step_at); free(b); }
}

void board_reset(KnightBoard *b, int sx, int sy) {
    int N = b->N;
    memset(b->visited_rows, 0, N * sizeof(uint64_t));
    memset(b->step_at, -1, b->total_squares * sizeof(int));
    memset(b->path, 0, b->total_squares * sizeof(int));
    b->cur_x = sx; b->cur_y = sy;
    b->step = 0; b->start_x = sx; b->start_y = sy;
    BB_SET(b, sy, sx);
    b->path[0] = POS_IDX(sx, sy, N);
    b->step_at[POS_IDX(sx, sy, N)] = 0;
}

// ============================================================
// 兼容旧接口 — 内部调用宏版本
// ============================================================
void board_make_move(KnightBoard *b, int x, int y) {
    BOARD_MAKE_MOVE(b, x, y);
}
void board_undo_move(KnightBoard *b, int x, int y, int px, int py) {
    BOARD_UNDO_MOVE(b, x, y, px, py);
}
int board_generate_moves(const KnightBoard *b, Candidate *cands) {
    int count;
    BOARD_GEN_MOVES(b, cands, count);
    return count;
}

// ============================================================
// 预计算走法表
//   关键优化: 每个位置的邻居数据预拆分为 (row, mask)
//   运行时 fast_degree 中无需 % 和 / 运算
// ============================================================
MoveTable* movetable_create(int N) {
    MoveTable *mt = (MoveTable*)malloc(sizeof(MoveTable));
    if (!mt) return NULL;
    mt->N = N;
    int total = N * N;

    mt->neighbor_count = (int*)malloc(total * sizeof(int));
    mt->neighbor_mask  = (uint64_t**)malloc(total * sizeof(uint64_t*));
    mt->neighbor_row   = (int**)malloc(total * sizeof(int*));
    mt->corner_dist    = (int*)malloc(total * sizeof(int));

    if (!mt->neighbor_count || !mt->neighbor_mask || !mt->neighbor_row || !mt->corner_dist) {
        movetable_free(mt); return NULL;
    }

    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            int pos = POS_IDX(x, y, N);

            // 角距离 (H2平局打破)
            int dx = (x < N - 1 - x) ? x : (N - 1 - x);
            int dy = (y < N - 1 - y) ? y : (N - 1 - y);
            mt->corner_dist[pos] = dx + dy;

            // 统计合法邻居数
            int cnt = 0;
            for (int k = 0; k < KNIGHT_MOVES; k++) {
                int nx = x + knight_dx[k];
                int ny = y + knight_dy[k];
                if (IN_BOUNDS(nx, ny, N)) cnt++;
            }

            mt->neighbor_count[pos] = cnt;
            mt->neighbor_mask[pos]  = (uint64_t*)malloc(cnt * sizeof(uint64_t));
            mt->neighbor_row[pos]   = (int*)malloc(cnt * sizeof(int));

            // 填充: 预拆分 (row, 1ULL<<col) 避免热路径中 % 和 /
            int idx = 0;
            for (int k = 0; k < KNIGHT_MOVES; k++) {
                int nx = x + knight_dx[k];
                int ny = y + knight_dy[k];
                if (IN_BOUNDS(nx, ny, N)) {
                    mt->neighbor_row[pos][idx]  = ny;
                    mt->neighbor_mask[pos][idx] = 1ULL << nx;
                    idx++;
                }
            }
        }
    }
    return mt;
}

void movetable_free(MoveTable *mt) {
    if (mt) {
        if (mt->neighbor_mask) {
            int total = mt->N * mt->N;
            for (int i = 0; i < total; i++) free(mt->neighbor_mask[i]);
            free(mt->neighbor_mask);
        }
        if (mt->neighbor_row) {
            int total = mt->N * mt->N;
            for (int i = 0; i < total; i++) free(mt->neighbor_row[i]);
            free(mt->neighbor_row);
        }
        free(mt->neighbor_count);
        free(mt->corner_dist);
        free(mt);
    }
}
