#ifndef __MAZEINIT_H__
#define __MAZEINIT_H__

// #define SYS_WIN32
#define TEST_DEBUG

#define MAZE_FALSE 0
#define MAZE_TRUE 1

#define MAX_TIME 150
#define MAZE_POS(col,row,width)  ((col) + (row) * (width))
#define AI_RANDOMNESS //if uncommented, it will randomly order similarly evaluated moves, so that it will play slightly differently each time

#define	SEARCH_STATUS_BLOCK	0x00//从来没有访问过或者是阻塞时，置为0
#define	SEARCH_STATUS_Up			0x01//上方已访问过。注意是位操作。
#define	SEARCH_STATUS_Down		0x02//下方已访问过。
#define	SEARCH_STATUS_Left		0x04//左方已访问过。
#define	SEARCH_STATUS_Right		0x08//右方已访问过。
#define	SEARCH_STATUS_NoWall	0x80//障碍物被清除。


#define	MAZE_MIN_WIDTH 5//迷宫的最小宽度
#define	MAZE_MIN_HEIGHT 5//迷宫的最小高度   
#define	MAZE_SIZE_MAX 255
#define	MAZE_MAX_WIDTH MAZE_SIZE_MAX//迷宫的最大宽度
#define	MAZE_MAX_HEIGHT MAZE_SIZE_MAX//迷宫的最大高度   

typedef enum
{
	ERR_FAILED=-1,
	ERR_SUCC=0
}MAZE_ERR_t;

typedef enum
{
	Status_GameOver=0,//游戏结束，*Maze不为NULL。存盘时不保存迷宫。
	Status_IDLE=1,//这是迷宫生成过程中的状态，不应作为CreateMaze()的输入。游戏尚未初始化，*Maze为NULL。存盘时不保存迷宫。
	Status_Initing=2,//游戏正在初始化中，*Maze不为NULL。存盘时不保存迷宫。
	Status_Reset=3,//迷宫不变，重新开始。这个中间状态不可能存盘。
	Status_Ready=4,//游戏已经初始化完毕，尚未开始玩，Maze[]中尚未包含玩的信息。退出时将迷宫存盘
	Status_Working=5//游戏正在玩，Maze中包含了玩的信息。退出时将迷宫存盘。
}STATUS_t;

typedef struct
{
	uint8 row;//模拟堆栈记录的迷宫Maze的数组行坐标
	uint8 col;//模拟堆栈记录的迷宫Maze的数组列坐标
}NODE_t;

typedef struct
{
	uint8 MazeStatus;		//迷宫的状态。参见枚举类型STATUS_t
	uint16 MazeSize;//迷宫的边长，该参数和width、height存在冗余。
	uint32 MazeTimeCost;	
	uint8 width;	//迷宫的地砖列数(宽度)。
	uint8 height;	//迷宫的地砖行数(高度)。
	uint8 cursor_x;	//当前用户的地砖位置X。
	uint8 cursor_y;	//当前用户的地砖位置Y。
	uint8 *Maze;	//迷宫数组指针
}MAZE_CTRL_t;


//创建一个width列宽、height行高的迷宫。创建成功则函数返回值为0，
//*Maze返回迷宫指针。
int32 MazeCreate(STATUS_t StatusCmd);
//释放一个迷宫。释放后DestroyMaze负责将指针置为NULL，将Maze_width、Maze_height置为0。
void MazeDestroy(void);
void SetMazeCtrlDefault(void);
extern MAZE_CTRL_t MazeCtrl;
#endif
