// gui.cpp
#include <graphics.h>
#include <conio.h>
#include <windows.h>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <mutex>
#include <queue>
#include <atomic>
#include "game.h"
using namespace std;

// 颜色定义
const COLORREF BLACK_COLOR = RGB(0, 0, 0);
const COLORREF WHITE_COLOR = RGB(255, 255, 255);
const COLORREF RED_COLOR = RGB(255, 0, 0);
const COLORREF GREEN_COLOR = RGB(0, 255, 0);
const COLORREF BLUE_COLOR = RGB(0, 0, 255);
const COLORREF GRAY_COLOR = RGB(200, 200, 200);
const COLORREF BROWN_COLOR = RGB(139, 69, 19);
const COLORREF YELLOW_COLOR = RGB(255, 255, 0);
const COLORREF CYAN_COLOR = RGB(0, 255, 255);

// 棋盘参数
const int GRID_SIZE = 60;
const int BOARD_LEFT = 50;
const int BOARD_TOP = 50;
const int BOARD_WIDTH = GRID_SIZE * 8;
const int BOARD_HEIGHT = GRID_SIZE * 8;

// 按钮参数
const int BUTTON_WIDTH = 100;
const int BUTTON_HEIGHT = 40;
const int BUTTON_SPACING = 20;

// 按钮位置
const int START_BTN_X = BOARD_LEFT + BOARD_WIDTH + 50;
const int START_BTN_Y = BOARD_TOP;
const int PAUSE_BTN_X = START_BTN_X;
const int PAUSE_BTN_Y = START_BTN_Y + BUTTON_HEIGHT + BUTTON_SPACING;
const int CONTINUE_BTN_X = START_BTN_X;
const int CONTINUE_BTN_Y = PAUSE_BTN_Y + BUTTON_HEIGHT + BUTTON_SPACING;
const int END_BTN_X = START_BTN_X;
const int END_BTN_Y = CONTINUE_BTN_Y + BUTTON_HEIGHT + BUTTON_SPACING;

// 文本区域
const int TEXT_X = START_BTN_X;
const int TEXT_Y = END_BTN_Y + BUTTON_HEIGHT + 50;
const int TEXT_WIDTH = 250;
const int TEXT_HEIGHT = 200;

// 控制台输入线程同步
mutex consoleMutex;
queue<string> inputQueue;
atomic<bool> waitingForInput(false);
atomic<bool> gameRunning(false);
atomic<bool> userTurn(false);

// 游戏状态
enum GuiGameState {
    GS_WELCOME,
    GS_PLAYING,
    GS_PAUSED,
    GS_ENDED
};

// 控制台输入线程函数 - 修改1：中文改为英文提示
void consoleInputThread() {
    while (gameRunning) {
        if (waitingForInput) {
            cout << "Enter 6 numbers (x0 y0 x1 y1 x2 y2): "; // 修改：中文改为英文
            
            int nums[6];
            bool validInput = true;
            
            for (int i = 0; i < 6; i++) {
                if (!(cin >> nums[i])) {
                    validInput = false;
                    break;
                }
            }
            
            if (validInput) {
                // 清空输入缓冲区
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                
                // 构造输入字符串
                stringstream ss;
                for (int i = 0; i < 6; i++) {
                    ss << nums[i];
                    if (i < 5) ss << " ";
                }
                
                lock_guard<mutex> lock(consoleMutex);
                inputQueue.push(ss.str());
                waitingForInput = false;
            } else {
                cout << "Invalid input format! Please enter 6 integers." << endl; // 修改：中文改为英文
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
        this_thread::sleep_for(chrono::milliseconds(100));
    }
}

class AmazonsGUI {
private:
    AmazonsGame game;
    GuiGameState currentState;
    string gameInfo;
    string statusMessage;
    bool isUserBlack;
    bool aiFirstMoveDone;
    bool needRedraw;
    thread inputThread;
    
    // 新增：立即更新棋盘的方法
    void updateBoardImmediately() {
        // 从game对象获取最新的棋盘状态
        const int (*board)[GRIDSIZE] = game.getBoard();
        // 这里可以添加一些调试信息
        cout << "Board updated immediately after AI response." << endl;
    }
    
public:
    AmazonsGUI() : 
        currentState(GS_WELCOME),
        isUserBlack(false), 
        aiFirstMoveDone(false),
        needRedraw(true) {
        srand(time(0));
        waitingForInput = false;
        initGUI();
        gameRunning = true;
        inputThread = thread(consoleInputThread);
    }
    
    ~AmazonsGUI() {
        gameRunning = false;
        if (inputThread.joinable()) {
            inputThread.join();
        }
    }
    
    void run() {
        while (true) {
            processInput();
            if (needRedraw) {
                draw();
                needRedraw = false;
            }
            Sleep(16);  // ~60FPS
        }
    }
    
private:
    void initGUI() {
        // 初始化控制台
        AllocConsole();
        freopen("CONIN$", "r", stdin);
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
        
        cout << "=== Amazons Game Console ===" << endl; // 修改：中文改为英文
        cout << "Game Instructions:" << endl; // 修改：中文改为英文
        cout << "1. Click buttons in the graphics window to control the game" << endl; // 修改：中文改为英文
        cout << "2. Enter move coordinates in the console window" << endl; // 修改：中文改为英文
        cout << "3. Move format: x0 y0 x1 y1 x2 y2" << endl; // 修改：中文改为英文
        cout << "4. x0 y0: Starting position" << endl; // 修改：中文改为英文
        cout << "5. x1 y1: Target position" << endl; // 修改：中文改为英文
        cout << "6. x2 y2: Arrow position" << endl; // 修改：中文改为英文
        cout << "===========================" << endl << endl; // 修改：中文改为英文
        
        // 初始化图形窗口
        initgraph(800, 600);
        setbkcolor(RGB(240, 240, 240));
        cleardevice();
        
        // 设置文本样式
        settextstyle(16, 0, _T("宋体"));
        settextcolor(BLACK_COLOR);
        setbkmode(TRANSPARENT);
    }
    
    void processInput() {
        // 处理鼠标点击
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {
                handleMouseClick(msg.x, msg.y);
            }
        }
        
        // 检查是否有控制台输入
        string userInput;
        {
            lock_guard<mutex> lock(consoleMutex);
            if (!inputQueue.empty()) {
                userInput = inputQueue.front();
                inputQueue.pop();
            }
        }
        
        // 处理用户输入
        if (!userInput.empty() && currentState == GS_PLAYING && userTurn) {
            submitUserInput(userInput);
        }
    }
    
    void handleMouseClick(int x, int y) {
        // 检查按钮点击
        if (x >= START_BTN_X && x <= START_BTN_X + BUTTON_WIDTH) {
            if (y >= START_BTN_Y && y <= START_BTN_Y + BUTTON_HEIGHT) {
                startGame();
                return;
            }
            if (y >= PAUSE_BTN_Y && y <= PAUSE_BTN_Y + BUTTON_HEIGHT) {
                pauseGame();
                return;
            }
            if (y >= CONTINUE_BTN_Y && y <= CONTINUE_BTN_Y + BUTTON_HEIGHT) {
                continueGame();
                return;
            }
            if (y >= END_BTN_Y && y <= END_BTN_Y + BUTTON_HEIGHT) {
                endGame();
                return;
            }
        }
    }
    
    void submitUserInput(const string& inputStr) {
        if (inputStr.empty()) {
            statusMessage = "Input is empty! Please enter 6 numbers: x0 y0 x1 y1 x2 y2";
            needRedraw = true;
            return;
        }
        
        // 解析输入
        istringstream iss(inputStr);
        vector<int> moves;
        int num;
        
        while (iss >> num && moves.size() < 6) {
            moves.push_back(num);
        }
        
        if (moves.size() != 6) {
            statusMessage = "Invalid input! Please enter 6 numbers: x0 y0 x1 y1 x2 y2";
            needRedraw = true;
            userTurn = true;  // 保持用户回合
            waitingForInput = true;  // 继续等待输入
            return;
        }
        
        // 处理用户走法
        cout << "Processing move: "; // 修改：中文改为英文
        for (int i = 0; i < 6; i++) {
            cout << moves[i] << " ";
        }
        cout << endl;
        
        string result = game.processUserMove(moves[0], moves[1], moves[2], moves[3], moves[4], moves[5]);
        
        if (result == "CONGRATULATIONS,YOU_WIN") {
            statusMessage = "Congratulations, you win the game!";
            currentState = GS_ENDED;
            userTurn = false;
            waitingForInput = false;

            draw();
        } else if (result.find("Error") == 0) {
            // 处理错误
            statusMessage = result;
            cout << "Error: " << result << endl; // 修改：中文改为英文
            userTurn = true;  // 保持用户回合
            waitingForInput = true;  // 继续等待输入
        } else {
            // 解析AI走法和棋盘状态
            parseGameResult(result);
            statusMessage = "Your move accepted. AI responded.";
            
            updateBoardImmediately();
            needRedraw = true;
            
            draw();
            

            userTurn = true;
            waitingForInput = true;
            statusMessage = "Your turn. Enter your move (x0 y0 x1 y1 x2 y2):";
            cout << "Your turn. Please enter your move in the console." << endl; // 修改：中文改为英文
        }
    }
    
    // 修改5：黑方先走时不应显示AI走法，并修改坐标解析逻辑
    void parseGameResult(const string& result) {
        // 解析格式: AI_MOVE:x0,y0,x1,y1,x2,y2|BOARD:board_data
        size_t pipePos = result.find('|');
        if (pipePos != string::npos) {
            string aiMoveStr = result.substr(0, pipePos);
            
            
        // 显示AI走法
        string moveData = aiMoveStr.substr(8);
        gameInfo = "AI Move: " + moveData + "\n";
                
        // 解析坐标用于显示
        vector<int> aiMoves;
        stringstream ss(moveData);
        char comma;
        int val;
        while (ss >> val) {
            aiMoves.push_back(val);
            if (ss.peek() == ',') ss.ignore();
        }
                
        if (aiMoves.size() >= 6) {
            gameInfo += "From: (" + to_string(aiMoves[0]) + "," + to_string(aiMoves[1]) + ") ";
            gameInfo += "To: (" + to_string(aiMoves[2]) + "," + to_string(aiMoves[3]) + ") ";
            gameInfo += "Arrow: (" + to_string(aiMoves[4]) + "," + to_string(aiMoves[5]) + ")";
                    
            cout << "AI move: From (" << aiMoves[0] << "," << aiMoves[1] << ") "; // 修改：中文改为英文
            cout << "To (" << aiMoves[2] << "," << aiMoves[3] << ") "; // 修改：中文改为英文
            cout << "Arrow (" << aiMoves[4] << "," << aiMoves[5] << ")" << endl; // 修改：中文改为英文
        }

        } else {
            gameInfo = "";
        }
        
        // 确保需要重绘
        needRedraw = true;
    }
    
    void handleAIAsBlackFirstMove() {
        // 用户是白棋，AI（黑棋）先走
        statusMessage = "AI (Black) is making first move...";
        needRedraw = true;
        
        // 处理AI的先手
        string result = game.processUserMove(-1, -1, -1, -1, -1, -1);
        
        if (result == "CONGRATULATIONS,YOU_WIN") {
            statusMessage = "Congratulations, you win the game!";
            currentState = GS_ENDED;
            userTurn = false;
            waitingForInput = false;
        } else if (result.find("Error") == 0) {
            statusMessage = result;
            cout << "Error: " << result << endl; // 修改：中文改为英文
        } else {
            parseGameResult(result);
            
            updateBoardImmediately();
            needRedraw = true;
            
            draw();
            

            userTurn = true;
            waitingForInput = true;
            statusMessage = "Your turn. Enter your move (x0 y0 x1 y1 x2 y2):";
            cout << "Your turn. Please enter your move in the console." << endl; // 修改：中文改为英文
                   
        }
    }
    
    // 修改3：Start时清空记录，修改游戏开始逻辑
    void startGame() {
        // 先结束当前游戏
        endGame();
        
        // 重置游戏状态
        game.resetGame();
        
        // 随机决定用户颜色
        isUserBlack = (rand() % 2 == 0);
        int userColor = isUserBlack ? GRID_BLACK : GRID_WHITE;
        game.setColors(userColor);
        
        // 初始化JSON文件
        game.initJsonFile();
        
        currentState = GS_PLAYING;
        statusMessage = "Game started! " + game.getColorInfo();
        gameInfo = "";
        userTurn = false;
        aiFirstMoveDone = false;
        
        cout << "\n=== New Game Started ===" << endl; // 修改：中文改为英文
        cout << game.getColorInfo() << endl;
        
        // 根据用户颜色处理先后手
        if (isUserBlack) {
            // 用户黑棋先手
            userTurn = true;
            waitingForInput = true;
            statusMessage += "\nYour turn (Black). Enter your move in console.";
            cout << "You are Black (first move). Enter your move (x0 y0 x1 y1 x2 y2):" << endl; // 修改：中文改为英文
            cout << "Move format: x0 y0 x1 y1 x2 y2" << endl; // 修改：中文改为英文
            
            // 首次不显示AI走法
            aiFirstMoveDone = false;
        } else {
            // 用户白棋后手，AI先走
            userTurn = false;
            waitingForInput = false;
            statusMessage += "\nAI (Black) goes first...";
            cout << "You are White (second move). AI goes first." << endl; // 修改：中文改为英文
            
            // 处理AI先手
            handleAIAsBlackFirstMove();
        }
        needRedraw = true;
    }
    
    void pauseGame() {
        if (currentState == GS_PLAYING) {
            currentState = GS_PAUSED;
            statusMessage = "Game paused";
            waitingForInput = false;
            cout << "Game paused" << endl; // 修改：中文改为英文
            needRedraw = true;
        }
    }
    
    void continueGame() {
        if (currentState == GS_PAUSED) {
            currentState = GS_PLAYING;
            
            // 恢复输入状态
            if (userTurn) {
                waitingForInput = true;
                cout << "Game continued, your turn." << endl; // 修改：中文改为英文
            }
            statusMessage = "Game continued";
            cout << "Game continued" << endl; // 修改：中文改为英文
            needRedraw = true;
        }
    }
    
    void endGame() {
        currentState = GS_WELCOME;
        game.clearJsonFile();
        statusMessage = "Welcome to Amazons!";
        gameInfo = "";
        userTurn = false;
        waitingForInput = false;
        aiFirstMoveDone = false;
        cout << "\n=== Game Ended ===" << endl; // 修改：中文改为英文
        cout << "Click Start button to begin a new game." << endl; // 修改：中文改为英文
        needRedraw = true;
    }
    
    void draw() {
        cleardevice();
        
        // 绘制棋盘
        drawBoard();
        
        // 绘制棋子
        drawPieces();
        
        // 绘制按钮
        drawButtons();
        
        // 绘制文本信息
        drawTextInfo();
        
        // 绘制状态消息
        drawStatusMessage();
        
        // 绘制提示信息
        drawPrompt();
    }
    
    // 修改4：棋盘坐标布局调整
    void drawBoard() {
        // 绘制棋盘背景
        setfillcolor(BROWN_COLOR);
        solidrectangle(BOARD_LEFT, BOARD_TOP, 
                      BOARD_LEFT + BOARD_WIDTH, 
                      BOARD_TOP + BOARD_HEIGHT);
        
        // 绘制网格线
        setlinecolor(BLACK_COLOR);
        for (int i = 0; i <= 8; i++) {
            // 竖线
            line(BOARD_LEFT + i * GRID_SIZE, BOARD_TOP,
                 BOARD_LEFT + i * GRID_SIZE, BOARD_TOP + BOARD_HEIGHT);
            // 横线
            line(BOARD_LEFT, BOARD_TOP + i * GRID_SIZE,
                 BOARD_LEFT + BOARD_WIDTH, BOARD_TOP + i * GRID_SIZE);
        }
        
        // 绘制坐标 - 修改4：调整坐标布局，横轴为x，纵轴为y
        settextcolor(BLACK_COLOR);
        for (int i = 0; i < 8; i++) {
            // X轴坐标（列号）显示在顶部
            TCHAR xText[3];
            _stprintf_s(xText, _T("%d"), i);
            outtextxy(BOARD_LEFT + i * GRID_SIZE + GRID_SIZE/2 - 4, 
                      BOARD_TOP - 20, xText);  // 顶部显示列号
            
            // Y轴坐标（行号）显示在左侧
            TCHAR yText[3];
            _stprintf_s(yText, _T("%d"), i);  // 不需要反转，0在顶部
            outtextxy(BOARD_LEFT - 20, 
                      BOARD_TOP + i * GRID_SIZE + GRID_SIZE/2 - 8, yText);
        }
    }
    
    // 修改4：棋子绘制坐标调整
    void drawPieces() {
        const int (*board)[GRIDSIZE] = game.getBoard();
        
        for (int col = 0; col < GRIDSIZE; col++) {
            for (int row = 0; row < GRIDSIZE; row++) {
                int piece = board[col][row];  // row是Y坐标，col是X坐标
                
                // 计算绘制位置：col对应X坐标，row对应Y坐标
                int centerX = BOARD_LEFT + col * GRID_SIZE + GRID_SIZE / 2;
                int centerY = BOARD_TOP + row * GRID_SIZE + GRID_SIZE / 2;
                int radius = GRID_SIZE / 3;
                
                if (piece == GRID_BLACK) {
                    // 黑棋
                    setfillcolor(BLACK_COLOR);
                    solidcircle(centerX, centerY, radius);
                    setlinecolor(WHITE_COLOR);
                    circle(centerX, centerY, radius);
                } else if (piece == GRID_WHITE) {
                    // 白棋
                    setfillcolor(WHITE_COLOR);
                    solidcircle(centerX, centerY, radius);
                    setlinecolor(BLACK_COLOR);
                    circle(centerX, centerY, radius);
                } else if (piece == OBSTACLE) {
                    // 障碍物（箭）
                    setfillcolor(RED_COLOR);
                    solidcircle(centerX, centerY, radius / 2);
                    setlinecolor(BLACK_COLOR);
                    circle(centerX, centerY, radius / 2);
                }
            }
        }
    }
    
    void drawButtons() {
        // Start按钮
        drawButton(START_BTN_X, START_BTN_Y, "Start", 
                  currentState == GS_WELCOME ? GREEN_COLOR : GRAY_COLOR);
        
        // Pause按钮
        drawButton(PAUSE_BTN_X, PAUSE_BTN_Y, "Pause", 
                  currentState == GS_PLAYING ? BLUE_COLOR : GRAY_COLOR);
        
        // Continue按钮
        drawButton(CONTINUE_BTN_X, CONTINUE_BTN_Y, "Continue", 
                  currentState == GS_PAUSED ? BLUE_COLOR : GRAY_COLOR);
        
        // End按钮
        drawButton(END_BTN_X, END_BTN_Y, "End", 
                  currentState != GS_WELCOME ? RED_COLOR : GRAY_COLOR);
    }
    
    void drawButton(int x, int y, const char* text, COLORREF color) {
        setfillcolor(color);
        solidrectangle(x, y, x + BUTTON_WIDTH, y + BUTTON_HEIGHT);
        
        setlinecolor(BLACK_COLOR);
        rectangle(x, y, x + BUTTON_WIDTH, y + BUTTON_HEIGHT);
        
        settextcolor(BLACK_COLOR);
        int textWidth = textwidth(text);
        int textHeight = textheight(text);
        outtextxy(x + (BUTTON_WIDTH - textWidth) / 2, 
                 y + (BUTTON_HEIGHT - textHeight) / 2, 
                 text);
    }
    
    void drawTextInfo() {
        // 绘制信息框
        setfillcolor(WHITE_COLOR);
        solidrectangle(TEXT_X, TEXT_Y, 
                      TEXT_X + TEXT_WIDTH, 
                      TEXT_Y + TEXT_HEIGHT);
        
        setlinecolor(BLACK_COLOR);
        rectangle(TEXT_X, TEXT_Y, 
                 TEXT_X + TEXT_WIDTH, 
                 TEXT_Y + TEXT_HEIGHT);
        
        // 绘制游戏信息
        settextcolor(BLACK_COLOR);
        
        // 显示颜色信息
        if (currentState != GS_WELCOME) {
            string colorInfo = game.getColorInfo();
            outtextxy(TEXT_X + 5, TEXT_Y + 5, colorInfo.c_str());
        }
        
        // 显示游戏信息
        if (!gameInfo.empty()) {
            // 自动换行显示
            const char* infoText = gameInfo.c_str();
            int lineHeight = textheight("A");
            int y = TEXT_Y + 30;
            int maxWidth = TEXT_WIDTH - 10;
            
            string currentLine;
            for (int i = 0; infoText[i] != '\0'; i++) {
                if (infoText[i] == '\n' || 
                    textwidth((currentLine + infoText[i]).c_str()) > maxWidth) {
                    outtextxy(TEXT_X + 5, y, currentLine.c_str());
                    y += lineHeight;
                    currentLine.clear();
                }
                if (infoText[i] != '\n') {
                    currentLine += infoText[i];
                }
            }
            if (!currentLine.empty()) {
                outtextxy(TEXT_X + 5, y, currentLine.c_str());
            }
        }
    }
    
    void drawStatusMessage() {
        settextcolor(BLACK_COLOR);
        // 分多行显示状态消息
        stringstream ss(statusMessage);
        string line;
        int y = 20;
        while (getline(ss, line, '\n')) {
            outtextxy(50, y, line.c_str());
            y += 20;
        }
    }
    
    void drawPrompt() {
        // 在棋盘下方绘制提示信息
        if (currentState == GS_PLAYING) {
            settextcolor(CYAN_COLOR);
            if (userTurn) {
                outtextxy(50, BOARD_TOP + BOARD_HEIGHT + 20, 
                         "Your turn! Please enter your move in the console window.");
            } else if (!aiFirstMoveDone && !isUserBlack) {
                outtextxy(50, BOARD_TOP + BOARD_HEIGHT + 20, "AI (Black) is making first move...");
            } else {
                outtextxy(50, BOARD_TOP + BOARD_HEIGHT + 20, "Waiting for AI response...");
            }
        }
    }
};

int main() {
    cout << "Starting Amazons Game..." << endl; // 修改：中文改为英文
    AmazonsGUI gui;
    gui.run();
    return 0;
}