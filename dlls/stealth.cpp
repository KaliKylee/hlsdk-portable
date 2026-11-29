//=========================================================
// monster_stealth - ThrillEX
// Reconstructed from the decompiled hl.dll (CStealth).
// A flying aircraft (models/stealth.mdl) that follows a chain of
// path_corner entities when it is triggered (USE_ON). It can be shot down:
// it then tumbles, trailing fire, and explodes when it hits the world.
//
// Not in the original: if there is no path (no target) the aircraft stays
// still. For testing with spawnmonster, the console cvar
// thrill_stealth_test (default 1) makes a path-less stealth take off by
// itself 3 s after spawning and fly straight ahead for 6 s, then hover (not in the original).
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"weapons.h"
#include	"hitproxy.h"
#include	"trex_log.h"

class CStealth : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	int Classify( void ) { return CLASS_MACHINE; }
	int BloodColor( void ) { return DONT_BLEED; }
	void Killed( entvars_t *pevAttacker, int iGib );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void UpdateOnRemove( void );
	void EXPORT MonsterUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT IdleThink( void );
	void EXPORT StealthThink( void );
	void EXPORT DyingThink( void );
	void EXPORT CrashTouch( CBaseEntity *pOther );
	void Crash( void );

	float m_flSpeed;
	int m_iSoundState;
	int m_iSpriteTexture;
	int m_iExplode;
	int m_iBodyGibs;
	float m_flTestEnd;
	float m_flAutoStart;
	float m_flNextDmgLog;
	void StartTestFlight( void );
	Vector m_vecTestDir;
	EHANDLE m_hProxy;
};

LINK_ENTITY_TO_CLASS( monster_stealth, CStealth )

void CStealth::Precache( void )
{
	PRECACHE_MODEL( "models/stealth.mdl" );
	PRECACHE_SOUND( "apache/ap_whine1.wav" );
	PRECACHE_SOUND( "weapons/mortarhit.wav" );
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/white.spr" );
	m_iExplode = PRECACHE_MODEL( "sprites/explode1.spr" );
	m_iBodyGibs = PRECACHE_MODEL( "models/shrapnel.mdl" );
}

void CStealth::Spawn( void )
{
	Precache();
	SET_MODEL( ENT( pev ), "models/stealth.mdl" );
	UTIL_SetSize( pev, Vector( -128, -128, 0 ), Vector( 128, 128, 84 ) );
	pev->solid = SOLID_BBOX;
	pev->movetype = MOVETYPE_FLY;
	UTIL_SetOrigin( pev, pev->origin );
	pev->flags |= FL_MONSTER;
	pev->takedamage = DAMAGE_YES;

	if( !FStringNull( pev->target ) )
	{
		pev->effects |= EF_BRIGHTLIGHT;
		pev->health = 100;
	}
	else
	{
		// original: 500. In test mode (no path) 100, like the path version, because
		// bullets only do 40% damage and 500 hp looks like "my gun does nothing"
		pev->health = ( CVAR_GET_FLOAT( "thrill_stealth_test" ) != 0 ) ? 100 : 500;
	}

	m_flSpeed = ( pev->speed == 0 ) ? 1000 : pev->speed;
	m_iSoundState = 0;
	m_flTestEnd = 0;
	m_flNextDmgLog = 0;
	m_flAutoStart = ( FStringNull( pev->target ) && CVAR_GET_FLOAT( "thrill_stealth_test" ) != 0 ) ? gpGlobals->time + 3.0 : 0;
	m_pGoalEnt = NULL;

	pev->sequence = 0;
	pev->frame = 0;
	ResetSequenceInfo();

	SetUse( &CStealth::MonsterUse );
	SetTouch( NULL );
	SetThink( &CStealth::IdleThink );
	pev->nextthink = gpGlobals->time + 0.2;
	TREX_Log( "stealth: spawned at (%.0f %.0f %.0f) target=%s health=%.0f speed=%.0f", pev->origin.x, pev->origin.y, pev->origin.z,
		FStringNull( pev->target ) ? "(none)" : STRING( pev->target ), pev->health, m_flSpeed );
}

void CStealth::UpdateOnRemove( void )
{
	HitProxy_Remove( m_hProxy );
	CBaseMonster::UpdateOnRemove();
}

void CStealth::IdleThink( void )
{
	HitProxy_Sync( this, m_hProxy );
	if( m_flAutoStart != 0 && gpGlobals->time >= m_flAutoStart )
	{
		m_flAutoStart = 0;
		StartTestFlight();
		return;
	}
	pev->nextthink = gpGlobals->time + 0.5;
}

void CStealth::StartTestFlight( void )
{
	UTIL_MakeVectors( pev->angles );
	m_vecTestDir = gpGlobals->v_forward;
	m_flTestEnd = gpGlobals->time + 6.0;
	SetThink( &CStealth::StealthThink );
	pev->nextthink = gpGlobals->time;
	TREX_Log( "stealth: no path, test flight forward for 6 s" );
}

void CStealth::MonsterUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	ALERT( at_console, "Stealth: Use!\n" );
	TREX_Log( "stealth: used (type %d)", (int)useType );

	if( useType != USE_ON )
		return;

	if( !FStringNull( pev->target ) )
	{
		CBaseEntity *pGoal = UTIL_FindEntityByTargetname( NULL, STRING( pev->target ) );
		if( pGoal )
		{
			m_pGoalEnt = pGoal;
			SetThink( &CStealth::StealthThink );
			pev->nextthink = gpGlobals->time;
			TREX_Log( "stealth: following path, first goal %s at (%.0f %.0f %.0f)", STRING( pGoal->pev->classname ), pGoal->pev->origin.x, pGoal->pev->origin.y, pGoal->pev->origin.z );
		}
		else
			TREX_Log( "stealth: target '%s' not found", STRING( pev->target ) );
	}
	else if( CVAR_GET_FLOAT( "thrill_stealth_test" ) != 0 )
		StartTestFlight();
}

void CStealth::StealthThink( void )
{
	HitProxy_Sync( this, m_hProxy );

	Vector vecDir;

	if( m_flTestEnd != 0 )
	{
		// test flight
		if( gpGlobals->time > m_flTestEnd )
		{
			m_flTestEnd = 0;
			pev->velocity = g_vecZero;
			pev->avelocity = g_vecZero;
			EMIT_SOUND_DYN( ENT( pev ), CHAN_STATIC, "apache/ap_whine1.wav", 0, 0, SND_STOP, 100 );
			m_iSoundState = 0;
			SetThink( &CStealth::IdleThink );
			pev->nextthink = gpGlobals->time + 0.5;
			TREX_Log( "stealth: test flight over" );
			return;
		}
		vecDir = m_vecTestDir;

		// not in the original: stop before a wall so the (big) model does not sink into it
		TraceResult trWall;
		UTIL_TraceLine( pev->origin, pev->origin + vecDir * 300, ignore_monsters, edict(), &trWall );
		if( trWall.flFraction < 1.0 )
		{
			TREX_Log( "stealth: wall ahead (%.0f units), test flight ends", trWall.flFraction * 300 );
			m_flTestEnd = gpGlobals->time - 1;	// next think ends the flight
			pev->velocity = g_vecZero;
			pev->nextthink = gpGlobals->time + 0.1;
			return;
		}
	}
	else
	{
		if( m_pGoalEnt == 0 )
		{
			ALERT( at_console, "Stealth: Goal entity is NULL!\n" );
			pev->nextthink = gpGlobals->time + 5.0;
			return;
		}

		if( ( m_pGoalEnt->pev->origin - pev->origin ).Length() < 64 )
		{
			CBaseEntity *pNext = m_pGoalEnt->GetNextTarget();
			if( !pNext )
			{
				ALERT( at_console, "Stealth: Reached a dead end!\n" );
				TREX_Log( "stealth: reached the end of the path, removing" );
				EMIT_SOUND_DYN( ENT( pev ), CHAN_STATIC, "apache/ap_whine1.wav", 0, 0, SND_STOP, 100 );
				m_pGoalEnt = NULL;
				SetThink( NULL );
				UTIL_Remove( this );
				return;
			}
			m_pGoalEnt = pNext;
			TREX_Log( "stealth: next goal %s at (%.0f %.0f %.0f)", STRING( pNext->pev->classname ), pNext->pev->origin.x, pNext->pev->origin.y, pNext->pev->origin.z );
		}

		vecDir = ( m_pGoalEnt->pev->origin - pev->origin ).Normalize();
	}

	pev->velocity = vecDir * m_flSpeed;

	// roll into the turn
	UTIL_MakeVectors( pev->angles );
	float flSide = vecDir.x * gpGlobals->v_right.x + vecDir.y * gpGlobals->v_right.y;
	Vector vecAng = UTIL_VecToAngles( vecDir );

	if( flSide < 0.0 )
	{
		if( pev->angles.z <= -60 )
			pev->avelocity.z = 0;
		else
			pev->avelocity.z -= ( 15.0 - flSide * 15.0 );
	}
	else if( flSide > 0.0 )
	{
		if( pev->angles.z >= 60 )
			pev->avelocity.z = 0;
		else
			pev->avelocity.z += 15.0 - flSide * 15.0;
	}

	pev->ideal_yaw = vecAng.y;
	ChangeYaw( 140 );

	if( m_iSoundState == 0 )
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_STATIC, "apache/ap_whine1.wav", 0.5, 0.4, 0, 90 );
		m_iSoundState = SND_CHANGE_PITCH;
	}

	pev->nextthink = gpGlobals->time + 0.1;
}

int CStealth::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( bitsDamageType & ( DMG_CLUB | DMG_NERVEGAS | DMG_POISON | DMG_RADIATION ) )
		flDamage = 0;
	float flIn = flDamage;
	if( bitsDamageType & DMG_BULLET )
		flDamage *= 0.4;
	int iRet = CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
	if( gpGlobals->time >= m_flNextDmgLog )
	{
		m_flNextDmgLog = gpGlobals->time + 0.3;
		TREX_Log( "stealth: damage in=%.1f applied=%.1f bits=0x%x health left=%.1f", flIn, flDamage, bitsDamageType, pev->health );
	}
	return iRet;
}

void CStealth::Killed( entvars_t *pevAttacker, int iGib )
{
	TREX_Log( "stealth: shot down (attacker %s), falling", pevAttacker ? STRING( pevAttacker->classname ) : "none" );
	HitProxy_Remove( m_hProxy );
	pev->movetype = MOVETYPE_TOSS;
	SetThink( &CStealth::DyingThink );
	SetTouch( &CStealth::CrashTouch );
	pev->effects = 0;
	pev->nextthink = gpGlobals->time + 0.1;
	pev->health = 0;
	pev->takedamage = DAMAGE_NO;
}

void CStealth::DyingThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	// fire / smoke trail
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 64 );
		WRITE_SHORT( m_iExplode );
		WRITE_BYTE( 30 );
		WRITE_BYTE( 160 );
	MESSAGE_END();

	pev->avelocity.x += 4;
	pev->avelocity.z += 12;
}

void CStealth::CrashTouch( CBaseEntity *pOther )
{
	// only the world stops it
	if( pOther->pev->solid == SOLID_BSP )
	{
		SetTouch( NULL );
		SetThink( NULL );
		Crash();
	}
}

void CStealth::Crash( void )
{
	TREX_Log( "stealth: crashed at (%.0f %.0f %.0f)", pev->origin.x, pev->origin.y, pev->origin.z );
	EMIT_SOUND_DYN( ENT( pev ), CHAN_STATIC, "apache/ap_whine1.wav", 0, 0, SND_STOP, 100 );

	Vector vecCenter = pev->origin;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecCenter );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( vecCenter.x );
		WRITE_COORD( vecCenter.y );
		WRITE_COORD( vecCenter.z + 256 );
		WRITE_SHORT( m_iExplode );
		WRITE_BYTE( 120 );
		WRITE_BYTE( 255 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_BEAMCYLINDER );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 2000 );
		WRITE_SHORT( m_iSpriteTexture );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 4 );
		WRITE_BYTE( 32 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 192 );
		WRITE_BYTE( 128 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	EMIT_SOUND_DYN( ENT( pev ), CHAN_STATIC, "weapons/mortarhit.wav", 1.0, 0.3, 0, 100 );

	// old SDK RadiusDamage: radius = damage * 2.5
	::RadiusDamage( pev->origin, pev, pev, 300.0, 750.0, CLASS_NONE, DMG_BLAST );

	// metal shrapnel
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecCenter );
		WRITE_BYTE( TE_BREAKMODEL );
		WRITE_COORD( vecCenter.x );
		WRITE_COORD( vecCenter.y );
		WRITE_COORD( vecCenter.z + 64 );
		WRITE_COORD( 400 );
		WRITE_COORD( 400 );
		WRITE_COORD( 128 );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 200 );
		WRITE_BYTE( 30 );
		WRITE_SHORT( m_iBodyGibs );
		WRITE_BYTE( 64 );
		WRITE_BYTE( 200 );
		WRITE_BYTE( 18 );
	MESSAGE_END();

	pev->deadflag = DEAD_DEAD;
	HitProxy_Remove( m_hProxy );
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time + 0.1;
}
