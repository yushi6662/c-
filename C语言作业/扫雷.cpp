#include <stdio.h>
#include <windows.h>
#include <time.h>
#include <conio.h>

// ===================== 1. 常量与结构体定义 =====================
// 颜色常量（Windows控制台：背景色(高4位)+前景色(低4位)）
#define COLOR_DEFAULT    0x07  // 默认：黑底白字
#define COLOR_BLACK_BLOCK 0x00 // 全黑方块：黑底黑字
#define COLOR_WHITE_BLOCK 0x77 // 全白方块：白底白字
#define COLOR_MINE       0x04  // 雷：黑底红字
#define COLOR_NUMBER     0x02  // 数字：黑底绿字
#define COLOR_FLAG       0x06  // 标记：黑底黄字
#define COLOR_CURSOR     0x0E  // 光标：黑底黄字

// 棋盘尺寸与雷数（可修改）
#define ROWS 10    // 行数
#define COLS 10    // 列数
#define MINE_COUNT 15 // 总雷数

// 单个格子状态结构体
typedef struct {
	int isMine;        // 0=非雷，1=雷
	int isRevealed;    // 0=未翻开，1=已翻开
	int isFlagged;     // 0=未标记，1=已标记
	int adjacentMines; // 周围雷数
} Cell;

// 游戏全局状态结构体
typedef struct {
	Cell board[ROWS][COLS]; // 棋盘
	int mineCount;          // 总雷数
	int revealedCount;      // 已翻开的非雷格子数
	int isGameOver;         // 0=进行中，1=失败，2=胜利，3=退出
	int cursorX;            // 光标行位置
	int cursorY;            // 光标列位置
} Game;

// ===================== 2. 基础工具函数 =====================
// 设置控制台颜色
void setColor(int color) {
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(hConsole, color);
}

// 清屏（Windows用cls，Linux用clear）
void clearScreen() {
	system("cls");
}

// 隐藏光标（使界面更美观）
void hideCursor() {
	HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO cursorInfo;
	GetConsoleCursorInfo(handle, &cursorInfo);
	cursorInfo.bVisible = 0; // 隐藏光标
	SetConsoleCursorInfo(handle, &cursorInfo);
}

// ===================== 3. 文件操作（存档/读档） =====================
// 保存游戏进度到文件
void saveGame(Game *game) {
	FILE *file = fopen("minegame_save.dat", "wb");
	if (file) {
		fwrite(game, sizeof(Game), 1, file);
		fclose(file);
		setColor(COLOR_NUMBER);
		printf("存档成功！按任意键继续...");
		getch();
		setColor(COLOR_DEFAULT);
	} else {
		setColor(COLOR_MINE);
		printf("存档失败！按任意键继续...");
		getch();
		setColor(COLOR_DEFAULT);
	}
}

// 从文件加载游戏进度
int loadGame(Game *game) {
	FILE *file = fopen("minegame_save.dat", "rb");
	if (file) {
		fread(game, sizeof(Game), 1, file);
		fclose(file);
		return 1; // 加载成功
	}
	return 0; // 无存档
}

// ===================== 4. 游戏逻辑核心 =====================
// 初始化棋盘：布雷+计算周围雷数
void initBoard(Game *game) {
	// 1. 初始化所有格子为默认状态
	for (int i = 0; i < ROWS; i++) {
		for (int j = 0; j < COLS; j++) {
			game->board[i][j].isMine = 0;
			game->board[i][j].isRevealed = 0;
			game->board[i][j].isFlagged = 0;
			game->board[i][j].adjacentMines = 0;
		}
	}
	
	// 2. 随机布雷
	srand((unsigned int)time(NULL)); // 随机数种子
	int minesPlaced = 0;
	while (minesPlaced < MINE_COUNT) {
		int x = rand() % ROWS;
		int y = rand() % COLS;
		if (!game->board[x][y].isMine) { // 避免重复布雷
			game->board[x][y].isMine = 1;
			minesPlaced++;
		}
	}
	
	// 3. 计算每个格子周围的雷数
	for (int i = 0; i < ROWS; i++) {
		for (int j = 0; j < COLS; j++) {
			if (game->board[i][j].isMine) continue; // 雷不需要计算
			int count = 0;
			// 遍历8个相邻格子
			for (int dx = -1; dx <= 1; dx++) {
				for (int dy = -1; dy <= 1; dy++) {
					int nx = i + dx;
					int ny = j + dy;
					// 边界检查：确保相邻格子在棋盘内
					if (nx >= 0 && nx < ROWS && ny >= 0 && ny < COLS) {
						if (game->board[nx][ny].isMine) count++;
					}
				}
			}
			game->board[i][j].adjacentMines = count;
		}
	}
	
	// 初始化游戏状态
	game->mineCount = MINE_COUNT;
	game->revealedCount = 0;
	game->isGameOver = 0;
	game->cursorX = 0; // 光标初始位置
	game->cursorY = 0;
}

// 递归翻开格子（空白格自动扩展）
void revealCell(Game *game, int x, int y) {
	// 边界/状态检查：越界、已翻开、已标记，直接返回
	if (x < 0 || x >= ROWS || y < 0 || y >= COLS) return;
	if (game->board[x][y].isRevealed || game->board[x][y].isFlagged) return;
	
	// 标记为已翻开
	game->board[x][y].isRevealed = 1;
	
	// 踩雷：游戏失败
	if (game->board[x][y].isMine) {
		game->isGameOver = 1;
		return;
	}
	
	// 非雷格子：已翻开数量+1
	game->revealedCount++;
	
	// 空白格（周围无雷）：递归翻开周围格子
	if (game->board[x][y].adjacentMines == 0) {
		for (int dx = -1; dx <= 1; dx++) {
			for (int dy = -1; dy <= 1; dy++) {
				revealCell(game, x + dx, y + dy);
			}
		}
	}
	
	// 检查胜利：已翻开非雷格子数 = 总格子数 - 雷数
	if (game->revealedCount == ROWS * COLS - MINE_COUNT) {
		game->isGameOver = 2;
	}
}

// 标记/取消标记格子
void toggleFlag(Game *game, int x, int y) {
	// 边界/已翻开检查：只能标记未翻开的格子
	if (x < 0 || x >= ROWS || y < 0 || y >= COLS) return;
	if (game->board[x][y].isRevealed) return;
	
	// 切换标记状态
	game->board[x][y].isFlagged = !game->board[x][y].isFlagged;
}

// ===================== 5. 界面绘制 =====================
// 绘制单个格子（核心：全黑/全白方块），带光标高亮
void drawCell(Game *game, int x, int y) {
	Cell cell = game->board[x][y];
	
	// 如果是光标位置，改变背景色
	if (x == game->cursorX && y == game->cursorY) {
		setColor(COLOR_CURSOR);
	}
	
	if (cell.isRevealed) {
		if (cell.isMine) { // 雷：红字炸弹
			setColor(COLOR_MINE);
			printf("💣 ");
		} else if (cell.adjacentMines == 0) { // 无雷：全白方块
			if (x == game->cursorX && y == game->cursorY) {
				setColor(COLOR_CURSOR);
			} else {
				setColor(COLOR_WHITE_BLOCK);
			}
			printf("  "); // 2个空格 = 方块大小
		} else { // 有雷数：绿字数字
			setColor(COLOR_NUMBER);
			printf("%2d", cell.adjacentMines);
		}
	} else {
		if (cell.isFlagged) { // 已标记：黄字旗子
			setColor(COLOR_FLAG);
			printf("🚩 ");
		} else { // 未翻开：全黑方块
			if (x == game->cursorX && y == game->cursorY) {
				setColor(COLOR_CURSOR);
			} else {
				setColor(COLOR_BLACK_BLOCK);
			}
			printf("  "); // 2个空格 = 方块大小
		}
	}
	setColor(COLOR_DEFAULT); // 恢复默认颜色
}

// 绘制完整棋盘与界面
void drawBoard(Game *game) {
	clearScreen();
	
	// 1. 标题与游戏状态
	setColor(COLOR_NUMBER);
	printf("===================== 扫雷游戏 =====================\n");
	setColor(COLOR_DEFAULT);
	printf("雷数：%d  |  已翻开：%d  |  状态：", game->mineCount, game->revealedCount);
	if (game->isGameOver == 0) printf("进行中");
	else if (game->isGameOver == 1) { setColor(COLOR_MINE); printf("失败（踩雷）"); }
	else if (game->isGameOver == 2) { setColor(COLOR_NUMBER); printf("胜利！"); }
	setColor(COLOR_DEFAULT);
	printf("\n=====================================================\n");
	
	// 2. 列坐标（顶部）
	printf("   "); // 左对齐行坐标
	for (int j = 0; j < COLS; j++) {
		printf("%2d", j); // 列号（0~9）
	}
	printf("\n");
	
	// 3. 棋盘主体（每行+行坐标）
	for (int i = 0; i < ROWS; i++) {
		printf("%2d ", i); // 行号（0~9）
		for (int j = 0; j < COLS; j++) {
			drawCell(game, i, j);
		}
		printf("\n");
	}
	
	// 4. 操作说明
	printf("\n操作说明：\n");
	printf("WASD/方向键 - 移动光标 | 空格 - 翻开格子 | F - 标记/取消标记\n");
	printf("S - 存档 | Q - 退出 | 当前光标位置: (%d, %d)\n", game->cursorX, game->cursorY);
}

// ===================== 6. 键盘输入处理 =====================
// 处理键盘输入（移动光标、翻开、标记等）
void handleKeyboardInput(Game *game) {
	if (_kbhit()) {
		int key = _getch();
		
		// 如果是方向键，需要读取第二个字节
		if (key == 0xE0) {
			key = _getch();
			switch (key) {
				case 72: // 上箭头
				if (game->cursorX > 0) game->cursorX--;
				break;
				case 80: // 下箭头
				if (game->cursorX < ROWS - 1) game->cursorX++;
				break;
				case 75: // 左箭头
				if (game->cursorY > 0) game->cursorY--;
				break;
				case 77: // 右箭头
				if (game->cursorY < COLS - 1) game->cursorY++;
				break;
			}
		} else {
			switch (key) {
				case 'w': case 'W': // 上
				if (game->cursorX > 0) game->cursorX--;
				break;
				case 's': case 'S': // 下
				if (game->cursorX < ROWS - 1) game->cursorX++;
				break;
				case 'a': case 'A': // 左
				if (game->cursorY > 0) game->cursorY--;
				break;
				case 'd': case 'D': // 右
				if (game->cursorY < COLS - 1) game->cursorY++;
				break;
				case ' ': // 空格键：翻开格子
				if (game->isGameOver == 0) {
					revealCell(game, game->cursorX, game->cursorY);
				}
				break;
				case 'f': case 'F': // F键：标记/取消标记
				if (game->isGameOver == 0) {
					toggleFlag(game, game->cursorX, game->cursorY);
				}
				break;
				case 'q': case 'Q': // Q键：退出
				game->isGameOver = 3;
				break;
				case 's': // S键：存档（已在上面的case中处理移动，这里需要单独处理）
				if (game->isGameOver == 0) saveGame(game);
				break;
			}
		}
	}
}

// ===================== 7. 主函数（程序入口） =====================
int main() {
	Game game;
	char choice;
	
	// 隐藏控制台光标
	hideCursor();
	
	// 1. 检查存档，询问是否继续
	if (loadGame(&game)) {
		clearScreen();
		setColor(COLOR_NUMBER);
		printf("检测到存档，是否继续游戏？(Y/N)：");
		setColor(COLOR_DEFAULT);
		scanf("%c", &choice);
		getchar(); // 吸收回车
		if (choice != 'Y' && choice != 'y') {
			initBoard(&game); // 不继续，初始化新游戏
		}
	} else {
		initBoard(&game); // 无存档，直接新游戏
	}
	
	// 2. 游戏主循环
	while (1) {
		drawBoard(&game); // 绘制界面
		handleKeyboardInput(&game); // 处理键盘输入
		
		// 游戏结束判断
		if (game.isGameOver == 1 || game.isGameOver == 2) {
			// 失败时显示所有雷
			if (game.isGameOver == 1) {
				for (int i = 0; i < ROWS; i++) {
					for (int j = 0; j < COLS; j++) {
						if (game.board[i][j].isMine) {
							game.board[i][j].isRevealed = 1;
						}
					}
				}
			}
			drawBoard(&game); // 重绘结束界面
			setColor(COLOR_DEFAULT);
			printf("按任意键退出...");
			getch();
			break;
		}
		if (game.isGameOver == 3) { // 主动退出
			clearScreen();
			printf("已退出游戏！\n");
			break;
		}
		
		Sleep(50); // 降低CPU占用
	}
	
	return 0;
}
