#include "WI_def.h"
int xfrac, yfrac;


void VL_Bar(int x, int y, int width, int height, int color)
{
	uint16 *ptr = gfxbuf + vwidth * y + x;
	while (height--) {
		memset(ptr, color, width*sizeof(uint16));
		ptr += vwidth;
	}	
}


void VW_Startup(void)
{
	VL_Startup();//视频子系统初始化，如分配gfxbuf缓冲区。
	
	xfrac = (vwidth << 16) / 176;
	yfrac = (vheight << 16) / 208;
}
