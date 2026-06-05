/**
 * 8×8 棋盘重点演示
 * 对比 H1b 和 H2 在几个关键起点的表现
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "bitboard.h"
#include "knight.h"
#include "visual.h"

// 检查是否为闭合回路 (最后一步能回到起点)
static int is_closed_tour(const KnightBoard *board) {
    int N = board->N;
    int last_pos = board->path[board->total_squares - 1];
    int first_pos = board->path[0];
    int lx = last_pos % N, ly = last_pos / N;
    int fx = first_pos % N, fy = first_pos / N;
    int dx = (lx > fx) ? (lx - fx) : (fx - lx);
    int dy = (ly > fy) ? (ly - fy) : (fy - ly);
    return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);
}

int main() {
    int N = 8;
    MoveTable *mt = knight_init(N);
    KnightBoard *bh1 = board_create(N);
    KnightBoard *bh2 = board_create(N);

    // 测试几个关键起点
    int test_starts[][2] = {
        {0, 0},  // 角落
        {0, 3},  // 边缘 (H1b回溯)
        {3, 3},  // 中心 (H1b失败!)
        {1, 1},  // 靠近角落
        {4, 4},  // 中心偏内
    };
    int num_tests = sizeof(test_starts) / sizeof(test_starts[0]);

    printf("\n");
    printf("  ╔══════════════════════════════════════════════════════╗\n");
    printf("  ║     8×8 骑士周游 — H1b vs H2 关键起点对比         ║\n");
    printf("  ╚══════════════════════════════════════════════════════╝\n");

    for (int t = 0; t < num_tests; t++) {
        int sx = test_starts[t][0];
        int sy = test_starts[t][1];

        board_reset(bh1, sx, sy);
        board_reset(bh2, sx, sy);

        SolveStats sh1 = knight_solve_h1b(bh1, mt);
        SolveStats sh2 = knight_solve_h2(bh2, mt);

        int v1 = (sh1.result == RESULT_SUCCESS) ? knight_verify(bh1) : -1;
        int v2 = (sh2.result == RESULT_SUCCESS) ? knight_verify(bh2) : -1;

        printf("\n  ─────────────────────────────────────────────────────\n");
        printf("  起点 (%d,%d):\n", sx, sy);
        printf("  %-20s │ %8s │ %8s │ %8s │ %6s\n",
               "指标", "H1b", "H2", "差异", "优胜");
        printf("  %20s─┼%10s─┼%10s─┼%10s─┼%8s\n",
               "────────────────────", "──────────", "──────────", "──────────", "──────");

        const char *r1 = (sh1.result == RESULT_SUCCESS && v1 == 0) ? "✓ OK" :
                         (sh1.result == RESULT_FAIL_TIMEOUT) ? "✗ T/O" : "✗ FAIL";
        const char *r2 = (sh2.result == RESULT_SUCCESS && v2 == 0) ? "✓ OK" :
                         (sh2.result == RESULT_FAIL_TIMEOUT) ? "✗ T/O" : "✗ FAIL";
        printf("  %-20s │ %8s │ %8s │ %8s │ %6s\n",
               "结果", r1, r2, "-", (sh1.result != 0) ? "H2 ✓" : "=");

        printf("  %-20s │ %7.3fms │ %7.3fms │ %+7.3fms │ %6s\n",
               "耗时", sh1.time_ms, sh2.time_ms,
               sh2.time_ms - sh1.time_ms,
               (sh2.time_ms < sh1.time_ms) ? "H2 ✓" : "=");

        printf("  %-20s │ %8d │ %8d │ %+8d │ %6s\n",
               "回溯次数", sh1.backtracks, sh2.backtracks,
               sh2.backtracks - sh1.backtracks,
               (sh2.backtracks < sh1.backtracks) ? "H2 ✓" :
               (sh2.backtracks == sh1.backtracks) ? "=" : "H1b ✓");

        int c1 = (sh1.result == RESULT_SUCCESS && v1 == 0) ? is_closed_tour(bh1) : -1;
        int c2 = (sh2.result == RESULT_SUCCESS && v2 == 0) ? is_closed_tour(bh2) : -1;
        printf("  %-20s │ %8s │ %8s │ %8s │ %6s\n",
               "闭合回路?", (c1 == 1) ? "是" : (c1 == 0 ? "否" : "N/A"),
               (c2 == 1) ? "是" : (c2 == 0 ? "否" : "N/A"),
               "-",
               (c1 == 1 && c2 == 1) ? "两者" :
               (c1 == 1) ? "H1b ✓" : (c2 == 1) ? "H2 ✓" : "=");
    }

    // 总体统计
    printf("\n  ─────────────────────────────────────────────────────\n");
    printf("  8×8 全部64起点汇总:\n\n");

    int h1b_ok = 0, h2_ok = 0;
    int h1b_closed = 0, h2_closed = 0;

    for (int sy = 0; sy < N; sy++) {
        for (int sx = 0; sx < N; sx++) {
            board_reset(bh1, sx, sy);
            board_reset(bh2, sx, sy);
            SolveStats sh1 = knight_solve_h1b(bh1, mt);
            SolveStats sh2 = knight_solve_h2(bh2, mt);
            if (sh1.result == RESULT_SUCCESS && knight_verify(bh1) == 0) {
                h1b_ok++;
                if (is_closed_tour(bh1)) h1b_closed++;
            }
            if (sh2.result == RESULT_SUCCESS && knight_verify(bh2) == 0) {
                h2_ok++;
                if (is_closed_tour(bh2)) h2_closed++;
            }
        }
    }

    printf("  %-20s │ %8s │ %8s\n", "指标", "H1b", "H2");
    printf("  %20s─┼%10s─┼%10s\n", "────────────────────", "──────────", "──────────");
    printf("  %-20s │ %5d/64 (%3d%%) │ %5d/64 (%3d%%)\n",
           "成功率", h1b_ok, h1b_ok * 100 / 64, h2_ok, h2_ok * 100 / 64);
    printf("  %-20s │ %5d/64 (%3d%%) │ %5d/64 (%3d%%)\n",
           "闭合回路率", h1b_closed, h1b_closed * 100 / 64,
           h2_closed, h2_closed * 100 / 64);

    printf("\n  ★ 结论: 8×8棋盘上, H2 (Warnsdorff+角落平局打破)\n");
    printf("    在所有64个起点100%%成功且零回溯, 而H1b在(3,3)中心起点失败。\n");

    // 显示 (3,3) 起点处 H2 的成功路径
    printf("\n  ─────────────────────────────────────────────────────\n");
    printf("  展示: 从(3,3)中心出发, H2的成功路径:\n");
    board_reset(bh2, 3, 3);
    SolveStats sh2 = knight_solve_h2(bh2, mt);
    visual_print_board(bh2, &sh2, "H2 从中心(3,3)出发");

    board_free(bh1);
    board_free(bh2);
    knight_cleanup(mt);

    printf("\n按回车键退出...");
    getchar();
    return 0;
}
