/**
 * 统一测试程序 — 传统H1b vs 位棋盘H2 三组实验
 * 用法: test_all.exe [模式]
 *   (无参数) = 三组实验全部运行
 *   demo      = 实验一: 8×8 (0,0)和中心点 两方案可视化对比
 *   full64    = 实验二: 8×8 全64起点对比
 *   scale     = 实验三: N=8~64 中心起点 回溯与成功率对比
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "bitboard.h"
#include "knight.h"
#include "traditional.h"
#include "visual.h"
#include "timer.h"


// 辅助: 判断闭合回路
static int is_closed_path(const int *path, int total, int N) {
    int lx = path[total-1] % N, ly = path[total-1] / N;
    int fx = path[0] % N, fy = path[0] / N;
    int dx = (lx > fx) ? lx - fx : fx - lx;
    int dy = (ly > fy) ? ly - fy : fy - ly;
    return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);
}

// ============================================================
// 辅助函数: 运行单个起点的两方案对比
// ============================================================
static void run_one_point(int N, int sx, int sy, int show_board,
                          SolveStats *out_trad, SolveStats *out_bb) {
    TradBoard *tb = trad_create(N);
    MoveTable *mt = knight_init(N);
    KnightBoard *bb = board_create(N);

    trad_reset(tb, sx, sy);
    board_reset(bb, sx, sy);

    SolveStats st = trad_solve_h1b(tb);
    SolveStats sb = knight_solve_h2(bb, mt);

    int vt = (st.result == RESULT_SUCCESS) ? trad_verify(tb) : -1;
    int vb = (sb.result == RESULT_SUCCESS) ? knight_verify(bb) : -1;

    if (show_board) {
        printf("\n  ── 起点 (%d,%d) ──\n", sx, sy);
        printf("  传统H1b: %s  回溯=%d  耗时=%.3fms  闭合=%s\n",
               (st.result==RESULT_SUCCESS && vt==0) ? "✓ OK" : "✗ FAIL",
               st.backtracks, st.time_ms,
               (st.result==RESULT_SUCCESS && vt==0 && is_closed_path(tb->path,N*N,N))?"是":"否");
        printf("  位棋盘H2: %s  回溯=%d  耗时=%.3fms  闭合=%s\n",
               (sb.result==RESULT_SUCCESS && vb==0) ? "✓ OK" : "✗ FAIL",
               sb.backtracks, sb.time_ms,
               (sb.result==RESULT_SUCCESS && vb==0 && is_closed_path(bb->path,N*N,N))?"是":"否");

        if (sb.result == RESULT_SUCCESS && vb == 0)
            visual_print_board(bb, &sb, "位棋盘 H2");
    }

    if (out_trad) *out_trad = st;
    if (out_bb) *out_bb = sb;

    trad_free(tb);
    board_free(bb);
    knight_cleanup(mt);
}

// ============================================================
// 实验一: 8×8 (0,0) 和 中心点 可视化对比
// ============================================================
static void mode_demo(int cx, int cy) {
    int N = 8;
    int center_x = N/2, center_y = N/2;

    printf("\n  ╔══════════════════════════════════════════════╗\n");
    printf("  ║  实验一: 8×8 两起点可视化对比                ║\n");
    printf("  ║  传统H1b vs 位棋盘H2                         ║\n");
    printf("  ╚══════════════════════════════════════════════╝\n");

    // 起点1: 用户指定或默认(0,0)
    printf("\n  ▸▸ 起点1: (%d,%d) 角落\n", cx, cy);
    run_one_point(N, cx, cy, 1, NULL, NULL);

    // 起点2: 中心
    printf("\n  ▸▸ 起点2: (%d,%d) 中心\n", center_x, center_y);
    run_one_point(N, center_x, center_y, 1, NULL, NULL);
}

// ============================================================
// 实验二: 8×8 全64起点对比
// ============================================================
static void mode_full64(void) {
    int N = 8;

    printf("\n  ╔══════════════════════════════════════════════╗\n");
    printf("  ║  实验二: 8×8 全64起点 — 传统H1b vs 位棋盘H2 ║\n");
    printf("  ╚══════════════════════════════════════════════╝\n\n");

    int trad_ok = 0, bb_ok = 0, trad_bt = 0, bb_bt = 0;
    double trad_tm = 0, bb_tm = 0;
    int trad_cl = 0, bb_cl = 0;

    MoveTable *mt = knight_init(N);
    KnightBoard *bb = board_create(N);

    printf("  %-4s %-4s │ %-8s %-8s %-6s │ %-8s %-8s %-6s\n",
           "sx", "sy", "H1b", "耗时ms", "回溯", "H2", "耗时ms", "回溯");
    printf("  %s\n", "────┼──────────────────────────┼──────────────────────────");

    for (int sy = 0; sy < N; sy++) {
        for (int sx = 0; sx < N; sx++) {
            TradBoard *tb = trad_create(N);
            trad_reset(tb, sx, sy);
            board_reset(bb, sx, sy);

            SolveStats st = trad_solve_h1b(tb);
            SolveStats sb = knight_solve_h2(bb, mt);

            int vt = (st.result == RESULT_SUCCESS) ? trad_verify(tb) : -1;
            int vb = (sb.result == RESULT_SUCCESS) ? knight_verify(bb) : -1;

            int t_ok = (st.result == RESULT_SUCCESS && vt == 0);
            int b_ok = (sb.result == RESULT_SUCCESS && vb == 0);

            // 仅打印有异常的行
            if (!t_ok || !b_ok || st.backtracks > 0 || sb.backtracks > 0) {
                printf("   %2d  %2d │ %s %7.3f %4d回 │ %s %7.3f %4d回\n",
                       sx, sy,
                       t_ok ? "   OK   " : "  FAIL  ", st.time_ms, st.backtracks,
                       b_ok ? "   OK   " : "  FAIL  ", sb.time_ms, sb.backtracks);
            }

            if (t_ok) { trad_ok++; trad_bt += st.backtracks; trad_tm += st.time_ms;
                if (is_closed_path(tb->path, N*N, N)) trad_cl++; }
            if (b_ok) { bb_ok++; bb_bt += sb.backtracks; bb_tm += sb.time_ms;
                if (is_closed_path(bb->path, N*N, N)) bb_cl++; }

            trad_free(tb);
        }
    }
    board_free(bb); knight_cleanup(mt);

    printf("\n  ══════════════════════════════════════════════\n");
    printf("  传统H1b: %d/64 (%.1f%%), 回溯=%d, 耗时=%.3fms, 闭合=%d\n",
           trad_ok, trad_ok*100.0/64, trad_bt, trad_tm, trad_cl);
    printf("  位棋盘H2: %d/64 (%.1f%%), 回溯=%d, 耗时=%.3fms, 闭合=%d\n",
           bb_ok, bb_ok*100.0/64, bb_bt, bb_tm, bb_cl);
    if (bb_tm > 0 && trad_tm > 0)
        printf("  加速比: %.1f×\n", trad_tm / bb_tm);
}

// ============================================================
// 实验三: N=8~64 全棋盘测试 成功率/回溯/耗时
// ============================================================
static void mode_scale(void) {
    printf("\n  ╔══════════════════════════════════════════════╗\n");
    printf("  ║  实验三: N=8~64 全棋盘测试                   ║\n");
    printf("  ║  传统H1b vs 位棋盘H2  成功率/回溯/耗时       ║\n");
    printf("  ╚══════════════════════════════════════════════╝\n\n");

    printf("  %-6s │ %5s │ %10s │ %10s │ %8s │ %8s │ %8s │ %8s\n",
           "N", "测试", "H1b成功", "H2成功", "H1b回", "H2回", "H1b总ms", "H2总ms");
    printf("  %s\n", "───────┼───────┼────────────┼────────────┼──────────┼──────────┼──────────┼──────────");

    int sizes[] = {8, 10, 12, 14, 16, 20, 24, 28, 32, 40, 48, 56, 64};
    for (int si = 0; si < 13; si++) {
        int N = sizes[si];
        int total = N * N;
        // 小棋盘全测, 大棋盘均匀抽样以控制时间
        int test_n = (N <= 16) ? total : 256;
        int step_n = (N <= 16) ? 1 : (N + 15) / 16; // 16×16 grid

        MoveTable *mt = knight_init(N);
        KnightBoard *bb = board_create(N);

        int t_ok = 0, b_ok = 0, t_bt = 0, b_bt = 0;
        double t_tm = 0, b_tm = 0;
        int tested = 0;

        for (int sy = 0; sy < N; sy += step_n) {
            for (int sx = 0; sx < N; sx += step_n) {
                if (tested >= test_n) break;
                int rx = (N <= 16) ? sx : (sx < N ? sx : N-1);
                int ry = (N <= 16) ? sy : (sy < N ? sy : N-1);
                if (rx >= N || ry >= N) continue;

                TradBoard *tb = trad_create(N);
                trad_reset(tb, rx, ry);
                board_reset(bb, rx, ry);

                SolveStats st = trad_solve_h1b(tb);
                SolveStats sb = knight_solve_h2(bb, mt);

                int vt = (st.result == RESULT_SUCCESS) ? trad_verify(tb) : -1;
                int vb = (sb.result == RESULT_SUCCESS) ? knight_verify(bb) : -1;

                if (st.result == RESULT_SUCCESS && vt == 0) {
                    t_ok++; t_bt += st.backtracks; t_tm += st.time_ms;
                }
                if (sb.result == RESULT_SUCCESS && vb == 0) {
                    b_ok++; b_bt += sb.backtracks; b_tm += sb.time_ms;
                }
                tested++;
                trad_free(tb);
            }
        }
        board_free(bb); knight_cleanup(mt);

        printf("  %3d×%2d │ %5d │ %5d/%-5d │ %5d/%-5d │ %7.1f │ %7.1f │ %7.2f │ %7.2f\n",
               N, N, tested,
               t_ok, tested, b_ok, tested,
               t_ok > 0 ? (double)t_bt/t_ok : 0,
               b_ok > 0 ? (double)b_bt/b_ok : 0,
               t_tm, b_tm);
    }
    printf("\n  ★ 全棋盘测试: N≤16 全测, N>16 均匀采样256点 (16×16网格)\n");
}

// ============================================================
// main
// ============================================================
int main(int argc, char *argv[]) {
    const char *cmd = (argc > 1) ? argv[1] : "";

    if (strcmp(cmd, "demo") == 0) {
        int cx = (argc > 2) ? atoi(argv[2]) : 0;
        int cy = (argc > 3) ? atoi(argv[3]) : 0;
        mode_demo(cx, cy);
    } else if (strcmp(cmd, "full64") == 0) {
        mode_full64();
    } else if (strcmp(cmd, "scale") == 0) {
        mode_scale();
    } else {
        // 默认: 三组实验全部运行
        printf("\n  传统H1b vs 位棋盘H2 — 三组实验\n");
        printf("  ========================================\n");

        printf("\n  >>> 实验一: 8×8 (0,0)和中心点 可视化对比\n");
        mode_demo(0, 0);

        printf("\n\n  >>> 实验二: 8×8 全64起点对比\n");
        mode_full64();

        printf("\n\n  >>> 实验三: N=8~64 全棋盘 成功率/回溯/耗时\n");
        mode_scale();

        printf("\n\n  全部实验完成!\n");
    }

    return 0;
}
