
#include "mrc_base.h"
#include "mrc_win.h"
#include "mrc_menu.h"
#include "mrc_text.h"
#include "mrc_aux.h"

#include "Maze.h"
#include "MazeInit.h"

int32 seed;
NODE_t *Stack;//模拟堆栈记录的节点Y坐标
uint16 StackTop;//模拟堆栈的栈顶指针。
uint16 MaxTop;

MAZE_CTRL_t MazeCtrl;

//建立图遍历所需要的辅助栈。
static int32 CreateTempStack(uint8 Maze_width,uint8 Maze_height);
//删除图遍历所需要的辅助栈。
static void DestroyTempStack(void);
//将节点入栈。注意实际上是进行值传递二
static uint32 push(NODE_t *Node);
//将栈顶元素出栈。
static uint32 pop(void);
//取栈顶元素，但是元素不出栈
static NODE_t *GetTop(void);

void PrintMaze(void);
static uint8 RandomPath(uint8 ValidPath);
//对[1..Maze_height-3,1..Maze_width-3]区域内的迷宫随机的找N块地砖，
//若该地砖是墙则去除，形成环路。这样的目的是增加迷宫的难度。
//N的值是Min(Maze_height-4,Maze_width-4)/8。
//边长为15的迷宫，n=1,边长为31的迷宫，n=3,边长为63的迷宫，n=7。
static void RandomConnect(void);
//执行图遍历。
static void MazeSearch(void);


static   uint32   mrc_next   =   1;   
    
  /**   
  	http://topic.csdn.net/t/20050508/16/3989599.html
    *   目前计算机上最常用的随机数产生方法是；线性同余法。   
    *   即   
    *   f(x+1)   =   (   a*f(x)   +   b   )   mod   m;   
    *   其中m一般去2的32次方减一，因为这是一个质数。   
    *   显然该式将产生0到m的伪随机数，然后重复。   
  */   
    
  uint32   mrc_rand(void){   
  mrc_next   =   mrc_next   *   1103515245   +   12345;   
  return   (uint32)(mrc_next   /65536)   %   32768;   
  }   
    
  void   mrc_sand(uint32   seed){   
  mrc_next   =   seed;   
  }   



void SetMazeCtrlDefault(void)
{
	MazeCtrl.MazeStatus=Status_IDLE;   
	MazeCtrl.MazeSize=4;	//该参数和width、height存在冗余。
	MazeCtrl.MazeTimeCost=0;	
	MazeCtrl.width=(1<<MazeCtrl.MazeSize)-1;			
	MazeCtrl.height=(1<<MazeCtrl.MazeSize)-1;			
	MazeCtrl.cursor_x=0;
	MazeCtrl.cursor_y=0;
	MazeCtrl.Maze=NULL; 
	return;
}



//将节点入栈。注意实际上是进行值传递。
static uint32 push(NODE_t *Node)
{
	uint8 status;
	status=MazeCtrl.Maze[MAZE_POS(Node[0].col,Node[0].row,MazeCtrl.width)];
	DBG_PRINTF(("push: Node(%d,%d,%x),StackTop change to %d\n",Node[0].col,Node[0].row,status,StackTop));	
	if(StackTop<MaxTop)
	{
		mrc_memcpy(&Stack[StackTop],Node,sizeof(NODE_t));
		StackTop++;	
		return StackTop;
	}else
	{
		DBG_PRINTF(("Push: Stack is full!!!StackTop=%d",StackTop));	
		return -1;
	}
	
}
//将栈顶元素出栈。
static uint32 pop(void)
{
	uint8 status;
	NODE_t *TopNode=NULL;
	if(StackTop==0)
	{
		DBG_PRINTF(("pop: Stack is empty!!!StackTop=%d\n",StackTop));
		return StackTop;
	}	
	TopNode=GetTop();
	status=MazeCtrl.Maze[MAZE_POS(TopNode[0].col,TopNode[0].row,MazeCtrl.width)];
	DBG_PRINTF(("pop: Node(%d,%d,%x)\n",TopNode[0].col,TopNode[0].row,status));
	StackTop--;	
	return StackTop;
}
//取栈顶元素，对其进行操作，但是元素不出栈
static NODE_t *GetTop(void)
{
	if(StackTop>0)
		return &Stack[StackTop-1];
	else
		return NULL;
}

int32 CreateTempStack(uint8 Maze_width,uint8 Maze_height)
{
	MaxTop=(Maze_width/2+1)*(Maze_height/2+1);
	Stack=(NODE_t *)mrc_malloc(MaxTop*sizeof(NODE_t));
	StackTop=0;
	if(Stack==NULL)
		return ERR_FAILED;
	else
	{
		mrc_memset(Stack,0,MaxTop*sizeof(NODE_t));	
		return ERR_SUCC;
	}
}

void DestroyTempStack(void)
{
	if(Stack!=NULL)
		mrc_free(Stack);
	Stack=NULL;
	StackTop=0;
	return;
}

void MazeDestroy(void)
{
	if(MazeCtrl.Maze!=NULL)
	{
		mrc_free(MazeCtrl.Maze);
		MazeCtrl.Maze=NULL;
	}
	MazeCtrl.cursor_x=0;
	MazeCtrl.cursor_y=0;
	MazeCtrl.MazeTimeCost=0;
	return;	
}


//检查当前节点的Direction方向是否可走子，若可走子，则返回值不为0。
//返回值:
//Bit0置为1则表示上方可走子；
//Bit1置为1则表示下方可走子；
//Bit2置为1则表示左方可走子；
//Bit3置为1则表示右方可走子；
static uint8 CanGoDirection(NODE_t *CurNode,uint8 Direction)
{
	uint8 CanGoPath=SEARCH_STATUS_BLOCK;
		//检查正上方节点是否尚未访问过，可达的必须同时满足下面三个条件:
		//(1)、不是最上方的节点，即行数大于2(0行是外边缘，1是第一行节点，2是第二行障碍物)
		//(2)、本节点需要往上搜索，即Direction&SEARCH_STATUS_Up为真
		//(3)、上面的节点没有被访问过。如果被访问过则不允许再次访问，避免形成回路。
		if(	CurNode[0].row>2 && 
				(Direction&SEARCH_STATUS_Up) &&
				!(MazeCtrl.Maze[MAZE_POS(CurNode[0].col,CurNode[0].row-2,MazeCtrl.width)]&0x0F)
			)
			CanGoPath|=SEARCH_STATUS_Up;
		
		//检查下方节点是否尚未访问过。
		if(	CurNode[0].row<(MazeCtrl.height-2) && 
				(Direction&SEARCH_STATUS_Down) &&
				!(MazeCtrl.Maze[MAZE_POS(CurNode[0].col,CurNode[0].row+2,MazeCtrl.width)]&0x0F)
			)
			CanGoPath|=SEARCH_STATUS_Down;	
		
		//检查左方节点是否尚未访问过。
		if(	CurNode[0].col>2	&&	
				(Direction&SEARCH_STATUS_Left) &&			
				!(MazeCtrl.Maze[MAZE_POS(CurNode[0].col-2,CurNode[0].row,MazeCtrl.width)]&0x0F)
			)			
			CanGoPath|=SEARCH_STATUS_Left;
		
		//检查右方节点是否尚未访问过。
		if(	CurNode[0].col<(MazeCtrl.width-2)	&&	
				(Direction&SEARCH_STATUS_Right) &&			
				!(MazeCtrl.Maze[MAZE_POS(CurNode[0].col+2,CurNode[0].row,MazeCtrl.width)]&0x0F)
			)
			CanGoPath|=SEARCH_STATUS_Right;
		
		CanGoPath&=Direction;
		return CanGoPath;
}

//从可能的方向中随机的选择一个方向。
static uint8 RandomPath(uint8 ValidPath)
{
	uint8 Mode=0,i,Path[4];
	//Mode=(uint8)(rand()%4);
	Mode=(uint8)(mrc_rand()%4);
	ValidPath&=0xf;
	if(ValidPath==SEARCH_STATUS_BLOCK)
		return SEARCH_STATUS_BLOCK;
	Path[0]=ValidPath&SEARCH_STATUS_Up;
	Path[1]=ValidPath&SEARCH_STATUS_Down;
	Path[2]=ValidPath&SEARCH_STATUS_Left;
	Path[3]=ValidPath&SEARCH_STATUS_Right;	
	for(i=Mode;;)
	{
		if(Path[i]!=SEARCH_STATUS_BLOCK)
			return Path[i];
		else
		{
			++i;
			i%=4;
		}
	}
	return ValidPath;
}

static void RandomConnect(void)
{
	uint8 MovedWalls,Range,row,col,me,left,right,up,down;
	if(MazeCtrl.width>MazeCtrl.height)
		Range=MazeCtrl.height-4;
	else
		Range=MazeCtrl.width-4;
	MovedWalls=(Range+5)>>3;
	while(MovedWalls-->0)
	{
		row=(uint8)(mrc_rand()%Range)+1;
		col=(uint8)(mrc_rand()%Range)+1;
		me=MazeCtrl.Maze[MAZE_POS(col,row,MazeCtrl.width)];
		left=MazeCtrl.Maze[MAZE_POS(col-1,row,MazeCtrl.width)];
		right=MazeCtrl.Maze[MAZE_POS(col+1,row,MazeCtrl.width)];
		up=MazeCtrl.Maze[MAZE_POS(col,row-1,MazeCtrl.width)];
		down=MazeCtrl.Maze[MAZE_POS(col,row+1,MazeCtrl.width)];
		if(!me)
		{
			MazeCtrl.Maze[MAZE_POS(col,row,MazeCtrl.width)]|=SEARCH_STATUS_NoWall;//		
			continue;			
		}
		MovedWalls++;
	}
	return;	
}


//深度优先遍历图得到迷宫。
void MazeSearch(void)
{
	uint8 CanGoPath,tmpStatus;
	NODE_t *OldNode,NewNode;
	//int32 EnterTime=mrc_getUptime(),CurTime=0,UsedTime=0;
	while(StackTop>=1)
	{
		OldNode=GetTop();
		tmpStatus=MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row,MazeCtrl.width)];
		CanGoPath=CanGoDirection(OldNode,(~tmpStatus)&0x0F);
		//只要有路可走，就继续压栈、搜索，一直走到叶子节点。
		while(CanGoPath)
		{
#ifdef AI_RANDOMNESS
   			CanGoPath=RandomPath(CanGoPath);
#endif			
			//上方可走子。则将上方节点入栈作为新栈顶，
			//修改新老栈顶的标志为已访问过该方向。将两个节点间
			//标记为连通状态。
			if(CanGoPath&SEARCH_STATUS_Up)
			{
				NewNode.col=OldNode[0].col;
				NewNode.row=OldNode[0].row-2;
				//将当前节点标记为已访问过上方。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row,MazeCtrl.width)]|=SEARCH_STATUS_Up;
				//将当前节点和新节点间的障碍物去除。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row-1,MazeCtrl.width)]=SEARCH_STATUS_NoWall;
				//将新节点标记为已访问过(下方)	。
				MazeCtrl.Maze[MAZE_POS(NewNode.col,NewNode.row,MazeCtrl.width)]|=SEARCH_STATUS_Down;
			}
			else if(CanGoPath&SEARCH_STATUS_Down)
			{
				NewNode.col=OldNode[0].col;
				NewNode.row=OldNode[0].row+2;
				//将当前节点标记为已访问过该方向。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row,MazeCtrl.width)]|=SEARCH_STATUS_Down;
				//将当前节点和新节点间的障碍物去除。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row+1,MazeCtrl.width)]=SEARCH_STATUS_NoWall;
				//将新节点标记为已访问过	该方向。
				MazeCtrl.Maze[MAZE_POS(NewNode.col,NewNode.row,MazeCtrl.width)]|=SEARCH_STATUS_Up;
			}
			else if(CanGoPath&SEARCH_STATUS_Left)
			{
				NewNode.col=OldNode[0].col-2;
				NewNode.row=OldNode[0].row;
				//将当前节点标记为已访问过该方向。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row,MazeCtrl.width)]|=SEARCH_STATUS_Left;
				//将当前节点和新节点间的障碍物去除。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col-1,OldNode[0].row,MazeCtrl.width)]=SEARCH_STATUS_NoWall;
				//将新节点标记为已访问过	该方向。
				MazeCtrl.Maze[MAZE_POS(NewNode.col,NewNode.row,MazeCtrl.width)]|=SEARCH_STATUS_Right;
			}
			else if(CanGoPath&SEARCH_STATUS_Right)
			{
				NewNode.col=OldNode[0].col+2;
				NewNode.row=OldNode[0].row;
				//将当前节点标记为已访问过该方向。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row,MazeCtrl.width)]|=SEARCH_STATUS_Right;
				//将当前节点和新节点间的障碍物去除。
				MazeCtrl.Maze[MAZE_POS(OldNode[0].col+1,OldNode[0].row,MazeCtrl.width)]=SEARCH_STATUS_NoWall;
				//将新节点标记为已访问过	该方向。
				MazeCtrl.Maze[MAZE_POS(NewNode.col,NewNode.row,MazeCtrl.width)]|=SEARCH_STATUS_Left;
			}
			//新节点压栈。
			push(&NewNode);
			OldNode=GetTop();
			tmpStatus=MazeCtrl.Maze[MAZE_POS(OldNode[0].col,OldNode[0].row,MazeCtrl.width)];
			CanGoPath=CanGoDirection(OldNode,(~tmpStatus)&0x0F);			
		}
		//当无路可走时，则出栈。直到栈顶元素有路可走为止。
		pop();
	}
	
   //mrc_timerStart(main_timer, 50, 0, white_checkAiTimer, 0);
   DestroyTempStack();
	MazeCtrl.MazeStatus=Status_Ready;
	return ;
}


//根据当前的迷宫状态，对迷宫进行初始化。
int32 MazeCreate(STATUS_t StatusCmd)
{
	NODE_t CurNode;
	uint8 i,j;

#ifdef AI_RANDOMNESS
	#ifdef SYS_WIN32
	   srand(time());	
	#else
   		//srand(mrc_getUptime());
		mrc_sand((uint32)mrc_getUptime());
	#endif
#endif	

	//检查输入的行列数是否有意义。
	if(   MazeCtrl.width	<	MAZE_MIN_WIDTH
		||MazeCtrl.width	>	MAZE_MAX_WIDTH
		||MazeCtrl.height	<	MAZE_MIN_HEIGHT
		||MazeCtrl.height	>	MAZE_MAX_HEIGHT
		||(MazeCtrl.width%2)==0
		||(MazeCtrl.height	%2)==0
		)
		return ERR_FAILED;

	switch(StatusCmd)
	{
		case Status_GameOver:
			//上一局结束，用户选择继续游戏，则不需要重新申请迷宫空间，
			//只需要重新生成迷宫路径。
			MazeCtrl.MazeStatus=Status_Initing;	
			mrc_memset(MazeCtrl.Maze,SEARCH_STATUS_BLOCK,MazeCtrl.width*MazeCtrl.height*sizeof(uint8));
			if(CreateTempStack(MazeCtrl.width,MazeCtrl.height)!=ERR_SUCC)
			{
					DestroyTempStack();
					DestroyTempStack();
					MazeCtrl.MazeStatus=Status_IDLE;						
					return ERR_FAILED;
			}
			CurNode.row=1;
			CurNode.col=1;
			push(&CurNode);
			MazeSearch();				
			break;
		case Status_IDLE:
			//迷宫的维数发生变化，并且没有分配空间，因此需要新分配空间
			MazeCtrl.MazeStatus=Status_Initing;			
			MazeCtrl.Maze=(uint8 *)mrc_malloc(MazeCtrl.width*MazeCtrl.height*sizeof(uint8));
			if(MazeCtrl.Maze==NULL)
			{
				MazeCtrl.MazeStatus=Status_IDLE;				
				return ERR_FAILED;	
			}
			mrc_memset(MazeCtrl.Maze,SEARCH_STATUS_BLOCK,MazeCtrl.width*MazeCtrl.height*sizeof(uint8));
			if(CreateTempStack(MazeCtrl.width,MazeCtrl.height)!=ERR_SUCC)
			{
					DestroyTempStack();
					MazeDestroy();
					MazeCtrl.MazeStatus=Status_IDLE;	
					return ERR_FAILED;
			}			
			CurNode.row=1;
			CurNode.col=1;
			push(&CurNode);
			MazeSearch();	
#ifdef AI_RANDOMNESS			
			RandomConnect();
#endif
			break;
		case Status_Initing:
			//这是中间状态，不应该进入该状态。
			break;
		case Status_Reset:
			MazeCtrl.MazeStatus=Status_Initing;	
			//只需要复位迷宫到初始状态，不需要重新生成路径。
			for(i=0;i<MazeCtrl.height;i++)
				for(j=0;j<MazeCtrl.width;j++)
					if(i%2==1 && j%2==1)
						MazeCtrl.Maze[MAZE_POS(j,i,MazeCtrl.width)]&=0x0F;
			MazeCtrl.cursor_x=1;
			MazeCtrl.cursor_y=1;
			MazeCtrl.MazeTimeCost=0;
			MazeCtrl.MazeStatus=Status_Ready;
			break;
		case Status_Ready:
			//迷宫初始化完毕，用户尚未走动。这个状态不需要重新生成路径。
			break;
		case Status_Working:
			//用户正在迷宫中走动。这个状态不需要重新生成路径。
			break;
		default:
			;
	}
	//PrintMaze();
	return ERR_SUCC;
}


void PrintMaze(void)
{
	uint8 i,j;
	uint16 temp;
	if(MazeCtrl.Maze==NULL)
		return;
	for(i=0;i<MazeCtrl.height;i++)
	{
		for(j=0;j<MazeCtrl.width;j++)
		{
			temp=MAZE_POS(j,i,MazeCtrl.width);
			if(MazeCtrl.Maze[temp]==0)
				DBG_PRINTF(("@"));
			else
				DBG_PRINTF(("-"));
		}
		DBG_PRINTF(("\n"));
	}
}

#ifdef SYS_WIN32
void main(void)
{
	SetMazeCtrlDefault();
	MazeCtrl.width=31;
	MazeCtrl.height=29
	if(MazeCreate(MazeCtrl.MazeStatus)==ERR_SUCC)
	{
		PrintMaze();
		MazeDestroy();
		MazeCtrl.MazeStatus=Status_IDLE;
	}
	return;			
}
#endif
