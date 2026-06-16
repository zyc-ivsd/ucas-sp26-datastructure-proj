# ============================================================
# Knight's Tour — 骑士周游启发式算法
# 编译器: g++ (MinGW/MSYS2)
# ============================================================
CXX      = g++
CXXFLAGS = -Wall -Wextra -O3 -std=c++17
LDFLAGS  =

TARGET   = knight_tour.exe
SOURCES  = main.cpp bitboard.cpp knight.cpp traditional.cpp visual.cpp
OBJECTS  = $(SOURCES:.cpp=.o)

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# 8×8棋盘对比测试
run:
	./$(TARGET) -n 8 -x 0 -y 0 --both

# 小棋盘快速测试
test:
	./$(TARGET) --batch --min 5 --max 20 --step 1

# 完整基准测试
bench:
	./$(TARGET) --batch --min 5 --max 50 --step 1

clean:
	rm -f $(OBJECTS) $(TARGET)

# 依赖关系
main.o: main.cpp types.h bitboard.h knight.h traditional.h visual.h
bitboard.o: bitboard.cpp bitboard.h types.h
knight.o: knight.cpp knight.h types.h bitboard.h
traditional.o: traditional.cpp traditional.h types.h timer.h
visual.o: visual.cpp visual.h types.h knight.h traditional.h
