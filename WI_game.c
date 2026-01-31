#include "WI_def.h"
/*
=============================================================================

						 GLOBAL VARIABLES

=============================================================================
*/

boolean		ingame;
gametype	gamestate;

long		spearx,speary;
unsigned	spearangle;
boolean		spearflag;

//===========================================================================

void InitVariable_game(void)
{
	//初始化game相关变量。
}

/*
==========================
=
= ScanInfoPlane
=
= Spawn all actors and mark down special places
=
==========================
*/

void ScanInfoPlane(void)
{
//这个函数功能是扫描活动物体平面，
//创建玩家。这里为了方便起见，在固定的位置创建一个玩家。
	if( (gamestate.player_tilex==0) && (gamestate.player_tiley==0) )
		SpawnPlayer(1,1, 1);
	else
		SpawnPlayer(gamestate.player_tilex,gamestate.player_tiley, 1);
}

/* ======================================================================== */

/*
==================
=
= SetupGameLevel
=
==================
*/

void SetupGameLevel(void)
{
	int x,y;
	int32 len;
	
	if (!loadedgame) {
		gamestate.TimeCount = 0;
	}


	/* load the level */
	//CA_CacheMap(gamestate.mapon+10*gamestate.episode);
	
	//if ((mapheaderseg[mapon]->width != 64) || (mapheaderseg[mapon]->height != 64))
	//	Quit("Map not 64*64!");

	//mapon -= gamestate.episode*10;
	
	memset(tilemap, 0, sizeof(tilemap));
	memset(actorat, 0, sizeof(actorat));

/* copy the wall data to a data segment array */	
	//map = mapsegs[0];
	for (y = 0; y < MazeHeight; y++)
	{
		for (x = 0; x < MazeWidth; x++) 
		{
			if(*(pMap+y*MazeWidth+x)==0)
			{
				tilemap[y][x] = 0x80;
				actorat[y][x] = 0x80;
			}		
		}
	}

	for (y = 1; y < MazeHeight-1; y++)
	{
		for (x = 1; x < MazeWidth-1; x++) 
		{
			if(tilemap[y][x]&0x80)//是墙。
			{
				//if( (tilemap[y][x+1] &0x80) &&(tilemap[y][x-1] &0x80))//X轴水平方向的中间砖块
				//	continue;
				//tilemap[y][x] = 0x81;
				//actorat[y][x] = 0x81;	
				if( (tilemap[y][x+1] &0x80) ||(tilemap[y][x-1] &0x80))//X轴水平方向的尽头砖块，置为0x81
					continue;

				tilemap[y][x] = 0x82;//垂直X轴方向的砖块
				actorat[y][x] = 0x82;				
				//if((tilemap[y+1][x] &0x80) &&(tilemap[y-1][x] &0x80))
				//	continue;
				//tilemap[y][x] = 0x83;
				//actorat[y][x] = 0x83;
			}
		}
	}

	tilemap[MazeHeight-2][MazeWidth-1]=0x84;//
	tilemap[MazeHeight-1][MazeWidth-2]=0x84;//
	
	actorat[MazeHeight-2][MazeWidth-2]=EXITTILE;//
	
	mrc_memset(pPic,0,sizeof(pPic));
	pPic[0]=mrc_readFileFromMrp("pic_wall_0.bmp",&len,0);	//0x80
	pPic[1]=mrc_readFileFromMrp("pic_wall_1.bmp",&len,0);	//0x81
	pPic[2]=mrc_readFileFromMrp("pic_wall_2.bmp",&len,0);	//0x82
	pPic[3]=mrc_readFileFromMrp("pic_wall_3.bmp",&len,0);	//0x83,end of maze.
    pPic[4]=mrc_readFileFromMrp("pic_wall_4.bmp",&len,0);	//0x84 end
	//pPic[5]=mrc_readFileFromMrp("pic_good_1.bmp",&len,0);
	//pPic[6]=mrc_readFileFromMrp("pic_good_2.bmp",&len,0);
	//pPic[7]=mrc_readFileFromMrp("pic_good_3.bmp",&len,0);		//0x8F
	
/*		
	for(y=0;y<8;y++)
	{
				tilemap[0][y] = 0x80;
			 	 actorat[0][y] = 0x80;	

				tilemap[8][y] = 0x80;
			 	 actorat[8][y] = 0x80;		

				tilemap[y][0] = 0x80;
			 	 actorat[y][0] = 0x80;			

				tilemap[y][7] = 0x80;
			 	 actorat[y][7] = 0x80;					 	 
	}

	tilemap[5][0] = 0x80;
 	 actorat[5][0] = 0x80;	
	tilemap[5][1] = 0x80;
 	 actorat[5][1] = 0x80;		
	tilemap[5][2] = 0x80;
 	 actorat[5][2] = 0x80;			
	tilemap[5][3] = 0x80;
 	 actorat[5][3] = 0x80;			 	 
*/
		
	InitActorList();	/* start spawning things with a clean slate */
	//InitDoorList();
	//InitStaticList();
	/* spawn doors */
	/* spawn actors */
	ScanInfoPlane();
}

