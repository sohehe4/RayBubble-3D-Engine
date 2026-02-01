#include <math.h>
#include "mrc_base.h"
#include "mrc_win.h"
#include "mrc_menu.h"
#include "mrc_text.h"
#include "mrc_aux.h"
#include "Mrc_bmp.h"

#include "Maze.h"
#include "payment.h"
#include "MazeInit.h"



#include "WI_def.h"
#include "MyMaze.h"
#include "Vi_comm.h"


/*
以下是全局变量定义区
在mythroad平台下，全局变量不能在定义的时候初始化
比如，如下的全局变量定义方式是不支持的:
int32 main_menu = 0;
对全局变量的使用规则同样适用于静态局部变量。
*/

//主界面菜单句柄
int32 main_menu;
//设置菜单句柄
int32 main_setting_menu;
//应用使用的定时器句柄
int32 main_timer;
//游戏中途菜单句柄。
int32 main_game_menu;
//游戏结束时的选择菜单句柄
int32 main_gameOver_menu;

//用于触发游戏定购提示的变量
int32 Check_payment;

//保存游戏窗体句柄全局变量
int32 white_GameWinHandle;
//保存游戏状态。bit0=1表示要暂停AI刷屏。

int32 white_GameCtrFlag;
uint8	ColorR,ColorG,ColorB;


void main_new(int32 data);
void main_load(int32 data);
void white_checkAiTimer(int32 data);

//根据触摸屏的鼠标位置返回光标当前位置的对象。
//status:
//	0	非法的屏幕状态；
//	1	当前屏幕状态为游戏棋盘界面。
//mouse_x	屏幕X	轴坐标
//mouse_y	屏幕Y	轴坐标
//ItemType		返回对象类型
//	0	未知的错误类型。
//	1	游戏窗口内对象
//	2	标题行
//	3	底部菜单项
//ItemX、ItemY是返回对象在对象数组的下标位置。
//当ItemType=1时，是棋子在棋局数组的下标位置，
//当ItemType=2、3时，是菜单项的下标位置。
int32 white_MouseToItem(int32 status,int32 mouse_x,int32 mouse_y,int32 *ItemType,int32 *ItemCol,int32 *ItemRow);



//楼主fireseed（【VC无敌，英明神武，千秋万代，一统江湖！】
//—奶油狗）2006-06-03 15:14:59 在CSDN VC/MFC / 基础类 提问
  char   *myitoa(   int   value,   char   *str,   int   radix   )   
  {   
  	//static   char   szMap[]   =   {   //平台不支持静态局部变量、全局变量在声明时赋值。
  	char   szMap[]   =   {   
  	'0',   '1',   '2',   '3',   '4',   '5',   
  	'6',   '7',   '8',   '9',   'a',   'b',   
  	'c',   'd',   'e',   'f',   'g',   'h',   
  	'i',   'j',   'k',   'l',   'm',   'n',   
  	'o',   'p',   'q',   'r',   's',   't',   
  	'u',   'v',   'w',   'x',   'y',   'z'   
  	}; //   字符映射表   
  	int   nCount   =   -1,   nIndex;   
  	char   *pStr   =   str,   nTemp;   
  	unsigned   int   nValue   =   *(unsigned*)&value;
  	if   (   radix   >=   2   &&   radix   <=   36   )   
  	{   //   限制radix必须在2到36之间   
  		if   (   value   <   0   &&   radix   ==   10   )   
  		{   //   如果是负数就在首位添加负号，并将字符串前移   
  			*pStr++   =   '-';   
  			value   =   -value;   //转为正数，   
  		}   
  		do   { //   循环转换每一个数字，直到结束   
 			 pStr[   ++nCount   ]   =   szMap[   nValue   %   radix   ];   
  			nValue   /=   radix;   
  		}   while(   nValue   >   0   );   //   转换结束后字符串是翻的   
  		nIndex   =   (   nCount   +   1   )   /   2;   //   计算出一半的长度   
  		while(   nIndex--   >   0   )   {   //   将字符串的字符序翻转   
  			nTemp   =   pStr[   nIndex   ];   
  			pStr[   nIndex   ]   =   pStr[   nCount   -   nIndex   ];   
  			pStr[   nCount   -   nIndex   ]   =   nTemp;   
  		}   
  	}   
  	pStr[   nCount   +   1   ]   =   '\0';   //   置结束符   
  	return   str;   
  }   

//根据触摸屏的鼠标位置返回光标当前位置的对象。
//status:
//	0	非法的屏幕状态；
//	1	当前屏幕状态为游戏棋盘界面。
//mouse_x	屏幕X	轴坐标
//mouse_y	屏幕Y	轴坐标
//ItemType		返回对象类型
//	0	未知的错误类型。
//	1	游戏窗口内对象
//	2	标题行
//	3	底部菜单项
//ItemX、ItemY是返回对象在对象数组的下标位置。
//当ItemType=1时，是棋子在棋局数组的下标位置，
//当ItemType=2、3时，是菜单项的下标位置。
int32 white_MouseToItem(int32 status,int32 mouse_x,int32 mouse_y,int32 *ItemType,int32 *ItemCol,int32 *ItemRow)
{
	int8 i=0,j=0;
	if(!status||mouse_x<0||mouse_y<0)
	{
		*ItemType=SCREENITEM_None;
		*ItemCol=-1;
		*ItemRow=-1;
		return -1;
	}
	if(status!=SCREENSTATUS_GAME)
		return -1;
	if(mouse_y<DRAW_GameTop)
	{
		//用户鼠标点击的是标题栏，暂时不作处理。	
		*ItemType=SCREENITEM_TOP;
		*ItemCol=-1;
		*ItemRow=-1;		
	}
	else if(mouse_y<GameBottom)
	{
		//用户鼠标点击的是游戏区域，暂时不处理。	
		*ItemType=SCREENITEM_GAME;
		*ItemCol=-1;
		*ItemRow=-1;		
	}
	else
	{
		//用户鼠标点击的是底部菜单选择项，需要处理。
		*ItemType=SCREENITEM_BOTTEM;
		*ItemCol=mouse_x/(vwidth>>1);
		*ItemRow=0;
	}
	return 0;
}


/*
保存游戏状态
*/
void main_save(void){
   int32 f; 
   f = mrc_open("Maze.sav", MR_FILE_RDWR+MR_FILE_CREATE);
   if (f){
      mrc_seek(f, 0, MR_SEEK_SET);
      mrc_write(f,&MazeCtrl,sizeof(MAZE_CTRL_t));
      mrc_write(f,&gamestate,sizeof(gametype));
      if(MazeCtrl.MazeStatus>=Status_Reset)
      		mrc_write(f, MazeCtrl.Maze, MazeCtrl.width*MazeCtrl.height*sizeof(uint8));
      mrc_close(f);
   }
}

void main_ReadMazeHead(void){
   int32 f,ret; 	
   f = mrc_open("Maze.sav", MR_FILE_RDONLY);
   if (!f)
   	{
	   	SetMazeCtrlDefault();
   		return;
   	}
    mrc_seek(f, 0, MR_SEEK_SET);
    ret=mrc_read(f,&MazeCtrl,sizeof(MAZE_CTRL_t));
    if(ret<sizeof(MAZE_CTRL_t))
    {
		SetMazeCtrlDefault();
		mrc_close(f);
		return;
    }
    MazeCtrl.Maze=NULL;
    mrc_close(f);
    return;
}

void main_Read(void){
   int32 f,ret; 	
   f = mrc_open("Maze.sav", MR_FILE_RDONLY);
   mrc_memset(&gamestate,0,sizeof(gametype));
   if (!f)
   	{
	   	SetMazeCtrlDefault();
   		return;
   	}
    mrc_seek(f, 0, MR_SEEK_SET);
    ret=mrc_read(f,&MazeCtrl,sizeof(MAZE_CTRL_t));
    if(ret<sizeof(MAZE_CTRL_t))
    {
		SetMazeCtrlDefault();
		mrc_close(f);
		return;
    }
    
	switch(MazeCtrl.MazeStatus)
	{
		case	Status_GameOver:
			MazeCtrl.MazeStatus=Status_IDLE;
			MazeCtrl.MazeTimeCost=0;			
			MazeCtrl.cursor_x=0;			
			MazeCtrl.cursor_y=0;
			MazeCtrl.Maze=NULL; 
			break;
		case	Status_Initing:
			//游戏结束或者初始化中被关闭，则不会保存游戏状态，需要重新生成棋局。
			//则读取BlockSize、width、height，初始化MazeTimeCost、Maze、cursor_x、cursor_y。
			MazeCtrl.MazeStatus=Status_IDLE;
			MazeCtrl.MazeTimeCost=0;			
			MazeCtrl.cursor_x=0;			
			MazeCtrl.cursor_y=0;
			MazeCtrl.Maze=NULL; 
			break;
		case	Status_Reset:
		case	Status_Ready:
			//游戏已经初始化完毕，尚未开始玩，Maze[]中尚未包含玩的信息。
		case Status_Working:
			//游戏正在玩，Maze中包含了玩的信息。
			MazeCtrl.Maze=(uint8 *)mrc_malloc(MazeCtrl.width*MazeCtrl.height*sizeof(uint8));
			if(MazeCtrl.Maze==NULL)
			{
				MazeCtrl.MazeTimeCost=0;
				MazeCtrl.cursor_x=0;
				MazeCtrl.cursor_y=0;
				MazeCtrl.Maze=NULL; 
				MazeCtrl.MazeStatus=Status_Initing;  
				break;
			}
			ret=mrc_read(f,&gamestate,sizeof(gametype));
			if(ret!=sizeof(gametype))
			{
				mrc_memset(&gamestate,0,sizeof(gametype));
			}
			ret=mrc_read(f, MazeCtrl.Maze, MazeCtrl.width*MazeCtrl.height*sizeof(uint8));	
			if(ret< (MazeCtrl.width*MazeCtrl.height*sizeof(uint8)) )
			{
				mrc_free(MazeCtrl.Maze);
				MazeCtrl.Maze=NULL;  
				SetMazeCtrlDefault();
				mrc_memset(&gamestate,0,sizeof(gametype));
			}
			break;
		case	Status_IDLE:
		default:			
			//游戏尚未初始化，初始化BlockSize、width、height、MazeTimeCost、
			//Maze、cursor_x、cursor_y。			
			SetMazeCtrlDefault();
	}		      
   mrc_close(f);
}

/*
游戏结束后，显示的结果窗体的"返回"  键回调函数
*/
void white_gameOverCB(int32 data)
{   
   	if(main_timer)
   	{
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	}   
   	
   MazeDestroy();
   MazeCtrl.MazeStatus=Status_GameOver;
   GameExit();
   main_save();   
   mrc_winCloseNotShow();//关闭提示窗口
   mrc_winCloseNotShow();//关闭游戏窗口
   mrc_winCloseNotShow();//关闭主菜单。
   mrc_init();
}

void white_pay(int32 data)
{

	if(smsCharge("Maze")==FALSE)
	{
		//发送计费包失败。
		DBG_PRINTF(("发送计费包失败。"));
	}
   //这里先保存付费信息文件再进行付费短信发送
   //if (mrc_saveSid() == MR_SUCCESS)
   //{
   //发送付费信息
    //mrc_payment();
      
         //这里如果需要更完善的设计，可以考虑添加
         //操作对mrc_payment的返回值进行判断和处理。
      
   //}
   mrc_winClose();
   white_GameCtrFlag|=0x01;
   //重启被付费中断的white_checkAiTimer
   Check_payment=0;
   mrc_timerStart(main_timer, 50, 0, white_checkAiTimer, 0);
}

void white_quit(int32 data)
{
   //未付费，退出应用
   mrc_winCloseNotShow();
   mrc_winCloseNotShow();
   mrc_winCloseNotShow();
   white_GameCtrFlag|=0x01;
   	if(main_timer)
   	{
	   	mrc_timerStop(main_timer);
	   mrc_timerDelete(main_timer);
   	}   
   	main_timer=0;
   	main_save();
   MazeDestroy();
   MazeCtrl.MazeStatus=Status_IDLE;
   GameExit();
   mrc_init();
}

/*
游戏结束回调函数
*/
//void white_gameOverTimer(int32 data)
//{
   //创建一个用于显示比赛结果的Text窗体
   //mrc_platTextNew("\x6b\xd4\x8d\x5b\x7e\xd3\x67\x9c",//游戏结
      //"\x52\x29\x30\x2", 
      //MR_DIALOG_CANCEL, 0, NULL, white_gameOverCB);
//}
void GameOver_GoAgain(int32 data)//重新走一次  
{   
   	if(main_timer)
   	{
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	}   
   	
   //MazeDestroy(MazeCtrl.MazeStatus);
	GameExit();
   MazeCtrl.MazeStatus=Status_Reset;
   main_save();//先保存迷宫状态再释放迷宫空间。
   MazeDestroy();
   mrc_winCloseNotShow();//关闭提示窗口
   mrc_winCloseNotShow();//关闭游戏窗口
   mrc_winCloseNotShow();//关闭主菜单。


   mrc_winInit();
   mrc_clearScreen(0, 0, 0);   
   //创建定时器
   main_timer = mrc_timerCreate();
   white_GameCtrFlag|=0x01;
   main_load(data);   
}

void GameOver_NewMaze(int32 data)//重新生成迷宫 
{   
   	if(main_timer)
   	{
   	   mrc_timerStop(main_timer);
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	}   
   	
   MazeDestroy();
   GameExit();
   MazeCtrl.MazeStatus=Status_GameOver;
   main_save();
   
   mrc_winCloseNotShow();//关闭提示窗口
   mrc_winCloseNotShow();//关闭游戏窗口
   mrc_winCloseNotShow();//关闭主菜单。


   mrc_winInit();
   mrc_clearScreen(0, 0, 0);   
   //创建定时器
   main_timer = mrc_timerCreate();
   white_GameCtrFlag|=0x01;
   main_new(data);   
}

void GameOver_NextLevel(int32 data)//进入下一关
{   
	uint16 temp=1;
   	if(main_timer)
   	{
	   mrc_timerStop(main_timer);
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	}   
   	
   MazeDestroy();
   MazeCtrl.MazeStatus=Status_GameOver;
   if(MazeCtrl.MazeSize>5)
   	{
	   MazeCtrl.width=63;
	   MazeCtrl.height=63;
	   MazeCtrl.MazeSize=6;
   	}
   else
   	{
	   MazeCtrl.MazeSize++;
 	   MazeCtrl.width=((temp<<MazeCtrl.MazeSize)-1)&0xff;//=255
	   MazeCtrl.height=((temp<<MazeCtrl.MazeSize)-1)&0xff;//=255	   	
   	}

	GameExit();   		
   main_save();   
   mrc_winCloseNotShow();//关闭提示窗口
   mrc_winCloseNotShow();//关闭游戏窗口
   mrc_winCloseNotShow();//关闭主菜单。


   mrc_winInit();
   mrc_clearScreen(0, 0, 0);   
   //创建定时器
   main_timer = mrc_timerCreate();
   white_GameCtrFlag|=0x01;
   main_new(data);
}


void GameOver_Return(int32 data)//回到主菜单
{   
   	if(main_timer)
   	{
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	}   
   	
   MazeDestroy();
   MazeCtrl.MazeStatus=Status_GameOver;
   GameExit();
   main_save();   
   mrc_winCloseNotShow();//关闭提示窗口
   mrc_winCloseNotShow();//关闭游戏窗口
   mrc_winCloseNotShow();//关闭主菜单。
   mrc_init();//初始化主菜单。
}

void white_gameOverTimer(int32 data)
{
	if(MazeCtrl.MazeSize<6)//2^6=64
	{
	   main_gameOver_menu = mrc_platMenuNew("\x80\xdc\x52\x29\x55\x66", 2);//胜利啦
	   if (main_gameOver_menu != MR_FAILED){
	      mrc_platMenuSetItem(main_gameOver_menu, "\x91\xcd\x65\xb0\x8d\x70\x4e\x0\x6b\x21", 0, GameOver_GoAgain, 0);//重新走一次  
	      //mrc_platMenuSetItem(main_gameOver_menu, "\x91\xcd\x65\xb0\x75\x1f\x62\x10\x8f\xf7\x5b\xab", 1, GameOver_NewMaze, 0); //重新生成迷宫 
	      //mrc_platMenuSetItem(main_gameOver_menu, "\x8f\xdb\x51\x65\x4e\xb\x4e\x0\x51\x73", 2, GameOver_NextLevel, 0); //进入下一关
	      mrc_platMenuSetItem(main_gameOver_menu, "\x56\xde\x52\x30\x4e\x3b\x83\xdc\x53\x55", 1, GameOver_Return, 0); //回到主菜单
	      mrc_platMenuSetItem(main_gameOver_menu, "\x56\xde\x52\x30\x4e\x3b\x83\xdc\x53\x55", 2, GameOver_Return, 0); //回到主菜单    
	      mrc_platMenuShow(main_gameOver_menu);      
	   }else{
	      return;
	   }
	}else
	{
	   main_gameOver_menu = mrc_platMenuNew("\x80\xdc\x52\x29\x55\x66", 2);//胜利啦
	   if (main_gameOver_menu != MR_FAILED){
	      mrc_platMenuSetItem(main_gameOver_menu, "\x91\xcd\x65\xb0\x8d\x70\x4e\x0\x6b\x21", 0, GameOver_GoAgain, 0);//重新走一次  
	     // mrc_platMenuSetItem(main_gameOver_menu, "\x91\xcd\x65\xb0\x75\x1f\x62\x10\x8f\xf7\x5b\xab", 1, GameOver_NewMaze, 0); //重新生成迷宫 
	      mrc_platMenuSetItem(main_gameOver_menu, "\x56\xde\x52\x30\x4e\x3b\x83\xdc\x53\x55", 1, GameOver_Return, 0); //回到主菜单
	      mrc_platMenuSetItem(main_gameOver_menu, "\x56\xde\x52\x30\x4e\x3b\x83\xdc\x53\x55", 2, GameOver_Return, 0); //回到主菜单    
	      mrc_platMenuShow(main_gameOver_menu);      
	   }else{
	      return;
	   }	
	}
}

/*
游戏中检查电脑是否需要落子的定时器回调函数
*/
void white_checkAiTimer(int32 data)
{	
   //mrc_printf("white_checkAiTimer");

   //尚未进行定购提示
   if (gamestate.time_second> 30 && Check_payment)
   {
   		DBG_PRINTF(("检查定购关系!"));
         //尚未定购
         	Check_payment=0;
   }

	if(white_GameCtrFlag&0x01)
		PlayLoop();
	if(!gamestate.victoryflag)
	{
		mrc_timerStart(main_timer, 50, 0, white_checkAiTimer, 0);
	}
	else
	{
		mrc_timerStart(main_timer, 500, 0, white_gameOverTimer, 0);
	}
}

//主菜单中退出应用
void main_exit(int32 data){
	if(main_timer)
	{
	   mrc_timerDelete(main_timer);
	   main_timer=0;
	}
   mrc_winClose();
}

//游戏中点选"功能"后弹出菜单的"隐藏地图"
void GameFunc_HideMap(int32 data){
   white_GameCtrFlag|=0x01;
   gamestate.IsShowMap=0;
   mrc_winClose();
}


//游戏中点选"功能"后弹出菜单的"显示地图"
void GameFunc_ShowMap(int32 data){
   white_GameCtrFlag|=0x01;
   gamestate.IsShowMap=1;
   mrc_winClose();
}


//游戏中点选"功能"后弹出菜单的"继续游戏"
void GameFunc_back(int32 data){
   white_GameCtrFlag|=0x01;
   mrc_winClose();
}

//游戏中点选"功能"后弹出菜单的"退出游戏"
void GameFunc_exit(int32 data){
	white_GameCtrFlag&=0xFFFE;
   main_save();
   mrc_winCloseNotShow();
   mrc_winCloseNotShow();
   mrc_winCloseNotShow();
   white_GameWinHandle=-1;
   	if(main_timer)
   	{
	   	mrc_timerStop(main_timer);
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	}
   MazeDestroy();
   MazeCtrl.MazeStatus=Status_IDLE;
   GameExit();
   mrc_init();
}


//游戏界面下的事件处理函数
static void white_KeyHandler(int32 data, int32 type,int32 p1,int32 p2)
{int32 ItemType=0,ItemCol=0,ItemRow=0;
   //用于保存悔棋前状态的临时数组变量
   //DBG_PRINTF(("(type,p1,p2)=(%d,%d,%d)", type, p1, p2));
   //DBG_PRINTF(("type=%d, p1=%d, p2=%d", type, p1, p2));
   if(type == MR_KEY_PRESS)
   {
	   lasttimecount=mrc_getUptime();   
      switch(p1)
      {
         case MR_KEY_UP:
         	Keyboard[sc_UpArrow]=true;
       	DBG_PRINTF(("MR_KEY_PRESS  MR_KEY_UP"));
         	break;
         case MR_KEY_LEFT:
         	Keyboard[sc_LeftArrow]=true;
         	DBG_PRINTF(("MR_KEY_PRESS  MR_KEY_LEFT"));
         	break;
         case MR_KEY_DOWN:
         	Keyboard[sc_DownArrow]=true;
         	DBG_PRINTF(("MR_KEY_PRESS  MR_KEY_DOWN"));
         	break;
         case MR_KEY_RIGHT:
         	Keyboard[sc_RightArrow]=true;
         	DBG_PRINTF(("MR_KEY_PRESS  MR_KEY_RIGHT"));
            break;
         case MR_KEY_SOFTLEFT:
         	DBG_PRINTF(("MR_KEY_PRESS  MR_KEY_SOFTLEFT"));
         	break;
         case MR_KEY_SELECT:
         	Keyboard[sc_Enter]=true;
         	DBG_PRINTF(("MR_KEY_PRESS  MR_KEY_SELECT"));
            break;
         case MR_KEY_SOFTRIGHT:
               //游戏中点选"功能"后弹出菜单
               white_GameCtrFlag&=0xFFFE;//当需要显示其他菜单时，不再刷屏。
               //否则菜单屏幕将有闪烁感，让用户以为手机屏幕或者游戏有问题。
				//清空键盘状态，以免出现自动旋转、走子的情况。               
               //mrc_memset(Keyboard,0,sizeof(Keyboard));
               IN_StartAck();
               if(gamestate.IsShowMap)
             	{
	               main_game_menu = mrc_platMenuNew("\x0\x33\x0\x44\x96\x8f\x67\x3a\x8f\xf7\x5b\xab", 3);            
	               if (main_game_menu != MR_FAILED){
	                  mrc_platMenuSetItem(main_game_menu, "\x96\x90\x85\xcf\x57\x30\x56\xfe", 0, GameFunc_HideMap, 0);   // 关闭导航地图              	
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 1, GameFunc_back, 0);   // 继续游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 2, GameFunc_exit, 0);   // 退出游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 3, GameFunc_back, 0);   // 继续游戏	                  
	                  mrc_platMenuShow(main_game_menu);
	               }else
	               {
	                  return;
	               }
             	 }
               else
             	 {
	               main_game_menu = mrc_platMenuNew("\x0\x33\x0\x44\x96\x8f\x67\x3a\x8f\xf7\x5b\xab", 3);            
	               if (main_game_menu != MR_FAILED){
	                  mrc_platMenuSetItem(main_game_menu, "\x66\x3e\x79\x3a\x57\x30\x56\xfe", 0, GameFunc_ShowMap, 0);   // 显示导航地图            	
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 1, GameFunc_back, 0);   // 继续游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 2, GameFunc_exit, 0);   // 退出游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 3, GameFunc_back, 0);   // 继续游戏	                  
	                  mrc_platMenuShow(main_game_menu);
	               }else
	               {
	                  return;
	               }             	 
             	 }
            break;
         default:
            break;
      }
   }
   if(type == MR_KEY_RELEASE)
   	{
      switch(p1)
      {
         case MR_KEY_UP:
         	//white_checkAiTimer(data);
         	Keyboard[sc_UpArrow]=false;
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_UP"));
         	break;
         case MR_KEY_LEFT:
         	//white_checkAiTimer(data);
         	Keyboard[sc_LeftArrow]=false;
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_LEFT"));
         	break;
         case MR_KEY_DOWN:
         	//white_checkAiTimer(data);
         	Keyboard[sc_DownArrow]=false;
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_DOWN"));
         	break;
         case MR_KEY_RIGHT:
         	//white_checkAiTimer(data);
         	Keyboard[sc_RightArrow]=false;
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_RIGHT"));
            break;
         case MR_KEY_SOFTLEFT:
         	Keyboard[sc_Enter]=false;
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_SOFTLEFT"));
         	break;
         case MR_KEY_SELECT:
         	Keyboard[sc_Enter]=false;
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_SELECT"));
            break;
         case MR_KEY_SOFTRIGHT:
         	DBG_PRINTF(("MR_KEY_RELEASE  MR_KEY_SOFTRIGHT"));
            break;
         default:
            break;
      }       
   	}

   //首先检查当前窗口，若当前窗口是游戏界面方进行相关处理。
   //否则退出触摸屏检查。
   //if(mrc_getActiveWinId()!=white_GameWinHandle)
   //return;
   //检查是否有触摸屏按下事件并予以处理。
   if(type==MR_MOUSE_DOWN)
   {
	//首先要计算按压的位置。
	if(white_MouseToItem(SCREENSTATUS_GAME,p1,p2,&ItemType,&ItemCol,&ItemRow)<0)
		return;
      switch(ItemType)
      {		
      	case SCREENITEM_BOTTEM:
      		//用户底部的选择菜单项。      		
      		if(ItemCol==1&&ItemRow==0)
      		{
               //游戏中点选"功能"后弹出菜单
               white_GameCtrFlag&=0xFFFE;//当需要显示其他菜单时，不再刷屏。
               //否则菜单屏幕将有闪烁感，让用户以为手机屏幕或者游戏有问题。
				 //清空键盘状态，以免出现自动旋转、走子的情况。               
    	        //mrc_memset(Keyboard,0,sizeof(Keyboard));      		               
    	        IN_StartAck();
               if(gamestate.IsShowMap)
             	{
	               main_game_menu = mrc_platMenuNew("\x0\x33\x0\x44\x96\x8f\x67\x3a\x8f\xf7\x5b\xab", 3);            
	               if (main_game_menu != MR_FAILED){
	                  mrc_platMenuSetItem(main_game_menu, "\x96\x90\x85\xcf\x57\x30\x56\xfe", 0, GameFunc_HideMap, 0);   // 关闭导航地图              	
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 1, GameFunc_back, 0);   // 继续游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 2, GameFunc_exit, 0);   // 退出游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 3, GameFunc_back, 0);   // 继续游戏	                  
	                  mrc_platMenuShow(main_game_menu);
	               }else
	               {
	                  return;
	               }
             	 }
               else
             	 {
	               main_game_menu = mrc_platMenuNew("\x0\x33\x0\x44\x96\x8f\x67\x3a\x8f\xf7\x5b\xab", 3);            
	               if (main_game_menu != MR_FAILED){
	                  mrc_platMenuSetItem(main_game_menu, "\x66\x3e\x79\x3a\x57\x30\x56\xfe", 0, GameFunc_ShowMap, 0);   // 显示导航地图            	
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 1, GameFunc_back, 0);   // 继续游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 2, GameFunc_exit, 0);   // 退出游戏
	                  mrc_platMenuSetItem(main_game_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 3, GameFunc_back, 0);   // 继续游戏	                  
	                  mrc_platMenuShow(main_game_menu);
	               }else
	               {
	                  return;
	               }             	 
             	 }		
      		}
      		break;
      	default:
      		break;
      	}
   }   
}



//游戏界面窗体事件处理
static void white_WinHandler(int32 data,int32 eventId)
{
   mrc_printf("data=%d, eventId=%d", data, eventId);
   switch(eventId)
   {
   	case WIN_EVENT_SHOW:
   	{
           white_WinHandler(data, WIN_EVENT_REFRESH);
   		break;
   	}
   	case WIN_EVENT_PAUSE:
   		break;
   	case WIN_EVENT_REFRESH:
        mrc_refreshScreen(0, 0, 240, 320);
   		break;
   	case WIN_EVENT_EXIT:
   		break;
   	default:
   		break;
   }
}

//开始游戏
void Game_start(int32 data)
{
   //检查游戏定购信息前，允许运行游戏30秒。
   Check_payment = 1;
	white_GameCtrFlag|=0x01;   
   white_GameWinHandle=mrc_platWinNew(0, white_WinHandler, white_KeyHandler);
   MazeCreate(MazeCtrl.MazeStatus);
   InitGame(240,320,MazeCtrl.width,MazeCtrl.height,MazeCtrl.Maze);
   MazeCtrl.MazeStatus=Status_Working;
   mrc_timerStart(main_timer, 50, 0, white_checkAiTimer, 0);
   
}

//新游戏
void main_new(int32 data){ 
	main_ReadMazeHead();
	MazeCtrl.MazeStatus=Status_IDLE;
   Game_start(data);
}

//继续游戏
void main_load(int32 data){
   //重新读取游戏设置和进度
	main_Read();
   Game_start(data);
}

//帮助
void main_help(int32 data){
   mrc_platTextNew("\x5e\x2e\x52\xa9", "\x96\x8f\x67\x3a\x8f\xf7\x5b\xab\x73\xa9\x6c\xd5\xff\x1a\x0\xa\x0\x31\x30\x1\x63\x9\x54\x11\x4e\xa\x95\x2e\x52\x19\x52\x4d\x8f\xdb\xff\x1b\x0\xa\x0\x32\x30\x1\x63\x9\x54\x11\x4e\xb\x95\x2e\x52\x19\x54\xe\x90\x0\xff\x1b\x0\xa\x0\x33\x30\x1\x63\x9\x5d\xe6\x95\x2e\x52\x19\x54\x11\x5d\xe6\x8f\x6c\xff\x1b\x0\xa\x0\x34\x30\x1\x63\x9\x53\xf3\x95\x2e\x52\x19\x54\x11\x53\xf3\x8f\x6c\xff\x1b\x0\xa\x0\x35\x30\x1\x8f\xdb\x51\x65\x6e\x38\x62\xf\x75\x4c\x97\x62\x53\xef\x4e\xe5\x63\x9\x52\x9f\x80\xfd\x95\x2e\x0\x28\x53\xf3\x8f\x6f\x95\x2e\x0\x29\x90\x9\x62\xe9\x66\x3e\x79\x3a\x5b\xfc\x82\x2a\x57\x30\x56\xfe\x30\x2\x0\xa\x0\x36\x30\x1\x73\xa9\x5b\xb6\x4e\xce\x8f\xf7\x5b\xab\x5d\xe6\x4e\xa\x89\xd2\x8d\x70\x52\x30\x53\xf3\x4e\xb\x89\xd2\x76\x84\x7e\xc8\x70\xb9\x53\x73\x4e\x3a\x80\xdc\x52\x29\x30\x2", 
   	MR_DIALOG_CANCEL, 0, NULL, NULL);
}
//设置界面下的返回回调
void main_setting_cb(int32 data){
   mrc_winCloseNotShow();
   mrc_winCloseNotShow();
   	mrc_winCloseNotShow();//关闭主菜单。
   	if(main_timer)
   	{
	   mrc_timerDelete(main_timer);
	   main_timer=0;
   	} 
   	mrc_init();

}

//设置界面下的选择难度回调
void main_setting_maze_min(int32 data){
	MazeCtrl.height= (int8)data;
	MazeCtrl.width= (int8)data;
	MazeCtrl.MazeSize=4;
	if(MazeCtrl.Maze)
		mrc_free(MazeCtrl.Maze);
	MazeCtrl.Maze=NULL;
	MazeCtrl.MazeStatus=Status_Initing;
	main_save();
   mrc_platDialogNew("\x52\x1d\x7e\xa7", "\x0\x31\x0\x35\x0\x2a\x0\x31\x0\x35\x8f\xf7\x5b\xab", MR_DIALOG_OK,//15*15
       0, main_setting_cb, main_setting_cb);   
}

void main_setting_maze_small(int32 data){
	MazeCtrl.height= (int8)data;
	MazeCtrl.width= (int8)data;
	MazeCtrl.MazeSize=5;
	if(MazeCtrl.Maze)
		mrc_free(MazeCtrl.Maze);
	MazeCtrl.Maze=NULL;
	MazeCtrl.MazeStatus=Status_Initing;
	main_save();
   mrc_platDialogNew("\x66\x6e\x90\x1a", "\x0\x33\x0\x31\x0\x2a\x0\x33\x0\x31\x8f\xf7\x5b\xab", MR_DIALOG_OK,//31*31
       0, main_setting_cb, main_setting_cb);   
}

void main_setting_maze_big(int32 data){
	MazeCtrl.height= (int8)data;
	MazeCtrl.width= (int8)data;
	MazeCtrl.MazeSize=6;
	if(MazeCtrl.Maze)
		mrc_free(MazeCtrl.Maze);
	MazeCtrl.Maze=NULL;
	MazeCtrl.MazeStatus=Status_Initing;
	main_save();
   mrc_platDialogNew("\x4e\x13\x5b\xb6", "\x0\x36\x0\x33\x0\x2a\x0\x36\x0\x33\x8f\xf7\x5b\xab", MR_DIALOG_OK,//63*63
       0, main_setting_cb, main_setting_cb);   
}

//设置界面菜单
void main_setting(int32 data){
   main_setting_menu = mrc_platMenuNew("\x8f\xf7\x5b\xab\x96\xbe\x5e\xa6", 3);//难度选择          
   if (main_setting_menu != MR_FAILED){
      mrc_platMenuSetItem(main_setting_menu, "\x52\x1d\x7e\xa7", 0, main_setting_maze_min, 15);//初级15*15   
      mrc_platMenuSetItem(main_setting_menu, "\x66\x6e\x90\x1a", 1, main_setting_maze_small, 31); //普通31*31 
      mrc_platMenuSetItem(main_setting_menu, "\x4e\x13\x5b\xb6", 2, main_setting_maze_big, 63); //高级63*63
      mrc_platMenuShow(main_setting_menu);
      
   }else{
      return;
   }
}


/*
应用初始化函数
该函数在应用初始化期间被mythroad平台调用，可以在这个
函数中进行全局变量的初始化等工作。
返回值:
MR_SUCCESS  应用初始化成功
MR_FAILED      应用初始化失败
*/
int32 mrc_init(void)
{
   mrc_winInit();
 
   //white_boardInit();
   mrc_clearScreen(0, 0, 0);
   
   //创建定时器
   main_timer = mrc_timerCreate();
   ColorR=ColorG=ColorB=0;

   //读取游戏设置和进度
	main_ReadMazeHead();

   //若上次退出时状态为可以继续游戏
   if (MazeCtrl.MazeStatus>=Status_Ready){
      //创建主菜单
      main_menu = mrc_platMenuNew("\x0\x33\x0\x44\x96\x8f\x67\x3a\x8f\xf7\x5b\xab", 5);             // 3D随机迷宫
      if (main_menu != MR_FAILED){
         mrc_platMenuSetItem(main_menu, "\x7e\xe7\x7e\xed\x6e\x38\x62\xf", 0, main_load, 0);   // 继续游戏
         mrc_platMenuSetItem(main_menu, "\x65\xb0\x6e\x38\x62\xf", 1, main_new, 0);   // 新游戏
         mrc_platMenuSetItem(main_menu, "\x8b\xbe\x7f\x6e", 2, main_setting, 0);   // 设置
         mrc_platMenuSetItem(main_menu, "\x5e\x2e\x52\xa9", 3, main_help, 0);   // 帮助
         mrc_platMenuSetItem(main_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 4, main_exit, 0);   // 退出游戏
         mrc_platMenuSetItem(main_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 5, main_exit, 0);   // 点击返回键，退出游戏         
         mrc_platMenuShow(main_menu);
         
      }else{
         return MR_FAILED;
      }
   }else{
      main_menu = mrc_platMenuNew("\x0\x33\x0\x44\x96\x8f\x67\x3a\x8f\xf7\x5b\xab", 4);             // 3D随机迷宫
      if (main_menu != MR_FAILED){
         mrc_platMenuSetItem(main_menu, "\x65\xb0\x6e\x38\x62\xf", 0, main_new, 0);   // 新游戏
         mrc_platMenuSetItem(main_menu, "\x8b\xbe\x7f\x6e", 1, main_setting, 0);   // 设置
         mrc_platMenuSetItem(main_menu, "\x5e\x2e\x52\xa9", 2, main_help, 0);   // 帮助
         mrc_platMenuSetItem(main_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 3, main_exit, 0);   // 退出游戏
         mrc_platMenuSetItem(main_menu, "\x90\x0\x51\xfa\x6e\x38\x62\xf", 4, main_exit, 0);   // 点击返回键，退出游戏         
         mrc_platMenuShow(main_menu);
         
      }else{
         return MR_FAILED;
      }
   }
   return MR_SUCCESS;


/*      
      if (main_timer){
         mrc_timerStart(main_timer, 3000, 0, main_timerCB3, 1);
      }
      main_timer = mrc_timerCreate();
      if (main_timer){
         mrc_timerStart(main_timer, 5000, 0, main_timerCB5, 1);
      }
      main_timer = mrc_timerCreate();
      if (main_timer){
         mrc_timerStart(main_timer, 1000, 0, main_timerCB1, 1);
      }
 */
   

}


int32 mrc_event(int32 code, int32 param0, int32 param1)
{
   mrc_winEvent(code, param0, param1);
   return MR_SUCCESS;
}


int32 mrc_pause(void)
{
   return 0;
}


int32 mrc_resume(void)
{
   mrc_winResume();
   return 0;
}


int32 mrc_exitApp(void)
{
   return 0;
}

int32 mrc_extRecvAppEventEx(void)
{
	return 0;
}

int32 mrc_extRecvAppEvent(void)
{
	return 0;
}
