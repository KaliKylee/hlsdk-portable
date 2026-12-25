/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#ifndef EXTDLL_H
#include "build.h"
#define EXTDLL_H


#ifdef _DEBUG
#define DEBUG 1
#endif

#pragma warning(disable : 4244)
#pragma warning(disable : 4305)
#pragma warning(disable : 4201)
#pragma warning(disable : 4514)
#pragma warning(disable : 4100)

#include "archtypes.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOWINRES
#define NOSERVICE
#define NOMCX
#define NOIME
#include "winsani_in.h"
#include "windows.h"
#include "winsani_out.h"
#else
#define FALSE 0
#define TRUE (!FALSE)
typedef uint32 ULONG;
typedef unsigned char BYTE;
typedef int BOOL;
#define MAX_PATH PATH_MAX
#include <limits.h>
#include <stdarg.h>
#include <string.h>
#ifndef min
#define min(a,b)  (((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a,b)  (((a) > (b)) ? (a) : (b))
#define _vsnprintf(a,b,c,d) vsnprintf(a,b,c,d)
#endif
#endif

#include "stdio.h"
#include "stdlib.h"
#include "math.h"

#include "vminmax.h"

typedef unsigned int func_t;
typedef float vec_t;

#include "vector.h"

#define vec3_t Vector

#include "const.h"
#include "progdefs.h"
#include "edict.h"

#include "eiface.h"

#include "cdll_dll.h"

#endif
