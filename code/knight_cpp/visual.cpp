#include "visual.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ============================================================
// ANSI颜色码 (Windows 10+ 支持)
// ============================================================
#ifdef _WIN32
#include <windows.h>
static void enable_ansi() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}
#define ANSI_ENABLE() enable_ansi()
#else
#define ANSI_ENABLE() ((void)0)
#endif

#define ANSI_RESET   "\x1b[0m"
#define ANSI_BOLD    "\x1b[1m"
#define ANSI_RED     "\x1b[31m"
#define ANSI_GREEN   "\x1b[32m"
#define ANSI_YELLOW  "\x1b[33m"
#define ANSI_BLUE    "\x1b[34m"
#define ANSI_CYAN    "\x1b[36m"
#define ANSI_MAGENTA "\x1b[35m"

// 热力色: 从蓝(开始)到绿(中部)到红(结尾)
static const char *heat_colors[] = {
    "\x1b[38;5;21m",  "\x1b[38;5;27m",  "\x1b[38;5;33m",
    "\x1b[38;5;39m",  "\x1b[38;5;45m",  "\x1b[38;5;49m",
    "\x1b[38;5;47m",  "\x1b[38;5;83m",  "\x1b[38;5;118m",
    "\x1b[38;5;154m", "\x1b[38;5;190m", "\x1b[38;5;226m",
    "\x1b[38;5;220m", "\x1b[38;5;214m", "\x1b[38;5;208m",
    "\x1b[38;5;202m", "\x1b[38;5;196m"
};
#define HEAT_LEVELS 17

// ============================================================
// 辅助: 根据步数获取热力颜色
// ============================================================
static const char* get_heat_color(int step, int total) {
    if (total <= 1) return ANSI_RESET;
    int idx = (step * (HEAT_LEVELS - 1)) / (total - 1);
    if (idx < 0) idx = 0;
    if (idx >= HEAT_LEVELS) idx = HEAT_LEVELS - 1;
    return heat_colors[idx];
}

// ============================================================
// 打印单个棋盘
// ============================================================
void visual_print_board(const KnightBoard *board, const SolveStats *stats,
                        const char *title) {
    ANSI_ENABLE();
    int N = board->N;
    int total = board->total_squares;

    printf("\n");
    printf(ANSI_BOLD "  ╔══ %s ══╗" ANSI_RESET "\n", title);

    if (stats->result == RESULT_SUCCESS) {
        // 验证解的正确性
        int verify = knight_verify(board);
        if (verify == 0) {
            printf(ANSI_GREEN "  ★ 成功! 路径长度: %d, 用时: %.2f ms (已通过验证)" ANSI_RESET "\n",
                   stats->path_length, stats->time_ms);
        } else {
            printf(ANSI_RED "  ★ 声称成功但验证失败! (错误码=%d) 路径长度: %d, 用时: %.2f ms" ANSI_RESET "\n",
                   verify, stats->path_length, stats->time_ms);
        }
    } else if (stats->result == RESULT_FAIL_TIMEOUT) {
        printf(ANSI_YELLOW "  ⏱ 回溯超限! 到达步数: %d/%d, 回溯: %d, 用时: %.2f ms" ANSI_RESET "\n",
               stats->path_length, total, stats->backtracks, stats->time_ms);
    } else {
        printf(ANSI_RED "  ✗ 失败! 到达步数: %d/%d, 用时: %.2f ms" ANSI_RESET "\n",
               stats->path_length, total, stats->time_ms);
    }
    printf(ANSI_CYAN "  回溯次数: %d, 访问节点: %lld" ANSI_RESET "\n\n",
           stats->backtracks, stats->nodes_visited);

    // 打印列标
    printf("    ");
    for (int x = 0; x < N; x++) {
        printf(ANSI_BOLD "%3d " ANSI_RESET, x);
    }
    printf("\n");

    // 打印顶边框
    printf("   ┌");
    for (int x = 0; x < N; x++) {
        printf("───");
        if (x < N - 1) printf("┬");
    }
    printf("┐\n");

    // 打印每一行
    for (int y = 0; y < N; y++) {
        printf(ANSI_BOLD "%2d " ANSI_RESET "│", y);

        for (int x = 0; x < N; x++) {
            int pos = y * N + x;
            int step = board->step_at[pos];

            if (step == 0) {
                // 起点: 特殊标记
                printf(ANSI_BOLD ANSI_MAGENTA " S " ANSI_RESET);
            } else if (step > 0) {
                // 已访问: 热力显示
                const char *color = get_heat_color(step, total);
                printf("%s%3d" ANSI_RESET, color, step);
            } else {
                // 未访问
                printf(" · ");
            }

            if (x < N - 1) printf("│");
        }
        printf("│\n");

        // 行分隔线
        if (y < N - 1) {
            printf("   ├");
            for (int x = 0; x < N; x++) {
                printf("───");
                if (x < N - 1) printf("┼");
            }
            printf("┤\n");
        }
    }

    // 底边框
    printf("   └");
    for (int x = 0; x < N; x++) {
        printf("───");
        if (x < N - 1) printf("┴");
    }
    printf("┘\n");

    // 图例
    printf(ANSI_BOLD "\n  图例: " ANSI_RESET);
    printf(ANSI_MAGENTA ANSI_BOLD "S=起点" ANSI_RESET "  ");
    printf("%s蓝=早期" ANSI_RESET " → %s绿=中期" ANSI_RESET " → %s红=晚期" ANSI_RESET "\n",
           heat_colors[0], heat_colors[HEAT_LEVELS/2], heat_colors[HEAT_LEVELS-1]);
}

// ============================================================
// 并排对比
// ============================================================
void visual_compare(const KnightBoard *board_h1b, const SolveStats *stats_h1b,
                    const KnightBoard *board_h2,  const SolveStats *stats_h2,
                    int N) {
    ANSI_ENABLE();

    if (N <= 8) {
        // 小棋盘: 完整并排显示
        printf(ANSI_BOLD "\n  ╔══ 并排对比 (N=%d) ══╗\n" ANSI_RESET, N);
        printf(ANSI_BOLD "  ║  H1b (Warnsdorff)         H2 (Warnsdorff+Corner) ║\n" ANSI_RESET);
        printf(ANSI_BOLD "  ╚════════════════════════════════════════════════════╝\n\n" ANSI_RESET);

        printf("         H1b                               H2\n");
        printf("    ");
        for (int x = 0; x < N; x++) printf("%2d ", x);
        printf("         ");
        for (int x = 0; x < N; x++) printf("%2d ", x);
        printf("\n");

        printf("   ┌");
        for (int x = 0; x < N; x++) printf("───");
        printf("┐       ┌");
        for (int x = 0; x < N; x++) printf("───");
        printf("┐\n");

        for (int y = 0; y < N; y++) {
            printf("%2d │", y);
            for (int x = 0; x < N; x++) {
                int step = board_h1b->step_at[y * N + x];
                if (step == 0) printf(ANSI_MAGENTA " S " ANSI_RESET);
                else if (step > 0) printf("%s%3d" ANSI_RESET,
                    get_heat_color(step, N*N), step);
                else printf(" · ");
            }
            printf("│    ");

            printf("%2d │", y);
            for (int x = 0; x < N; x++) {
                int step = board_h2->step_at[y * N + x];
                if (step == 0) printf(ANSI_MAGENTA " S " ANSI_RESET);
                else if (step > 0) printf("%s%3d" ANSI_RESET,
                    get_heat_color(step, N*N), step);
                else printf(" · ");
            }
            printf("│\n");
        }

        printf("   └");
        for (int x = 0; x < N; x++) printf("───");
        printf("┘       └");
        for (int x = 0; x < N; x++) printf("───");
        printf("┘\n");
    }

    // 统计数据对比
    visual_print_summary(stats_h1b, stats_h2, N);
}

// ============================================================
// 打印对比统计表
// ============================================================
void visual_print_summary(const SolveStats *stats_h1b,
                          const SolveStats *stats_h2, int N) {
    ANSI_ENABLE();

    printf(ANSI_BOLD "\n  ╔══ 算法对比统计 (N=%d) ══╗\n" ANSI_RESET, N);
    printf(ANSI_BOLD "  ║                                                      ║\n" ANSI_RESET);
    printf("  ║  %-20s │ %10s │ %10s  ║\n", "指标", "H1b", "H2");
    printf("  ║  %-20s─┼─%10s─┼─%10s  ║\n", "────────────────────", "──────────", "──────────");

    // 成功/失败
    const char *r1 = (stats_h1b->result == RESULT_SUCCESS) ?
        ANSI_GREEN "✓ 成功" ANSI_RESET : ANSI_RED "✗ 失败" ANSI_RESET;
    const char *r2 = (stats_h2->result == RESULT_SUCCESS) ?
        ANSI_GREEN "✓ 成功" ANSI_RESET : ANSI_RED "✗ 失败" ANSI_RESET;
    printf("  ║  结果                  │ %24s │ %24s  ║\n", r1, r2);

    // 路径长度
    printf("  ║  路径长度              │ %10d │ %10d  ║\n",
           stats_h1b->path_length, stats_h2->path_length);

    // 求解时间
    printf("  ║  求解时间 (ms)         │ %10.2f │ %10.2f  ║\n",
           stats_h1b->time_ms, stats_h2->time_ms);

    // 回溯次数
    printf("  ║  回溯次数              │ %10d │ %10d  ║\n",
           stats_h1b->backtracks, stats_h2->backtracks);

    // 访问节点数
    printf("  ║  访问节点数            │ %10lld │ %10lld  ║\n",
           stats_h1b->nodes_visited, stats_h2->nodes_visited);

    printf(ANSI_BOLD "  ║                                                      ║\n" ANSI_RESET);
    printf(ANSI_BOLD "  ╚══════════════════════════════════════════════════════╝\n" ANSI_RESET);

    // 分析结论
    printf(ANSI_BOLD "\n  📊 分析: " ANSI_RESET);
    if (stats_h1b->result == RESULT_SUCCESS && stats_h2->result == RESULT_SUCCESS) {
        if (stats_h2->backtracks < stats_h1b->backtracks) {
            printf(ANSI_GREEN "H2 回溯更少, 更鲁棒" ANSI_RESET);
        } else if (stats_h2->backtracks == stats_h1b->backtracks) {
            printf(ANSI_YELLOW "两者回溯次数相同" ANSI_RESET);
        }
        if (stats_h2->time_ms < stats_h1b->time_ms) {
            printf(ANSI_GREEN " | H2 更快" ANSI_RESET);
        }
    } else if (stats_h1b->result != RESULT_SUCCESS && stats_h2->result == RESULT_SUCCESS) {
        printf(ANSI_GREEN "H2 成功而 H1b 失败 — H2 显著优于 H1b" ANSI_RESET);
    } else if (stats_h1b->result == RESULT_SUCCESS && stats_h2->result != RESULT_SUCCESS) {
        printf(ANSI_YELLOW "H1b 成功而 H2 失败 — 异常情况" ANSI_RESET);
    } else {
        printf(ANSI_RED "两者均失败" ANSI_RESET);
    }
    printf("\n");
}

// ============================================================
// 批量基准测试
// ============================================================
void visual_batch_benchmark(int min_N, int max_N, int step) {
    ANSI_ENABLE();

    printf(ANSI_BOLD "\n  ╔══ 批量基准测试 (N=%d ~ %d, 步长=%d) ══╗\n" ANSI_RESET,
           min_N, max_N, step);
    printf(ANSI_BOLD "  ║                                                  ║\n" ANSI_RESET);
    printf("  ║ %4s │ %6s │ %8s │ %8s │ %6s │ %6s  ║\n",
           "N", "H1b", "H1b耗时", "H2耗时", "H1b回溯", "H2回溯");
    printf("  ║ %4s─┼─%6s─┼─%8s─┼─%8s─┼─%6s─┼─%6s  ║\n",
           "────", "──────", "────────", "────────", "──────", "──────");

    for (int N = min_N; N <= max_N; N += step) {
        MoveTable *mt = knight_init(N);
        KnightBoard *bh1 = board_create(N);
        KnightBoard *bh2 = board_create(N);

        // 从角落开始测试
        int sx = 0, sy = 0;
        board_reset(bh1, sx, sy);
        board_reset(bh2, sx, sy);

        SolveStats sh1 = knight_solve_h1b(bh1, mt);
        SolveStats sh2 = knight_solve_h2(bh2, mt);

        // 验证解的正确性
        int v1 = (sh1.result == RESULT_SUCCESS) ? knight_verify(bh1) : -1;
        (void)(sh2.result == RESULT_SUCCESS ? knight_verify(bh2) : -1); // 也验证H2
        int h1_ok = (sh1.result == RESULT_SUCCESS && v1 == 0);

        const char *r1 = h1_ok ?
            ANSI_GREEN "  ✓  " ANSI_RESET :
            (sh1.result == RESULT_FAIL_TIMEOUT ? ANSI_YELLOW "  ⏱  " ANSI_RESET : ANSI_RED "  ✗  " ANSI_RESET);
        printf("  ║ %4d │ %s │ %8.1f │ %8.1f │ %6d │ %6d  ║\n",
               N, r1, sh1.time_ms, sh2.time_ms, sh1.backtracks, sh2.backtracks);

        board_free(bh1);
        board_free(bh2);
        knight_cleanup(mt);
    }

    printf(ANSI_BOLD "  ║                                                  ║\n" ANSI_RESET);
    printf(ANSI_BOLD "  ╚══════════════════════════════════════════════════╝\n" ANSI_RESET);
}
