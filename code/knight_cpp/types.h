#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ============================================================
// 编译器适配：GCC/Clang内置位操作 vs MSVC
// ============================================================
#ifdef _MSC_VER
#include <intrin.h>
#pragma intrinsic(_BitScanForward64)
#pragma intrinsic(__popcnt64)

static inline int ctz64(uint64_t x) {
    unsigned long idx;
    _BitScanForward64(&idx, x);
    return (int)idx;
}
static inline int popcnt64(uint64_t x) {
    return (int)__popcnt64(x);
}
#else
// GCC / Clang
static inline int ctz64(uint64_t x) {
    return __builtin_ctzll(x);
}
static inline int popcnt64(uint64_t x) {
    return __builtin_popcountll(x);
}
#endif

// ============================================================
// 棋盘常量
// ============================================================
#define MAX_BOARD_SIZE 64      // 最大棋盘尺寸 (64x64, 每行一个uint64_t)
#define MIN_BOARD_SIZE 5       // 最小棋盘尺寸

// ============================================================
// 骑士步法 8个方向
// ============================================================
#define KNIGHT_MOVES 8
static const int knight_dx[KNIGHT_MOVES] = { 1,  2,  2,  1, -1, -2, -2, -1};
static const int knight_dy[KNIGHT_MOVES] = { 2,  1, -1, -2, -2, -1,  1,  2};

// ============================================================
// 核心数据结构
// 借鉴 Gomoku 的位棋盘设计：
//   - rows[y] 的位x表示棋盘位置(x,y)是否被访问
//   - make/undo 模式支持快速状态保存与恢复
//   - 预计算邻接表加速走法生成
// ============================================================

typedef struct {
    int N;                          // 棋盘大小 N x N
    uint64_t *visited_rows;         // 位棋盘: N个uint64_t, visited_rows[y]的第x位=1表示已访问
    int *path;                      // 路径: path[step] = 位置索引 (y*N + x)
    int *step_at;                   // 反向索引: step_at[pos] = 步数, -1表示未访问
    int cur_x, cur_y;               // 当前骑士位置
    int step;                       // 当前步数 (0-based)
    int start_x, start_y;           // 起始位置
    int total_squares;              // N * N
} KnightBoard;

// ============================================================
// 预计算的走法邻接表 (借鉴Gomoku的bit_move_set查表思想)
//   neighbors[pos] = 邻接位置数组
//   neighbor_count[pos] = 邻接位置数量
// ============================================================
typedef struct {
    int N;
    int **neighbors;        // neighbors[pos][k] = 第k个邻接位置索引
    int *neighbor_count;     // neighbor_count[pos] = 邻接位置数量
    int *corner_dist;        // corner_dist[pos] = 到最近角的曼哈顿距离 (h2平局打破)
} MoveTable;

// ============================================================
// 算法结果
// ============================================================
typedef enum {
    RESULT_SUCCESS = 0,
    RESULT_FAIL_DEAD_END = 1,   // 走入死胡同
    RESULT_FAIL_TIMEOUT = 2,
} SolveResult;

typedef struct {
    SolveResult result;
    int *path;                  // path[step] = 位置索引
    int path_length;            // = N*N on success, < N*N on failure
    double time_ms;             // 求解时间 (毫秒)
    int backtracks;             // 回溯次数 (贪婪算法为0)
    long long nodes_visited;    // 访问的节点数 (贪婪算法 = N*N)
} SolveStats;

// ============================================================
// 算法类型
// ============================================================
typedef enum {
    ALGO_H1B = 0,   // Warnsdorff 最少选项策略
    ALGO_H2 = 1,    // Warnsdorff + 角落优先平局打破
} Algorithm;

// ============================================================
// 候选走法 (用于启发式排序)
// ============================================================
typedef struct {
    int pos;        // 位置索引
    int degree;     // 后续可能移动数 (h1b值)
    int corner_dist; // 到角落距离 (h2平局打破)
} Candidate;

#endif // TYPES_H
