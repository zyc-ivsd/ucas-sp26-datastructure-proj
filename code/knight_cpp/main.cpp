/**
 * 骑士周游 (Knight's Tour) — 传统H1b vs 位棋盘H2 对比
 *
 * 方案1: 传统二维数组 + H1b (Warnsdorff), 教材标准实现
 * 方案2: 位棋盘 + MoveTable + H2 (Warnsdorff+角落平局打破)
 *
 * 参考:
 *   严蔚敏《数据结构》2.4④ 马踏棋盘
 *   Paris (2003) Heuristic Strategies for the Knight Tour Problem
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "bitboard.h"
#include "knight.h"
#include "traditional.h"
#include "visual.h"

#ifdef _WIN32
#include <windows.h>
static void setup_console() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}
#endif

// ============================================================
// 交互模式: 单起点对比
// ============================================================
static void interactive_mode(int N, int start_x, int start_y) {
    printf("\n  ╔════════════════════════════════════════════════╗\n");
    printf("  ║  骑士周游 — 传统H1b vs 位棋盘H2              ║\n");
    printf("  ║  棋盘: %d×%d  起点: (%d, %d)                 ║\n",
           N, N, start_x, start_y);
    printf("  ╚════════════════════════════════════════════════╝\n");

    // 方案1: 传统 H1b
    printf("\n  [1/4] 运行传统 H1b (Warnsdorff)...\n");
    TradBoard *tb = trad_create(N);
    trad_reset(tb, start_x, start_y);
    SolveStats st = trad_solve_h1b(tb);
    int vt = (st.result == RESULT_SUCCESS) ? trad_verify(tb) : -1;

    // 方案2: 位棋盘 H2
    printf("  [2/4] 运行位棋盘 H2 (Warnsdorff+角落平局打破)...\n");
    MoveTable *mt = knight_init(N);
    KnightBoard *bb = board_create(N);
    board_reset(bb, start_x, start_y);
    SolveStats sb = knight_solve_h2(bb, mt);

    // 显示结果
    printf("  [3/4] 传统 H1b 结果:\n");
    if (st.result == RESULT_SUCCESS && vt == 0) {
        visual_print_trad(tb, &st, "传统 H1b (Warnsdorff)");
    } else {
        printf("    传统H1b: %s (验证:%s) 回溯=%d 耗时=%.3fms\n",
               st.result == RESULT_SUCCESS ? "声称成功" : "失败",
               vt == 0 ? "通过" : "失败",
               st.backtracks, st.time_ms);
    }

    printf("\n  [4/4] 位棋盘 H2 结果:\n");
    visual_print_board(bb, &sb, "位棋盘 H2 (Warnsdorff+角落平局打破)");

    // 统计对比
    visual_compare_summary(&st, &sb, N);

    // 清理
    trad_free(tb);
    board_free(bb);
    knight_cleanup(mt);

    printf("\n  完成! 按回车键退出...");
    getchar();
}

// ============================================================
// 批量测试模式
// ============================================================
static void batch_mode(int min_N, int max_N, int step) {
    printf("\n  ╔════════════════════════════════════════════════╗\n");
    printf("  ║  批量基准测试 — 传统H1b vs 位棋盘H2           ║\n");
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
    printf("  骑士周游 (Knight's Tour) — 传统H1b vs 位棋盘H2\n\n");
    printf("  用法:\n");
    printf("    %s [选项]\n\n", prog);
    printf("  选项:\n");
    printf("    -n <N>        棋盘大小 (默认: 8, 范围: 5-64)\n");
    printf("    -x <x>        起始列坐标 (默认: 0)\n");
    printf("    -y <y>        起始行坐标 (默认: 0)\n");
    printf("    --batch        批量基准测试模式\n");
    printf("    --min <N>      批量测试最小N (默认: 5)\n");
    printf("    --max <N>      批量测试最大N (默认: 40)\n");
    printf("    --step <N>     批量测试步长 (默认: 5)\n");
    printf("    -h, --help     显示此帮助\n\n");
    printf("  示例:\n");
    printf("    %s -n 8 -x 0 -y 0       # 8×8棋盘, (0,0)起点, 对比两方案\n", prog);
    printf("    %s --batch --min 5 --max 40  # 批量测试\n", prog);
}

// ============================================================
// 主函数
// ============================================================
int main(int argc, char *argv[]) {
#ifdef _WIN32
    setup_console();
#endif

    int N = 8;
    int start_x = 0;
    int start_y = 0;
    int do_batch = 0;
    int batch_min = 5;
    int batch_max = 40;
    int batch_step = 5;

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
        interactive_mode(N, start_x, start_y);
    }

    return 0;
}
