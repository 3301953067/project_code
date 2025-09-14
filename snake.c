#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 跨平台兼容性头文件
#ifdef _WIN32
#include <windows.h>
#include <conio.h> // For _kbhit() and _getch()
#else
#include <unistd.h>  // For usleep()
#include <termios.h> // For non-blocking input
#include <fcntl.h>   // For fcntl
#endif

// --- 游戏常量定义 ---
#define MAP_WIDTH 40  // 地图宽度 (必须是偶数，因为一个中文字符占两个控制台单位)
#define MAP_HEIGHT 20 // 地图高度
#define INITIAL_SPEED 200 // 初始速度 (ms/帧，越小越快)
#define SPEED_INCREMENT 5 // 每得多少分，速度提升一次
#define MIN_SPEED 50      // 最小速度（最快）

// --- 颜色宏定义 (ANSI 转义序列) ---
#define COLOR_RESET "\x1b[0m"
#define COLOR_RED "\x1b[31m"
#define COLOR_GREEN "\x1b[32m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_BLUE "\x1b[34m"
#define COLOR_CYAN "\x1b[36m"
#define COLOR_WHITE "\x1b[37m"
#define BG_BLACK "\x1b[40m"

// --- 游戏元素UTF-8字符 ---
// 注意：这些宽字符在终端中占两个字符位置
#define SNAKE_HEAD "🐍"
#define SNAKE_BODY "■"
#define FOOD "🍎"
#define WALL_H "═"
#define WALL_V "║"
#define CORNER_TL "╔"
#define CORNER_TR "╗"
#define CORNER_BL "╚"
#define CORNER_BR "╝"

// --- 数据结构定义 ---

// 坐标结构体
typedef struct
{
    int x;
    int y;
} Point;

// 蛇身节点
typedef struct SnakeNode
{
    Point pos;
    struct SnakeNode *next;
} SnakeNode;

// 方向枚举
typedef enum
{
    UP,
    DOWN,
    LEFT,
    RIGHT
} Direction;

// 游戏状态结构体
typedef struct
{
    SnakeNode *snake;
    Point food;
    int score;
    int level;
    int speed;
    Direction dir;
    int isGameOver;
    int isPaused;
} GameState;

// --- 平台特定功能函数 ---

void gotoxy(int x, int y)
{
#ifdef _WIN32
    COORD coord = {x, y};
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
#else
    printf("\033[%d;%dH", y + 1, x + 1);
#endif
}

void hideCursor()
{
#ifdef _WIN32
    CONSOLE_CURSOR_INFO cursor_info = {1, 0};
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursor_info);
#else
    printf("\033[?25l");
#endif
}

void showCursor()
{
#ifdef _WIN32
    CONSOLE_CURSOR_INFO cursor_info = {1, 1};
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursor_info);
#else
    printf("\033[?25h");
#endif
}

void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}


#ifndef _WIN32
struct termios oldt, newt;
void initTermios(int echo) {
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~ICANON;
    newt.c_lflag &= echo ? ECHO : ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
}
void resetTermios(void) {
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}
int _kbhit(void) {
    struct timeval tv;
    fd_set rdfs;
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    FD_ZERO(&rdfs);
    FD_SET(STDIN_FILENO, &rdfs);
    select(STDIN_FILENO + 1, &rdfs, NULL, NULL, &tv);
    return FD_ISSET(STDIN_FILENO, &rdfs);
}
#endif

// --- 游戏核心逻辑函数 ---

void initGame(GameState *game)
{
    srand(time(NULL));
    SnakeNode *head = (SnakeNode *)malloc(sizeof(SnakeNode));
    head->pos.x = MAP_WIDTH / 2;
    head->pos.y = MAP_HEIGHT / 2;
    head->next = NULL;

    SnakeNode *body1 = (SnakeNode *)malloc(sizeof(SnakeNode));
    body1->pos.x = MAP_WIDTH / 2 - 2;
    body1->pos.y = MAP_HEIGHT / 2;
    body1->next = NULL;
    head->next = body1;
    
    game->snake = head;
    game->dir = RIGHT;
    game->score = 0;
    game->level = 1;
    game->speed = INITIAL_SPEED;
    game->isGameOver = 0;
    game->isPaused = 0;
}

int isOnSnake(SnakeNode *snake, int x, int y)
{
    SnakeNode *current = snake;
    while (current != NULL)
    {
        if (current->pos.x == x && current->pos.y == y) return 1;
        current = current->next;
    }
    return 0;
}

void generateFood(GameState *game)
{
    do
    {
        game->food.x = (rand() % (MAP_WIDTH / 2 - 2) + 1) * 2;
        game->food.y = rand() % (MAP_HEIGHT - 2) + 1;
    } while (isOnSnake(game->snake, game->food.x, game->food.y));
}

void drawMap()
{
    gotoxy(0, 0);
    printf(COLOR_CYAN "%s", CORNER_TL);
    for (int i = 0; i < MAP_WIDTH; i++) printf("%s", WALL_H);
    printf("%s" COLOR_RESET, CORNER_TR);
    for (int i = 1; i < MAP_HEIGHT; i++)
    {
        gotoxy(0, i); printf(COLOR_CYAN "%s" COLOR_RESET, WALL_V);
        gotoxy(MAP_WIDTH + 2, i); printf(COLOR_CYAN "%s" COLOR_RESET, WALL_V);
    }
    gotoxy(0, MAP_HEIGHT);
    printf(COLOR_CYAN "%s", CORNER_BL);
    for (int i = 0; i < MAP_WIDTH; i++) printf("%s", WALL_H);
    printf("%s" COLOR_RESET, CORNER_BR);
}

void drawUI(const GameState *game)
{
    gotoxy(MAP_WIDTH + 6, 2);
    printf(COLOR_YELLOW "贪吃蛇 v1.0" COLOR_RESET "  ");
    gotoxy(MAP_WIDTH + 6, 4);
    printf(COLOR_WHITE "分数: %-5d" COLOR_RESET, game->score);
    gotoxy(MAP_WIDTH + 6, 6);
    printf(COLOR_WHITE "等级: %-5d" COLOR_RESET, game->level);
    gotoxy(MAP_WIDTH + 6, 10);
    printf(COLOR_GREEN "操作指南:" COLOR_RESET);
    gotoxy(MAP_WIDTH + 6, 12);
    printf(" W/↑ - 上");
    gotoxy(MAP_WIDTH + 6, 13);
    printf(" S/↓ - 下");
    gotoxy(MAP_WIDTH + 6, 14);
    printf(" A/← - 左");
    gotoxy(MAP_WIDTH + 6, 15);
    printf(" D/→ - 右");
    gotoxy(MAP_WIDTH + 6, 17);
    printf(" P   - 暂停/继续");
    gotoxy(MAP_WIDTH + 6, 18);
    printf(" Q   - 退出游戏");

    if (game->isPaused) {
        gotoxy(MAP_WIDTH / 2 - 4, MAP_HEIGHT / 2);
        printf(COLOR_YELLOW "== 已暂停 ==" COLOR_RESET);
    }
}

void drawGame(const GameState *game)
{
    gotoxy(game->food.x, game->food.y);
    printf(COLOR_RED "%s" COLOR_RESET, FOOD);
    SnakeNode *current = game->snake;
    gotoxy(current->pos.x, current->pos.y);
    printf(COLOR_GREEN "%s" COLOR_RESET, SNAKE_HEAD);
    current = current->next;
    while (current != NULL)
    {
        gotoxy(current->pos.x, current->pos.y);
        printf(COLOR_GREEN "%s" COLOR_RESET, SNAKE_BODY);
        current = current->next;
    }
}

void handleInput(GameState *game)
{
#ifdef _WIN32
    if (_kbhit())
    {
        int key = _getch();
        if (key == 224) { 
            key = _getch();
            switch (key)
            {
            case 72: if (game->dir != DOWN) game->dir = UP; break;
            case 80: if (game->dir != UP) game->dir = DOWN; break;
            case 75: if (game->dir != RIGHT) game->dir = LEFT; break;
            case 77: if (game->dir != LEFT) game->dir = RIGHT; break;
            }
        } else {
            switch (key)
            {
            case 'w': case 'W': if (game->dir != DOWN) game->dir = UP; break;
            case 's': case 'S': if (game->dir != UP) game->dir = DOWN; break;
            case 'a': case 'A': if (game->dir != RIGHT) game->dir = LEFT; break;
            case 'd': case 'D': if (game->dir != LEFT) game->dir = RIGHT; break;
            case 'p': case 'P': game->isPaused = !game->isPaused; drawUI(game); break;
            case 'q': case 'Q': game->isGameOver = 1; break;
            }
        }
    }
#else
    if (_kbhit())
    {
        char key = getchar();
        if (key == '\033') {
            getchar(); 
            switch(getchar()) {
                case 'A': if (game->dir != DOWN) game->dir = UP; break;
                case 'B': if (game->dir != UP) game->dir = DOWN; break;
                case 'C': if (game->dir != LEFT) game->dir = RIGHT; break;
                case 'D': if (game->dir != RIGHT) game->dir = LEFT; break;
            }
        } else {
            switch (key)
            {
            case 'w': case 'W': if (game->dir != DOWN) game->dir = UP; break;
            case 's': case 'S': if (game->dir != UP) game->dir = DOWN; break;
            case 'a': case 'A': if (game->dir != RIGHT) game->dir = LEFT; break;
            case 'd': case 'D': if (game->dir != LEFT) game->dir = RIGHT; break;
            case 'p': case 'P': game->isPaused = !game->isPaused; drawUI(game); break;
            case 'q': case 'Q': game->isGameOver = 1; break;
            }
        }
    }
#endif
}

void updateGame(GameState *game)
{
    if (game->isGameOver || game->isPaused) return;

    Point newHeadPos = game->snake->pos;
    switch (game->dir)
    {
    case UP:    newHeadPos.y--; break;
    case DOWN:  newHeadPos.y++; break;
    case LEFT:  newHeadPos.x -= 2; break;
    case RIGHT: newHeadPos.x += 2; break;
    }

    if (newHeadPos.x < 2 || newHeadPos.x >= MAP_WIDTH || newHeadPos.y < 1 || newHeadPos.y >= MAP_HEIGHT)
    {
        game->isGameOver = 1;
        return;
    }
    if (isOnSnake(game->snake->next, newHeadPos.x, newHeadPos.y))
    {
        game->isGameOver = 1;
        return;
    }

    SnakeNode *newHead = (SnakeNode *)malloc(sizeof(SnakeNode));
    newHead->pos = newHeadPos;
    newHead->next = game->snake;
    game->snake = newHead;

    if (newHeadPos.x == game->food.x && newHeadPos.y == game->food.y)
    {
        game->score++;
        if (game->score % SPEED_INCREMENT == 0 && game->speed > MIN_SPEED)
        {
            game->level++;
            game->speed -= 10;
        }
        generateFood(game);
    }
    else
    {
        SnakeNode *current = game->snake;
        while (current->next->next != NULL)
        {
            current = current->next;
        }
        gotoxy(current->next->pos.x, current->next->pos.y);
        printf("  ");
        free(current->next);
        current->next = NULL;
    }
}

void cleanup(GameState *game)
{
    SnakeNode *current = game->snake;
    while (current != NULL)
    {
        SnakeNode *temp = current;
        current = current->next;
        free(temp);
    }
}

void showGameOverScreen(const GameState *game) {
    gotoxy(MAP_WIDTH / 2 - 5, MAP_HEIGHT / 2 - 2);
    printf(COLOR_RED "==============" COLOR_RESET);
    gotoxy(MAP_WIDTH / 2 - 5, MAP_HEIGHT / 2 - 1);
    printf(COLOR_RED "  GAME OVER   " COLOR_RESET);
    gotoxy(MAP_WIDTH / 2 - 5, MAP_HEIGHT / 2);
    printf(COLOR_RED "==============" COLOR_RESET);
    gotoxy(MAP_WIDTH / 2 - 8, MAP_HEIGHT / 2 + 2);
    printf(COLOR_YELLOW "你的最终得分是: %d" COLOR_RESET, game->score);
    gotoxy(MAP_WIDTH / 2 - 12, MAP_HEIGHT / 2 + 4);
    printf("按 'R' 重新开始, 按 'Q' 退出。");
}

void showWelcomeScreen() {
    clearScreen();
    drawMap();
    gotoxy(MAP_WIDTH / 2 - 6, MAP_HEIGHT / 2 - 2);
    printf(COLOR_YELLOW "欢迎来到贪吃蛇" COLOR_RESET);
    gotoxy(MAP_WIDTH / 2 - 10, MAP_HEIGHT / 2);
    printf("按任意键开始游戏...");
    fflush(stdout); // 确保文字被打印
#ifdef _WIN32
    _getch();
#else
    getchar();
#endif
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#else
    initTermios(0);
#endif

    GameState game;
    
    while(1) {
        showWelcomeScreen();
        
        clearScreen();
        hideCursor();
        initGame(&game);
        generateFood(&game);
        drawMap();
        
        while (!game.isGameOver)
        {
            drawUI(&game);
            drawGame(&game);
            handleInput(&game);
            updateGame(&game);
            sleep_ms(game.speed);
        }
        
        showGameOverScreen(&game);
        showCursor();

        char choice;
        do {
        #ifdef _WIN32
            choice = _getch();
        #else
            choice = getchar();
        #endif
        } while (choice = 'r' && choice != 'R' && choice != 'q' && choice != 'Q');

        cleanup(&game);

        if (choice == 'q' || choice == 'Q') {
            break;
        }
    }
    
    clearScreen();
    gotoxy(0, 0);
    printf("感谢游玩，再见！\n");
    
#ifndef _WIN32
    resetTermios();
#endif
    return 0;
}