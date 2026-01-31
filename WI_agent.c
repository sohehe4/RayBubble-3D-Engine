#include "WI_def.h"
/*
=============================================================================

						 LOCAL CONSTANTS

=============================================================================
*/

#define MOVESCALE		150
#define BACKMOVESCALE		100
#define ANGLESCALE		20

/*
=============================================================================

						 GLOBAL VARIABLES

=============================================================================
*/

//
// player state info
//
long		thrustspeed;

unsigned	plux, pluy;	// player coordinates scaled to unsigned

int		anglefrac;
int		gotgatgun;

objtype		*LastAttacker;

/*
=======================
=
= ControlMovement
=
= Takes controlx,controly, and buttonstate[bt_strafe]
=
= Changes the player's angle and position
=
= There is an angle hack because when going 70 fps, the roundoff becomes
= significant
=
=======================
*/

void ControlMovement(objtype *ob)
{
	int		angle;
	int		angleunits;

	thrustspeed = 0;
//
// side to side move
//
	if (buttonstate[bt_strafe])//bt_strafe=1
	{
	//
	// strafing
	//
	//
		if (controlx > 0)
		{
			angle = ob->angle - ANGLES/4;
			if (angle < 0)
				angle += ANGLES;
			Thrust (angle,controlx*MOVESCALE);	// move to left
		}
		else if (controlx < 0)
		{
			angle = ob->angle + ANGLES/4;
			if (angle >= ANGLES)
				angle -= ANGLES;
			Thrust (angle,-controlx*MOVESCALE);	// move to right
		}
	} else {
	//
	// not strafing
	//
		anglefrac += controlx;
		angleunits = anglefrac/ANGLESCALE;//注意，这里是整除运算
		anglefrac -= angleunits*ANGLESCALE;
		ob->angle -= angleunits;

		if (ob->angle >= ANGLES)
			ob->angle -= ANGLES;
		if (ob->angle < 0)
			ob->angle += ANGLES;

	}

//
// forward/backwards move
//
	if (controly < 0)
	{
		Thrust (ob->angle,-controly*MOVESCALE);	// move forwards前进
	}
	else if (controly > 0)
	{
		angle = ob->angle + ANGLES/2;
		if (angle >= ANGLES)
			angle -= ANGLES;
		Thrust (angle,controly*BACKMOVESCALE);		// move backwards后退
	}

	if (gamestate.victoryflag)		// watching the BJ actor
		return;
}



/*
===================
=
= TryMove
=
= returns true if move ok
=
判断是否可以移动。每个玩家占据一个半径为PLAYERSIZE	的圆周。
===================
*/

boolean TryMove(objtype *ob)
{
	int		xl,yl,xh,yh,x,y;
	objtype		*check;
	long		deltax,deltay;

	xl = (ob->x-PLAYERSIZE) >>TILESHIFT;
	yl = (ob->y-PLAYERSIZE) >>TILESHIFT;

	xh = (ob->x+PLAYERSIZE) >>TILESHIFT;
	yh = (ob->y+PLAYERSIZE) >>TILESHIFT;

//检查是否有挡路的墙。
// check for solid walls
//
	for (y=yl;y<=yh;y++)
		for (x=xl;x<=xh;x++)
		{
			//actorat[x][y]!=0表明其已经被占用(玩家走到了这里)，
			//而actorat[x][y] & 0x8000=1表示这是一块墙壁。
			//if (actorat[x][y] && !(actorat[x][y] & 0x8000))
			if (actorat[x][y] & 0x80)
				return false;
		}

//检查附近是否有挡路的活动物体。
// check for actors
//
	if (yl>0)
		yl--;
	if (yh<MAPSIZE-1)
		yh++;
	if (xl>0)
		xl--;
	if (xh<MAPSIZE-1)
		xh++;
	
	//在这个矩形区域内扫描。
	for (y=yl;y<=yh;y++)
		for (x=xl;x<=xh;x++)
		{
			if (actorat[x][y] & 0x8000) //这个地方有物体。
			{
				//根据物体的编号得到其数据结构指针。
				check = &objlist[actorat[x][y] & ~0x8000]; 
				//物体是可攻击的。
				if (check->flags & FL_SHOOTABLE)
				{
					deltax = ob->x - check->x;
					//X轴距离在玩家半径外
					if (deltax < -MINACTORDIST || deltax > MINACTORDIST)
						continue;
					//Y轴距离在玩家半径外
					deltay = ob->y - check->y;
					if (deltay < -MINACTORDIST || deltay > MINACTORDIST)
						continue;
					//在这个半径内又怎样?停下来攻击?
					return false;
				}
			}
		}

	return true;
}

/*
===================
=
= ClipMove
=玩家走动。X坐标增量为xmove，Y坐标增量为ymove
=
===================
*/

void ClipMove(objtype *ob, long xmove, long ymove)
{
	long	basex,basey;

	basex = ob->x;
	basey = ob->y;

	ob->x = basex+xmove;
	ob->y = basey+ymove;
	if (TryMove(ob))//判断是否可以移动到目的坐标点。
		return;

	if (noclip && ob->x > 2*TILEGLOBAL && ob->y > 2*TILEGLOBAL &&
	ob->x < (((long)(mapwidth-1))<<TILESHIFT)
	&& ob->y < (((long)(mapheight-1))<<TILESHIFT) )
		return;		// walk through walls Debug测试
		
	//if (!SD_SoundPlaying())
	//	SD_PlaySound (HITWALLSND);

	ob->x = basex+xmove;
	ob->y = basey;
	if (TryMove(ob))//尝试X轴方向运动；
		return;

	ob->x = basex;
	ob->y = basey+ymove;
	if (TryMove(ob))//尝试Y轴方向运动。
		return;

	ob->x = basex;//无法移动，恢复为尝试之前的值。
	ob->y = basey;
}

//==========================================================================

/*
===================
=
= VictoryTile
=
===================
*/

void VictoryTile(void)
{
#ifndef SPEAR
	//SpawnBJVictory();
#endif
	gamestate.victoryflag = true;
}

/*
===================
=
= Thrust
=
===================
*/

void Thrust(int angle, long speed)
{
	long xmove,ymove;
	unsigned offset;

	thrustspeed += speed;
//
// moving bounds speed
//
	if (speed >= MINDIST*2)//这个边界值有什么含义呢。
		speed = MINDIST*2-1;

	xmove = FixedByFrac(speed,costable[angle]);	//X方向移动量；
	ymove = -FixedByFrac(speed,sintable[angle]);	//Y方向移动量。

	//判断新位置是否可达。若可达则移动到该位置。
	ClipMove(player,xmove,ymove);

	player->tilex = player->x >> TILESHIFT;		// scale to tile values
	player->tiley = player->y >> TILESHIFT;
	gamestate.player_tilex=player->tilex;
	gamestate.player_tiley=player->tiley;
	

	offset = farmapylookup[player->tiley]+player->tilex;
	//玩家所处的地方编号。
	//player->areanumber = *(mapsegs[0] + offset) -AREATILE;

	if(actorat[player->tiley][player->tilex]==EXITTILE)
		VictoryTile();
	//到达出口，胜利。
	//if (*(mapsegs[1] + offset) == EXITTILE)
	//	VictoryTile();
}


/*
=============================================================================

								ACTIONS

=============================================================================
*/


/*
===============
=
= Cmd_Fire
=
===============
*/

void Cmd_Fire(void)
{
/*
	buttonheld[bt_attack] = true;

	gamestate.weaponframe = 0;

	player->state = s_attack;

	gamestate.attackframe = 0;
	gamestate.attackcount =
		attackinfo[gamestate.weapon][gamestate.attackframe].tics;
	gamestate.weaponframe =
		attackinfo[gamestate.weapon][gamestate.attackframe].frame;
*/		
}

//===========================================================================

/*
===============
=
= Cmd_Use
=
===============
*/

void Cmd_Use(void)
{

	int checkx, checky, doornum, dir;
	boolean elevatorok;

//
// find which cardinal direction the player is facing
//
	if (player->angle < ANGLES/8 || player->angle > 7*ANGLES/8)
	{
		checkx = player->tilex + 1;
		checky = player->tiley;
		dir = di_east;
		elevatorok = true;
	}
	else if (player->angle < 3*ANGLES/8)
	{
		checkx = player->tilex;
		checky = player->tiley-1;
		dir = di_north;
		elevatorok = false;
	}
	else if (player->angle < 5*ANGLES/8)
	{
		checkx = player->tilex - 1;
		checky = player->tiley;
		dir = di_west;
		elevatorok = true;
	}
	else
	{
		checkx = player->tilex;
		checky = player->tiley + 1;
		dir = di_south;
		elevatorok = false;
	}
/*
	doornum = tilemap[checkx][checky];
	if (*(mapsegs[1]+farmapylookup[checky]+checkx) == PUSHABLETILE)
	{
	//
	// pushable wall
	//

		PushWall (checkx,checky,dir);
		return;
	}
	if (!buttonheld[bt_use] && doornum == ELEVATORTILE && elevatorok)
	{
	//
	// use elevator
	//
		buttonheld[bt_use] = true;

		tilemap[checkx][checky]++;		// flip switch
		if (*(mapsegs[0]+farmapylookup[player->tiley]+player->tilex) == ALTELEVATORTILE)
			playstate = ex_secretlevel;
		else
			playstate = ex_completed;
		SD_PlaySound(LEVELDONESND);
		SD_WaitSoundDone();
	}
	else if (!buttonheld[bt_use] && doornum & 0x80)
	{
		buttonheld[bt_use] = true;
		OperateDoor(doornum & ~0x80);
	}
	else
		SD_PlaySound(DONOTHINGSND);
*/
}



/*
=============================================================================

						   PLAYER CONTROL

=============================================================================
*/



/*
===============
=
= SpawnPlayer
=
===============
*/

void SpawnPlayer (int tilex, int tiley, int dir)
{
	player->obclass = playerobj;
	player->active = ac_yes;
	player->tilex = tilex;
	player->tiley = tiley;
	//player->areanumber =
	//	*(mapsegs[0] + farmapylookup[player->tiley]+player->tilex);
	//初始化时，玩家的坐标是地砖坐标转换为16bit定点小数。
	player->x = ((long)tilex<<TILESHIFT)+TILEGLOBAL/2;
	player->y = ((long)tiley<<TILESHIFT)+TILEGLOBAL/2;
	player->state = s_player;
	player->angle = (1-dir)*90;
	if (player->angle<0)
		player->angle += ANGLES;//玩家的角度。0，90，180，270度。
	player->flags = FL_NEVERMARK;
	Thrust (0,0);				// set some variables

	//InitAreas();
}


//===========================================================================

//===========================================================================

void InitVariable_agent(void)
{
	//初始化agent相关变量。
}

/*
===============
=
= VictorySpin
=
===============
*/

void VictorySpin(void)
{
	long desty;

	if (player->angle > 270)
	{
		player->angle -= tics * 3;
		if (player->angle < 270)
			player->angle = 270;
	}
	else if (player->angle < 270)
	{
		player->angle += tics * 3;
		if (player->angle > 270)
			player->angle = 270;
	}
/*
	desty = (((long)player->tiley-5)<<TILESHIFT)-0x3000;

	if (player->y > desty)
	{
		player->y -= tics*4096;
		if (player->y < desty)
			player->y = desty;
	}
*/	
}


//===========================================================================

/*
===============
=
= T_Player
=
===============
*/

void T_Player(objtype *ob)
{
	if (gamestate.victoryflag)		// watching the BJ actor
	{
		VictorySpin();
		return;
	}

	//UpdateFace();
	//CheckWeaponChange();

	if (buttonstate[bt_use])
		Cmd_Use();

	if (buttonstate[bt_attack] && !buttonheld[bt_attack])
		Cmd_Fire();

	ControlMovement(ob);
	if (gamestate.victoryflag)		// watching the BJ actor
		return;

	plux = player->x >> UNSIGNEDSHIFT;			// scale to fit in unsigned
	pluy = player->y >> UNSIGNEDSHIFT;
	player->tilex = player->x >> TILESHIFT;		// scale to tile values
	player->tiley = player->y >> TILESHIFT;
}

