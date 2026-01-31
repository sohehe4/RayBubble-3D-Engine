#ifndef __ID_HEADS_H__
#define __ID_HEADS_H__


#include <math.h>

#include "id_vh.h"
#include "mrc_base.h"

int32 mrc_bitmapGetInfo(uint32 di,mr_bitmapSt *bitmapInfo);
//#define __ARM7_COMPILER
#define __INTEL_COMPILER

#ifdef __cplusplus
typedef bool boolean;
#else
typedef enum { false, true } boolean;
#endif




/* ---------------- */

typedef uint8	byte;
typedef uint16	word;
typedef uint32	longword;
typedef uint32	dword;
typedef long fixed;
typedef void * memptr;

#include "vi_comm.h"

#include "id_vh.h"



#undef PI
#define PI		3.1415926535897932384626433832795028841971693993751058209749445920

#define	MAXTICS		10
#define DEMOTICS	4

extern int tics;

#define mapwidth	64
#define mapheight	64

#endif
