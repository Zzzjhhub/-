#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <windows.h>

// 难度模式
typedef enum {
    EASY,      // 3×4 (6对)
    MEDIUM,    // 4×4 (8对)
    HARD       // 4×6 (12对)
} DifficultyMode;

// 卡片状态
#define HIDDEN 0
#define REVEALED 1
#define MATCHED 2

// 回放记录动作类型
typedef enum {
    MOVE_SELECT_FIRST,  // 选择第一张牌
    MOVE_SELECT_SECOND, // 选择第二张牌
    MOVE_MATCH,         // 匹配成功
    MOVE_MISMATCH       // 不匹配
} MoveType;

// 回放记录结构
typedef struct {
    MoveType type;      // 动作类型
    int row1, col1;     // 第一张牌位置
    int row2, col2;     // 第二张牌位置
    int card1, card2;   // 两张牌的数字
    int moveNumber;     // 移动次数
    int elapsedTime;    // 经过的时间（秒）
} ReplayMove;

// 回放记录
typedef struct {
    DifficultyMode difficulty;  // 游戏难度
    int rows, cols;             // 游戏板大小
    int totalMoves;             // 总移动次数
    int totalPairs;             // 总对数
    time_t gameDate;            // 游戏日期
    int totalTime;              // 总用时（秒）
    ReplayMove* moves;          // 移动记录数组
    int moveCount;              // 移动记录数量
} ReplayRecord;

// 最好成绩类型
typedef enum {
    RECORD_LEAST_MOVES,   // 最少移动次数记录
    RECORD_FASTEST_TIME   // 最短时间记录
} RecordType;

// 最好成绩结构
typedef struct {
    int bestMoves;      // 最好移动次数
    int bestTime;       // 最好时间（秒）
    time_t date;        // 记录日期
    DifficultyMode difficulty;  // 难度模式
    RecordType type;    // 记录类型
} BestRecord;

// 当前游戏状态
DifficultyMode currentDifficulty = MEDIUM;
int rows = 4;
int cols = 4;
int totalPairs = 8;

// 游戏板（使用最大尺寸）
int board[6][6];
int state[6][6];

// 游戏状态
int moves = 0;
int matchedPairs = 0;
time_t startTime = 0;

// 最好成绩记录（每个难度有两种记录：最少移动次数和最短时间）
BestRecord bestRecords[3][2] = {
    // 简单难度
    {{9999, 9999, 0, EASY, RECORD_LEAST_MOVES}, {9999, 9999, 0, EASY, RECORD_FASTEST_TIME}},
    // 中等难度
    {{9999, 9999, 0, MEDIUM, RECORD_LEAST_MOVES}, {9999, 9999, 0, MEDIUM, RECORD_FASTEST_TIME}},
    // 困难难度
    {{9999, 9999, 0, HARD, RECORD_LEAST_MOVES}, {9999, 9999, 0, HARD, RECORD_FASTEST_TIME}}
};

// 回放记录相关
ReplayRecord currentReplay;    // 当前游戏的回放记录
int isRecording = 0;           // 是否正在记录回放

// 文件名
#define RECORD_FILE "memory_game_record.dat"
#define REPLAY_PREFIX "replay_"
#define REPLAY_EXT ".mgp"

// 根据难度设置参数
static void setDifficulty(DifficultyMode mode) {
    currentDifficulty = mode;

    switch (mode) {
    case EASY:
        rows = 3;
        cols = 4;
        totalPairs = 6;
        break;
    case MEDIUM:
        rows = 4;
        cols = 4;
        totalPairs = 8;
        break;
    case HARD:
        rows = 4;
        cols = 6;
        totalPairs = 12;
        break;
    }
}

// 初始化回放记录
static void initReplayRecord() {
    currentReplay.difficulty = currentDifficulty;
    currentReplay.rows = rows;
    currentReplay.cols = cols;
    currentReplay.totalPairs = totalPairs;
    currentReplay.gameDate = time(NULL);
    currentReplay.totalMoves = 0;
    currentReplay.totalTime = 0;
    currentReplay.moveCount = 0;

    // 分配初始内存（每次分配100个动作的空间）
    currentReplay.moves = (ReplayMove*)malloc(100 * sizeof(ReplayMove));
    if (currentReplay.moves == NULL) {
        printf("无法分配内存用于回放记录！\n");
        isRecording = 0;
        return;
    }

    isRecording = 1;
}

// 添加回放动作
static void addReplayMove(MoveType type, int row1, int col1, int row2, int col2,
    int card1, int card2, int elapsedTime) {
    if (!isRecording || currentReplay.moveCount >= 1000) {
        return;
    }

    // 如果空间不足，重新分配更大的内存
    if (currentReplay.moveCount % 100 == 0 && currentReplay.moveCount > 0) {
        ReplayMove* newMoves = (ReplayMove*)realloc(currentReplay.moves,
            (currentReplay.moveCount + 100) * sizeof(ReplayMove));
        if (newMoves == NULL) {
            printf("无法扩展回放记录内存！\n");
            return;
        }
        currentReplay.moves = newMoves;
    }

    ReplayMove* move = &currentReplay.moves[currentReplay.moveCount];
    move->type = type;
    move->row1 = row1;
    move->col1 = col1;
    move->row2 = row2;
    move->col2 = col2;
    move->card1 = card1;
    move->card2 = card2;
    move->moveNumber = currentReplay.moveCount / 2 + 1;  // 每2个动作算一次移动
    move->elapsedTime = elapsedTime;

    currentReplay.moveCount++;
}

// 保存回放记录
static void saveReplayRecord() {
    if (!isRecording || currentReplay.moveCount == 0) {
        return;
    }

    // 设置文件名（使用时间戳确保唯一性）
    char filename[100];
    struct tm* timeinfo = localtime(&currentReplay.gameDate);
    snprintf(filename, sizeof(filename), "%s%04d%02d%02d_%02d%02d%02d_%s%s",
        REPLAY_PREFIX,
        timeinfo->tm_year + 1900,
        timeinfo->tm_mon + 1,
        timeinfo->tm_mday,
        timeinfo->tm_hour,
        timeinfo->tm_min,
        timeinfo->tm_sec,
        currentDifficulty == EASY ? "easy" :
        currentDifficulty == MEDIUM ? "medium" : "hard",
        REPLAY_EXT);

    FILE* file = NULL;
    fopen_s(&file, filename, "wb");
    if (file != NULL) {
        // 写入回放记录头部
        fwrite(&currentReplay.difficulty, sizeof(DifficultyMode), 1, file);
        fwrite(&currentReplay.rows, sizeof(int), 1, file);
        fwrite(&currentReplay.cols, sizeof(int), 1, file);
        fwrite(&currentReplay.totalMoves, sizeof(int), 1, file);
        fwrite(&currentReplay.totalPairs, sizeof(int), 1, file);
        fwrite(&currentReplay.gameDate, sizeof(time_t), 1, file);
        fwrite(&currentReplay.totalTime, sizeof(int), 1, file);
        fwrite(&currentReplay.moveCount, sizeof(int), 1, file);

        // 写入所有动作
        fwrite(currentReplay.moves, sizeof(ReplayMove), currentReplay.moveCount, file);

        fclose(file);
        printf("回放记录已保存到: %s\n", filename);
    }
    else {
        printf("无法保存回放记录到文件！\n");
    }

    // 释放内存
    free(currentReplay.moves);
    currentReplay.moves = NULL;
    isRecording = 0;
}

// 加载回放记录
static ReplayRecord* loadReplayRecord(const char* filename) {
    FILE* file = NULL;
    fopen_s(&file, filename, "rb");
    if (file == NULL) {
        printf("无法打开回放文件: %s\n", filename);
        return NULL;
    }

    ReplayRecord* replay = (ReplayRecord*)malloc(sizeof(ReplayRecord));
    if (replay == NULL) {
        fclose(file);
        printf("无法分配内存用于回放记录！\n");
        return NULL;
    }

    // 读取头部
    fread(&replay->difficulty, sizeof(DifficultyMode), 1, file);
    fread(&replay->rows, sizeof(int), 1, file);
    fread(&replay->cols, sizeof(int), 1, file);
    fread(&replay->totalMoves, sizeof(int), 1, file);
    fread(&replay->totalPairs, sizeof(int), 1, file);
    fread(&replay->gameDate, sizeof(time_t), 1, file);
    fread(&replay->totalTime, sizeof(int), 1, file);
    fread(&replay->moveCount, sizeof(int), 1, file);

    // 读取动作
    replay->moves = (ReplayMove*)malloc(replay->moveCount * sizeof(ReplayMove));
    if (replay->moves == NULL) {
        fclose(file);
        free(replay);
        printf("无法分配内存用于回放动作！\n");
        return NULL;
    }

    fread(replay->moves, sizeof(ReplayMove), replay->moveCount, file);
    fclose(file);

    return replay;
}

// 释放回放记录内存
static void freeReplayRecord(ReplayRecord* replay) {
    if (replay != NULL) {
        if (replay->moves != NULL) {
            free(replay->moves);
        }
        free(replay);
    }
}

// 显示回放信息
static void displayReplayInfo(ReplayRecord* replay) {
    printf("\n=== 回放信息 ===\n");
    printf("难度: ");
    switch (replay->difficulty) {
    case EASY: printf("简单 (3×4)"); break;
    case MEDIUM: printf("中等 (4×4)"); break;
    case HARD: printf("困难 (4×6)"); break;
    }
    printf("\n");

    printf("游戏板: %d×%d\n", replay->rows, replay->cols);
    printf("总对数: %d\n", replay->totalPairs);

    struct tm* timeinfo = localtime(&replay->gameDate);
    char timeStr[50];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", timeinfo);
    printf("游戏日期: %s\n", timeStr);

    printf("总移动次数: %d\n", replay->totalMoves);
    printf("总用时: %02d:%02d\n", replay->totalTime / 60, replay->totalTime % 60);
    printf("动作数量: %d\n", replay->moveCount);
}

// 观看回放
static void watchReplay(ReplayRecord* replay) {
    if (replay == NULL || replay->moves == NULL || replay->moveCount == 0) {
        printf("回放记录无效！\n");
        return;
    }

    // 初始化临时游戏板用于回放
    int tempBoard[6][6];
    int tempState[6][6];

    // 创建初始游戏板（需要重新生成相同的随机排列）
    srand((unsigned int)replay->gameDate);  // 使用游戏日期作为随机种子

    int maxCards = replay->rows * replay->cols;
    int* numbers = (int*)malloc(maxCards * sizeof(int));

    // 创建数字对
    for (int i = 0; i < replay->totalPairs; i++) {
        numbers[i * 2] = i + 1;
        numbers[i * 2 + 1] = i + 1;
    }

    // 随机打乱数字（使用相同的随机种子）
    for (int i = 0; i < maxCards; i++) {
        int randomIndex = rand() % maxCards;
        int temp = numbers[i];
        numbers[i] = numbers[randomIndex];
        numbers[randomIndex] = temp;
    }

    // 填充游戏板
    int count = 0;
    for (int i = 0; i < replay->rows; i++) {
        for (int j = 0; j < replay->cols; j++) {
            tempBoard[i][j] = numbers[count++];
            tempState[i][j] = HIDDEN;
        }
    }

    free(numbers);

    printf("\n=== 观看回放 ===\n");
    printf("按任意键开始回放...\n");
    getchar();

    int currentMove = 0;
    for (int i = 0; i < replay->moveCount; i++) {
        ReplayMove* move = &replay->moves[i];

        system("cls");
        printf("=== 回放中 ===\n");
        printf("动作 %d/%d | 移动 %d/%d | 时间: %02d:%02d\n",
            i + 1, replay->moveCount,
            move->moveNumber, replay->totalMoves,
            move->elapsedTime / 60, move->elapsedTime % 60);

        // 显示游戏板
        printf("\n   ");
        for (int j = 0; j < replay->cols; j++) {
            printf(" %2d ", j + 1);
        }
        printf("\n");

        for (int r = 0; r < replay->rows; r++) {
            printf("%2d ", r + 1);
            for (int c = 0; c < replay->cols; c++) {
                // 如果是当前动作涉及到的卡片，显示数字
                if ((r == move->row1 && c == move->col1) ||
                    (r == move->row2 && c == move->col2)) {
                    if (r == move->row1 && c == move->col1) {
                        printf(" %2d ", move->card1);
                    }
                    else if (r == move->row2 && c == move->col2) {
                        printf(" %2d ", move->card2);
                    }
                }
                else if (tempState[r][c] == HIDDEN) {
                    printf(" ** ");
                }
                else {
                    printf(" %2d ", tempBoard[r][c]);
                }
            }
            printf("\n");
        }

        // 显示动作信息
        printf("\n动作: ");
        switch (move->type) {
        case MOVE_SELECT_FIRST:
            printf("选择第一张牌 (%d,%d) = %d\n",
                move->row1 + 1, move->col1 + 1, move->card1);
            tempState[move->row1][move->col1] = REVEALED;
            break;
        case MOVE_SELECT_SECOND:
            printf("选择第二张牌 (%d,%d) = %d\n",
                move->row2 + 1, move->col2 + 1, move->card2);
            tempState[move->row2][move->col2] = REVEALED;
            break;
        case MOVE_MATCH:
            printf("匹配成功！两张牌都是 %d\n", move->card1);
            tempState[move->row1][move->col1] = MATCHED;
            tempState[move->row2][move->col2] = MATCHED;
            break;
        case MOVE_MISMATCH:
            printf("不匹配！%d 和 %d\n", move->card1, move->card2);
            tempState[move->row1][move->col1] = HIDDEN;
            tempState[move->row2][move->col2] = HIDDEN;
            break;
        }

        // 等待用户按键
        printf("\n按任意键继续下一个动作 (ESC退出回放)...\n");

        int key = getchar();
        if (key == 27) {  // ESC键
            printf("回放已中断\n");
            break;
        }

        // 如果输入缓冲区还有字符，清空
        while (getchar() != '\n');

        // 如果动作完成，等待一下
        if (move->type == MOVE_MATCH || move->type == MOVE_MISMATCH) {
            Sleep(1000);
        }
    }

    printf("\n回放结束！\n");
    printf("按任意键返回主菜单...");
    getchar();
}

// 列出所有回放文件
static void listReplayFiles() {
    printf("\n=== 可用的回放文件 ===\n");

    WIN32_FIND_DATA findFileData;
    HANDLE hFind = FindFirstFile("replay_*.mgp", &findFileData);

    if (hFind == INVALID_HANDLE_VALUE) {
        printf("没有找到回放文件\n");
        return;
    }

    int count = 0;
    char replayFiles[100][100];

    do {
        if (!(findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            strcpy_s(replayFiles[count], sizeof(replayFiles[count]), findFileData.cFileName);
            count++;
        }
    } while (FindNextFile(hFind, &findFileData) != 0 && count < 100);

    FindClose(hFind);

    if (count == 0) {
        printf("没有找到回放文件\n");
        return;
    }

    // 显示回放文件列表
    for (int i = 0; i < count; i++) {
        // 解析文件名获取信息
        char* filename = replayFiles[i];
        printf("%2d. %s\n", i + 1, filename);
    }

    // 让用户选择要观看的回放
    printf("\n请输入要观看的回放编号 (0返回): ");
    int choice;
    if (scanf_s("%d", &choice) == 1 && choice > 0 && choice <= count) {
        while (getchar() != '\n');  // 清空输入缓冲区

        ReplayRecord* replay = loadReplayRecord(replayFiles[choice - 1]);
        if (replay != NULL) {
            displayReplayInfo(replay);
            printf("\n是否观看此回放？(1=是, 0=否): ");
            int watch;
            if (scanf_s("%d", &watch) == 1 && watch == 1) {
                while (getchar() != '\n');  // 清空输入缓冲区
                watchReplay(replay);
            }
            freeReplayRecord(replay);
        }
    }
    while (getchar() != '\n');  // 清空输入缓冲区
}

// 初始化游戏板
static void initBoard() {
    int i, j;
    int maxCards = rows * cols;
    int* numbers = (int*)malloc(maxCards * sizeof(int));

    // 创建数字对
    for (i = 0; i < totalPairs; i++) {
        numbers[i * 2] = i + 1;
        numbers[i * 2 + 1] = i + 1;
    }

    // 如果卡片数量不是偶数对数的两倍（应该不会发生），但为了安全
    if (maxCards > totalPairs * 2) {
        // 填充剩余位置
        for (i = totalPairs * 2; i < maxCards; i++) {
            numbers[i] = (i % totalPairs) + 1;
        }
    }

    // 随机打乱数字
    srand((unsigned int)time(NULL));
    for (i = 0; i < maxCards; i++) {
        int randomIndex = rand() % maxCards;
        int temp = numbers[i];
        numbers[i] = numbers[randomIndex];
        numbers[randomIndex] = temp;
    }

    // 填充游戏板
    int count = 0;
    for (i = 0; i < rows; i++) {
        for (j = 0; j < cols; j++) {
            board[i][j] = numbers[count++];
            state[i][j] = HIDDEN;
        }
    }

    free(numbers);

    // 重置游戏状态
    moves = 0;
    matchedPairs = 0;
    startTime = time(NULL);

    // 初始化回放记录
    initReplayRecord();
}

// 显示所有卡片（用于初始显示）
static void displayAllCards() {
    int i, j;

    printf("\n=== 记住所有卡片的位置（10秒后隐藏） ===\n");
    printf("   ");
    for (j = 0; j < cols; j++) {
        printf(" %2d ", j + 1);
    }
    printf("\n");

    for (i = 0; i < rows; i++) {
        printf("%2d ", i + 1);
        for (j = 0; j < cols; j++) {
            printf(" %2d ", board[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

// 显示游戏板（正常游戏时使用）
static void displayBoard() {
    int i, j;

    printf("\n");
    printf("   ");
    for (j = 0; j < cols; j++) {
        printf(" %2d ", j + 1);
    }
    printf("\n");

    for (i = 0; i < rows; i++) {
        printf("%2d ", i + 1);
        for (j = 0; j < cols; j++) {
            if (state[i][j] == HIDDEN || state[i][j] == REVEALED) {
                printf(" ** ");
            }
            else {
                printf(" %2d ", board[i][j]);
            }
        }
        printf("\n");
    }
    printf("\n");
    printf("已匹配: %d/%d, 移动次数: %d\n", matchedPairs, totalPairs, moves);

    time_t currentTime = time(NULL);
    int elapsed = (int)(currentTime - startTime);
    printf("已用时间: %02d:%02d\n", elapsed / 60, elapsed % 60);

    // 显示当前难度
    printf("当前难度: ");
    switch (currentDifficulty) {
    case EASY: printf("简单 (3×4)\n"); break;
    case MEDIUM: printf("中等 (4×4)\n"); break;
    case HARD: printf("困难 (4×6)\n"); break;
    }

    // 显示回放记录状态
    if (isRecording) {
        printf("正在记录回放...\n");
    }
}

// 显示临时翻开的游戏板
static void displayRevealedBoard(int row1, int col1, int row2, int col2) {
    int i, j;

    printf("\n");
    printf("   ");
    for (j = 0; j < cols; j++) {
        printf(" %2d ", j + 1);
    }
    printf("\n");

    for (i = 0; i < rows; i++) {
        printf("%2d ", i + 1);
        for (j = 0; j < cols; j++) {
            if ((i == row1 && j == col1) || (i == row2 && j == col2)) {
                printf(" %2d ", board[i][j]);
            }
            else if (state[i][j] == HIDDEN || state[i][j] == REVEALED) {
                printf(" ** ");
            }
            else {
                printf(" %2d ", board[i][j]);
            }
        }
        printf("\n");
    }
    printf("\n");
}

// 选择卡片
static int selectCard(int* row, int* col) {
    int r = 0, c = 0;

    printf("请选择一张卡片 (行 列): ");
    if (scanf_s("%d %d", &r, &c) != 2) {
        printf("输入无效，请重新输入\n");
        while (getchar() != '\n');
        return 0;
    }

    r--;
    c--;

    if (r < 0 || r >= rows || c < 0 || c >= cols) {
        printf("无效的位置，请重新选择\n");
        return 0;
    }

    if (state[r][c] != HIDDEN) {
        printf("此卡片已被翻开或匹配，请选择其他卡片\n");
        return 0;
    }

    *row = r;
    *col = c;
    return 1;
}

// 执行一次移动
static void makeMove() {
    int row1 = 0, col1 = 0, row2 = 0, col2 = 0;
    time_t currentTime;
    int elapsed;

    // 选择第一张牌
    while (!selectCard(&row1, &col1));
    state[row1][col1] = REVEALED;

    // 记录选择第一张牌的动作
    currentTime = time(NULL);
    elapsed = (int)(currentTime - startTime);
    addReplayMove(MOVE_SELECT_FIRST, row1, col1, -1, -1,
        board[row1][col1], -1, elapsed);

    displayBoard();

    // 选择第二张牌
    while (!selectCard(&row2, &col2));
    state[row2][col2] = REVEALED;

    // 记录选择第二张牌的动作
    currentTime = time(NULL);
    elapsed = (int)(currentTime - startTime);
    addReplayMove(MOVE_SELECT_SECOND, row1, col1, row2, col2,
        board[row1][col1], board[row2][col2], elapsed);

    displayRevealedBoard(row1, col1, row2, col2);

    if (board[row1][col1] == board[row2][col2]) {
        printf("匹配成功！\n");
        state[row1][col1] = MATCHED;
        state[row2][col2] = MATCHED;
        matchedPairs++;

        // 记录匹配成功的动作
        currentTime = time(NULL);
        elapsed = (int)(currentTime - startTime);
        addReplayMove(MOVE_MATCH, row1, col1, row2, col2,
            board[row1][col1], board[row2][col2], elapsed);
    }
    else {
        printf("不匹配！\n");
        printf("等待2秒后继续...\n");

        // 记录不匹配的动作
        currentTime = time(NULL);
        elapsed = (int)(currentTime - startTime);
        addReplayMove(MOVE_MISMATCH, row1, col1, row2, col2,
            board[row1][col1], board[row2][col2], elapsed);

        Sleep(2000);
        state[row1][col1] = HIDDEN;
        state[row2][col2] = HIDDEN;
    }

    moves++;
    currentReplay.totalMoves = moves;
}

// 检查游戏是否完成
static int isGameCompleted() {
    return matchedPairs == totalPairs;
}

// 加载最好成绩
static void loadBestRecords() {
    FILE* file = NULL;
    fopen_s(&file, RECORD_FILE, "rb");
    if (file != NULL) {
        // 读取所有记录（3个难度 × 2种记录）
        fread(bestRecords, sizeof(BestRecord), 3 * 2, file);
        fclose(file);
    }
}

// 保存最好成绩
static void saveBestRecords() {
    FILE* file = NULL;
    fopen_s(&file, RECORD_FILE, "wb");
    if (file != NULL) {
        // 保存所有记录（3个难度 × 2种记录）
        fwrite(bestRecords, sizeof(BestRecord), 3 * 2, file);
        fclose(file);
    }
    else {
        printf("无法保存最好成绩记录！\n");
    }
}

// 获取当前难度的最好成绩索引
static int getCurrentDifficultyIndex() {
    return currentDifficulty;
}

// 获取指定类型的最好成绩
static BestRecord* getBestRecord(RecordType type) {
    int difficultyIndex = getCurrentDifficultyIndex();
    // 找到对应类型的记录
    for (int i = 0; i < 2; i++) {
        if (bestRecords[difficultyIndex][i].type == type) {
            return &bestRecords[difficultyIndex][i];
        }
    }
    return &bestRecords[difficultyIndex][0]; // 默认返回第一个
}

// 检查并更新最好成绩（分别检查最少移动次数和最短时间）
static void checkAndUpdateBestRecords() {
    time_t currentTime = time(NULL);
    int elapsed = (int)(currentTime - startTime);
    currentReplay.totalTime = elapsed;

    // 获取当前难度的两种记录
    BestRecord* leastMovesRecord = getBestRecord(RECORD_LEAST_MOVES);
    BestRecord* fastestTimeRecord = getBestRecord(RECORD_FASTEST_TIME);

    printf("\n=== 游戏统计 ===\n");
    printf("本次游戏移动次数：%d\n", moves);
    printf("本次游戏用时：%02d:%02d\n", elapsed / 60, elapsed % 60);

    // 显示当前难度的最好成绩
    printf("\n=== 当前难度最好成绩 ===\n");

    // 显示最少移动次数记录
    printf("最少移动次数记录：\n");
    if (leastMovesRecord->bestMoves == 9999) {
        printf("  暂无记录\n");
    }
    else {
        struct tm* timeinfo = localtime(&leastMovesRecord->date);
        char timeStr[20];
        strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", timeinfo);
        printf("  移动次数：%d 次\n", leastMovesRecord->bestMoves);
        printf("  用时：%02d:%02d\n", leastMovesRecord->bestTime / 60, leastMovesRecord->bestTime % 60);
        printf("  记录时间：%s\n", timeStr);
    }

    // 显示最短时间记录
    printf("\n最短时间记录：\n");
    if (fastestTimeRecord->bestTime == 9999) {
        printf("  暂无记录\n");
    }
    else {
        struct tm* timeinfo = localtime(&fastestTimeRecord->date);
        char timeStr[20];
        strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", timeinfo);
        printf("  移动次数：%d 次\n", fastestTimeRecord->bestMoves);
        printf("  用时：%02d:%02d\n", fastestTimeRecord->bestTime / 60, fastestTimeRecord->bestTime % 60);
        printf("  记录时间：%s\n", timeStr);
    }

    // 检查是否打破了最少移动次数记录
    int isNewLeastMovesRecord = 0;
    if (moves < leastMovesRecord->bestMoves) {
        leastMovesRecord->bestMoves = moves;
        leastMovesRecord->bestTime = elapsed;
        leastMovesRecord->date = time(NULL);
        isNewLeastMovesRecord = 1;
        printf("\n🎉 恭喜你创造了新的最少移动次数记录！🎉\n");
        printf("新记录：%d 次移动，用时 %02d:%02d\n",
            moves, elapsed / 60, elapsed % 60);
    }
    else if (moves == leastMovesRecord->bestMoves && elapsed < leastMovesRecord->bestTime) {
        // 如果移动次数相同但时间更短，也更新最少移动次数记录
        leastMovesRecord->bestTime = elapsed;
        leastMovesRecord->date = time(NULL);
        printf("\n👍 平了最少移动次数记录，但用时更短！\n");
    }

    // 检查是否打破了最短时间记录
    int isNewFastestTimeRecord = 0;
    if (elapsed < fastestTimeRecord->bestTime) {
        fastestTimeRecord->bestMoves = moves;
        fastestTimeRecord->bestTime = elapsed;
        fastestTimeRecord->date = time(NULL);
        isNewFastestTimeRecord = 1;
        printf("\n🏆 恭喜你创造了新的最短时间记录！🏆\n");
        printf("新记录：用时 %02d:%02d，移动次数 %d 次\n",
            elapsed / 60, elapsed % 60, moves);
    }
    else if (elapsed == fastestTimeRecord->bestTime && moves < fastestTimeRecord->bestMoves) {
        // 如果时间相同但移动次数更少，也更新最短时间记录
        fastestTimeRecord->bestMoves = moves;
        fastestTimeRecord->date = time(NULL);
        printf("\n👍 平了最短时间记录，但移动次数更少！\n");
    }

    // 如果没有任何新记录
    if (!isNewLeastMovesRecord && !isNewFastestTimeRecord) {
        printf("\n离最好成绩还有差距：\n");
        printf("最少移动次数记录：还需要减少 %d 次移动\n",
            moves - leastMovesRecord->bestMoves);
        printf("最短时间记录：还需要减少 %d 秒\n",
            elapsed - fastestTimeRecord->bestTime);
    }

    // 保存记录到文件
    if (isNewLeastMovesRecord || isNewFastestTimeRecord) {
        saveBestRecords();
        printf("\n新记录已保存！\n");
    }

    // 保存回放记录
    if (isRecording) {
        saveReplayRecord();
    }
}

// 显示所有难度的最好成绩
static void displayAllBestRecords() {
    printf("\n=== 所有难度最好成绩 ===\n");

    char* difficultyNames[] = { "简单 (3×4)", "中等 (4×4)", "困难 (4×6)" };

    for (int difficulty = 0; difficulty < 3; difficulty++) {
        printf("\n--- %s ---\n", difficultyNames[difficulty]);

        // 找到该难度的两种记录
        BestRecord* leastMovesRecord = NULL;
        BestRecord* fastestTimeRecord = NULL;

        for (int i = 0; i < 2; i++) {
            if (bestRecords[difficulty][i].type == RECORD_LEAST_MOVES) {
                leastMovesRecord = &bestRecords[difficulty][i];
            }
            else if (bestRecords[difficulty][i].type == RECORD_FASTEST_TIME) {
                fastestTimeRecord = &bestRecords[difficulty][i];
            }
        }

        // 显示最少移动次数记录
        printf("最少移动次数记录：\n");
        if (leastMovesRecord->bestMoves == 9999) {
            printf("  暂无记录\n");
        }
        else {
            struct tm* timeinfo = localtime(&leastMovesRecord->date);
            char timeStr[20];
            strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", timeinfo);
            printf("  移动次数：%d 次\n", leastMovesRecord->bestMoves);
            printf("  用时：%02d:%02d\n", leastMovesRecord->bestTime / 60, leastMovesRecord->bestTime % 60);
            printf("  记录时间：%s\n", timeStr);
        }

        // 显示最短时间记录
        printf("\n最短时间记录：\n");
        if (fastestTimeRecord->bestTime == 9999) {
            printf("  暂无记录\n");
        }
        else {
            struct tm* timeinfo = localtime(&fastestTimeRecord->date);
            char timeStr[20];
            strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", timeinfo);
            printf("  移动次数：%d 次\n", fastestTimeRecord->bestMoves);
            printf("  用时：%02d:%02d\n", fastestTimeRecord->bestTime / 60, fastestTimeRecord->bestTime % 60);
            printf("  记录时间：%s\n", timeStr);
        }
    }
}

// 重置最好成绩
static void resetBestRecords() {
    printf("确定要重置所有难度的最好成绩吗？(1=是, 0=否): ");
    int confirm;
    if (scanf_s("%d", &confirm) == 1 && confirm == 1) {
        // 重置所有记录
        for (int difficulty = 0; difficulty < 3; difficulty++) {
            for (int type = 0; type < 2; type++) {
                bestRecords[difficulty][type].bestMoves = 9999;
                bestRecords[difficulty][type].bestTime = 9999;
                bestRecords[difficulty][type].date = 0;
            }
        }
        saveBestRecords();
        printf("所有最好成绩已重置！\n");
    }
    while (getchar() != '\n');  // 清空输入缓冲区
}

// 选择难度
static void selectDifficulty() {
    int choice;

    do {
        printf("\n=== 选择难度 ===\n");
        printf("1. 简单 (3×4, 6对)\n");
        printf("2. 中等 (4×4, 8对)\n");
        printf("3. 困难 (4×6, 12对)\n");
        printf("请选择 (1-3): ");

        if (scanf_s("%d", &choice) != 1) {
            printf("输入无效，请重新输入\n");
            while (getchar() != '\n');
            choice = 0;
            continue;
        }

        switch (choice) {
        case 1: setDifficulty(EASY); break;
        case 2: setDifficulty(MEDIUM); break;
        case 3: setDifficulty(HARD); break;
        default:
            printf("无效的选择，请重新输入\n");
            choice = 0;
            break;
        }
    } while (choice < 1 || choice > 3);
}

// 显示主菜单
static void displayMainMenu() {
    printf("\n=== 翻牌配对游戏 ===\n");
    printf("1. 开始新游戏\n");
    printf("2. 观看回放\n");
    printf("3. 查看最好成绩\n");
    printf("4. 选择难度 (当前: ");
    switch (currentDifficulty) {
    case EASY: printf("简单"); break;
    case MEDIUM: printf("中等"); break;
    case HARD: printf("困难"); break;
    }
    printf(")\n");
    printf("5. 重置最好成绩\n");
    printf("6. 退出游戏\n");
    printf("请选择 (1-6): ");
}

// 主函数
int main() {
    int choice = 0;

    // 加载最好成绩
    loadBestRecords();

    do {
        displayMainMenu();

        if (scanf_s("%d", &choice) != 1) {
            printf("输入无效，请重新输入\n");
            while (getchar() != '\n');
            continue;
        }

        switch (choice) {
        case 1: {
            int playAgain = 0;

            do {
                // 初始化游戏
                initBoard();

                printf("\n=== 翻牌配对游戏 ===\n");
                printf("规则：找到所有匹配的数字对！\n");
                printf("所有卡片初始状态都是 **\n");
                printf("翻开后会短暂显示数字，如果不匹配会返回 **\n");
                printf("匹配成功的卡片会一直显示数字\n");
                printf("（游戏过程会自动记录回放）\n\n");

                // 先显示所有卡片10秒钟
                displayAllCards();
                printf("10秒后卡片将隐藏...\n");

                // 倒计时显示
                for (int i = 10; i > 0; i--) {
                    printf("%d... ", i);
                    Sleep(1000); // 等待1秒
                }

                // 清屏
                system("cls");

                printf("=== 翻牌配对游戏 ===\n");
                printf("游戏开始！\n");

                // 游戏主循环
                while (!isGameCompleted()) {
                    displayBoard();
                    makeMove();
                }

                displayBoard();
                printf("\n恭喜！你完成了游戏！\n");

                // 检查并更新最好成绩
                checkAndUpdateBestRecords();

                printf("\n是否再玩一次？(1=是, 0=否): ");
                scanf_s("%d", &playAgain);
                while (getchar() != '\n');

            } while (playAgain);
            break;
        }

        case 2: {
            listReplayFiles();
            break;
        }

        case 3: {
            printf("\n1. 查看当前难度最好成绩\n");
            printf("2. 查看所有难度最好成绩\n");
            printf("请选择 (1-2): ");

            int subChoice;
            if (scanf_s("%d", &subChoice) == 1) {
                if (subChoice == 1) {
                    // 获取当前难度的两种记录
                    BestRecord* leastMovesRecord = getBestRecord(RECORD_LEAST_MOVES);
                    BestRecord* fastestTimeRecord = getBestRecord(RECORD_FASTEST_TIME);

                    printf("\n=== 当前难度最好成绩 ===\n");

                    // 显示最少移动次数记录
                    printf("最少移动次数记录：\n");
                    if (leastMovesRecord->bestMoves == 9999) {
                        printf("  暂无记录\n");
                    }
                    else {
                        struct tm* timeinfo = localtime(&leastMovesRecord->date);
                        char timeStr[20];
                        strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", timeinfo);
                        printf("  移动次数：%d 次\n", leastMovesRecord->bestMoves);
                        printf("  用时：%02d:%02d\n", leastMovesRecord->bestTime / 60, leastMovesRecord->bestTime % 60);
                        printf("  记录时间：%s\n", timeStr);
                    }

                    // 显示最短时间记录
                    printf("\n最短时间记录：\n");
                    if (fastestTimeRecord->bestTime == 9999) {
                        printf("  暂无记录\n");
                    }
                    else {
                        struct tm* timeinfo = localtime(&fastestTimeRecord->date);
                        char timeStr[20];
                        strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", timeinfo);
                        printf("  移动次数：%d 次\n", fastestTimeRecord->bestMoves);
                        printf("  用时：%02d:%02d\n", fastestTimeRecord->bestTime / 60, fastestTimeRecord->bestTime % 60);
                        printf("  记录时间：%s\n", timeStr);
                    }
                }
                else if (subChoice == 2) {
                    displayAllBestRecords();
                }
            }
            while (getchar() != '\n');

            printf("\n按任意键继续...");
            getchar();
            break;
        }

        case 4: {
            selectDifficulty();
            break;
        }

        case 5: {
            resetBestRecords();
            break;
        }

        case 6: {
            printf("感谢游玩！\n");
            break;
        }

        default: {
            printf("无效的选择，请重新输入\n");
            break;
        }
        }

    } while (choice != 6);

    // 防止窗口立即关闭
    printf("按任意键退出...");
    getchar();
    return 0;
}