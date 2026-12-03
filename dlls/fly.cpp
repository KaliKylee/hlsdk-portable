//=========================================================
// monster_fly - ThrillEX
// Reconstructed from the decompiled hl.dll (CFly).
// Tiny ambient insect: wanders around at random heights between the floor
// and the ceiling, avoids walls, buzzes. A player can "use" it to smash it.
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"trex_log.h"

class CFly : public CBaseAnimating
{
public:
	void Spawn( void );
	void Precache( void );
	int ObjectCaps( void ) { return FCAP_IMPULSE_USE; }
	void EXPORT FlyThink( void );
	void EXPORT KillUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void FindHeights( void );
	float CheckAhead( void );
	void PlayBuzz( void );
	void Smash( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	float m_flTurn;		// yaw rate set when avoiding an obstacle
	BOOL m_fBlocked;
	float m_flSmoothSpeed;
	float m_flBlockedFrac;
	float m_flFloorZ;
	float m_flCeilZ;
	float m_flTargetZ;
	float m_flNextHeights;
	float m_flNextTargetChange;
	float m_flNextAhead;
	float m_flSpeed;
	int m_iThinks;
	int m_iActivity;
};

LINK_ENTITY_TO_CLASS( monster_fly, CFly )

TYPEDESCRIPTION CFly::m_SaveData[] =
{
	DEFINE_FIELD( CFly, m_flTurn, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_fBlocked, FIELD_BOOLEAN ),
	DEFINE_FIELD( CFly, m_flSmoothSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_flBlockedFrac, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_flFloorZ, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_flCeilZ, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_flTargetZ, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_flNextHeights, FIELD_TIME ),
	DEFINE_FIELD( CFly, m_flNextTargetChange, FIELD_TIME ),
	DEFINE_FIELD( CFly, m_flNextAhead, FIELD_TIME ),
	DEFINE_FIELD( CFly, m_flSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( CFly, m_iThinks, FIELD_INTEGER ),
	DEFINE_FIELD( CFly, m_iActivity, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CFly, CBaseAnimating )

static const char *pFlySounds[] =
{
	"fly/fly1.wav",
	"fly/fly2.wav",
	"fly/fly3.wav",
};

void CFly::Precache( void )
{
	PRECACHE_MODEL( "models/fly.mdl" );
	PRECACHE_SOUND( "roach/rch_smash.wav" );
	for( int i = 0; i < 3; i++ )
		PRECACHE_SOUND( pFlySounds[i] );
}

void CFly::Spawn( void )
{
	Precache();
	SET_MODEL( ENT( pev ), "models/fly.mdl" );
	UTIL_SetSize( pev, Vector( -1, -1, -1 ), Vector( 1, 1, 1 ) );
	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_FLY;
	pev->flags |= FL_FLY;
	pev->health = 1;
	pev->takedamage = DAMAGE_NO;
	pev->sequence = 5;
	pev->framerate = 1;
	ResetSequenceInfo();

	m_flTurn = 0;
	m_fBlocked = FALSE;
	m_flSmoothSpeed = 0;
	m_flBlockedFrac = 1;
	m_flFloorZ = pev->origin.z - 8;
	m_flCeilZ = pev->origin.z + 8;
	m_flTargetZ = pev->origin.z;
	m_flNextHeights = 0;
	m_flNextTargetChange = 0;
	m_flNextAhead = 0;
	m_flSpeed = 0;
	m_iThinks = 0;
	m_iActivity = 5;

	SetThink( &CFly::FlyThink );
	SetUse( &CFly::KillUse );
	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.5 );
	pev->velocity = g_vecZero;
}

void CFly::PlayBuzz( void )
{
	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, pFlySounds[RANDOM_LONG( 0, 2 )], 1.0, 0.8, 0, 100 + RANDOM_LONG( -5, 5 ) );
}

// finds the floor and ceiling above/below the fly and picks a new target height
void CFly::FindHeights( void )
{
	TraceResult tr;

	UTIL_TraceLine( pev->origin, pev->origin - Vector( 0, 0, 400 ), ignore_monsters, edict(), &tr );
	m_flFloorZ = ( tr.flFraction == 1.0 ) ? pev->origin.z - 400 : tr.vecEndPos.z + 1;

	UTIL_TraceLine( pev->origin, pev->origin + Vector( 0, 0, 200 ), ignore_monsters, edict(), &tr );
	m_flCeilZ = ( tr.flFraction == 1.0 ) ? pev->origin.z + 200 : tr.vecEndPos.z - 1;

	float lo = m_flFloorZ * 0.8 + m_flCeilZ * 0.2;
	float hi = m_flFloorZ * 0.2 + m_flCeilZ * 0.8;
	m_flTargetZ = RANDOM_FLOAT( lo, hi );
	m_flNextHeights = gpGlobals->time + RANDOM_FLOAT( 3, 6 );
}

// returns 1.0 when the way ahead is free, otherwise the trace fraction (smaller = closer wall)
float CFly::CheckAhead( void )
{
	TraceResult tr;
	Vector vecAng = pev->angles;
	vecAng.x = -vecAng.x;
	UTIL_MakeVectors( vecAng );

	Vector vecAhead = gpGlobals->v_forward * 45;
	UTIL_TraceLine( pev->origin, pev->origin + vecAhead, ignore_monsters, edict(), &tr );
	float flFrac = tr.flFraction;

	if( flFrac == 1.0 )
	{
		// feelers on both sides
		Vector vecSide = gpGlobals->v_right * 8;
		UTIL_TraceLine( pev->origin + vecSide, pev->origin + vecSide + vecAhead, ignore_monsters, edict(), &tr );
		if( tr.flFraction != 1.0 )
			return tr.flFraction;
		UTIL_TraceLine( pev->origin - vecSide, pev->origin - vecSide + vecAhead, ignore_monsters, edict(), &tr );
		return tr.flFraction;
	}
	return flFrac;
}

void CFly::FlyThink( void )
{
	if( !FNullEnt( FIND_CLIENT_IN_PVS( edict() ) ) )
	{
		pev->nextthink = gpGlobals->time + 0.1;
		m_iThinks++;

		if( RANDOM_LONG( 0, 99 ) <= 5 )
			PlayBuzz();

		if( m_flNextHeights < gpGlobals->time )
			FindHeights();

		if( m_flNextTargetChange < gpGlobals->time )
		{
			m_flTargetZ = ( RANDOM_FLOAT( m_flFloorZ, m_flCeilZ ) + m_flTargetZ ) * 0.5;
			m_flNextTargetChange = gpGlobals->time + RANDOM_FLOAT( 1, 4 );
		}

		float flJitter = 0;
		if( RANDOM_LONG( 0, 99 ) < 10 )
			flJitter = RANDOM_LONG( -30, 30 );

		float flFrac = CheckAhead();
		if( flFrac < 0.1 )
			flFrac = 0.1;

		UTIL_MakeVectors( pev->angles );

		if( flFrac == 1.0 )
		{
			if( m_flTurn != 0 )
				m_flTurn = 0;
			m_fBlocked = FALSE;
			m_flSpeed = UTIL_Approach( 350, m_flSpeed, 8 );
			Vector vecAng = pev->angles;
			vecAng.x = -vecAng.x;
			UTIL_MakeVectors( vecAng );
			pev->velocity = gpGlobals->v_forward * m_flSpeed;
		}
		else
		{
			m_fBlocked = TRUE;
			m_flBlockedFrac = 1.0 / flFrac;
			if( m_flTurn == 0 )
			{
				// pick the freer side
				TraceResult trL, trR;
				UTIL_MakeVectors( pev->angles );
				Vector vecAhead = gpGlobals->v_forward * 45;
				Vector vecSide = gpGlobals->v_right * 4;
				UTIL_TraceLine( pev->origin + vecSide, pev->origin + vecSide + vecAhead, ignore_monsters, edict(), &trR );
				UTIL_TraceLine( pev->origin - vecSide, pev->origin - vecSide + vecAhead, ignore_monsters, edict(), &trL );
				float d = trR.flFraction - trL.flFraction;
				if( d > 0.1 || ( d > -0.1 && RANDOM_LONG( 0, 100 ) < 50 ) )
					m_flTurn = -90;
				else
					m_flTurn = 90;
			}
			m_flSpeed = UTIL_Approach( -175, m_flSpeed, m_flBlockedFrac );
			Vector vecAng = pev->angles;
			vecAng.x = -vecAng.x;
			UTIL_MakeVectors( vecAng );
			pev->velocity = gpGlobals->v_forward * m_flSpeed;
		}

		pev->ideal_yaw = flJitter + m_flTurn;

		// wing animation speed follows speed changes
		float flDelta = ( m_flSpeed - m_flSmoothSpeed ) * 0.1;
		m_flSmoothSpeed = m_flSpeed * 0.2 + m_flSmoothSpeed * 0.8;
		if( flDelta < 0 )
			flDelta = -flDelta;
		flDelta += 1.0;
		pev->framerate = Q_max( 0.5f, Q_min( flDelta, 1.9f ) );

		pev->avelocity.y = m_fBlocked ? pev->ideal_yaw * m_flBlockedFrac : pev->ideal_yaw;

		int iSeq = ( pev->avelocity.y > 150 || pev->avelocity.y < -150 ) ? 1 : 5;

		// climb / descend towards the target height
		float dz = m_flTargetZ - pev->origin.z;
		if( dz >= -10 )
			pev->angles.x = UTIL_Approach( dz <= 10 ? 0 : 30, pev->angles.x, 6 );
		else
			pev->angles.x = UTIL_Approach( -30, pev->angles.x, 6 );

		pev->avelocity.z = -( pev->avelocity.y * 0.25 + pev->angles.z );

		if( iSeq != m_iActivity )
		{
			m_iActivity = iSeq;
			pev->sequence = iSeq;
			pev->frame = 0;
			ResetSequenceInfo();
		}
		StudioFrameAdvance( 0 );

	}
	else
	{
		// nobody around: sleep
		pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 1, 1.5 );
		pev->velocity = g_vecZero;
	}
}

void CFly::Smash( void )
{
	pev->solid = SOLID_NOT;
	EMIT_SOUND_DYN( ENT( pev ), CHAN_BODY, "roach/rch_smash.wav", 0.7, 0.8, 0, 80 + RANDOM_LONG( 0, 39 ) );
	SetUse( NULL );
	UTIL_Remove( this );
}

void CFly::KillUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( pActivator && pActivator->IsPlayer() && RANDOM_LONG( 0, 1 ) )
	{
		Smash();
	}
}
