#include "WI_def.h"
#ifdef SDK_MOD
#include "assert.h"
#define Myassert(a)  assert(a)
#else
#define Myassert(a) 
#endif
/* C AsmRefresh() and related code
   originally from David Haslam -- dch@sirius.demon.co.uk */

/* the door is the last picture before the sprites */
//#define DOORWALL	(PMSpriteStart-8)

#define ACTORSIZE	0x4000

static unsigned wallheight[MAXVIEWWIDTH];

/* refresh variables */
//fixed viewx, viewy;		/* the focal point */

static int viewangle;

static unsigned tilehit;

static int xtile, ytile;
static int xtilestep, ytilestep;
static long xintercept, yintercept;

static unsigned postx;

static fixed focallength;
static fixed scale;
static long heightnumerator;
uint32 GameBottom;

static void AsmRefresh(void);
static void drawTop(void);
static void drawBottom(void);
static void drawMap(void);

/* ======================================================================== */
static double radtoint;

/*
====================
=
= CalcProjection
=
====================
*/


void CalcProjection(long focal)
{
	int     i;
	long    intang;
	double angle, tang, facedist;
	int     halfview;

	focallength = focal;
	facedist = focal+MINDIST;	// 0x5800+0x5800脸到手枪的距离(焦距)+手枪到物体的最小距离。
	halfview = viewwidth/2;     /* half view in pixels */

/*
 calculate scale value for vertical height calculations
 and sprite x calculations
*/
//李波从TransformActor的注释得到的信息scale		: conversion from global value to screen value
//(viewWidth/2)/(VIEWGLOBAL/2)	得到归一化屏幕中，每单位长度占据的实际屏幕象素数。
//facedist是玩家的脸离物体的最小的距离，在这个距离上，物体高度是占满屏幕的。
	scale = halfview*facedist/(VIEWGLOBAL/2);
//为什么使用viewWidth/VIEWGLOBAL而不是用viewHeight/TILEGLOBAL呢?
//一个可能是，(viewWidth/2)<viewHeight，即在屏幕坐标系中(Y轴为向下)
//玩家站在屏幕中间(viewWidth/2,viewHeight)往左右看的最大距离比往前看的距离小。

/*
 divide heightnumerator by a posts distance to get the posts height for
 the heightbuffer.  The pixel height is height>>2
*/
//TILEGLOBAL是归一化屏幕的高度。当玩家与墙的距离
//小于等于facedist时，则墙的实际高度等于实际屏幕的高度。
//由于这是一个四面有墙的大小有限的封闭迷宫，所以最大距离时，
//求得的高度将刚好是一个合适的高度而不是理论上的无穷远的地平线。

	heightnumerator = (TILEGLOBAL*scale)>>6;//注意到撞墙时分母右移了8bit，后来对结果又右移2bit，所以我认为这个移位主要是精度保持的需要。

/* calculate the angle offset from view angle of each pixel's ray */
	for (i = 0; i < halfview; i++)
	{//VIEWGLOBAL是坐标系里面屏幕的宽度；
	//i/wiewwidth是i点占宽度VIEWGLOBAL的比例；
	//facedist是tan的分母。
		tang = ((double)i)*VIEWGLOBAL/viewwidth/facedist;
		angle = atan(tang);//反三角函数，返回值的单位是弧度，值域为(-PI/2,PI/2)
		//atan 函数返回与所传递的数值相应的角度（单位为弧度）。如想用角度来表示，请将结果乘以180/PI。
		intang = angle*radtoint;//转换为角度，注意，为了保证精度，这里是1800/PI。
		pixelangle[halfview-1-i] = intang;//保存角度
		pixelangle[halfview+i] = -intang;//pixelangle存储的是投影平面上每个点相对于玩家眼睛以及法线的夹角。
	}
}

/* ======================================================================== */

/*
=====================
=
= CalcRotate
=
=====================
*/

static const int dirangle[9] = {0,ANGLES/8,2*ANGLES/8,3*ANGLES/8,4*ANGLES/8, 5*ANGLES/8,6*ANGLES/8,7*ANGLES/8,ANGLES};

static int CalcRotate(objtype *ob)
{
	int	angle,viewangle;

	/* this isn't exactly correct, as it should vary by a trig value, */
	/* but it is close enough with only eight rotations */

	viewangle = player->angle + (centerx - ob->viewx)/8;

	if (ob->obclass == rocketobj || ob->obclass == hrocketobj)
		angle =  (viewangle-180)- ob->angle;
	else
		angle =  (viewangle-180)- dirangle[ob->dir];

	angle+=ANGLES/16;
	while (angle>=ANGLES)
		angle-=ANGLES;
	while (angle<0)
		angle+=ANGLES;

	if (gamestates[ob->state].rotate == 2)  // 2 rotation pain frame
		return 4*(angle/(ANGLES/2));    // seperated by 3

	return angle/(ANGLES/8);
}


/*
=====================
=
= DrawScaleds
=
= Draws all objects that are visible
=
=====================
*/

#define MAXVISABLE      64

typedef struct {
	int viewx;
	int viewheight;
	int shapenum;
} visobj_t;

static visobj_t vislist[MAXVISABLE], *visptr, *visstep, *farthest;

/* ======================================================================== */

/*
==============
=
= DrawPlayerWeapon
=
= Draw the player's hands
=
==============
*/

static int weaponscale[NUMWEAPONS] ;

/*
====================
=
= WallRefresh
=
====================
*/

static void WallRefresh(void)
{
	//玩家视线正前方(dir方向)与绝对坐标系X轴(平行线)的夹角(锐角)。
	viewangle = player->angle;
	
	viewsin = sintable[viewangle];	//视线的sin值；
	viewcos = costable[viewangle];	//视线的cos值。
	//求得焦点(用户视线交叉点)的坐标。
	viewx = player->x - FixedByFrac(focallength, viewcos);	//焦点(眼睛)的X坐标
	viewy = player->y + FixedByFrac(focallength, viewsin);	//焦点(眼睛)的Y坐标

	AsmRefresh();
}

/* ======================================================================== */

#define	MAXVIEWHEIGHT	(MAXVIEWWIDTH/2)

static int spanstart[MAXVIEWHEIGHT/2];

static fixed basedist[MAXVIEWHEIGHT/2];

static byte planepics[8192];	/* 4k of ceiling, 4k of floor */

static int halfheight = 0;

static byte *planeylookup[MAXVIEWHEIGHT/2];
static unsigned	mirrorofs[MAXVIEWHEIGHT/2];

static int mr_rowofs;
static int mr_count;
static unsigned short int mr_xstep;
static unsigned short int mr_ystep;
static unsigned short int mr_xfrac;
static unsigned short int mr_yfrac;
static byte *mr_dest;



/* ======================================================================== */

static unsigned int Ceiling[1];

/*
=====================
=
= ClearScreen
=
=====================
*/

static void ClearScreen(void)
{
	//unsigned int ceiling = Ceiling[gamestate.episode*10+mapon] & 0xFF;
	unsigned int ceiling = Ceiling[0];
	unsigned int floor = 0x19;

	//mrc_drawRect(xoffset,yoffset,viewwidth,viewheight/2,DRAW_SKY_rgb);
	mrc_memset(bitmapInfo.p+viewwidth*yoffset,DRAW_SKY_rgb16,viewwidth*viewheight/2*sizeof(uint16));
	//VL_Bar(xoffset, yoffset, viewwidth, viewheight/2, ceiling);//设置为天空或者说天花板的颜色
	//mrc_drawRect(xoffset,yoffset + viewheight / 2,viewwidth,viewheight/2,DRAW_FLOOR_rgb);
	mrc_memset(bitmapInfo.p+viewwidth*(yoffset + viewheight / 2),DRAW_FLOOR_rgb16,viewwidth*viewheight/2*sizeof(uint16));
	//VL_Bar(xoffset, yoffset + viewheight / 2, viewwidth, viewheight/2, floor);//设置为地板的颜色。
}

/* ======================================================================== */

/*
========================
=
= ThreeDRefresh
=
========================
*/

#ifndef DRAWCEIL
 /* #define DRAWCEIL */
#endif
 
void ThreeDRefresh(void)
{
	int32 EnterTime,Leavetime,TimePassed,time_memset,time_ClearScreen,time_WallRefresh;
	int32 time_drawTop,time_drawBottom,time_drawMap=0,time_VW_UpdateScreen;
	EnterTime=mrc_getUptime();
/* clear out the traced array */
	memset(spotvis, 0, sizeof(spotvis));
	Leavetime=mrc_getUptime();
	time_memset=Leavetime-EnterTime;
	EnterTime=mrc_getUptime();
	
	ClearScreen();	
	Leavetime=mrc_getUptime();
	time_ClearScreen=Leavetime-EnterTime;
	EnterTime=mrc_getUptime();
	
	WallRefresh();
	Leavetime=mrc_getUptime();
	time_WallRefresh=Leavetime-EnterTime;
	EnterTime=mrc_getUptime();
	
	drawTop();
	Leavetime=mrc_getUptime();
	time_drawTop=Leavetime-EnterTime;
	EnterTime=mrc_getUptime();
	
	drawBottom();
/* draw all the scaled images */
	//DrawScaleds();		/* draw scaled stuff */
	//DrawPlayerWeapon();	/* draw player's hands */

/* show screen and time last cycle */	
	Leavetime=mrc_getUptime();
	time_drawBottom=Leavetime-EnterTime;
	EnterTime=mrc_getUptime();
	if(gamestate.IsShowMap)
	{
		drawMap();
		Leavetime=mrc_getUptime();
		time_drawMap=Leavetime-EnterTime;
	}
	
	VW_UpdateScreen();
	Leavetime=mrc_getUptime();
	time_VW_UpdateScreen=Leavetime-EnterTime;
	mrc_printf("ThreeDRefresh:memset=%dms ClearScreen=%dms WallRefresh=%dms drawTop=%dms drawBottom=%dms drawMap=%dms VW_UpdateScreen=%dms",
		time_memset,time_ClearScreen,time_WallRefresh,time_drawTop,time_drawBottom,time_drawMap,time_VW_UpdateScreen);
	frameon++;
}

/* ======================================================================== */
//画缩放的直线到屏幕上。
//*gfx是源图片，*vid是目的缓冲区，
//frac是源图片的采样点，delta是采样间隔/增量。
//从处理的代码倒推分析，源图片是按照列优先存储的，即同一列
//的象素点其存储位置是相邻的。
//。Picture[col][row]
static void ScaledDraw(uint16 *gfx, int count, uint16 *vid, unsigned int frac, unsigned int delta)
{
	while (count--) {
		*vid = gfx[frac >> 16];//复制单个象素。
		vid += vwidth;//新的一行。
		frac += delta;//增量为delta
	}
}

//在屏幕上画高度为height象素的直线段，这个直线段的一半长度在Y=viewheight/2之上，
//另外一半在下面。线段的源缓冲区是source，在游戏区域的X轴坐标是x。
//游戏区域的高度为viewheight，宽度为viewwidth；
//屏幕区域的高度为vheight,宽度为vwidth；
//
static void ScaleLine(unsigned int height, uint16 *source, int x)
{
	unsigned int y, frac, delta,temp1,temp2,temp3;
	unsigned int count;
	
	if (height) 
	{
		//源图片64象素高度与需要的贴图高度之比。
		//得到放大倍数的倒数，用于插值。
		frac = (64 << 16) / height;
		//frac = (128 << 16) / height;
		delta = (64 << 16) - frac*height;//误差损失。
		//delta = (128 << 16) - frac*height;//误差损失。
		
		if (height < viewheight) 
		{
			//线段上侧端点的Y坐标。
			y = yoffset + (viewheight - height) / 2;			
			//ScaledDraw(source, height, gfxbuf + (y * vwidth) + x + xoffset, delta, frac);
			count=height;
			temp1=y+height;
			temp2=x + xoffset;
			count=y;
			temp3=vwidth;
			while(count<temp1)
			{
				//Myassert((yoffset+height-count)>=DRAW_GameTop && (yoffset+height-count)<=GameBottom);
				//Myassert((x + xoffset)>=0 && (x + xoffset)<240);			
				//mrc_drawPoint(x + xoffset,y+height-count,source[delta>>16]);
				*(bitmapInfo.p+count*temp3+temp2)=*(source+(delta>>16));
				delta+=frac;
				count++;
			}
			return;	
		} 
		//height比viewheight还要大，则说明占据了整个Y轴方向。
		//下面两行代码主要是要截去不可见部分。
		//height - viewheight 是需要截去的不可见部分，除以2则是取得
		//(缩放后的)上端点。而乘以frac则是得到缩放前原始图片
		//中对应的端点坐标。
		y = (height - viewheight) / 2;
		y *= frac;
		//这种情况下我们只需要画满屏幕即可。
		//ScaledDraw(source, viewheight, gfxbuf + (yoffset * vwidth) + x + xoffset, y+delta, frac);
		delta=y+delta;
		count=viewheight;
		temp1=yoffset+viewheight;
		temp2=x + xoffset;	
		count=yoffset;
		temp3=vwidth;
		while(count<temp1)
		{
			
			//mrc_drawPoint(x + xoffset,yoffset+viewheight-count,source[delta>>16]);

			//Myassert((yoffset+height-count)>=0 && (yoffset+height-count)<=319);
			//Myassert((x + xoffset)>=0 && (x + xoffset)<240);
			*(bitmapInfo.p+count*temp3+temp2)=*(source+(delta>>16));
			delta+=frac;
			count++;
		}		
	}
}

static byte *spritegfx[SPR_TOTAL];//指针数组spritegfx的每个元素均存储了一个指针，
//每个指针指向一个byte缓冲区。



/* ======================================================================== */

/*
====================
=
= CalcHeight
=
= Calculates the height of xintercept,yintercept from viewx,viewy
=
====================
*/

static int CalcHeight(void)
{
	fixed gxt,gyt,nx,gx,gy;

	gx = xintercept - viewx;
	gxt = FixedByFrac(gx, viewcos);

	gy = yintercept - viewy;
	gyt = FixedByFrac(gy, viewsin);

	nx = gxt-gyt;
	//nx是玩家到物体的直线距离。
  //
  // calculate perspective ratio (heightnumerator/(nx>>8))
  //
	if (nx < MINDIST)
		nx = MINDIST;			/* don't let divide overflow */
	
	return heightnumerator/(nx>>8);
}

static void ScalePost(uint16 *wall, int texture)
{
	int height;
	uint16 *source;
	//下面这个高度为什么这样处理呢?
	//右移两bit是去除小数部分。在函数CalcProjection中，heightnumerator是右移6bit，
	//而在函数CalcHeight中，heightnumerator/(nx>>8)，这说明结果还带了分子的两bit的小数
	//所以在最后使用前需要去除分子的小数部分，即右移2bit。
	//而bit2置为0是保证高度是偶数值，使得绘图对称。
	height = (wallheight[postx] & 0xFFF8) >> 2;
	source = wall+texture;
	ScaleLine(height, source, postx);//线段的高度、源数据缓冲区、投影屏幕位置。
}

static void HitVertWall(void)
{
	int wallpic;
	unsigned texture;
	uint16 *wall;
	//yintercept是Y轴上的截距或者说Y坐标。右移4bit即除以16是什么含义呢?
	//(1)、在地图中，每个地砖的逻辑边长为1个单位长度，64*64象素；
	//(2)、截距是一个32bit的定点小数，高16bit是整数部分即单位长度的
	//数量，对应表示地砖的块数。
	//(3)、低16bit则是最后一块地砖和射线相交的截距。
	//(4)、低16bit的bit15~bit10，对应了64个纵列的，bit0~bit9将被忽略。
	//(5)、由于需要求出相交点的象素内存偏移，所以需要乘以64，因此，
	//我们利用了bit9~bit4。通过右移4bit，将bit3~bit0剔除；通过和0xfc0按位
	//相与，将这6bit置为0，从而得到对应点的内存偏移。

	texture = (yintercept>>4)&0xfc0;
	//texture = (yintercept >>2) & 0x3F80;//0x3F80=(11 1111 1000 0000)b
	//如果xtilestep==-1，说明墙在玩家的左侧，贴图的左右方向和在右侧时
	//相反，则需要进行左右对换的镜像操作。(64*64象素=4096)-64=4032=0xfc0但是为什么不是用4096减texture呢。
	if (xtilestep == -1) {
		texture = 0xfc0-texture;
		//texture = 0x3F80-texture;
		xintercept += TILEGLOBAL;//加一个单位长度。
	}
	
	wallheight[postx] = CalcHeight();//计算墙的高度。

	if (tilehit & 0x40) 
	{ // check for adjacent doors检查邻近的门?
		ytile = yintercept>>TILESHIFT;
		if (tilemap[xtile-xtilestep][ytile] & 0x80)
		{
			//wallpic = DOORWALL+3;//门框的图片。
		}
		else
			wallpic = vertwall[tilehit & ~0x40];//
	} else
		wallpic = vertwall[tilehit];//
		
	//wall = PM_GetPage(wallpic);
	wall=pPic[tilehit&0x07];
	ScalePost(wall, texture);
}

static void HitHorizWall(void)
{
	int wallpic;
	unsigned texture;
	uint16 *wall;
	//yintercept是Y轴上的截距或者说Y坐标。右移4bit即除以16是什么含义呢?
	//(1)、在地图中，每个地砖的逻辑边长为1个单位长度，64*64象素；
	//(2)、截距是一个32bit的定点小数，高16bit是整数部分即单位长度的
	//数量，对应表示地砖的块数。
	//(3)、低16bit则是最后一块地砖和射线相交的截距。
	//(4)、低16bit的bit15~bit10，对应了64个纵列的，bit0~bit9将被忽略。
	//(5)、由于需要求出相交点的象素内存偏移，所以需要乘以64，因此，
	//我们利用了bit9~bit4。通过右移4bit，将bit3~bit0剔除；通过和0xfc0按位
	//相与，将这6bit置为0，从而得到对应点的内存偏移。

	
	texture = (xintercept >> 4) & 0xfc0;//0xfc0=(1111 1100 0000)b
	//texture = (xintercept >> 2) & 0x3F80;//0x3F80=(11 1111 1000 0000)b
	if (ytilestep == -1)
		yintercept += TILEGLOBAL;
	else
		texture = 0xfc0 - texture;
		//texture = 0x3F80 - texture;
		
	wallheight[postx] = CalcHeight();
	//有门的墙。
	if (tilehit & 0x40) { // check for adjacent doors
		xtile = xintercept>>TILESHIFT;
		if (tilemap[xtile][ytile-ytilestep] & 0x80)
		{
			//wallpic = DOORWALL+2;//门框的图片。
		}
		else
			wallpic = horizwall[tilehit & ~0x40];
	} else
		wallpic = horizwall[tilehit];//指定的墙的图片

	//wall = PM_GetPage(wallpic);
	wall=pPic[tilehit&0x07];
	ScalePost(wall, texture);
}

#define DEG90	900
#define DEG180	1800
#define DEG270	2700
#define DEG360	3600

static int samex(int intercept, int tile)
{
	if (xtilestep > 0) {
		if ((intercept>>TILESHIFT) >= tile)
			return 0;
		else
			return 1;
	} else {
		if ((intercept>>TILESHIFT) <= tile)
			return 0;
		else
			return 1;
	}
}

static int samey(int intercept, int tile)
{
	if (ytilestep > 0) 
	{
		if ((intercept>>TILESHIFT) >= tile)
			return 0;
		else
			return 1;
	} 
	else 
	{
		if ((intercept>>TILESHIFT) <= tile)
			return 0;
		else
			return 1;
	}
}

static void GetPassTime(void)
{
	int32 curtime,timepass,temp;
	curtime=mrc_getUptime();
	timepass=curtime-gamestate.time_old;
	if(timepass<0 )
	{
		gamestate.time_old=curtime;
		return;
	}
	gamestate.time_old=curtime;
	temp=timepass/(1000*60);
	timepass=timepass%(1000*60);
	gamestate.time_minute+=temp;
	temp=timepass/(1000);
	timepass=timepass%(1000);	
	gamestate.time_second+=temp;
	temp=timepass/(100);
	gamestate.time_100milsec+=temp;
	temp=timepass%(100);
	temp=gamestate.time_old-temp;
	if(temp>0)
		gamestate.time_old=temp;



	//处理进位
	if(gamestate.time_100milsec>9)
	{
		gamestate.time_second++;
		gamestate.time_100milsec-=10;			
	}
	if(gamestate.time_second>59)
	{
		gamestate.time_minute++;
		gamestate.time_second-=60;			
	}			
}

static void drawTop(void)
{
	char bufout[70],buftemp[20];
	bufout[0]=0;
   //mrc_drawRect(0, 0, vwidth, DRAW_GameTop-3, DRAW_top_rgb);
   mrc_memset(bitmapInfo.p,DRAW_top_rgb16,(vwidth*(DRAW_GameTop-3))<<1);   
   //mrc_drawRect(0, DRAW_GameTop-3, vwidth, 3, DRAW_bottom_line_rgb);
   mrc_memset(bitmapInfo.p+vwidth*(DRAW_GameTop-3),DRAW_bottom_rgb16,(vwidth*3)<<1);   
   mrc_drawLine(vwidth>>1, 0, vwidth>>1, DRAW_GameTop-4, DRAW_bottom_line_rgb);   
   if(!gamestate.victoryflag)
	   GetPassTime();
   mrc_sprintf(buftemp,"%3d:",gamestate.time_minute);
   mrc_strcat(bufout,buftemp);
   mrc_sprintf(buftemp,"%2d:",gamestate.time_second);
   mrc_strcat(bufout,buftemp);
   mrc_sprintf(buftemp,"%d",gamestate.time_100milsec);
   mrc_strcat(bufout,buftemp);
   //mrc_drawText("3D迷宫", 4, 3, 255, 255, 255, 0, MR_FONT_BIG);
   mrc_drawText(bufout, 4, 3, 255, 255, 255, 0, MR_FONT_BIG);
}
static void drawBottom(void)
{
   mrc_memset(bitmapInfo.p+vwidth*GameBottom,DRAW_bottom_rgb16,(vwidth*3)<<1);
   //mrc_drawRect(0, GameBottom, vwidth, GameBottom+3, DRAW_bottom_line_rgb);
   mrc_memset(bitmapInfo.p+vwidth*(GameBottom+3),DRAW_top_rgb16,vwidth*(vheight-GameBottom-3)*sizeof(uint16));
   //mrc_drawRect(0, GameBottom+3, vwidth, vheight- GameBottom-3, DRAW_bottom_rgb);
   mrc_drawLine(vwidth>>1, GameBottom+3, vwidth>>1,vheight, DRAW_bottom_line_rgb);      
   mrc_drawText("功能", (vwidth>>1)+20, GameBottom+16, 255, 255, 255, 0, MR_FONT_BIG);
}

static void drawMap(void)
{	int32 row,col,MazeHeight2,vwidth2,row2,col2;
	MazeHeight2=GameBottom-(MazeHeight<<1);
	vwidth2=(vwidth>>1)-MazeWidth;
	for(row=MazeHeight-1;row>=0;row--)
		for(col=MazeWidth-1;col>=0;col--)
	   		if(actorat[row][col]&0x80)//是墙才画点而通道则不画点，这样得到镂空的效果。
	   		{
	   			row2=row<<1;
	   			col2=col<<1;
	   			bitmapInfo.p[(MazeHeight2+row2)*vwidth+(col2 + vwidth2)]=0x78E3;
	   			bitmapInfo.p[(MazeHeight2+row2)*vwidth+(col2+ vwidth2)+1]=0x78E3;
	   			bitmapInfo.p[(MazeHeight2+row2+1)*vwidth+(col2 + vwidth2)]=0x78E3;
	   			bitmapInfo.p[(MazeHeight2+row2+1)*vwidth+(col2+ vwidth2)+1]=0x78E3;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1))*vwidth+((col<<1) + (vwidth>>1)-MazeWidth)]=0x78E3;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1))*vwidth+((col<<1) + (vwidth>>1)-MazeWidth)+1]=0x78E3;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1)+1)*vwidth+((col<<1) + (vwidth>>1)-MazeWidth)]=0x78E3;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1)+1)*vwidth+((col<<1)+ (vwidth>>1)-MazeWidth)+1]=0x78E3;	   			
	   		}
	   		else
	   		{
	   			row2=row<<1;
	   			col2=col<<1;
	   			//bitmapInfo.p[(MazeHeight2+row2)*vwidth+(col2 + vwidth2)]=0xE3;
	   			//bitmapInfo.p[(MazeHeight2+row2)*vwidth+(col2+ vwidth2)+1]=0xE3;
	   			//bitmapInfo.p[(MazeHeight2+row2+1)*vwidth+(col2 + vwidth2)]=0xE3;
	   			//bitmapInfo.p[(MazeHeight2+row2+1)*vwidth+(col2+ vwidth2)+1]=0xE3;	   		
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1))*vwidth+((col<<1) + (vwidth>>1)-MazeWidth)]=0x3800;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1))*vwidth+((col<<1) + (vwidth>>1)-MazeWidth)+1]=0x3800;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1)+1)*vwidth+((col<<1 )+ (vwidth>>1)-MazeWidth)]=0x3800;
	   			//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(row<<1)+1)*vwidth+((col<<1) + (vwidth>>1)-MazeWidth)+1]=0x3800;	   				   			
	   		}
	   		
	bitmapInfo.p[(MazeHeight2+(player[0].tilex<<1))*vwidth+((player[0].tiley<<1)+ vwidth2)]=0xffff;	   		
	bitmapInfo.p[(MazeHeight2+(player[0].tilex<<1))*vwidth+((player[0].tiley<<1)+ vwidth2)+1]=0xffff;	   		
	bitmapInfo.p[(MazeHeight2+(player[0].tilex<<1)+1)*vwidth+((player[0].tiley<<1)+ vwidth2)]=0xffff;	   		
	bitmapInfo.p[(MazeHeight2+(player[0].tilex<<1)+1)*vwidth+((player[0].tiley<<1)+ vwidth2)+1]=0xffff;	   			
	//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(player[0].tilex<<1))*vwidth+((player[0].tiley<<1)+ (vwidth>>1)-MazeWidth)]=0xffff;	   		
	//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(player[0].tilex<<1))*vwidth+((player[0].tiley<<1)+ (vwidth>>1)-MazeWidth)+1]=0xffff;	   		
	//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(player[0].tilex<<1)+1)*vwidth+((player[0].tiley<<1)+ (vwidth>>1)-MazeWidth)]=0xffff;	   		
	//bitmapInfo.p[(GameBottom-(MazeHeight<<1)+(player[0].tilex<<1)+1)*vwidth+((player[0].tiley<<1)+ (vwidth>>1)-MazeWidth)+1]=0xffff;	   				
}


void InitVariable_draw(void)
{
	radtoint = (double)FINEANGLES/2.0/PI;
	
	weaponscale[0] = SPR_KNIFEREADY;
	weaponscale[1] = SPR_PISTOLREADY;
	weaponscale[2] = SPR_MACHINEGUNREADY;
	weaponscale[3] = SPR_CHAINREADY;

	Ceiling[0]=0xfd8;
}


static void AsmRefresh(void)
{
	unsigned xpartialup, xpartialdown, ypartialup, ypartialdown;
	unsigned xpartial, ypartial;
	int doorhit;
	int angle;    /* ray angle through postx */
	int midangle;
	int focaltx, focalty;
	int xstep, ystep;
	int tmptitle;
	int32 EnterTime=0,Leavetime=0,TimePassed=0,TimeTotal=0,FirstEnterTime=0;
	
	//用户视线与X轴的夹角是[0,360]度，精确到度，而pixelangle精度为0.1度
	//要把两者相加则需要乘以10。
	midangle = viewangle*(FINEANGLES/ANGLES);
	xpartialdown = (viewx&(TILEGLOBAL-1));	//viewx的小数部分
	xpartialup = TILEGLOBAL-xpartialdown;	// 1-viewx小数部分
	ypartialdown = (viewy&(TILEGLOBAL-1));
	ypartialup = TILEGLOBAL-ypartialdown;

	focaltx = viewx>>TILESHIFT;//viewx的整数部分
	focalty = viewy>>TILESHIFT;
	//对从玩家到无穷远(经过法平面的)每个射线，用<计算机图形学>
	//中<光栅图形学>的数值微分(DDA)法从进行碰撞检测。
	FirstEnterTime=mrc_getUptime();
for (postx = 0; postx < viewwidth; postx++) 
{
	EnterTime=mrc_getUptime();
	angle = midangle + pixelangle[postx];//angle就是玩家与坐标系正方向的夹角。

	if (angle < 0) 
	{
		/* -90 - -1 degree arc */
		angle += FINEANGLES;
		goto entry360;
	} else if (angle < DEG90) 
	{//第一象限运动，则x增加，y减小。
		/* 0-89 degree arc */ //0
	entry90:
		//感觉上这里求角度使用的坐标系和运动使用的坐标系不一样。
		xtilestep = 1;
		ytilestep = -1;
		xstep = finetangent[DEG90-1-angle];//视角的余切值。
		ystep = -finetangent[angle];//是视角的正切值。
		xpartial = xpartialup;//源点(玩家)在格子中的X轴截距。
		ypartial = ypartialdown;//源点(玩家)在格子中的Y轴截距。
	} else if (angle < DEG180) 
	{//第二象限内运动
		/* 90-179 degree arc */
		xtilestep = -1;
		ytilestep = -1;
		xstep = -finetangent[angle-DEG90];//正切
		ystep = -finetangent[DEG180-1-angle];
		xpartial = xpartialdown;
		ypartial = ypartialdown;
	} else if (angle < DEG270) 
	{//第三象限内运动
		/* 180-269 degree arc */
		xtilestep = -1;
		ytilestep = 1;
		xstep = -finetangent[DEG270-1-angle];
		ystep = finetangent[angle-DEG180];
		xpartial = xpartialdown;
		ypartial = ypartialup;
	} else if (angle < DEG360) 
	{//第四象限内运动
		/* 270-359 degree arc */
	entry360:
		xtilestep = 1;
		ytilestep = 1;
		xstep = finetangent[angle-DEG270];
		ystep = finetangent[DEG360-1-angle];
		xpartial = xpartialup;
		ypartial = ypartialup;
	} else
	{
		angle -= FINEANGLES;
		goto entry90;
	}
	//求得第一次和Y轴相交时的Y轴截距的定点小数值。
	//ystep是Y轴正切值，ystep=deltaY/deltaX，所以deltaY=deltaX*ystep
	yintercept = viewy + FixedByFrac(xpartial, ystep); // + xtilestep;
	xtile = focaltx + xtilestep;
	//求得第一次和X轴相交时的的X轴截距的定点小数值。
	//xstep是Y轴余切值，xstep=deltaX/deltaY，所以deltaX=deltaY*xstep
	xintercept = viewx + FixedByFrac(ypartial, xstep); // + ytilestep;
	ytile = focalty + ytilestep;

/* CORE LOOP */

#define TILE(n) ((n)>>TILESHIFT)

	/* check intersections with vertical walls */
vertcheck://检查垂直方向
	//检查Y轴方向单调(不变)性。如果Y轴方向地砖坐标跨格子无变化，
	//则继续在X轴方向前进、检测碰撞；否则转到Y轴方向前进、检查。
	if (!samey(yintercept, ytile))
		goto horizentry;
		
vertentry:
	tilehit = tilemap[xtile][TILE(yintercept)];
	/* printf("vert: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d\n", postx, tilehit, xtile, ytile, xintercept, yintercept, xpartialup, xpartialdown, ypartialup, ypartialdown, xpartial, ypartial, doorhit, angle, midangle, focaltx, focalty, xstep, ystep); */
	
	if (tilehit)//遇到障碍物。
	{
			//障碍物是墙，则X轴截距为地砖的位置。
		xintercept = xtile << TILESHIFT;
		HitVertWall();//垂直的墙
		Leavetime=mrc_getUptime();
		TimePassed=Leavetime-EnterTime;
		TimeTotal+=TimePassed;
		//mrc_printf("HitVertWall:TimeTotal=%dms Ray[%d]=%dms",TimeTotal,postx,TimePassed);		
		
		continue;//遇到了障碍物，则转到下一条射线的处理。
	}
passvert://无障碍物、可通过，标记为已访问过，X
	tmptitle=TILE(yintercept);
	spotvis[xtile][tmptitle] = 1;
	xtile += xtilestep;//数值微分，X轴方向地砖加1
	yintercept += ystep;//数值微分，Y轴方向增加增量定点小数ystep，
	//由于地图是单位长度(边长等于1)的地砖，所以正切、余切值和截距增量相等。
	goto vertcheck;//继续前进、继续用数值微分DDA计算。
	
horizcheck://检查水平方向
	/* check intersections with horizontal walls */
	
	if (!samex(xintercept, xtile))
		goto vertentry;

horizentry:
	tilehit = tilemap[TILE(xintercept)][ytile];
	/* printf("horz: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d\n", postx, tilehit, xtile, ytile, xintercept, yintercept, xpartialup, xpartialdown, ypartialup, ypartialdown, xpartial, ypartial, doorhit, angle, midangle, focaltx, focalty, xstep, ystep); */
	
	if (tilehit) 
	{
		yintercept = ytile << TILESHIFT;
		HitHorizWall();
		Leavetime=mrc_getUptime();
		TimePassed=Leavetime-EnterTime;
		TimeTotal+=TimePassed;
		//mrc_printf("HitHorizWall:TimeTotal=%dms Ray[%d]=%dms",TimeTotal,postx,TimePassed);		
		continue;
	}
passhoriz:
	tmptitle=TILE(xintercept);
	spotvis[tmptitle][ytile] = 1;
	ytile += ytilestep;
	//由于地图是单位长度(边长等于1)的地砖，所以正切、余切值和截距增量相等。
	xintercept += xstep;
	goto horizcheck;
}
Leavetime=mrc_getUptime();
TimeTotal=Leavetime-FirstEnterTime;
mrc_printf("HitAll:TimeTotal=%dms",TimeTotal);		
}
