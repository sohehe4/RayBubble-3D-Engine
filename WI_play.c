#include "WI_def.h"

/*
=============================================================================

						 GLOBAL VARIABLES

=============================================================================
*/

boolean		madenoise;		// true when shooting or screaming

exit_t		playstate;

int		DebugOk;

objtype 	objlist[MAXACTORS],*newObj,*obj,*player,*lastobj,
			*objfreelist,*killerobj;

unsigned	farmapylookup[MAPSIZE];

boolean		singlestep,godmode,noclip;

byte		tilemap[MAPSIZE][MAPSIZE];	// wall values only
byte		spotvis[MAPSIZE][MAPSIZE];
int		actorat[MAPSIZE][MAPSIZE];

int tics;

//
// control info
//
boolean		mouseenabled,joystickenabled,joypadenabled;
int			joystickport;
int			dirscan[4] ;
int			buttonscan[NUMBUTTONS] ;
int			buttonmouse[4];
int			buttonjoy[4];

boolean		buttonheld[NUMBUTTONS];

boolean		demorecord,demoplayback;
byte		*demoptr, *lastdemoptr;
memptr		demobuffer;

//
// curent user input
//
int		controlx,controly;	/* range from -100 to 100 per tic */
boolean		buttonstate[NUMBUTTONS];

#define BASEMOVE		35


void InitVariable_play(void)
{
	dirscan[0] = sc_UpArrow;
	dirscan[1] = sc_RightArrow;
	dirscan[2] = sc_DownArrow;
	dirscan[3] = sc_LeftArrow;
	
	buttonscan[0] =sc_Enter;
	buttonscan[0] =sc_BackSpace;
	buttonscan[0] =sc_LShift;
	buttonscan[0] =sc_Space;
	buttonscan[0] =sc_1;
	buttonscan[0] =sc_2;
	buttonscan[0] =sc_3;
	buttonscan[0] =sc_4;
	
	buttonmouse[0]=bt_attack;
	buttonmouse[1]=bt_strafe;
	buttonmouse[2]=bt_use;
	buttonmouse[3]=bt_nobutton;
	
	buttonjoy[0]=bt_attack;
	buttonjoy[1]=bt_strafe;
	buttonjoy[2]=bt_use;
	buttonjoy[3]=bt_run;

}


/*
===================
=
= PollKeyboardButtons
=
===================
*/

void PollKeyboardButtons(void)
{
	int i;
	for (i=0;i<NUMBUTTONS;i++)//扫描8个命令键当前状态。
		if (IN_KeyDown(buttonscan[i]))//回车、退格、左shift、空格、1、2、3、4。
			buttonstate[i] = true;		
}

/*
===================
=
= PollKeyboardMove
=
===================
*/

void PollKeyboardMove(void)
{		//扫描，上箭头di_north、右箭头di_east、下箭头di_south、左箭头di_west
		if (IN_KeyDown(dirscan[di_north]))
			controly -= BASEMOVE*tics;
		if (IN_KeyDown(dirscan[di_south]))
			controly += BASEMOVE*tics;
		if (IN_KeyDown(dirscan[di_west]))
			controlx -= BASEMOVE*tics;
		if (IN_KeyDown(dirscan[di_east]))
			controlx += BASEMOVE*tics;
}





void UpdateInput(void)
{
//
// get button states
//扫描、读取被按下的命令、动作键值
	PollKeyboardButtons();
//
// get movements
//根据运动方向和状态修改运动增量的x、y轴方向分量controlx、controly
	PollKeyboardMove();
}


/*
===================
=
= PollControls
=
= Gets user or demo input, call once each frame
=
= controlx		set between -100 and 100 per tic
= controly
= buttonheld[]	the state of the buttons LAST frame
= buttonstate[]	the state of the buttons THIS frame
=
===================
*/

void PollControls(void)
{
	int max, min;

	controlx = 0;
	controly = 0;
	memcpy(buttonheld, buttonstate, sizeof(buttonstate));
	memset(buttonstate, 0, sizeof(buttonstate));

	/* Update keys */
	IN_CheckAck(); 
	//获取当前的命令键状态和controlx、controly的值。
	UpdateInput();
	
//
// bound movement to a maximum
//
	max = 100*tics;
	min = -max;
	if (controlx > max)
		controlx = max;
	else if (controlx < min)
		controlx = min;

	if (controly > max)
		controly = max;
	else if (controly < min)
		controly = min;
}


//===========================================================================

/*
#############################################################################

				  The objlist data structure

#############################################################################

objlist containt structures for every actor currently playing.  The structure
is accessed as a linked list starting at *player, ending when ob->next ==
NULL.  GetNewObj inserts a new object at the end of the list, meaning that
if an actor spawn another actor, the new one WILL get to think and react the
same frame.  RemoveObj unlinks the given object and returns it to the free
list, but does not damage the objects ->next pointer, so if the current object
removes itself, a linked list following loop can still safely get to the
next element.

<backwardly linked free list>

#############################################################################
*/


/*
=========================
=
= InitActorList
=
= Call to clear out the actor object lists returning them all to the free
= list.  Allocates a special spot for the player.
=
=========================
*/

void InitActorList(void)
{
	int	i;
//
// init the actor lists
//
	memset(objlist,0,MAXACTORS*sizeof(objtype));
	for (i = 0; i < MAXACTORS; i++)
	{
		objlist[i].id = i;
		objlist[i].prev = &objlist[i+1];
		objlist[i].next = NULL;
	}

	objlist[MAXACTORS-1].prev = NULL;

	objfreelist = &objlist[0];
	lastobj = NULL;

/* give the player the first free spots */
	GetNewActor();
	player = newObj;
}

//===========================================================================

/*
=========================
=
= GetNewActor
=
= Sets the global variable new to point to a free spot in objlist.
= The free spot is inserted at the end of the liked list
=
=========================
*/

void GetNewActor(void)
{
	int id;
	
	//if (!objfreelist)
		//Quit("GetNewActor: No free spots in objlist!");
	if(!objfreelist)
		return;
	
	newObj = objfreelist;
	id = newObj->id;
	objfreelist = newObj->prev;
	
	memset(newObj, 0, sizeof(*newObj));
	newObj->id = id;
	
	if (lastobj)
		lastobj->next = newObj;
	newObj->prev = lastobj;	// newObj->next is already NULL from memset

	newObj->active = ac_no;
	lastobj = newObj;
}

//===========================================================================

/*
=========================
=
= RemoveObj
=
= Add the given object back into the free list, and unlink it from its
= neighbors
=
=========================
*/

static void RemoveObj(objtype *gone)
{
	if (gone == player)
	{
		//说明GameOver
		//Quit("RemoveObj: Tried to remove the player!");
	}

	gone->state = s_none;

//
// fix the next object's back link
//
	if (gone == lastobj)
		lastobj = gone->prev;
	else
		gone->next->prev = gone->prev;

//
// fix the previous object's forward link
//
	gone->prev->next = gone->next;

//
// add it back in to the free list
//
	gone->prev = objfreelist;
	objfreelist = gone;

}

/*
=============================================================================

						CORE PLAYLOOP

=============================================================================
*/


/*
=====================
=
= DoActor
=
=====================
*/

void DoActor(objtype *ob)
{
	void (*think)(objtype *);//这里声明了一个函数指针，函数的型参是objtype *

	if (!ob->active )
		return;//玩家不是活动状态。

	if (!(ob->flags & (FL_NONMARK|FL_NEVERMARK)))
		actorat[ob->tilex][ob->tiley] = 0;//这个是干嘛的呢?

//
// non transitional object
//
	gamestates[ob->state].rotate=false;
	gamestates[ob->state].shapenum=0;
	gamestates[ob->state].tictime=0;
	gamestates[ob->state].think=T_Player;
	gamestates[ob->state].action=NULL;
	gamestates[ob->state].next=s_none;
	
	if (!ob->ticcount)
	{
		think =	gamestates[ob->state].think;
		if (think)
		{
			think(ob);
			if (ob->state == s_none)
			{//删除对象
				RemoveObj (ob);
				return;
			}
		}

		if (ob->flags&FL_NEVERMARK)
			return;

		if ((ob->flags&FL_NONMARK) && actorat[ob->tilex][ob->tiley])
			return;

		actorat[ob->tilex][ob->tiley] = ob->id | 0x8000;
		return;
	}

//
// transitional object
//
	ob->ticcount-=tics;
	while (ob->ticcount <= 0)
	{
		think = gamestates[ob->state].action;	// end of state action
		if (think)
		{
			think(ob);
			if (ob->state == s_none)
			{
				RemoveObj(ob);
				return;
			}
		}

		ob->state = gamestates[ob->state].next;

		if (ob->state == s_none)
		{
			RemoveObj(ob);
			return;
		}

		if (!gamestates[ob->state].tictime)
		{
			ob->ticcount = 0;
			goto think;
		}

		ob->ticcount += gamestates[ob->state].tictime;
	}

think:
	//
	// think
	//
	think =	gamestates[ob->state].think;
	if (think)
	{
		think(ob);
		if (ob->state == s_none)
		{
			RemoveObj(ob);
			return;
		}
	}

	if (ob->flags&FL_NEVERMARK)
		return;

	if ((ob->flags&FL_NONMARK) && actorat[ob->tilex][ob->tiley])
		return;

	actorat[ob->tilex][ob->tiley] = ob->id | 0x8000;
}

//==========================================================================


//===========================================================================


/*
=====================
=
= CheckKeys
=
=====================
*/

void CheckKeys(void)
{
	//检查用户输入的命令并作出反应、处理。
}



//==========================================================================


/*
===================
=
= PlayLoop
=
===================
*/
void PlayLoop(void)
{
		/* get timing info for last frame */
		//计算滴答数。
		CalcTics();
		/* handle input */
		//读取用户按下的命令按键，并且得到位移变化量controlx、controly
		PollControls();
		//执行游戏中的活动对象(士兵等)的AI动作。
		for (obj = player; obj; obj = obj->next)
			DoActor(obj);
		ThreeDRefresh();
		gamestate.TimeCount += tics;

		//CheckKeys();
}
