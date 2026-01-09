#include "ai.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include <random>
#include <fstream>
#include <sstream>

using namespace std;

// 方向数组（8个方向）
const int dx[] = { -1,-1,-1,0,0,1,1,1 };
const int dy[] = { -1,0,1,-1,1,-1,0,1 };

// MCTS参数
const int TIME_LIMIT = 900;
const int MAX_SIMULATIONS = 1000;
const double C_PARAM = 1.4;

// ==================== Move结构体实现 ====================
Move::Move(int x0, int y0, int x1, int y1, int x2, int y2) 
    : x0(x0), y0(y0), x1(x1), y1(y1), x2(x2), y2(y2) {}

bool Move::operator==(const Move& other) const {
    return x0 == other.x0 && y0 == other.y0 &&
           x1 == other.x1 && y1 == other.y1 &&
           x2 == other.x2 && y2 == other.y2;
}

bool Move::isValid() const {
    return x0 >= 0;  // 认输的走法x0为-2
}

// ==================== GameState实现 ====================
GameState::GameState() {
    for (int i = 0; i < GRIDSIZE; i++)
        for (int j = 0; j < GRIDSIZE; j++)
            grid[i][j] = 0;
    currentPlayer = GRID_BLACK;
}

GameState::GameState(const int board[GRIDSIZE][GRIDSIZE], int player) {
    copyFrom(board, player);
}

GameState::GameState(const GameState& other) {
    for (int i = 0; i < GRIDSIZE; i++)
        for (int j = 0; j < GRIDSIZE; j++)
            grid[i][j] = other.grid[i][j];
    currentPlayer = other.currentPlayer;
}

void GameState::copyFrom(const int board[GRIDSIZE][GRIDSIZE], int player) {
    for (int i = 0; i < GRIDSIZE; i++)
        for (int j = 0; j < GRIDSIZE; j++)
            grid[i][j] = board[i][j];
    currentPlayer = player;
}

vector<Move> GameState::getLegalMoves() const {
    vector<Move> moves;
    for (int i = 0; i < GRIDSIZE; ++i) {
        for (int j = 0; j < GRIDSIZE; ++j) {
            if (grid[i][j] != currentPlayer)
                continue;

            for (int k = 0; k < 8; ++k) {
                for (int delta1 = 1; delta1 < GRIDSIZE; delta1++) {
                    int xx = i + dx[k] * delta1;
                    int yy = j + dy[k] * delta1;
                    if (xx < 0 || xx >= GRIDSIZE || yy < 0 || yy >= GRIDSIZE)
                        break;
                    if (grid[xx][yy] != 0)
                        break;
                    
                    for (int l = 0; l < 8; ++l) {
                        for (int delta2 = 1; delta2 < GRIDSIZE; delta2++) {
                            int xxx = xx + dx[l] * delta2;
                            int yyy = yy + dy[l] * delta2;
                            if (xxx < 0 || xxx >= GRIDSIZE || yyy < 0 || yyy >= GRIDSIZE)
                                break;
                            if (grid[xxx][yyy] != 0 && !(i == xxx && j == yyy))
                                break;
                            
                            moves.push_back(Move(i, j, xx, yy, xxx, yyy));
                        }
                    }
                }
            }
        }
    }
    return moves;
}

void GameState::doMove(const Move& move) {
    if (grid[move.x0][move.y0] != currentPlayer) return;
    if (grid[move.x1][move.y1] != 0) return;
    if (grid[move.x2][move.y2] != 0 && !(move.x0 == move.x2 && move.y0 == move.y2)) return;
    
    grid[move.x0][move.y0] = 0;
    grid[move.x1][move.y1] = currentPlayer;
    grid[move.x2][move.y2] = OBSTACLE;
    currentPlayer = -currentPlayer;
}

bool GameState::isTerminal() const {
    vector<Move> moves = getLegalMoves();
    return moves.empty();
}

int GameState::getResult() const {
    vector<Move> moves = getLegalMoves();
    if (moves.empty()) {
        return -currentPlayer; // 对手获胜
    }
    return 0; // 游戏未结束
}

// ==================== MCTS节点结构体 ====================
struct MCTSNode {
    GameState state;
    MCTSNode* parent;
    Move moveFromParent;
    vector<MCTSNode*> children;
    int visitCount;
    double winScore;
    vector<Move> untriedMoves;
    
    MCTSNode(const GameState& gameState, MCTSNode* parentNode = nullptr, const Move& move = Move())
        : state(gameState), parent(parentNode), moveFromParent(move), 
          visitCount(0), winScore(0.0) {
        untriedMoves = state.getLegalMoves();
        std::random_device rd;
        std::mt19937 rng(rd());
        std::shuffle(untriedMoves.begin(), untriedMoves.end(), rng);
    }
    
    ~MCTSNode() {
        for (MCTSNode* child : children) {
            delete child;
        }
    }
    
    MCTSNode* bestChild(double cParam = C_PARAM) {
        MCTSNode* best = nullptr;
        double bestValue = -1e9;
        
        for (MCTSNode* child : children) {
            if (child->visitCount == 0) continue;
            
            double exploit = child->winScore / child->visitCount;
            double explore = cParam * sqrt(log(visitCount) / child->visitCount);
            double uctValue = exploit + explore;
            
            if (uctValue > bestValue) {
                bestValue = uctValue;
                best = child;
            }
        }
        
        return best;
    }
    
    MCTSNode* expand() {
        if (untriedMoves.empty()) return nullptr;
        
        Move move = untriedMoves.back();
        untriedMoves.pop_back();
        
        GameState newState = state;
        newState.doMove(move);
        
        MCTSNode* child = new MCTSNode(newState, this, move);
        children.push_back(child);
        return child;
    }
    
    bool isFullyExpanded() {
        return untriedMoves.empty();
    }
    
    bool isRoot() {
        return parent == nullptr;
    }
};

// ==================== AmazonsAI实现 ====================
AmazonsAI::AmazonsAI(int color) : currBotColor(color) {
    initBoard();
}

void AmazonsAI::setColor(int color) {
    currBotColor = color;
}

void AmazonsAI::setBoard(const int board[GRIDSIZE][GRIDSIZE]) {
    for (int i = 0; i < GRIDSIZE; i++)
        for (int j = 0; j < GRIDSIZE; j++)
            gridInfo[i][j] = board[i][j];
}

void AmazonsAI::initBoard() {
    // 清空棋盘
    for (int i = 0; i < GRIDSIZE; i++)
        for (int j = 0; j < GRIDSIZE; j++)
            gridInfo[i][j] = 0;
    
    // 亚马逊棋初始布局
    gridInfo[0][(GRIDSIZE-1)/3] = gridInfo[(GRIDSIZE - 1) / 3][0] 
               = gridInfo[GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)][0]
               = gridInfo[GRIDSIZE-1][(GRIDSIZE - 1) / 3] = GRID_BLACK;
    gridInfo[0][GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)] = gridInfo[(GRIDSIZE - 1) / 3][GRIDSIZE - 1] 
               = gridInfo[GRIDSIZE - 1 - ((GRIDSIZE - 1) / 3)][GRIDSIZE - 1]
               = gridInfo[GRIDSIZE - 1][GRIDSIZE-1-((GRIDSIZE-1)/3)] = GRID_WHITE;
}

bool AmazonsAI::procStep(int x0, int y0, int x1, int y1, int x2, int y2, int color, bool check_only) {
    // 判断是否在地图内
    auto inMap = [](int x, int y) {
        return x >= 0 && x < GRIDSIZE && y >= 0 && y < GRIDSIZE;
    };
    
    if (!inMap(x0, y0) || !inMap(x1, y1) || !inMap(x2, y2))
        return false;
    if (gridInfo[x0][y0] != color || gridInfo[x1][y1] != 0)
        return false;
    if (gridInfo[x2][y2] != 0 && !(x2 == x0 && y2 == y0))
        return false;
    if (!check_only) {
        gridInfo[x0][y0] = 0;
        gridInfo[x1][y1] = color;
        gridInfo[x2][y2] = OBSTACLE;
    }
    return true;
}

void AmazonsAI::updateBoardFromHistory(const string& jsonStr) {
    Json::Reader reader;
    Json::Value input;
    reader.parse(jsonStr, input);
    
    // 分析自己收到的输入和自己过往的输出，并恢复状态
    int turnID = input["responses"].size();
    
    for (int i = 0; i < turnID; i++) {
        // 对方走法
        int x0 = input["requests"][i]["x0"].asInt();
        int y0 = input["requests"][i]["y0"].asInt();
        int x1 = input["requests"][i]["x1"].asInt();
        int y1 = input["requests"][i]["y1"].asInt();
        int x2 = input["requests"][i]["x2"].asInt();
        int y2 = input["requests"][i]["y2"].asInt();
        if (x0 >= 0)
            procStep(x0, y0, x1, y1, x2, y2, -currBotColor, false);
        
        // 我方走法
        x0 = input["responses"][i]["x0"].asInt();
        y0 = input["responses"][i]["y0"].asInt();
        x1 = input["responses"][i]["x1"].asInt();
        y1 = input["responses"][i]["y1"].asInt();
        x2 = input["responses"][i]["x2"].asInt();
        y2 = input["responses"][i]["y2"].asInt();
        if (x0 >= 0)
            procStep(x0, y0, x1, y1, x2, y2, currBotColor, false);
    }
    
    // 当前回合的对方走法
    int x0 = input["requests"][turnID]["x0"].asInt();
    int y0 = input["requests"][turnID]["y0"].asInt();
    int x1 = input["requests"][turnID]["x1"].asInt();
    int y1 = input["requests"][turnID]["y1"].asInt();
    int x2 = input["requests"][turnID]["x2"].asInt();
    int y2 = input["requests"][turnID]["y2"].asInt();
    if (x0 >= 0) {
        procStep(x0, y0, x1, y1, x2, y2, -currBotColor, false);
    } 
}

bool AmazonsAI::updateFromJsonString(const std::string& jsonStr) {
    // 只更新最后一次bot走法，而不是整个历史
    Json::Reader reader;
    Json::Value input;
    if (!reader.parse(jsonStr, input)) {
        return false;
    }
    
    // 获取最后一条回应
    if (!input.isMember("response")) {
        return false;  // 没有response字段
    }
    
    Json::Value response = input["response"];
    
    int x0 = response["x0"].asInt();
    int y0 = response["y0"].asInt();
    int x1 = response["x1"].asInt();
    int y1 = response["y1"].asInt();
    int x2 = response["x2"].asInt();
    int y2 = response["y2"].asInt();    

    
    // 执行走法
    return procStep(x0, y0, x1, y1, x2, y2, currBotColor, false);
}

Move AmazonsAI::think(const GameState& state, int timeLimit) {
    // 直接调用MCTS搜索
    return mctsSearch(state, timeLimit);
}

string AmazonsAI::processJson(const string& jsonInput) {
    // 设置随机种子
    srand(time(0));
    
    // 更新棋盘状态
    updateBoardFromHistory(jsonInput);
    
    // 创建当前游戏状态
    GameState currentState(gridInfo, currBotColor);
    
    // 使用MCTS选择最佳走法
    Move bestMove = mctsSearch(currentState, TIME_LIMIT);
    
    // 输出结果
    Json::Value ret;
    ret["response"]["x0"] = bestMove.x0;
    ret["response"]["y0"] = bestMove.y0;
    ret["response"]["x1"] = bestMove.x1;
    ret["response"]["y1"] = bestMove.y1;
    ret["response"]["x2"] = bestMove.x2;
    ret["response"]["y2"] = bestMove.y2;
    
    // 输出调试信息
    vector<Move> legalMoves = currentState.getLegalMoves();
    ret["debug"]["posCount"] = (int)legalMoves.size();
    ret["debug"]["move"] = "MCTS";
    
    Json::FastWriter writer;
    return writer.write(ret);
}

void AmazonsAI::runConsoleMode() {
    string input;
    while (getline(cin, input)) {
        string output = processJson(input);
        cout << output << endl;
    }
}

void AmazonsAI::runGuiMode(const std::string& jsonFile) {
    // 读取JSON文件内容
    std::string jsonContent = aireadJsonFile(jsonFile);
    if (jsonContent.empty()) {
        lastOutput = "Error: Cannot read JSON file";
        return;
    }
    
    // 处理JSON输入
    lastOutput = processJson(jsonContent);
}

// ==================== 辅助函数实现 ====================
std::string AmazonsAI::aireadJsonFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}



// ==================== MCTS算法实现 ====================
double AmazonsAI::monteCarloSimulation(GameState state) {
    int depth = 0;
    const int MAX_DEPTH = 50;
    
    while (!state.isTerminal() && depth < MAX_DEPTH) {
        vector<Move> moves = state.getLegalMoves();
        if (moves.empty()) break;
        
        // 随机选择一个走法
        Move move = moves[rand() % moves.size()];
        state.doMove(move);
        depth++;
    }
    
    // 返回结果
    int result = state.getResult();
    if (result == currBotColor) return 1.0;
    else if (result == -currBotColor) return 0.0;
    else return 0.5;
}

Move AmazonsAI::mctsSearch(const GameState& rootState, int maxTimeMs) {
    MCTSNode* root = new MCTSNode(rootState);
    clock_t startTime = clock();
    int simulations = 0;
    
    // 首先看看是否需要认输
    if (rootState.getLegalMoves().empty()) {
        delete root;
        return Move(-2, -2, -2, -2, -2, -2); // 认输走法
    }
    
    // MCTS主循环
    while ((clock() - startTime) * 1000 / CLOCKS_PER_SEC < maxTimeMs && 
           simulations < MAX_SIMULATIONS) {
        
        // 1. 选择
        MCTSNode* node = root;
        while (node->isFullyExpanded() && !node->state.isTerminal()) {
            node = node->bestChild();
        }
        
        // 2. 扩展
        if (!node->state.isTerminal()) {
            if (!node->isFullyExpanded()) {
                node = node->expand();
            }
        }
        
        // 3. 模拟
        double simulationResult = monteCarloSimulation(node->state);
        
        // 4. 回溯
        while (node != nullptr) {
            node->visitCount++;
            node->winScore += simulationResult;
            node = node->parent;
        }
        
        simulations++;
    }
    
    // 选择访问次数最多的子节点
    Move bestMove;
    int maxVisits = -1;
    
    for (MCTSNode* child : root->children) {
        if (child->visitCount > maxVisits) {
            maxVisits = child->visitCount;
            bestMove = child->moveFromParent;
        }
    }
    
    // 如果没有找到最佳走法，随机选择一个合法走法
    vector<Move> legalMoves = rootState.getLegalMoves();
    if (!legalMoves.empty() && maxVisits == -1) {
        bestMove = legalMoves[rand() % legalMoves.size()];
    } else if (legalMoves.empty()) {
        bestMove = Move(-2, -2, -2, -2, -2, -2); // 认输走法
    }
    
    delete root;
    return bestMove;
}