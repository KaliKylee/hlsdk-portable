/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*
*	Use, distribution, and modification of this source code and/or resulting
*	object code is restricted to non-commercial enhancements to products from
*	Valve LLC.  All other use, distribution, or modification is prohibited
*	without written permission from Valve LLC.
*
****/

#ifndef CFMODENGINE_H
#define CFMODENGINE_H

#define FOLDER_ADDON			0
#define FOLDER_HD				1

class CFMODEngine
{
public:
	void Initialize( void );
	void InitializeHUD( void );
	void PlayMusic( const char *_cMusic, const float _flVol, const bool _bLooped );
	void Shutdown( void );
	void Update( void );

	int m_iSystemState;

private:
	void ApplyVolume( float flMultiplier );

	bool m_bFadeOut;
	bool m_bPlaying;
	char m_cPathMusic[64];
	cvar_t *m_cvVolumeMusic;
	float m_flUserVolume;
	float m_flVolumeMultiplier;
	float m_flLastTime;
};

extern CFMODEngine gFMOD;

#endif
