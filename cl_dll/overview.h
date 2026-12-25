//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef OVERVIEW_H
#define OVERVIEW_H
#pragma once


class CHudOverview : public CHudBase
{
public:
	int Init();
	int VidInit();

	int Draw(float flTime);
	void InitHUDData( void );

private:
	HLSPRITE m_hsprPlayer;
	HLSPRITE m_hsprViewcone;
};


#endif
