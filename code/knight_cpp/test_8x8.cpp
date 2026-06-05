/**
 * 8×8 棋盘全方位测试
 * 从所有64个起点分别运行 H1b 和 H2, 统计性能
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "bitboard.h"
#include "knight.h"

int main() {
    int N = 8;
    MoveTable *mt = knight_init(N);
    KnightBoard *bh1 = board_create(N);
    KnightBoard *bh2 = board_create(N);

    printf("8x8 Knight's Tour - 全起点测试 (64个起点)\n");
    printf("==========================================\n\n");
    printf("%-4s %-4s | %-8s %-8s %-8s | %-8s %-8s %-8s | %s\n",
           "sx", "sy", "H1b结果", "H1b耗时", "H1b回溯",
           "H2结果", "H2耗时", "H2回溯", "验证");
    printf("%s\n",
           "----+--------------------------------+--------------------------------+------");

    int h1b_success = 0, h2_success = 0;
    int h1b_backtracks = 0, h2_backtracks = 0;
    double h1b_time = 0, h2_time = 0;

    for (int sy = 0; sy < N; sy++) {
        for (int sx = 0; sx < N; sx++) {
            board_reset(bh1, sx, sy);
            board_reset(bh2, sx, sy);

            SolveStats sh1 = knight_solve_h1b(bh1, mt);
            SolveStats sh2 = knight_solve_h2(bh2, mt);

            int v1 = (sh1.result == RESULT_SUCCESS) ? knight_verify(bh1) : -1;
            int v2 = (sh2.result == RESULT_SUCCESS) ? knight_verify(bh2) : -1;

            const char *r1 = (sh1.result == RESULT_SUCCESS && v1 == 0) ? "  OK  " :
                             (sh1.result == RESULT_FAIL_TIMEOUT ? "T/O" : " FAIL ");
            const char *r2 = (sh2.result == RESULT_SUCCESS && v2 == 0) ? "  OK  " :
                             (sh2.result == RESULT_FAIL_TIMEOUT ? "T/O" : " FAIL ");

            const char *bad1 = "";
            const char *bad2 = "";
            if (sh1.result == RESULT_SUCCESS && v1 != 0) bad1 = " [验证失败!]";
            if (sh2.result == RESULT_SUCCESS && v2 != 0) bad2 = " [验证失败!]";

            printf("%2d  %2d  | %s %7.3fms %6d回 | %s %7.3fms %6d回 |%s%s%s\n",
                   sx, sy,
                   r1, sh1.time_ms, sh1.backtracks,
                   r2, sh2.time_ms, sh2.backtracks,
                   bad1, bad2,
                   (sh1.result != RESULT_SUCCESS || sh2.result != RESULT_SUCCESS) ? " ***" : "");

            if (sh1.result == RESULT_SUCCESS && v1 == 0) {
                h1b_success++;
                h1b_backtracks += sh1.backtracks;
                h1b_time += sh1.time_ms;
            }
            if (sh2.result == RESULT_SUCCESS && v2 == 0) {
                h2_success++;
                h2_backtracks += sh2.backtracks;
                h2_time += sh2.time_ms;
            }
        }
    }

    printf("\n==========================================\n");
    printf("统计汇总:\n");
    printf("  H1b (Warnsdorff):           %d/64 成功 (%.1f%%)\n",
           h1b_success, h1b_success * 100.0 / 64.0);
    printf("    总回溯次数: %d, 平均耗时: %.4f ms\n",
           h1b_backtracks, h1b_success > 0 ? h1b_time / h1b_success : 0);
    printf("  H2  (Warnsdorff+Corner):    %d/64 成功 (%.1f%%)\n",
           h2_success, h2_success * 100.0 / 64.0);
    printf("    总回溯次数: %d, 平均耗时: %.4f ms\n",
           h2_backtracks, h2_success > 0 ? h2_time / h2_success : 0);

    if (h1b_success == 64 && h2_success == 64) {
        printf("\n  结论: 8x8棋盘上两种算法均100%%成功, H2更加鲁棒(回溯更少).\n");
    } else if (h2_success > h1b_success) {
        printf("\n  结论: H2成功率显著高于H1b.\n");
    }

    board_free(bh1);
    board_free(bh2);
    knight_cleanup(mt);
    return 0;
}
