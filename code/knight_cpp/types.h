#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>


// 编译器适配：GCC/Clang内置位操作  MSVC      直接映射到cpu指令，加速

#ifdef _MSC_VER    //适配windows + vscode 
#include <intrin.h>
#pragma intrinsic(_BitScanForward64)
#pragma intrinsic(__popcnt64)       
static inline int ctz64(uint64_t x) { unsigned long idx; _BitScanForward64(&idx, x); return (int)idx; }
static inline int popcnt64(uint64_t x) { return (int)__popcnt64(x); }
#else     // gcc/ clang 
#define ctz64(x)    __builtin_ctzll(x)     
#define popcnt64(x) __builtin_popcountll(x)    
#endif


// 棋盘常量

#define MAX_BOARD_SIZE 64
#define MIN_BOARD_SIZE 5


// 骑士步法 8个方向

#define KNIGHT_MOVES 8
static const int knight_dx[KNIGHT_MOVES] = { 1,  2,  2,  1, -1, -2, -2, -1};
static const int knight_dy[KNIGHT_MOVES] = { 2,  1, -1, -2, -2, -1,  1,  2};

// 教材 2.4④ 马踏棋盘方向数组
// 马位于 (i,j) 时, 可走到 (i+HTry1[h], j+HTry2[h]), h=0..7
static const int HTry1[8] = {-2, -1, 1, 2, 2, 1, -1, -2};
static const int HTry2[8] = { 1,  2, 2, 1,-1,-2, -2, -1};

//   所有热路径操作均用宏展开, 避免函数调用开销

// 坐标 ↔ 位置索引 (编译期常量折叠)
#define POS_IDX(x, y, N)        ((y) * (N) + (x))
#define POS_X(p, N)             ((p) % (N))
#define POS_Y(p, N)             ((p) / (N))

// 边界检查
#define IN_BOUNDS(x, y, N)      ((unsigned int)(x) < (unsigned int)(N) && \
                                  (unsigned int)(y) < (unsigned int)(N))

// 位棋盘操作 
#define BB_VISITED(b, y, x)     (((b)->visited_rows[(y)] >> (x)) & 1ULL)
#define BB_SET(b, y, x)         ((b)->visited_rows[(y)] |= (1ULL << (x)))
#define BB_CLEAR(b, y, x)       ((b)->visited_rows[(y)] &= ~(1ULL << (x)))

// 邻居状态检查
#define NEIGHBOR_FREE(b, row, mask)  (!((b)->visited_rows[(row)] & (mask)))


// 棋盘结构 (位棋盘)

typedef struct {
    int N;
    uint64_t *visited_rows;     
    int *path;                  
    int *step_at;               
    int cur_x, cur_y;
    int step;                   
    int start_x, start_y;
    int total_squares;
} KnightBoard;


// 预计算走法表
//   每个位置的邻居数据预拆分为 (行索引, 位掩码),
//   避免热路径中 % 和 / 运算

typedef struct {
    int N;
    int *neighbor_count;        // neighbor_count[pos] = 邻居数量
    uint64_t **neighbor_mask;   // neighbor_mask[pos][k] = 1ULL << neighbor_x
    int **neighbor_row;         // neighbor_row[pos][k] = neighbor_y
    int *corner_dist;           // 到最近角的曼哈顿距离 (H2平局打破)
} MoveTable;


// 算法结果 / 类型

typedef enum {
    RESULT_SUCCESS = 0,
    RESULT_FAIL_DEAD_END = 1,
    RESULT_FAIL_TIMEOUT = 2,
} SolveResult;

typedef struct {
    SolveResult result;
    int *path;
    int path_length;
    double time_ms;
    int backtracks;
    long long nodes_visited;
} SolveStats;

typedef struct {
    int pos;
    int degree;
    int corner_dist;
} Candidate;

#endif // TYPES_H
