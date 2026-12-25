//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#if !defined( PM_MOVEVARSH )
#define PM_MOVEVARSH

typedef struct movevars_s movevars_t;

struct movevars_s
{
	float	gravity;
	float	stopspeed;
	float	maxspeed;
	float	spectatormaxspeed;
	float	accelerate;
	float	airaccelerate;
	float	wateraccelerate;
	float	friction;          
	float   edgefriction;
	float	waterfriction;
	float	entgravity;
	float   bounce;
	float   stepsize;
	float   maxvelocity;
	float	zmax;
	float	waveHeight;
	qboolean footsteps;
	char	skyName[32];
	float	rollangle;
	float	rollspeed;
	float	skycolor_r;
	float	skycolor_g;
	float	skycolor_b;
	float	skyvec_x;
	float	skyvec_y;
	float	skyvec_z;
};

extern movevars_t movevars;

#endif