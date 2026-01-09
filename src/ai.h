// ai.h (修改部分)
#ifndef AMAZONS_AI_H
#define AMAZONS_AI_H

#include <string>
#include <vector>
#include "jsoncpp/json.h"  

// 棋盘常量
const int GRIDSIZE = 8;
const int OBSTACLE = 2;
const int GRID_BLACK = 1;
const int GRID_WHITE = -1;

// 走法结构体
struct Move {
    int x0, y0, x1, y1, x2, y2;
    Move(int x0=0, int y0=0, int x1=0, int y1=0, int x2=0, int y2=0);
    bool operator==(const Move& other) const;
    bool isValid() const;  // 判断是否是有效走法（非认输）
};

// 游戏状态类
class GameState {
private:
    int grid[GRIDSIZE][GRIDSIZE];
    int currentPlayer;
    
public:
    GameState();
    GameState(const int board[GRIDSIZE][GRIDSIZE], int player);
    GameState(const GameState& other);
    
    // 获取棋盘状态
    const int* operator[](int index) const { return grid[index]; }
    int getCurrentPlayer() const { return currentPlayer; }
    
    // 游戏逻辑
    std::vector<Move> getLegalMoves() const;
    void doMove(const Move& move);
    bool isTerminal() const;
    int getResult() const;
    
    // 工具函数
    void copyFrom(const int board[GRIDSIZE][GRIDSIZE], int player);
};

// AI主类
class AmazonsAI {
private:
    int currBotColor;  // 我方颜色（1为黑，-1为白）
    int gridInfo[GRIDSIZE][GRIDSIZE];  // 当前棋盘状态
    
public:
    // 构造函数和设置
    AmazonsAI(int color = GRID_BLACK);
    void setColor(int color);
    void setBoard(const int board[GRIDSIZE][GRIDSIZE]);
    
    // 主要接口函数
    std::string processJson(const std::string& jsonInput);
    Move think(const GameState& state, int timeLimit = 900);
    
    // 运行模式
    void runConsoleMode();
    void runGuiMode(const std::string& jsonFile);  // 新增：GUI模式
    
    // 获取当前状态
    const int (*getBoard() const)[GRIDSIZE] { return gridInfo; }
    int getColor() const { return currBotColor; }
    bool procStep(int x0, int y0, int x1, int y1, int x2, int y2, int color, bool check_only);
    
    // 新增：获取最后一次输出
    std::string getLastOutput() const { return lastOutput; }
    
    // 新增：更新棋盘从JSON字符串（不处理整个历史）
    bool updateFromJsonString(const std::string& jsonStr);
    void initBoard();
private:
    // 内部辅助函数
    void updateBoardFromHistory(const std::string& jsonStr);
    
    // MCTS相关（保持私有）
    Move mctsSearch(const GameState& rootState, int maxTimeMs);
    double monteCarloSimulation(GameState state);
    
    // 新增：存储最后一次输出
    std::string lastOutput;
    
    // 新增：解析JSON文件
    std::string aireadJsonFile(const std::string& filename);
    
};

#endif // AMAZONS_AI_H