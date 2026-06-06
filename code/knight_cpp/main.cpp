/**
 * 骑士周游 (Knight's Tour) — 启发式算法实现与对比
 *
 * 算法来源:
 *   "Heuristic Strategies for the Knight Tour Problem"
 *   — Luis Paris, The University of Mississippi
 *
 * 优化技术来源:
 *   Gomoku_Remote 项目 (五子棋AI)
 *   - 位棋盘 (BitBoard) 状态表示
 *   - __builtin_popcount/ctz 硬件加速位操作
 *   - 预计算走法查表 (MoveTable)
 *   - make/undo 增量状态更新模式
 *   - 插入排序少量候选走法
 *
 * 算法:
 *   H1b — Warnsdorff 最少选项策略 (1823年经典)
 *   H2  — Warnsdorff + 角落优先平局打破 (改进版)
 *
 * 特点:
 *   - 非递归: 使用显式栈实现回溯
 *   - 尽量少的回溯: 贪心优先, 仅在死胡同时回溯
 *   - 位棋盘优化: 借鉴五子棋项目的硬件加速位运算
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "types.h"
#include "bitboard.h"
#include "knight.h"
#include "visual.h"

#ifdef _WIN32
#include <windows.h>
static void setup_console() {
    // 设置控制台为UTF-8
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    // 启用ANSI转义序列
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}
#endif

// ============================================================
// 交互模式: 单次求解并显示
// ============================================================
static void interactive_mode(int N, int start_x, int start_y, int show_both) {
    printf("\n  ╔════════════════════════════════════════════════╗\n");
    printf("  ║  骑士周游 (Knight's Tour) — 启发式算法求解   ║\n");
    printf("  ║  棋盘: %d×%d  起点: (%d, %d)                 ║\n",
           N, N, start_x, start_y);
    printf("  ╚════════════════════════════════════════════════╝\n");

    // 预计算走法表 (两个算法共享)
    printf("\n  [1/4] 初始化预计算走法表...\n");
    MoveTable *mt = knight_init(N);

    // 初始化棋盘
    printf("  [2/4] 初始化位棋盘...\n");
    KnightBoard *board_h1b = NULL, *board_h2 = NULL;

    if (show_both <= 1) { // H1b or both
        board_h1b = board_create(N);
        board_reset(board_h1b, start_x, start_y);
    }
    if (show_both >= 1) { // H2 or both
        board_h2 = board_create(N);
        board_reset(board_h2, start_x, start_y);
    }

    // 求解
    printf("  [3/4] 运行算法...\n");
    SolveStats stats_h1b, stats_h2;
    memset(&stats_h1b, 0, sizeof(stats_h1b));
    memset(&stats_h2, 0, sizeof(stats_h2));

    if (board_h1b) {
        printf("    → H1b (Warnsdorff 最少选项)...\n");
        stats_h1b = knight_solve_h1b(board_h1b, mt);
    }
    if (board_h2) {
        printf("    → H2  (Warnsdorff + 角落平局打破)...\n");
        stats_h2 = knight_solve_h2(board_h2, mt);
    }

    // 显示结果
    printf("  [4/4] 显示结果...\n");
    if (show_both == 1 && board_h1b && board_h2) {
        visual_compare(board_h1b, &stats_h1b, board_h2, &stats_h2, N);
    } else if (board_h1b) {
        visual_print_board(board_h1b, &stats_h1b, "H1b - Warnsdorff 最少选项策略");
    } else if (board_h2) {
        visual_print_board(board_h2, &stats_h2, "H2 - Warnsdorff + 角落平局打破");
    }

    // 清理
    if (board_h1b) board_free(board_h1b);
    if (board_h2) board_free(board_h2);
    knight_cleanup(mt);

    printf("\n  完成! 按回车键退出...");
    getchar();
}

// ============================================================
// 批量测试模式
// ============================================================
static void batch_mode(int min_N, int max_N, int step) {
    printf("\n  ╔════════════════════════════════════════════════╗\n");
    printf("  ║  批量基准测试                                  ║\n");
    printf("  ║  N = %d ~ %d (步长 %d)                        ║\n",
           min_N, max_N, step);
    printf("  ╚════════════════════════════════════════════════╝\n");

    visual_batch_benchmark(min_N, max_N, step);

    printf("\n  完成! 按回车键退出...");
    getchar();
}

// ============================================================
// 帮助信息
// ============================================================
static void print_help(const char *prog) {
    printf("  骑士周游 (Knight's Tour) 启发式算法求解器\n\n");
    printf("  用法:\n");
    printf("    %s [选项]\n\n", prog);
    printf("  选项:\n");
    printf("    -n <N>        棋盘大小 (默认: 8, 范围: 5-64)\n");
    printf("    -x <x>        起始列坐标 (默认: 0)\n");
    printf("    -y <y>        起始行坐标 (默认: 0)\n");
    printf("    --h1b          仅运行 H1b (Warnsdorff)\n");
    printf("    --h2           仅运行 H2  (Warnsdorff + 角落)\n");
    printf("    --both         同时运行两个算法并对比 (默认)\n");
    printf("    --batch        批量基准测试模式\n");
    printf("    --min <N>      批量测试最小N (默认: 5)\n");
    printf("    --max <N>      批量测试最大N (默认: 40)\n");
    printf("    --step <N>     批量测试步长 (默认: 5)\n");
    printf("    -h, --help     显示此帮助\n\n");
    printf("  示例:\n");
    printf("    %s -n 8 -x 0 -y 0 --both     # 8x8棋盘, 从(0,0)开始, 对比两个算法\n", prog);
    printf("    %s -n 20 --both                # 20x20棋盘, 对比\n", prog);
    printf("    %s --batch --min 5 --max 40    # 批量测试5到40\n", prog);
}

// ============================================================
// 主函数
// ============================================================
int main(int argc, char *argv[]) {
#ifdef _WIN32
    setup_console();
#endif

    // 默认参数
    int N = 8;
    int start_x = 0;
    int start_y = 0;
    int show_both = 1;   // 0=solo-H1b, 1=both, 2=solo-H2
    int do_batch = 0;
    int batch_min = 5;
    int batch_max = 40;
    int batch_step = 5;

    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_help(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            N = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-x") == 0 && i + 1 < argc) {
            start_x = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-y") == 0 && i + 1 < argc) {
            start_y = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--h1b") == 0) {
            show_both = 0;
        } else if (strcmp(argv[i], "--h2") == 0) {
            show_both = 2;
        } else if (strcmp(argv[i], "--both") == 0) {
            show_both = 1;
        } else if (strcmp(argv[i], "--batch") == 0) {
            do_batch = 1;
        } else if (strcmp(argv[i], "--min") == 0 && i + 1 < argc) {
            batch_min = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--max") == 0 && i + 1 < argc) {
            batch_max = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--step") == 0 && i + 1 < argc) {
            batch_step = atoi(argv[++i]);
        }
    }

    // 验证参数
    if (N < MIN_BOARD_SIZE || N > MAX_BOARD_SIZE) {
        printf("  错误: 棋盘大小必须在 %d 到 %d 之间\n", MIN_BOARD_SIZE, MAX_BOARD_SIZE);
        return 1;
    }
    if (start_x < 0 || start_x >= N || start_y < 0 || start_y >= N) {
        printf("  错误: 起始位置 (%d, %d) 不在棋盘范围内 (0-%d)\n",
               start_x, start_y, N - 1);
        return 1;
    }

    if (do_batch) {
        batch_mode(batch_min, batch_max, batch_step);
    } else {
        interactive_mode(N, start_x, start_y, show_both);
    }

    return 0;
}
