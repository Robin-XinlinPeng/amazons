// game.h
#ifndef AMAZONS_GAME_H
#define AMAZONS_GAME_H

#include "ai.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <random>
#include <ctime>
#include <sstream>
#include "jsoncpp/json.h"  
using namespace std;

class AmazonsGame {
private:
    AmazonsAI ai;
    string jsonFilename;
    int userColor;  // 用户颜色 (1: 黑, -1: 白)
    int botColor;   // AI颜色
    
    // 私有辅助方法
    Json::Value readJsonFile();
    bool writeJsonFile(const Json::Value& root);
    string formatOutput(const Json::Value& output, const int (*board)[GRIDSIZE]);
    
public:
    AmazonsGame();
    
    // 新增：重置游戏状态
    void resetGame();
    
    // 设置玩家颜色 (userColor: 1=黑, -1=白)
    void setColors(int userColor);
    
    // 初始化JSON文件
    bool initJsonFile();
    
    // 清空JSON文件
    bool clearJsonFile();
    
    // 处理用户走法
    string processUserMove(int x0, int y0, int x1, int y1, int x2, int y2);
    
    // 获取当前棋盘状态
    const int (*getBoard() const)[GRIDSIZE];
    
    // 获取颜色信息
    string getColorInfo() const;
    
    // 获取用户颜色
    int getUserColor() const;
};

#endif // AMAZONS_GAME_H