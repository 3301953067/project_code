#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <windows.h>
#include <time.h>

// 游戏区域大小
#define WIDTH 50
#define HEIGHT 20

// 蛇的方向
enum Direction {
    STOP = 0, LEFT, RIGHT, UP, DOWN
};

// 游戏变量
int gameOver;
int score;
int x, y; // 蛇头位置
int fruitX, fruitY; // 食物位置
int tailX[100], tailY[100]; // 蛇身位置
int nTail; // 蛇身长度
enum Direction dir;

// 控制台句柄
HANDLE hConsole = NULL;

// 设置控制台光标位置
void gotoxy(int x, int y) {
    COORD coord;
    coord.X = x;
    coord.Y = y;
    SetConsoleCursorPosition(hConsole, coord);
}

// 隐藏控制台光标
void hideCursor() {
    CONSOLE_CURSOR_INFO cursor_info = {1, 0};
    SetConsoleCursorInfo(hConsole, &cursor_info);
}

// 初始化游戏
void Setup() {
    // 初始化控制台
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    hideCursor();
    
    gameOver = 0;
    dir = STOP;
    x = WIDTH / 2;
    y = HEIGHT / 2;
    
    // 随机生成食物位置
    srand(time(NULL));
    fruitX = rand() % (WIDTH - 2) + 1;
    fruitY = rand() % HEIGHT;
    score = 0;
    nTail = 0;
    
    // 清屏并设置初始边框
    system("cls");
    
    // 绘制顶部和底部边界
    gotoxy(0, 0);
    for (int i = 0; i < WIDTH + 2; i++)
        printf("#");
    
    gotoxy(0, HEIGHT + 1);
    for (int i = 0; i < WIDTH + 2; i++)
        printf("#");
    
    // 绘制左右边界
    for (int i = 1; i <= HEIGHT; i++) {
        gotoxy(0, i);
        printf("#");
        gotoxy(WIDTH + 1, i);
        printf("#");
    }
    
    // 显示操作说明
    gotoxy(0, HEIGHT + 3);
    printf("使用WASD键控制蛇的移动，按X键退出游戏");
}

// 绘制游戏界面（优化版本，使用定位更新而不是清屏）
void Draw() {
    // 更新蛇头
    gotoxy(x + 1, y + 1); // +1 是因为有边框
    printf("O");
    
    // 更新食物
    gotoxy(fruitX + 1, fruitY + 1);
    printf("F");
    
    // 更新蛇身
    for (int i = 0; i < nTail; i++) {
        gotoxy(tailX[i] + 1, tailY[i] + 1);
        printf("o");
    }
    
    // 清除上一帧的蛇尾
    if (nTail > 0) {
        gotoxy(tailX[nTail - 1] + 1, tailY[nTail - 1] + 1);
        printf(" ");
    }
    
    // 更新分数
    gotoxy(0, HEIGHT + 2);
    printf("分数: %d              ", score); // 额外空格用于清除可能的残留字符
}

// 处理输入
void Input() {
    if (_kbhit()) { // 检测是否有按键按下
        switch (_getch()) {
            case 'a':
                if (dir != RIGHT) dir = LEFT;
                break;
            case 'd':
                if (dir != LEFT) dir = RIGHT;
                break;
            case 'w':
                if (dir != DOWN) dir = UP;
                break;
            case 's':
                if (dir != UP) dir = DOWN;
                break;
            case 'x':
                gameOver = 1;
                break;
        }
    }
}

// 游戏逻辑
void Logic() {
    // 保存上一个蛇头位置用于蛇身移动
    int prevX = tailX[0];
    int prevY = tailY[0];
    int prev2X, prev2Y;
    tailX[0] = x;
    tailY[0] = y;
    
    // 移动蛇身
    for (int i = 1; i < nTail; i++) {
        prev2X = tailX[i];
        prev2Y = tailY[i];
        tailX[i] = prevX;
        tailY[i] = prevY;
        prevX = prev2X;
        prevY = prev2Y;
    }
    
    // 根据方向移动蛇头
    switch (dir) {
        case LEFT:
            x--;
            break;
        case RIGHT:
            x++;
            break;
        case UP:
            y--;
            break;
        case DOWN:
            y++;
            break;
        case STOP:
            // 初始状态下按任意方向键开始移动
            return;
    }
    
    // 碰撞检测：边界
    if (x <= 0 || x >= WIDTH - 1 || y < 0 || y >= HEIGHT)
        gameOver = 1;
    
    // 碰撞检测：自身
    for (int i = 0; i < nTail; i++)
        if (tailX[i] == x && tailY[i] == y)
            gameOver = 1;
    
    // 检测是否吃到食物
    if (x == fruitX && y == fruitY) {
        score += 10;
        nTail++;
        // 重新生成食物，确保不会出现在蛇身上
        int foodOnSnake;
        do {
            foodOnSnake = 0;
            fruitX = rand() % (WIDTH - 2) + 1; // 确保在边界内
            fruitY = rand() % HEIGHT;
            // 检查食物是否在蛇身上
            for (int i = 0; i < nTail; i++) {
                if (tailX[i] == fruitX && tailY[i] == fruitY) {
                    foodOnSnake = 1;
                    break;
                }
            }
        } while (foodOnSnake || (fruitX == x && fruitY == y));
    }
}

int main() {
    Setup();
    while (!gameOver) {
        Draw();
        Input();
        Logic();
        Sleep(80); // 稍微提高游戏速度
    }
    
    // 游戏结束时显示最终分数
    gotoxy(0, HEIGHT + 4);
    printf("游戏结束！最终分数: %d\n", score);
    
    // 恢复光标显示
    CONSOLE_CURSOR_INFO cursor_info = {1, 1};
    SetConsoleCursorInfo(hConsole, &cursor_info);
    
    return 0;
}