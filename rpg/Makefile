CXX = g++
CXXFLAGS = -Wall -std=c++17 -O2

INC_DIR = C:/Users/user/Downloads/raylib-6.0_win64_mingw-w64/raylib-6.0_win64_mingw-w64/include
LIB_DIR = C:/Users/user/Downloads/raylib-6.0_win64_mingw-w64/raylib-6.0_win64_mingw-w64/lib

CXXFLAGS += -I$(INC_DIR)
LDFLAGS = -L$(LIB_DIR) -mconsole
LDLIBS = -lraylib -lopengl32 -lgdi32 -lwinmm

# 폴더 설정 구조 반영
SRC_DIR = source
OBJ_DIR = obj
BIN_DIR = bin

TARGET = $(BIN_DIR)/RPG_main.exe

# source 폴더 및 그 하위의 모든 폴더에서 .cpp 파일을 찾습니다.
SRCS = $(wildcard $(SRC_DIR)/**/*.cpp) $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

# 하위 폴더 구조를 그대로 obj 안에 만들어주면서 컴파일하기 위한 규칙
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@if not exist "$(dir $@)" mkdir "$(dir $@)"
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN_DIR) $(OBJ_DIR):
	@mkdir $@

clean:
	if exist $(OBJ_DIR) rmdir /S /Q $(OBJ_DIR)
	if exist $(BIN_DIR) rmdir /S /Q $(BIN_DIR)

.PHONY: all clean