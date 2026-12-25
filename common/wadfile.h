/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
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
#pragma once
#if !defined(WADFILE_H)
#define WADFILE_H

#define IDWAD3HEADER	(('3'<<24)+('D'<<16)+('A'<<8)+'W')

#define CMP_NONE		0
#define CMP_LZSS		1

#define TYP_QPAL		64
#define TYP_QTEX		65
#define TYP_QPIC		66
#define TYP_MIPTEX		67
#define TYP_QMIP		68
#define TYP_RAW		69
#define TYP_QFONT		70

typedef struct lmp_s
{
	unsigned int	width;
	unsigned int	height;
} lmp_t;

typedef struct mip_s
{
	char		name[16];
	unsigned int	width;
	unsigned int	height;
	unsigned int	offsets[4];
} mip_t;

#endif
