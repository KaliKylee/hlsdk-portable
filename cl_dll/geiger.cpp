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

#include "hud.h"
#include "cl_util.h"
#include <string.h>
#include <time.h>
#include <stdio.h>

#include "parsemsg.h"

DECLARE_MESSAGE( m_Geiger, Geiger )

int CHudGeiger::Init( void )
{
	HOOK_MESSAGE( Geiger );

	m_iGeigerRange = 0;
	m_iFlags = 0;

	gHUD.AddHudElem( this );

	srand( (unsigned)time( NULL ) );

	return 1;
}

int CHudGeiger::VidInit( void )
{
	return 1;
}

int CHudGeiger::MsgFunc_Geiger( const char *pszName,  int iSize, void *pbuf )
{

	BEGIN_READ( pbuf, iSize );

	m_iGeigerRange = READ_BYTE();
	m_iGeigerRange = m_iGeigerRange << 2;

	m_iFlags |= HUD_ACTIVE;

	return 1;
}

int CHudGeiger::Draw( float flTime )
{
	return 1;
}

void CHudGeiger::Think()
{
	int pct;
	float flvol = 0.0f;
	int i = 0;

	if( m_iGeigerRange < 1000 && m_iGeigerRange > 0 )
	{
		if( m_iGeigerRange > 800 )
		{
			pct = 0;
		}
		else if( m_iGeigerRange > 600 )
		{
			pct = 2;
			flvol = 0.4f;
			i = 2;
		}
		else if( m_iGeigerRange > 500 )
		{
			pct = 4;
			flvol = 0.5f;
			i = 2;
		}
		else if( m_iGeigerRange > 400 )
		{
			pct = 8;
			flvol = 0.6f;
			i = 3;
		}
		else if( m_iGeigerRange > 300 )
		{
			pct = 8;
			flvol = 0.7f;
			i = 3;
		}
		else if( m_iGeigerRange > 200 )
		{
			pct = 28;
			flvol = 0.78f;
			i = 3;
		}
		else if( m_iGeigerRange > 150 )
		{
			pct = 40;
			flvol = 0.80f;
			i = 3;
		}
		else if( m_iGeigerRange > 100 )
		{
			pct = 60;
			flvol = 0.85;
			i = 3;
		}
		else if( m_iGeigerRange > 75 )
		{
			pct = 80;
			flvol = 0.9f;
			i = 3;
		}
		else if( m_iGeigerRange > 50 )
		{
			pct = 90;
			flvol = 0.95f;
			i = 2;
		}
		else
		{
			pct = 95;
			flvol = 1.0f;
			i = 2;
		}

		flvol = ( flvol * ( ( rand() & 127 ) ) / 255 ) + 0.25f;

		if( ( rand() & 127 ) < pct || ( rand() & 127 ) < pct )
		{
			char sz[256];

			int j = rand() & 1;
			if( i > 2 )
				j += rand() & 1;

			sprintf( sz, "player/geiger%d.wav", j + 1 );
			PlaySound( sz, flvol );
		}
	}
}
