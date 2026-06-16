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

基于严蔚敏《数据结构》教材 2.4④ 节"马踏棋盘"习题，采用 C++17 实现了两种棋盘数据结构和两种启发式算法的骑士周游求解系统，支持交互式求解和批量基准测试。

**参考文献：**
- Paris, L. *Heuristic Strategies for the Knight Tour Problem.* The University of Mississippi, 2003.
- 严蔚敏, 吴伟民.《数据结构（C语言版）》. 清华大学出版社.

### 两种方案

| 方案 | 数据结构 | 算法 | 特点 |
|------|---------|------|------|
| **传统H1b** (`traditional.h/cpp`) | `int board[N][N]` 二维数组 | H1b: Warnsdorff 最少选项 | 教材标准实现；显式栈回溯；回溯上限 100000 |
| **位棋盘H2** (`bitboard.h/cpp` + `knight.h/cpp`) | `uint64_t visited_rows[N]` + MoveTable 预计算 | H2: Warnsdorff + 角落优先平局打破 | 位运算 + 预拆分消除 % 和 /；回溯上限 5000；**全规模 100% 成功** |

### 关键创新点

1. **预拆分邻居数据（MoveTable）：** 将邻居预存为 `(row, mask)` 对，度数计算完全消除 `%` 和 `/`，每条检查仅一次按位与
2. **宏展开热路径：** `BOARD_GEN_MOVES` 将 8 方向走法生成为内联代码，消除循环和函数调用开销
3. **硬件位运算加速：** 适配 GCC `__builtin_ctzll/popcountll` 和 MSVC intrinsics，映射到单周期 CPU 指令
4. **显式栈非递归回溯：** 消除递归栈帧开销，回溯操作 $O(1)$

### 如何运行

#### 编译

```bash
cd code/knight_cpp
g++ -O3 -std=c++17 -o knight_tour.exe main.cpp bitboard.cpp knight.cpp traditional.cpp visual.cpp
g++ -O3 -std=c++17 -o test_all.exe test_all.cpp bitboard.cpp knight.cpp traditional.cpp visual.cpp
```

#### 主程序

```bash
# 8×8 单起点对比（默认）
./knight_tour.exe -n 8 -x 0 -y 0

# 指定其他起点
./knight_tour.exe -n 8 -x 3 -y 3

# 批量基准测试
./knight_tour.exe --batch --min 5 --max 40 --step 5
```

#### 测试程序（三组实验）

```bash
./test_all.exe              # 运行全部三组实验
./test_all.exe demo 0 0     # 实验一: 8×8 (0,0)和中心点 可视化对比
./test_all.exe full64       # 实验二: 8×8 全64起点对比
./test_all.exe scale        # 实验三: N=8~64 全棋盘 成功率/回溯/耗时
```

#### 命令行参数

| 参数 | 说明 | 默认值 |
|------|------|--------|
| `-n <N>` | 棋盘大小 (5--64) | 8 |
| `-x <x>` | 起始列坐标 | 0 |
| `-y <y>` | 起始行坐标 | 0 |
| `--batch` | 批量基准测试 | — |
| `--min/max/step` | 批量测试范围/步长 | 5/40/5 |
| `-h, --help` | 帮助信息 | — |

#### 实验报告

详见 [`code/knight_cpp/report.pdf`](code/knight_cpp/report.pdf)。

### 性能概览

| 指标 | 传统H1b | 位棋盘H2 |
|------|---------|----------|
| 8×8 成功率 | 64/64 (100%) | 64/64 (100%) |
| 8×8 总回溯 | 24（仅1个起点） | **0** |
| 8×8 闭合回路 | 4/64 (6.3%) | **14/64 (21.9%)** |
| N=64 全棋盘成功率 | 214/256 (83.6%) | **256/256 (100%)** |
| 耗时趋势 | $O(N^2)$ | $O(N^2)$，2--3× 更快 |

---

## AVL 树 — `code/avl-tree/`

详见 [`code/avl-tree/README.md`](code/avl-tree/README.md)。

## 马踏棋盘（神经元风格）— `code/knight_tour_neuron/`

详见 [`code/knight_tour_neuron/readme.md`](code/knight_tour_neuron/readme.md)。
