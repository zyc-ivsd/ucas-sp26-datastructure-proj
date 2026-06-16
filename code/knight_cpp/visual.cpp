#include "visual.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ============================================================
// ANSI颜色码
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
#define ANSI_CYAN    "\x1b[36m"
#define ANSI_MAGENTA "\x1b[35m"

static const char *heat_colors[] = {
    "\x1b[38;5;21m",  "\x1b[38;5;27m",  "\x1b[38;5;33m",
    "\x1b[38;5;39m",  "\x1b[38;5;45m",  "\x1b[38;5;49m",
    "\x1b[38;5;47m",  "\x1b[38;5;83m",  "\x1b[38;5;118m",
    "\x1b[38;5;154m", "\x1b[38;5;190m", "\x1b[38;5;226m",
    "\x1b[38;5;220m", "\x1b[38;5;214m", "\x1b[38;5;208m",
    "\x1b[38;5;202m", "\x1b[38;5;196m"
};
#define HEAT_LEVELS 17

static const char* get_heat_color(int step, int total) {
    if (total <= 1) return ANSI_RESET;
    int idx = (step * (HEAT_LEVELS - 1)) / (total - 1);
    if (idx < 0) idx = 0;
    if (idx >= HEAT_LEVELS) idx = HEAT_LEVELS - 1;
    return heat_colors[idx];
}

// ============================================================
// 打印位棋盘
// ============================================================
void visual_print_board(const KnightBoard *board, const SolveStats *stats,
                        const char *title) {
    ANSI_ENABLE();
    int N = board->N;
    int total = board->total_squares;

    printf("\n");
    printf(ANSI_BOLD "  ╔══ %s ══╗" ANSI_RESET "\n", title);

    if (stats->result == RESULT_SUCCESS) {
        int verify = knight_verify(board);
        if (verify == 0) {
            printf(ANSI_GREEN "  ★ 成功! 步数: %d, 耗时: %.3f ms, 回溯: %d (已通过验证)" ANSI_RESET "\n",
                   stats->path_length, stats->time_ms, stats->backtracks);
        } else {
            printf(ANSI_RED "  ★ 声称成功但验证失败! (错误码=%d)" ANSI_RESET "\n", verify);
        }
    } else if (stats->result == RESULT_FAIL_TIMEOUT) {
        printf(ANSI_YELLOW "  ⏱ 回溯超限! 到达步数: %d/%d, 回溯: %d, 耗时: %.3f ms" ANSI_RESET "\n",
               stats->path_length, total, stats->backtracks, stats->time_ms);
    } else {
        printf(ANSI_RED "  ✗ 失败! 到达步数: %d/%d, 耗时: %.3f ms" ANSI_RESET "\n",
               stats->path_length, total, stats->time_ms);
    }

    // 仅小棋盘显示完整棋面
    if (N <= 10) {
        printf("\n    ");
        for (int x = 0; x < N; x++) printf(ANSI_BOLD "%3d " ANSI_RESET, x);
        printf("\n   ┌");
        for (int x = 0; x < N; x++) { printf("───"); if (x < N-1) printf("┬"); }
        printf("┐\n");

        for (int y = 0; y < N; y++) {
            printf(ANSI_BOLD "%2d " ANSI_RESET "│", y);
            for (int x = 0; x < N; x++) {
                int step = board->step_at[y * N + x];
                if (step == 0) printf(ANSI_BOLD ANSI_MAGENTA " S " ANSI_RESET);
                else if (step > 0) printf("%s%3d" ANSI_RESET, get_heat_color(step, total), step);
                else printf(" · ");
                if (x < N-1) printf("│");
            }
            printf("│\n");
            if (y < N-1) {
                printf("   ├");
                for (int x = 0; x < N; x++) { printf("───"); if (x < N-1) printf("┼"); }
                printf("┤\n");
            }
        }
        printf("   └");
        for (int x = 0; x < N; x++) { printf("───"); if (x < N-1) printf("┴"); }
        printf("┘\n");
        printf(ANSI_BOLD "\n  图例: " ANSI_RESET);
        printf(ANSI_MAGENTA "S=起点" ANSI_RESET "  ");
        printf("%s蓝=早期" ANSI_RESET " → %s绿=中期" ANSI_RESET " → %s红=晚期" ANSI_RESET "\n",
               heat_colors[0], heat_colors[HEAT_LEVELS/2], heat_colors[HEAT_LEVELS-1]);
    }
}

// ============================================================
// 打印传统棋盘
// ============================================================
void visual_print_trad(const TradBoard *tb, const SolveStats *stats,
                       const char *title) {
    ANSI_ENABLE();
    int N = tb->N;
    int total = tb->total_squares;

    printf("\n");
    printf(ANSI_BOLD "  ╔══ %s ══╗" ANSI_RESET "\n", title);

    if (stats->result == RESULT_SUCCESS) {
        int verify = trad_verify(tb);
        if (verify == 0) {
            printf(ANSI_GREEN "  ★ 成功! 步数: %d, 耗时: %.3f ms, 回溯: %d (已通过验证)" ANSI_RESET "\n",
                   stats->path_length, stats->time_ms, stats->backtracks);
        } else {
            printf(ANSI_RED "  ★ 声称成功但验证失败! (错误码=%d)" ANSI_RESET "\n", verify);
        }
    } else if (stats->result == RESULT_FAIL_TIMEOUT) {
        printf(ANSI_YELLOW "  ⏱ 回溯超限! 到达步数: %d/%d, 回溯: %d, 耗时: %.3f ms" ANSI_RESET "\n",
               stats->path_length, total, stats->backtracks, stats->time_ms);
    } else {
        printf(ANSI_RED "  ✗ 失败! 到达步数: %d/%d, 耗时: %.3f ms" ANSI_RESET "\n",
               stats->path_length, total, stats->time_ms);
    }

    // 仅小棋盘显示完整棋面
    if (N <= 10) {
        trad_print_board(tb);
    }
}

// ============================================================
// 传统H1b vs 位棋盘H2 统计对比
// ============================================================
void visual_compare_summary(const SolveStats *st_trad,
                            const SolveStats *st_bb, int N) {
    ANSI_ENABLE();

    printf(ANSI_BOLD "\n  ╔══ 对比统计 (N=%d) ══╗\n" ANSI_RESET, N);
    printf("  ║  %-20s │ %10s │ %10s  ║\n", "指标", "传统H1b", "位棋盘H2");
    printf("  ║  %-20s─┼─%10s─┼─%10s  ║\n", "────────────────────", "──────────", "──────────");

    const char *r1 = (st_trad->result == RESULT_SUCCESS) ?
        ANSI_GREEN "✓ 成功" ANSI_RESET : ANSI_RED "✗ 失败" ANSI_RESET;
    const char *r2 = (st_bb->result == RESULT_SUCCESS) ?
        ANSI_GREEN "✓ 成功" ANSI_RESET : ANSI_RED "✗ 失败" ANSI_RESET;
    printf("  ║  结果                  │ %24s │ %24s  ║\n", r1, r2);
    printf("  ║  路径长度              │ %10d │ %10d  ║\n",
           st_trad->path_length, st_bb->path_length);
    printf("  ║  求解时间 (ms)         │ %10.3f │ %10.3f  ║\n",
           st_trad->time_ms, st_bb->time_ms);
    printf("  ║  回溯次数              │ %10d │ %10d  ║\n",
           st_trad->backtracks, st_bb->backtracks);
    printf("  ║  访问节点数            │ %10lld │ %10lld  ║\n",
           st_trad->nodes_visited, st_bb->nodes_visited);

    if (st_trad->time_ms > 0 && st_bb->time_ms > 0) {
        printf("  ║  加速比                │ %10s │ %8.1f×  ║\n",
               "--", st_trad->time_ms / st_bb->time_ms);
    }

    printf(ANSI_BOLD "  ╚══════════════════════════════════════════════════════╝\n" ANSI_RESET);

    // 分析
    printf(ANSI_BOLD "\n  📊 分析: " ANSI_RESET);
    if (st_trad->result == RESULT_SUCCESS && st_bb->result == RESULT_SUCCESS) {
        if (st_bb->backtracks < st_trad->backtracks)
            printf(ANSI_GREEN "H2 回溯更少 (%.0f%%), 更鲁棒" ANSI_RESET,
                   100.0*(st_trad->backtracks - st_bb->backtracks)/st_trad->backtracks);
        if (st_bb->time_ms < st_trad->time_ms)
            printf(ANSI_GREEN " | H2 快 %.1f×" ANSI_RESET, st_trad->time_ms/st_bb->time_ms);
    } else if (st_bb->result == RESULT_SUCCESS && st_trad->result != RESULT_SUCCESS) {
        printf(ANSI_GREEN "H2 成功而 H1b 失败 — H2 显著优于 H1b" ANSI_RESET);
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
    printf("  ║ %4s │ %10s │ %10s │ %8s │ %6s  ║\n",
           "N", "传统H1b", "位棋盘H2", "H1b回溯", "H2回溯");
    printf("  ║ %4s─┼─%10s─┼─%10s─┼─%8s─┼─%6s  ║\n",
           "────", "──────────", "──────────", "────────", "──────");

    for (int N = min_N; N <= max_N; N += step) {
        TradBoard *tb = trad_create(N);
        MoveTable *mt = knight_init(N);
        KnightBoard *bb = board_create(N);

        trad_reset(tb, 0, 0);
        board_reset(bb, 0, 0);

        SolveStats st = trad_solve_h1b(tb);
        SolveStats sb = knight_solve_h2(bb, mt);

        int vt = (st.result == RESULT_SUCCESS) ? trad_verify(tb) : -1;
        const char *r1 = (st.result == RESULT_SUCCESS && vt == 0) ?
            ANSI_GREEN "  ✓  " ANSI_RESET :
            (st.result == RESULT_FAIL_TIMEOUT ? ANSI_YELLOW "  ⏱  " ANSI_RESET : ANSI_RED "  ✗  " ANSI_RESET);
        printf("  ║ %4d │ %s %7.1fms │ %7.1fms │ %8d │ %6d  ║\n",
               N, r1, st.time_ms, sb.time_ms, st.backtracks, sb.backtracks);

        trad_free(tb);
        board_free(bb);
        knight_cleanup(mt);
    }

    printf(ANSI_BOLD "  ╚══════════════════════════════════════════════════════╝\n" ANSI_RESET);
}
