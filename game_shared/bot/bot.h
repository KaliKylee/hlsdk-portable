//========= Copyright � 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef BOT_H
#define BOT_H

#if !defined ( _WIN32 )
#define MAX_OSPATH PATH_MAX
#else
#define MAX_OSPATH 260
#endif

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

#include "bot_manager.h"
#include "bot_util.h"
#include "bot_constants.h"

extern DLL_GLOBAL float g_flBotCommandInterval;
extern DLL_GLOBAL float g_flBotFullThinkInterval;

extern DLL_GLOBAL CBotManager *TheBots;

class BotProfile;


template <class T> T * CreateBot( const BotProfile *profile )
{
	edict_t * pentBot;

	if ( UTIL_ClientsInGame() >= gpGlobals->maxClients )
	{
		CONSOLE_ECHO( "Unable to create bot: Server is full (%d/%d clients).\n", UTIL_ClientsInGame(), gpGlobals->maxClients );
		return NULL;
	}

	char netname[64];

	UTIL_ConstructBotNetName(netname, 64, profile);

	pentBot = CREATE_FAKE_CLIENT( netname );

	if ( FNullEnt( pentBot ) )
	{
		CONSOLE_ECHO( "Unable to create bot: pfnCreateFakeClient() returned null.\n" );
		return NULL;
	}
	else
	{
		T * pBot = NULL;

		FREE_PRIVATE( pentBot );
		pBot = GetClassPtr( (T *)VARS( pentBot ) );

		pBot->Initialize( profile );

		return pBot;
	}
}

class CBot : public CBasePlayer 
{
public:
	CBot( void );
	virtual bool Initialize( const BotProfile *profile );

	unsigned int GetID( void ) const	{ return m_id; }

	virtual BOOL IsBot( void ) { return true; }	

	virtual void SpawnBot( void ) = 0;
	virtual void Upkeep( void ) = 0;
	virtual void Update( void ) = 0;


	virtual void Run( void );
	virtual void Walk( void );
	bool IsRunning( void ) const	{ return m_isRunning; }

	virtual void Crouch( void );
	virtual void StandUp( void );
	bool IsCrouching( void ) const	{ return m_isCrouching; }

	void PushPostureContext( void );
	void PopPostureContext( void );

	virtual void MoveForward( void );
	virtual void MoveBackward( void );
	virtual void StrafeLeft( void );
	virtual void StrafeRight( void );

	#define MUST_JUMP true
	virtual bool Jump( bool mustJump = false );
	bool IsJumping( void );
	float GetJumpTimestamp( void ) const	{ return m_jumpTimestamp; }

	virtual void ClearMovement( void );

	virtual void UseEnvironment( void );
	virtual void PrimaryAttack( void );
	virtual void ClearPrimaryAttack( void );
	virtual void TogglePrimaryAttack( void );
	virtual void SecondaryAttack( void );
	virtual void Reload( void );

	float GetActiveWeaponAmmoRatio( void ) const;
	bool IsActiveWeaponClipEmpty( void ) const;
	bool IsActiveWeaponOutOfAmmo( void ) const;
	bool IsActiveWeaponReloading( void ) const;
	bool IsActiveWeaponRecoilHigh( void ) const;
	CBasePlayerWeapon *GetActiveWeapon( void ) const;
	bool IsUsingScope( void ) const;


	virtual int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType )
	{
		return CBasePlayer::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
	}

	virtual void Killed( entvars_t *pevAttacker, int iGib )
	{ 
		CBasePlayer::Killed( pevAttacker, iGib );
	}

	virtual void OnTouchingWeapon( CWeaponBox *box ) { }

	virtual void OnEvent( GameEventType event, CBaseEntity *entity = NULL, CBaseEntity *other = NULL ) { }

	enum VisiblePartType
	{
		NONE		= 0x00,
		CHEST		= 0x01,
		HEAD		= 0x02,
		LEFT_SIDE	= 0x04,
		RIGHT_SIDE	= 0x08,
		FEET		= 0x10
	};

	#define CHECK_FOV true
	virtual bool IsVisible( const Vector *pos, bool testFOV = false ) const = 0;
	virtual bool IsVisible( CBasePlayer *player, bool testFOV = false, unsigned char *visParts = NULL ) const = 0;

	virtual bool IsEnemyPartVisible( VisiblePartType part ) const = 0;

	virtual bool IsPlayerFacingMe( CBasePlayer *enemy ) const;
	virtual bool IsPlayerLookingAtMe( CBasePlayer *enemy ) const;


	bool IsEnemy( CBaseEntity *ent ) const;
	int GetEnemiesRemaining( void ) const;
	int GetFriendsRemaining( void ) const;

	bool IsLocalPlayerWatchingMe( void ) const;

	void Print( char *format, ... ) const;
	void PrintIfWatched( char *format, ... ) const;

	virtual void ExecuteCommand( void );
	virtual void SetModel( const char *modelName );
	virtual Vector GetAutoaimVector( float delta );

	void Spawn( void );
	void BotThink( void );
	bool IsNetClient( void ) const			{ return FALSE; }
	int Save( CSave &save )	const			{ return 0; }
	int Restore( CRestore &restore ) const	{ return 0; }
	virtual void Think( void ) { }

	const BotProfile *GetProfile( void ) const		{ return m_profile; }

protected:
	void ClientCommand( const char *cmd, const char *arg1 = NULL, const char *arg2 = NULL, const char *arg3 = NULL );

	const BotProfile *m_profile;

private:
	unsigned int m_id;

	float m_flNextBotThink;
	float m_flNextFullBotThink;

	float m_flPreviousCommandTime;

	bool m_isRunning;
	bool m_isCrouching;
	float m_forwardSpeed;
	float m_strafeSpeed;
	float m_verticalSpeed;
	unsigned short m_buttonFlags;

	float m_jumpTimestamp;

	struct PostureContext
	{
		bool isRunning;
		bool isCrouching;
	};
	enum { MAX_POSTURE_STACK = 8 };
	PostureContext m_postureStack[ MAX_POSTURE_STACK ];
	int m_postureStackIndex;

	void ResetCommand( void );
	byte ThrottledMsec( void ) const;

	float GetMoveSpeed( void );
};


inline void CBot::SetModel( const char *modelName )
{
	SET_CLIENT_KEY_VALUE( entindex(), GET_USERINFO(edict()), "model", (char *)modelName );
}

inline float CBot::GetMoveSpeed( void )
{
	if (m_isRunning || m_isCrouching)
		return pev->maxspeed;

	return 0.4f * pev->maxspeed;
}

inline void CBot::Run( void )
{
	m_isRunning = true;
}

inline void CBot::Walk( void )
{
	m_isRunning = false;
}

inline CBasePlayerWeapon *CBot::GetActiveWeapon( void ) const
{
	return static_cast<CBasePlayerWeapon *>( m_pActiveItem );
}

inline bool CBot::IsActiveWeaponReloading( void ) const
{
	CBasePlayerWeapon *gun = GetActiveWeapon();
	if (gun == NULL)
		return false;

	return (gun->m_fInReload || gun->m_fInSpecialReload) ? true : false;
}

inline bool CBot::IsActiveWeaponRecoilHigh( void ) const
{
	CBasePlayerWeapon *gun = GetActiveWeapon();
	if (gun == NULL)
		return false;

	const float highRecoil = 0.4f;
	return (gun->m_flAccuracy > highRecoil) ? true : false;
}

inline void CBot::PushPostureContext( void )
{
	if (m_postureStackIndex == MAX_POSTURE_STACK)
	{
		if (pev)
			PrintIfWatched( "PushPostureContext() overflow error!\n" );
		return;
	}

	m_postureStack[ m_postureStackIndex ].isRunning = m_isRunning;
	m_postureStack[ m_postureStackIndex ].isCrouching = m_isCrouching;
	++m_postureStackIndex;
}

inline void CBot::PopPostureContext( void )
{
	if (m_postureStackIndex == 0)
	{
		if (pev)
			PrintIfWatched( "PopPostureContext() underflow error!\n" );
		m_isRunning = true;
		m_isCrouching = false;
		return;
	}

	--m_postureStackIndex;
	m_isRunning = m_postureStack[ m_postureStackIndex ].isRunning;
	m_isCrouching = m_postureStack[ m_postureStackIndex ].isCrouching;
}

inline bool CBot::IsPlayerFacingMe( CBasePlayer *other ) const
{
	Vector toOther = other->pev->origin - pev->origin;

	UTIL_MakeVectors( other->pev->v_angle + other->pev->punchangle );
	Vector otherDir = gpGlobals->v_forward;

	if (otherDir.x * toOther.x + otherDir.y * toOther.y < 0.0f)
		return true;

	return false;
}

inline bool CBot::IsPlayerLookingAtMe( CBasePlayer *other ) const
{
	Vector toOther = other->pev->origin - pev->origin;
	toOther.NormalizeInPlace();

	UTIL_MakeVectors( other->pev->v_angle + other->pev->punchangle );
	Vector otherDir = gpGlobals->v_forward;

	const float lookAtCos = 0.9f;
	if (otherDir.x * toOther.x + otherDir.y * toOther.y < -lookAtCos)
	{
		Vector vec(other->EyePosition());
		if (IsVisible( &vec ))
			return true;
	}

	return false;
}


extern void InstallBotControl( void );
extern void Bot_ServerCommand( void );
extern void Bot_RegisterCvars( void );


#endif
