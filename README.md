# ucas-sp26-datastructure-proj

UCAS 2026 春数据结构大作业 —— 马踏棋盘与 AVL 树

## 仓库结构

- `code/knight_cpp/`：马踏棋盘 C++ 实现（位棋盘 + 启发式算法）
- `code/knight_tour_neuron/`：马踏棋盘 C/Python 神经元风格实现
- `code/avl-tree/`：AVL 平衡二叉树 C 实现
- `ppt/`：存放课件汇报 PPT 文件

---

## 马踏棋盘（Knight's Tour）— `code/knight_cpp/`

### 项目简介

基于严蔚敏《数据结构》教材 2.4④ 节"马踏棋盘"习题，采用 C++17 实现了完整的骑士周游求解系统，包含两种棋盘数据结构与两种启发式算法的正交组合，支持交互式求解、批量基准测试和多方案性能对比。

**参考文献：**
- Paris, L. *Heuristic Strategies for the Knight Tour Problem.* The University of Mississippi, 2003.
- 严蔚敏, 吴伟民.《数据结构（C语言版）》. 清华大学出版社.

### 数据结构

| 方案 | 核心结构 | 设计与特点 |
|------|---------|-----------|
| **传统棋盘** (`traditional.h/cpp`) | `int board[N][N]` 二维数组 | 与教材描述一致；显式栈管理回溯状态；适合教学演示 |
| **位棋盘** (`bitboard.h/cpp`) | `uint64_t visited_rows[N]` 行位图 | 每行一个 64 位整数，访问/清除/检查均为 $O(1)$ 位运算；无分支边界检查 |
| **预计算走法表** (`types.h`—`MoveTable`) | 邻居预拆分为 `(row, mask)` 二元组 | 消除热路径中 `%` 和 `/` 运算；角距离预计算供 H2 使用 |

**核心类型定义：**

```
KnightBoard  — 位棋盘（visited_rows + path + step_at + 坐标状态）
MoveTable    — 预计算邻居掩码/行号/角距离
TradBoard    — 传统二维数组棋盘 + 显式回溯栈
```

### 算法

| 算法 | 策略 | 关键特征 |
|------|------|---------|
| **纯回溯法** (`trad_solve`) | 严格按 `HTry1/HTry2` 方向顺序 DFS | 教材原始算法，无启发式剪枝；$N \leq 6$ 可解，$N = 8$ 极慢 |
| **H1b** (`knight_solve_h1b`) | Warnsdorff 最少选项策略（1823） | 贪心选度数最小的候选，平局时按位置索引；非递归显式栈；绝大多数起点一次成功 |
| **H2** (`knight_solve_h2`) | Warnsdorff + 角落优先平局打破 | 度数相同时选角距离最近的方格；**8×8 全 64 起点 100% 成功率**；回溯次数降低 ~70%，闭合回路率翻倍 |

所有算法采用非递归（显式栈）实现，避免递归深度限制和函数调用开销。

### 关键创新点

1. **预拆分邻居数据（MoveTable）：** 将每个位置的邻居预存为 `(row, mask)` 对，运行时的度数计算（`FAST_DEGREE`）完全消除 `%` 和 `/` 运算，每条邻居检查仅需一次按位与。
2. **宏展开热路径：** `BOARD_GEN_MOVES` 将 8 方向走法生成直接展开为内联代码，消除循环开销和方向数组间接寻址。
3. **硬件位运算加速：** 适配 GCC `__builtin_ctzll`/`__builtin_popcountll` 和 MSVC `_BitScanForward64`/`__popcnt64`，位操作映射到单周期 CPU 指令。
4. **分支外提优化：** H1b/H2 的差异（是否计算角距离）在候选评估循环外部分支判定，消除循环内条件判断。
5. **跨平台高精度计时：** Windows `QueryPerformanceCounter` / Linux `clock_gettime`，精度达微秒级。
6. **系统化对比框架：** 传统 H1b vs 位棋盘 H1b vs 位棋盘 H2 三方案在统一测试平台下公平对比，含 64 起点全覆盖、多尺度棋盘基准和失败案例分析。

### 如何运行

#### 环境要求

- **编译器：** g++（MinGW/MSYS2 或 Linux），支持 C++17
- **构建工具：** make
- **操作系统：** Windows / Linux

#### 编译

```bash
cd code/knight_cpp
make          # 编译生成 knight_tour.exe
```

#### 运行

```bash
# 交互模式：8×8 棋盘，从 (0,0) 出发，对比 H1b 和 H2
make run
# 或手动指定参数
./knight_tour.exe -n 8 -x 0 -y 0 --both

# 仅运行 H1b
./knight_tour.exe -n 8 -x 0 -y 0 --h1b

# 仅运行 H2
./knight_tour.exe -n 8 -x 3 -y 3 --h2

# 批量基准测试（N=5~40，步长 5）
./knight_tour.exe --batch --min 5 --max 40 --step 5

# 测试更多尺寸
./knight_tour.exe --batch --min 5 --max 50 --step 1
```

#### 测试程序（test_all.cpp）

```bash
# 手动编译测试程序
g++ -O3 -std=c++17 -o test_all.exe test_all.cpp bitboard.cpp knight.cpp traditional.cpp visual.cpp

# 五种测试模式
./test_all.exe            # 默认：64 起点对比 + 三方案对比
./test_all.exe compare    # 三方案（传统H1b / 位棋盘H1b / 位棋盘H2）8×8 对比
./test_all.exe bench      # 多尺寸加速比（N=8,12,16,20,24,30,40）
./test_all.exe demo       # 关键起点可视化演示
./test_all.exe diag 22    # 诊断 N=22 时 H2 的决策过程
```

#### 命令行参数

| 参数 | 说明 | 默认值 |
|------|------|--------|
| `-n <N>` | 棋盘大小 (5--64) | 8 |
| `-x <x>` | 起始列坐标 | 0 |
| `-y <y>` | 起始行坐标 | 0 |
| `--h1b` | 仅运行 H1b 算法 | — |
| `--h2` | 仅运行 H2 算法 | — |
| `--both` | 同时运行并对比两个算法 | 默认 |
| `--batch` | 批量基准测试模式 | — |
| `--min <N>` | 批量测试起始 N | 5 |
| `--max <N>` | 批量测试终止 N | 40 |
| `--step <N>` | 批量测试步长 | 5 |
| `-h, --help` | 显示帮助信息 | — |

#### 实验报告

详见 [`code/knight_cpp/report.pdf`](code/knight_cpp/report.pdf)（23 页完整实验报告，含数据结构设计、算法推导、优化技术分析、五组实验对比）。

### 性能概览

| 指标 | 传统 H1b | 位棋盘 H1b | 位棋盘 H2 |
|------|---------|-----------|----------|
| 8×8 成功率 | 64/64 (100%) | 62/64 (96.9%) | **64/64 (100%)** |
| 平均耗时（8×8, μs） | 5--8 | 2.5--4.5 | **1.5--3.0** |
| 闭合回路率（8×8） | 28--34% | 31--39% | **55--70%** |
| 加速比（vs 传统） | 1.0× | 2.0--3.0× | **3.0--5.0×** |

---

## AVL 树 — `code/avl-tree/`

详见 [`code/avl-tree/README.md`](code/avl-tree/README.md)。

## 马踏棋盘（神经元风格）— `code/knight_tour_neuron/`

详见 [`code/knight_tour_neuron/readme.md`](code/knight_tour_neuron/readme.md)。
