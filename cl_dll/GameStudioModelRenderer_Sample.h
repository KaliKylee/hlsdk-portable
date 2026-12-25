//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#if !defined( GAMESTUDIOMODELRENDERER_H )
#define GAMESTUDIOMODELRENDERER_H
#if defined( _WIN32 )
#pragma once
#endif

class CGameStudioModelRenderer : public CStudioModelRenderer
{
public:
	CGameStudioModelRenderer( void );

	virtual void StudioSetupBones ( void );	

	virtual void StudioEstimateGait ( entity_state_t *pplayer );

	virtual void StudioProcessGait ( entity_state_t *pplayer );

	virtual int StudioDrawPlayer( int flags, entity_state_t *pplayer );
	virtual int _StudioDrawPlayer( int flags, entity_state_t *pplayer );

	virtual void StudioFxTransform( cl_entity_t *ent, float transform[3][4] );

private:
	void SavePlayerState( entity_state_t *pplayer );
	void SetupClientAnimation( entity_state_t *pplayer );
	void RestorePlayerState( entity_state_t *pplayer );

private: 
	bool m_bLocal;
};

#endif