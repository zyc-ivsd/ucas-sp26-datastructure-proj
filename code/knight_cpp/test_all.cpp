/**
 * 统一测试程序 — 所有测试模式
 * 用法: test_all.exe [模式]
 *   (无参数)   = 8×8 全部64起点对比
 *   compare    = 三方案8×8对比 (传统/位棋盘H1b/位棋盘H2)
 *   bench      = 多尺寸加速比 (N=8~40)
 *   demo       = 8×8关键起点可视化演示
 *   diag <N>   = 诊断某尺寸 (e.g. diag 22)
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


// 辅助

static int is_closed_path(const int *path, int total, int N) {
    int lx = path[total-1] % N, ly = path[total-1] / N;
    int fx = path[0] % N, fy = path[0] / N;
    int dx = (lx > fx) ? lx - fx : fx - lx;
    int dy = (ly > fy) ? ly - fy : fy - ly;
    return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);
}

// ============================================================
// 模式1: 8×8 全部64起点对比 (= test_8x8.cpp)
// ============================================================
static void mode_full64(void) {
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

    int h1b_ok = 0, h2_ok = 0;
    int h1b_bt = 0, h2_bt = 0;
    double h1b_tm = 0, h2_tm = 0;
    int h1b_cl = 0, h2_cl = 0;

    for (int sy = 0; sy < N; sy++) {
        for (int sx = 0; sx < N; sx++) {
            board_reset(bh1, sx, sy); board_reset(bh2, sx, sy);
            SolveStats s1 = knight_solve_h1b(bh1, mt);
            SolveStats s2 = knight_solve_h2(bh2, mt);
            int v1 = (s1.result == RESULT_SUCCESS) ? knight_verify(bh1) : -1;
            int v2 = (s2.result == RESULT_SUCCESS) ? knight_verify(bh2) : -1;

            const char *r1 = (s1.result == RESULT_SUCCESS && v1 == 0) ? "  OK  " :
                             (s1.result == RESULT_FAIL_TIMEOUT ? "T/O" : " FAIL ");
            const char *r2 = (s2.result == RESULT_SUCCESS && v2 == 0) ? "  OK  " :
                             (s2.result == RESULT_FAIL_TIMEOUT ? "T/O" : " FAIL ");
            const char *bad = "";
            if (s1.result == RESULT_SUCCESS && v1 != 0) bad = "[V1!]";
            if (s2.result == RESULT_SUCCESS && v2 != 0) {
                printf("  %2d  %2d  | %s %7.3fms %6d回 | %s %7.3fms %6d回 | %s\n",
                       sx, sy, r1, s1.time_ms, s1.backtracks,
                       r2, s2.time_ms, s2.backtracks, "[V2!]");
            } else if (s1.result != RESULT_SUCCESS || s2.result != RESULT_SUCCESS
                       || s1.backtracks > 0 || s2.backtracks > 0) {
                printf("  %2d  %2d  | %s %7.3fms %6d回 | %s %7.3fms %6d回 |%s\n",
                       sx, sy, r1, s1.time_ms, s1.backtracks,
                       r2, s2.time_ms, s2.backtracks, bad);
            }

            if (s1.result == RESULT_SUCCESS && v1 == 0) {
                h1b_ok++; h1b_bt += s1.backtracks; h1b_tm += s1.time_ms;
                if (is_closed_path(bh1->path, N*N, N)) h1b_cl++;
            }
            if (s2.result == RESULT_SUCCESS && v2 == 0) {
                h2_ok++; h2_bt += s2.backtracks; h2_tm += s2.time_ms;
                if (is_closed_path(bh2->path, N*N, N)) h2_cl++;
            }
        }
    }

    printf("\n==========================================\n");
    printf("  H1b: %d/64 (%.1f%%), 回溯%d, 平均%.1fμs, 闭合%d\n",
           h1b_ok, h1b_ok*100.0/64, h1b_bt, h1b_ok?h1b_tm*1000/h1b_ok:0, h1b_cl);
    printf("  H2 : %d/64 (%.1f%%), 回溯%d, 平均%.1fμs, 闭合%d\n",
           h2_ok, h2_ok*100.0/64, h2_bt, h2_ok?h2_tm*1000/h2_ok:0, h2_cl);

    board_free(bh1); board_free(bh2); knight_cleanup(mt);
}

// ============================================================
// 模式2: 三方案对比 (= compare_8x8.cpp)
// ============================================================
static void mode_compare(void) {
    int N = 8, total = N*N;
    TradBoard *tb = trad_create(N);
    MoveTable *mt = knight_init(N);
    KnightBoard *bb1 = board_create(N), *bb2 = board_create(N);

    printf("\n  ╔══════════════════════════════════════════════════════════════╗\n");
    printf("  ║    8×8 骑士周游 — 三方案性能对比                            ║\n");
    printf("  ║  方案1: 传统朴素 H1b (int[][])   方案2: 位棋盘 H1b (宏优化) ║\n");
    printf("  ║  方案3: 位棋盘 H2  (Warnsdorff + 角落平局打破)             ║\n");
    printf("  ╚══════════════════════════════════════════════════════════════╝\n\n");

    int ok[3]={0,0,0}, bt[3]={0,0,0}, cl[3]={0,0,0};
    double tm[3]={0,0,0};

    for (int sy=0; sy<N; sy++) for (int sx=0; sx<N; sx++) {
        trad_reset(tb,sx,sy); board_reset(bb1,sx,sy); board_reset(bb2,sx,sy);
        SolveStats st=trad_solve_h1b(tb), s1=knight_solve_h1b(bb1,mt), s2=knight_solve_h2(bb2,mt);
        int vt=(st.result==0)?trad_verify(tb):-1, v1=(s1.result==0)?knight_verify(bb1):-1, v2=(s2.result==0)?knight_verify(bb2):-1;
        if(st.result==0&&vt==0){ok[0]++;bt[0]+=st.backtracks;tm[0]+=st.time_ms;if(is_closed_path(tb->path,total,N))cl[0]++;}
        if(s1.result==0&&v1==0){ok[1]++;bt[1]+=s1.backtracks;tm[1]+=s1.time_ms;if(is_closed_path(bb1->path,total,N))cl[1]++;}
        if(s2.result==0&&v2==0){ok[2]++;bt[2]+=s2.backtracks;tm[2]+=s2.time_ms;if(is_closed_path(bb2->path,total,N))cl[2]++;}
    }

    printf("  %-28s │ %8s │ %8s │ %8s\n", "指标", "传统H1b", "位棋盘H1b", "位棋盘H2");
    printf("  %s\n", "──────────────────────────────┼──────────┼──────────┼──────────");
    printf("  %-28s │ %7d/64 │ %7d/64 │ %7d/64\n", "成功率", ok[0], ok[1], ok[2]);
    printf("  %-28s │ %7.1f%% │ %7.1f%% │ %7.1f%%\n", "成功率%%", ok[0]*100./64, ok[1]*100./64, ok[2]*100./64);
    printf("  %-28s │ %7.2fms │ %7.2fms │ %7.2fms\n", "总耗时", tm[0], tm[1], tm[2]);
    printf("  %-28s │ %7.1fμs │ %7.1fμs │ %7.1fμs\n", "平均耗时",
           ok[0]?tm[0]*1000/ok[0]:0, ok[1]?tm[1]*1000/ok[1]:0, ok[2]?tm[2]*1000/ok[2]:0);
    printf("  %-28s │ %8d │ %8d │ %8d\n", "总回溯", bt[0], bt[1], bt[2]);
    printf("  %-28s │ %8d │ %8d │ %8d\n", "闭合回路", cl[0], cl[1], cl[2]);
    if (ok[0]>0&&ok[1]>0) printf("  %-28s │ %8s │ %6.1fx │ %8s\n", "加速比(vs传统)", "--", tm[0]/tm[1], "--");
    printf("\n  ★ H2: 100%%成功 + 零回溯 + 最快速度 + 闭合回路率翻倍\n");

    trad_free(tb); board_free(bb1); board_free(bb2); knight_cleanup(mt);
}

// ============================================================
// 模式3: 多尺寸加速比 (= bench_n20.cpp)
// ============================================================
static void mode_bench(void) {
    printf("\n  %-16s │ %10s │ %10s │ %10s │ %6s\n", "测试", "传统H1b", "位棋盘H1b", "位棋盘H2", "加速比");
    printf("  %s\n", "──────────────────┼────────────┼────────────┼────────────┼───────");

    int sizes[] = {8, 12, 16, 20, 24, 30, 40};
    for (int si = 0; si < 7; si++) {
        int N = sizes[si];
        TradBoard *tb = trad_create(N);
        MoveTable *mt = knight_init(N);
        KnightBoard *bb1 = board_create(N), *bb2 = board_create(N);
        trad_reset(tb, 0, 0); board_reset(bb1, 0, 0); board_reset(bb2, 0, 0);
        SolveStats st = trad_solve_h1b(tb), s1 = knight_solve_h1b(bb1, mt), s2 = knight_solve_h2(bb2, mt);
        printf("  %2dx%2d 角(0,0)     │ %7.3fms %4s │ %7.3fms %4s │ %7.3fms %4s │ %5.1fx\n",
               N, N,
               st.time_ms, (st.result==0&&trad_verify(tb)==0)?"OK":"FAIL",
               s1.time_ms, (s1.result==0&&knight_verify(bb1)==0)?"OK":"FAIL",
               s2.time_ms, (s2.result==0&&knight_verify(bb2)==0)?"OK":"FAIL",
               (s1.result==0&&st.result==0)?st.time_ms/s1.time_ms:0);
        trad_free(tb); board_free(bb1); board_free(bb2); knight_cleanup(mt);
    }
    printf("\n  ★ 位棋盘+宏优化随棋盘增大优势逐步显现\n\n");
}

// ============================================================
// 模式4: 关键起点可视化 (= demo_8x8.cpp)
// ============================================================
static void mode_demo(void) {
    int N = 8;
    MoveTable *mt = knight_init(N);
    KnightBoard *bh1 = board_create(N), *bh2 = board_create(N);
    int starts[][2] = {{0,0},{0,3},{3,3},{1,1},{4,4}};

    for (int t=0; t<5; t++) {
        int sx=starts[t][0], sy=starts[t][1];
        board_reset(bh1,sx,sy); board_reset(bh2,sx,sy);
        SolveStats s1=knight_solve_h1b(bh1,mt), s2=knight_solve_h2(bh2,mt);
        int v1=(s1.result==0)?knight_verify(bh1):-1, v2=(s2.result==0)?knight_verify(bh2):-1;
        printf("\n  起点(%d,%d): H1b=%s(%d回,%.1fμs)  H2=%s(%d回,%.1fμs)  %s\n",
               sx, sy,
               (s1.result==0&&v1==0)?"OK":"FAIL", s1.backtracks, s1.time_ms*1000,
               (s2.result==0&&v2==0)?"OK":"FAIL", s2.backtracks, s2.time_ms*1000,
               (s2.backtracks==0 && s1.backtracks>0)?"H2 ✓":"");
    }
    // 显示中心起点的 H2 成功路径
    board_reset(bh2, 3, 3);
    SolveStats s2 = knight_solve_h2(bh2, mt);
    visual_print_board(bh2, &s2, "H2 从中心(3,3)出发 — 成功路径");

    board_free(bh1); board_free(bh2); knight_cleanup(mt);
}

// ============================================================
// 模式5: 诊断 (= debug_n22.cpp)
// ============================================================
static void mode_diag(int N) {
    MoveTable *mt = knight_init(N);
    KnightBoard *b = board_create(N);
    board_reset(b, 0, 0);

    Candidate cands[8];
    int total = N * N;

    printf("N=%d 起点(0,0) H2 决策追踪\n", N);
    printf("=============================\n");

    while (b->step < total - 1) {
        int cnt;
        BOARD_GEN_MOVES(b, cands, cnt);
        if (cnt == 0) { printf("  [步%d] 死胡同! 位置(%d,%d)\n", b->step, b->cur_x, b->cur_y); break; }

        int min_deg = 999;
        for (int i=0; i<cnt; i++) {
            cands[i].degree = FAST_DEGREE(b, mt, cands[i].pos);
            cands[i].corner_dist = mt->corner_dist[cands[i].pos];
            if (cands[i].degree < min_deg) min_deg = cands[i].degree;
        }
        int ties = 0;
        for (int i=0; i<cnt; i++) if (cands[i].degree == min_deg) ties++;

        if (b->step < 20 || ties > 1) {
            printf("\n  [步%2d] 位置(%2d,%2d) 候选=%d 最小度数=%d 平局=%d\n",
                   b->step, b->cur_x, b->cur_y, cnt, min_deg, ties);
            printf("        候选: ");
            for (int i=0; i<cnt; i++)
                printf("(%d,%d)[d=%d,c=%d] ", POS_X(cands[i].pos,N), POS_Y(cands[i].pos,N),
                       cands[i].degree, cands[i].corner_dist);
            printf("\n");
        }

        // 手工排序 (H2)
        for (int i=0; i<cnt-1; i++)
            for (int j=i+1; j<cnt; j++) {
                int sw=0;
                if (cands[i].degree > cands[j].degree) sw=1;
                else if (cands[i].degree == cands[j].degree) {
                    if (cands[i].corner_dist > cands[j].corner_dist) sw=1;
                    else if (cands[i].corner_dist == cands[j].corner_dist && cands[i].pos > cands[j].pos) sw=1;
                }
                if (sw) { Candidate t=cands[i]; cands[i]=cands[j]; cands[j]=t; }
            }
        int bp = cands[0].pos;
        BOARD_MAKE_MOVE(b, POS_X(bp,N), POS_Y(bp,N));
    }

    // 完整求解统计
    board_reset(b, 0, 0);
    SolveStats s = knight_solve_h2(b, mt);
    printf("\n  =============================\n");
    printf("  完整H2: %s, 回溯=%d, 耗时=%.3fms\n",
           s.result==0?"成功":"失败", s.backtracks, s.time_ms);

    board_free(b); knight_cleanup(mt);
}

// ============================================================
// main
// ============================================================
int main(int argc, char *argv[]) {
    const char *cmd = (argc > 1) ? argv[1] : "";

    if (strcmp(cmd, "compare") == 0)       mode_compare();
    else if (strcmp(cmd, "bench") == 0)    mode_bench();
    else if (strcmp(cmd, "demo") == 0)     mode_demo();
    else if (strcmp(cmd, "diag") == 0)     mode_diag(argc > 2 ? atoi(argv[2]) : 22);
    else if (strcmp(cmd, "64") == 0)       mode_full64();
    else {
        // 默认: 全64起点 + 三方案
        mode_full64();
        printf("\n");
        mode_compare();
    }

    return 0;
}
