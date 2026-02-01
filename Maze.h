#ifndef __MAZE_H__
#define __MAZE_H__

#define MAZE_DEBUG

#ifdef MAZE_DEBUG
#define DBG_PRINTF(a) mrc_printf a
#else
#define DBG_PRINTF(a) 
#endif

typedef enum
{
	SCREENITEM_None,
	SCREENITEM_TOP,
	SCREENITEM_GAME,
	SCREENITEM_BOTTEM
}SCREENITEM_t;

 typedef enum
{
	SCREENSTATUS_None,
	SCREENSTATUS_GAME
}SCREENSTATUS_t;

#endif
