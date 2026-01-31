#include "WI_def.h"
/*
=============================================================================

						   WOLFENSTEIN 3-D

					  An Id Software production

						   by John Carmack

=============================================================================
*/

#define FOCALLENGTH     0x5800		/* in global coordinates */

char str[80], str2[20];

int viewwidth, viewheight;
int viewwidthwin, viewheightwin; /* for borders */
int xoffset, yoffset;
int vwidth, vheight; /* size of screen */
int viewsize;

int centerx;
int shootdelta;			/* pixels away from centerx a target can be */

boolean startgame,loadedgame;
int mouseadjustment;

long frameon;
long lasttimecount;
fixed viewsin, viewcos;
fixed viewx, viewy;		/* the focal point */
int pixelangle[MAXVIEWWIDTH];
long finetangent[FINEANGLES/4];//0到90度的正切值。精确到0.1度，即[0,900)。
int horizwall[MAXWALLTILES], vertwall[MAXWALLTILES];

char configname[13] = "config.";

fixed sintable[ANGLES+ANGLES/4+1], *costable;//360度的正弦值。

uint16 MazeWidth,MazeHeight;
byte *pMap;
uint16 *pPic[8];//图片缓冲，色深16bit
mr_bitmapSt bitmapInfo;



/*
========================
=
= FixedByFrac (FixedMul)
=
= multiply two 16/16 bit, 2's complement fixed point numbers
=
========================
*/
#ifdef __SYMBIAN32__
	fixed FixedByFrac(fixed a, fixed b)
	{
		int ret;

		// multiply the values -> r6:r7
		asm volatile ( "SMULL r6, r7, %0, %1" : : 
					   "r"(a), "r"(b) : "r6", "r7" );
		// shift away the lowest 16 bits of result precision 
		asm volatile ( "MOV r6, r6, LSR #16" : : : "r6" );
		// or the halfwords together
		asm volatile ( "ORR r6, r6, r7, LSL #16" : : : "r6" );
		// store in memory for return
		asm volatile ( "STR r6, %0" : "=m"(ret) );
 
		return ret;
	}
#else
	#ifdef NOASM
		#if defined(__INTEL_COMPILER)
			typedef int64 int64_t;
		#endif
		#if defined(__ARM7_COMPILER)
			typedef __int64 int64_t;
		#endif
		fixed FixedByFrac(fixed a, fixed b)
		{
			int64_t ra = a;
			int64_t rb = b;
			int64_t r;
			
			r = ra * rb;
			r >>= TILESHIFT;
			return (fixed)r;
		}
	#endif
#endif


/*
=====================
=
= CalcTics
=计算两个帧之间相隔的的滴答数。
=大致上是秒数(通常是零点零几秒)乘以70。
=如果滴答数大于10，则限制为10。
=====================
*/

void CalcTics(void)
{
	int newtime;
	int ticcount;
	
	ticcount = 0 + 1; /* 35 Hz */
	
	/* glossing over a bug in the deathcam code.. */
	newtime = mrc_getUptime();
	if ((newtime - lasttimecount) < 0)
		lasttimecount=newtime;
		
	do {
		newtime = mrc_getUptime();
		tics = (newtime - lasttimecount)/20;//除以20是调节速度。
		if(tics<0)
			tics=-tics;
	} while (tics <= ticcount);
	
	lasttimecount = newtime;
	
	if (tics > MAXTICS)
	  tics = MAXTICS;
	//tics%=MAXTICS;
}


/*
==================
=
= BuildTables
=
==================
*/

static double radtoint ;//radtoint = (double)FINEANGLES/2.0/PI;单位是0.1度/弧度

void BuildTables(void)
{
	int i;
	double tang, angle, anglestep;
	fixed value;

/* calculate fine tangents */

	finetangent[0] = 0;
	for (i = 1; i < FINEANGLES/8; i++) { // 1 到45度
		tang = tan((double)i/radtoint);// 1到45度对应的正切值。
		finetangent[i] =(long) (tang*TILEGLOBAL);
		finetangent[FINEANGLES/4-1-i] =(long) (TILEGLOBAL/tang);// 45度到90度用近似计算?
	}
	
	/* fight off asymptotic behaviour at 90 degrees */
	finetangent[FINEANGLES/4-1] = finetangent[FINEANGLES/4-2]+1;
	
//
// costable overlays sintable with a quarter phase shift
// ANGLES is assumed to be divisable by four
//

	angle = 0.0;
	anglestep = PI/2.0/ANGLEQUAD;
	for (i = 0; i <= ANGLEQUAD; i++) {
		value =(long) (GLOBAL1*sin(angle));
		
		sintable[i] = 
		sintable[i+ANGLES] =  
		sintable[ANGLES/2-i] = value;
		
		sintable[ANGLES-i] =
		sintable[ANGLES/2+i] = -value;
		
		angle += anglestep;
	}
}

/*
===================
=
= SetupWalls
=
= Map tile values to scaled pics
=
===================
*/

void SetupWalls(void)
{
	int i;

	for (i=1;i<MAXWALLTILES;i++)
	{
		horizwall[i]=(i-1)*2;
		vertwall[i]=(i-1)*2+1;
	}
}



void NewViewSize(int width)
{

	//if (width > 12)
	//	width = 12;
	if (width < 4)
		width = 4;	
	
	if (width==12) 
	{
		viewwidthwin = 176;
		viewheightwin = 208;
		viewsize = 12;//这个12是什么含义呢?

		viewwidth = 176;
		viewheight = 208;

		centerx = viewwidth/2-1;
		shootdelta = viewwidth/10;

		yoffset = 0;
		xoffset = 0;
	} else 
	{
		if ((width*16) > vwidth)
			width = vwidth / 16;
		
		if ((width*16*HEIGHTRATIO) > (vheight - 40/*vheight/208*/))
			width = (vheight - 40/*vheight/208*/)/8;
		
		viewwidthwin = width*16/*176/vwidth*/;
		viewheightwin =(int) (width*16*HEIGHTRATIO)/*176/vwidth*/;
		viewsize = width/*176/vwidth*/;
		
		viewwidth = width*16;
		viewheight =(int) (width*16*HEIGHTRATIO);
		if (viewheight%2) {
			viewheight+=1;
			viewheightwin+=1;
	}
	
	centerx = viewwidth/2-1;
	shootdelta = viewwidth/10;
	
	//yoffset = (vheight-STATUSLINES/*vheight/208*/-viewheight)/2;
	//xoffset = (vwidth-viewwidth)/2
	yoffset = 0;
	xoffset = 0;
	}
	yoffset=DRAW_GameTop;
	GameBottom=DRAW_GameTop+viewheight;
//
// calculate trace angles and projection constants
//
	CalcProjection(FOCALLENGTH);

}


/*
==========================
=
= InitGame
=
= Load a few things right away
=
==========================
*/

void InitVariable_main(void)
{
	radtoint = (double)FINEANGLES/2.0/PI;
	costable = sintable+(ANGLES/4);
}

int32 InitGame(uint16 ScreenWidth,uint16 ScreenHeight,uint16 nMazeWidth,uint16 nMazeHeight,byte *Maze)
{
	//
	//MM_Startup(); 
	//页面文件
	//PM_Startup();
	//Cache缓冲文件
	//CA_Startup();
	//视频子系统初始化
	//vwidth=176;
	//vheight=208;	
	vwidth=ScreenWidth;
	vheight=ScreenHeight;
	MazeWidth=nMazeWidth;
	MazeHeight=nMazeHeight;		
	pMap=Maze;
	gamestate.time_old=mrc_getUptime();
	
	gamestate.victoryflag = false;

	mrc_bitmapGetInfo(30,&bitmapInfo);	 


 	InitVariable_play();
 	InitVariable_draw();
 	InitVariable_main();
 	InitVariable_game();
 	InitVariable_agent();
 	InitVariable_act3();
 	InitVariable_MyThroad();
 	InitVariable_Vi_comm();

	
	VW_Startup();
	//输入设备初始化
	IN_Startup();
	memset (buttonstate,0,sizeof(buttonstate));	
	//声音初始化
	//SD_Startup();
	//用户管理初始化
	//US_Startup();
	
//
// build some tables
//
/*
	for (i = 0;i < MAPSIZE; i++)
	{
		farmapylookup[i] = i*64;
	}
*/
	//ReadConfig();

	BuildTables();
	SetupWalls();
	viewsize=15;
	NewViewSize(viewsize);
	SetupGameLevel();
	playstate = lasttimecount = 0;	
	frameon = 0;
	anglefrac = 0;
	return 0;
}

void GameExit(void)//退出游戏前释放内存。
{
	//释放图片缓冲区内存空间
	//清除gamestate中保存的游戏状态。
	IN_Shutdown();//关闭键盘，清除键盘信息。
	mrc_memset(&gamestate,0,sizeof(gamestate));
}
