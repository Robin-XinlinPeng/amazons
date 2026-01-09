// game.cpp
#include "game.h"
using namespace std;

AmazonsGame::AmazonsGame() : ai(GRID_BLACK), jsonFilename("game_history.json") {
    srand(time(0));
}

void AmazonsGame::setColors(int userColor) {
    this->userColor = userColor;
    this->botColor = -userColor;
    ai.setColor(botColor);
}

bool AmazonsGame::initJsonFile() {
    Json::Value root;
    Json::Value requests(Json::arrayValue);
    Json::Value responses(Json::arrayValue);
    

    
    root["requests"] = requests;
    root["responses"] = responses;
    
    return writeJsonFile(root);
}

bool AmazonsGame::clearJsonFile() {
    Json::Value root;
    root["requests"] = Json::arrayValue;
    root["responses"] = Json::arrayValue;
    return writeJsonFile(root);
}

void AmazonsGame::resetGame() {
    // 重置AI的棋盘
    ai.initBoard();  
    
    // 清空JSON文件
    clearJsonFile();
    
    // 重置AI颜色（如果需要）
    ai.setColor(botColor);
}

string AmazonsGame::processUserMove(int x0, int y0, int x1, int y1, int x2, int y2) {
    // 1. 读取当前JSON
    Json::Value root = readJsonFile();
    if (root.isNull()) {
        return "Error: Cannot read JSON file";
    }
    
    // 2. 添加用户走法到requests
    Json::Value userMove;
    userMove["x0"] = x0;
    userMove["y0"] = y0;
    userMove["x1"] = x1;
    userMove["y1"] = y1;
    userMove["x2"] = x2;
    userMove["y2"] = y2;
    root["requests"].append(userMove);
    
    // 3. 写入更新后的JSON
    if (!writeJsonFile(root)) {
        return "Error: Cannot write JSON file";
    }
    
    // 4. 运行AI的思考
    ai.runGuiMode(jsonFilename);
    string aiOutput = ai.getLastOutput();
    
    // 5. 解析AI输出
    Json::Reader reader;
    Json::Value output;
    if (!reader.parse(aiOutput, output)) {
        return "Error: AI output parse error";
    }
    
    // 6. 检查AI是否认输
    int aiX0 = output["response"]["x0"].asInt();
    if (aiX0 == -2) {
        // AI认输，用户胜利
        return "CONGRATULATIONS,YOU_WIN";
    }
    
    // 7. 更新JSON文件，添加AI的走法
    root["responses"].append(output["response"]);
    if (!writeJsonFile(root)) {
        return "Error: Cannot update JSON file";
    }
    
    // 8. 更新棋盘状态
    ai.updateFromJsonString(aiOutput);
    
    // 9. 返回棋盘状态和AI走法
    string result = formatOutput(output, ai.getBoard());
    return result;
}

const int (*AmazonsGame::getBoard() const)[GRIDSIZE] {
    return ai.getBoard();
}

string AmazonsGame::getColorInfo() const {
    if (userColor == GRID_BLACK) {
        return "User: Black | Bot: White";
    } else {
        return "User: White | Bot: Black";
    }
}

int AmazonsGame::getUserColor() const { return userColor; }

Json::Value AmazonsGame::readJsonFile() {
    ifstream file(jsonFilename);
    if (!file.is_open()) {
        return Json::Value();
    }
    
    Json::Value root;
    Json::Reader reader;
    if (!reader.parse(file, root)) {
        return Json::Value();
    }
    
    return root;
}

bool AmazonsGame::writeJsonFile(const Json::Value& root) {
    ofstream file(jsonFilename);
    if (!file.is_open()) {
        return false;
    }
    
    Json::FastWriter writer;
    file << writer.write(root);
    file.close();
    return true;
}

string AmazonsGame::formatOutput(const Json::Value& output, const int (*board)[GRIDSIZE]) {
    stringstream ss;
    
    // 添加AI走法
    ss << "AI_MOVE:" 
       << output["response"]["x0"].asInt() << ","
       << output["response"]["y0"].asInt() << ","
       << output["response"]["x1"].asInt() << ","
       << output["response"]["y1"].asInt() << ","
       << output["response"]["x2"].asInt() << ","
       << output["response"]["y2"].asInt();
    
    // 添加棋盘状态
    ss << "|BOARD:";
    for (int i = 0; i < GRIDSIZE; i++) {
        for (int j = 0; j < GRIDSIZE; j++) {
            ss << board[i][j];
            if (i != GRIDSIZE-1 || j != GRIDSIZE-1) {
                ss << ",";
            }
        }
    }
    
    return ss.str();
}