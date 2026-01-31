#include "WI_def.h"
#include "Vi_comm.h"

uint16 *gfxbuf;

void InitVariable_MyThroad(void)
{
	return;
}

void VW_UpdateScreen(void)
{
	//VL_WaitVBL(1); //这个函数用于等待射线返回，防止屏幕闪烁。
	//memcpy(graphmem, gfxbuf, vwidth*vheight);//写显存。
	//memcpy(VideoBuf.Data, gfxbuf, vwidth*vheight);//写显存。
	//mrc_bitmapShowEx(gfxbuf,0,0,240,240,320,BM_COPY,0,0);
	mrc_refreshScreen(0, 0, 240, 320);	
}

void INL_Update(void)
{
	//扫描键盘状态变化。
	//由于采用了异步事件处理方式，将由键盘事件的
	//回调函数进行处理。
}

/*
=======================
=
= VL_Startup
=
=======================
*/

void VL_Startup(void)
{
	//gfxbuf = mrc_malloc(vwidth * vheight * sizeof(uint16));
	gfxbuf=0;
}

/*
=======================
=
= VL_Shutdown
=
=======================
*/

void VL_Shutdown(void)
{
	if (gfxbuf != NULL) {
		mrc_free(gfxbuf);
		gfxbuf = NULL;
	}
}

