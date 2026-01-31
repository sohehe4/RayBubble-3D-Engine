#ifndef __MY_MAZE_H__
#define  __MY_MAZE_H__

int32 InitGame(uint16 ScreenWidth,uint16 ScreenHeight,uint16 nMazeWidth,uint16 nMazeHeight,byte *Maze);
void	PlayLoop (void);
void GameExit(void);//退出游戏前释放内存。
#endif
