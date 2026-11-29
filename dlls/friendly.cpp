/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
****/
//=========================================================
// monster_friendly / monster_mrfriendly (+ friendlyspit) - ThrillEX
// Reconstructed from the decompiled hl.dll (CFriendly / CFriendlySpit).
//
// A big predator that behaves like a bullsquid:
//  - spits acid in a lob (friendlyspit), which explodes on contact
//  - bites at close range
//  - special "attack" sequence (range attack 2): a lunge that kills
//    whatever it catches in one hit (event 3)
//  - takes reduced damage from bullets / blast / clubs, immune to paralyze
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"soundent.h"
#include	"weapons.h"
#include	"decals.h"
#include	"skill.h"
#include	"animation.h"
#include	"hitproxy.h"
#include	"trex_log.h"

#define FRIENDLY_AE_SPIT		1
#define FRIENDLY_AE_BITE		2
#define FRIENDLY_AE_KILLBITE		3

#define FRIENDLY_BLOOD_COLOR		54	// palette index used by the original

extern cvar_t thrill_friendly_speed;
extern cvar_t thrill_friendly_instakill;

static const char *pFriendlyHitSounds[] =
{
	"zombie/claw_strike1.wav",
	"zombie/claw_strike2.wav",
	"zombie/claw_strike3.wav",
};

static const char *pFriendlyMissSounds[] =
{
	"zombie/claw_miss1.wav",
	"zombie/claw_miss2.wav",
};

//=========================================================
// friendlyspit
//=========================================================
class CFriendlySpit : public CBaseEntity
{
public:
	void Spawn( void );
	static void Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity );
	void Touch( CBaseEntity *pOther );
	void EXPORT Animate( void );
	void Explode( void );
	void HitSound( void );

	int m_fExplode;
};

LINK_ENTITY_TO_CLASS( friendlyspit, CFriendlySpit )

void CFriendlySpit::Spawn( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->classname = MAKE_STRING( "friendlyspit" );
	pev->solid = SOLID_BBOX;

	SET_MODEL( ENT( pev ), "models/spit.mdl" );
	UTIL_SetSize( pev, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );
}

void CFriendlySpit::HitSound( void )
{
	int iPitch = RANDOM_LONG( 90, 110 );
	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_acid1.wav", 1, ATTN_NORM, 0, iPitch );

	if( RANDOM_LONG( 0, 1 ) == 0 )
		EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_spithit1.wav", 1, ATTN_NORM, 0, iPitch );
	else
		EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_spithit2.wav", 1, ATTN_NORM, 0, iPitch );
}

void CFriendlySpit::Explode( void )
{
	entvars_t *pevOwner = pev->owner ? VARS( pev->owner ) : pev;
	float flDmg = gSkillData.friendlyDmgSpit > 0 ? gSkillData.friendlyDmgSpit : 15.0f;

	TREX_Log( "friendlyspit: explode at %.0f %.0f %.0f dmg=%.0f", pev->origin.x, pev->origin.y, pev->origin.z, flDmg );
	RadiusDamage( pev->origin, pev, pevOwner, flDmg, 32, CLASS_NONE, DMG_PARALYZE | DMG_NEVERGIB );
}

void CFriendlySpit::Animate( void )
{
	// face the way we are flying
	pev->angles = UTIL_VecToAngles( pev->velocity );
	pev->angles.x = -pev->angles.x;

	// tiny entities get no touch events here, so look around by hand
	CBaseEntity *pEnt = NULL;
	while( ( pEnt = UTIL_FindEntityInSphere( pEnt, pev->origin, 8 ) ) != NULL )
	{
		if( pEnt == this || pEnt->edict() == pev->owner )
			continue;
		if( pEnt->Classify() != CLASS_NONE )
		{
			HitSound();
			if( m_fExplode )
				Explode();
			m_fExplode = 0;
			SetTouch( NULL );
			SetThink( &CBaseEntity::SUB_Remove );
			pev->nextthink = gpGlobals->time;
			return;
		}
	}

	pev->nextthink = gpGlobals->time + 0.02f;
}

void CFriendlySpit::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity )
{
	CFriendlySpit *pSpit = GetClassPtr( (CFriendlySpit *)NULL );
	pSpit->Spawn();

	UTIL_SetOrigin( pSpit->pev, vecStart );
	pSpit->pev->velocity = vecVelocity;
	pSpit->pev->owner = ENT( pevOwner );
	pSpit->pev->angles = UTIL_VecToAngles( vecVelocity );
	pSpit->m_fExplode = 1;

	pSpit->SetThink( &CFriendlySpit::Animate );
	pSpit->pev->nextthink = gpGlobals->time + 0.1f;
}

void CFriendlySpit::Touch( CBaseEntity *pOther )
{
	if( pOther->edict() == pev->owner )
		return;

	HitSound();

	if( !pOther->pev->takedamage )
	{
		// make a splat on the wall
		TraceResult tr;
		UTIL_TraceLine( pev->origin, pev->origin + pev->velocity * 10, dont_ignore_monsters, ENT( pev ), &tr );
		UTIL_DecalTrace( &tr, DECAL_SPIT1 + RANDOM_LONG( 0, 1 ) );
	}

	if( m_fExplode )
		Explode();
	m_fExplode = 0;

	SetTouch( NULL );
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}

//=========================================================
// monster_friendly
//=========================================================
enum
{
	SCHED_FRIENDLY_UNUSED = LAST_COMMON_SCHEDULE + 1,
};

class CFriendly : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void );
	int Classify( void ) { return CLASS_ALIEN_PREDATOR; }
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	void IdleSound( void );
	void AlertSound( void );
	void StartTask( Task_t *pTask );
	void RunTask( Task_t *pTask );
	BOOL CheckMeleeAttack1( float flDot, float flDist );
	BOOL CheckRangeAttack1( float flDot, float flDist );
	BOOL CheckRangeAttack2( float flDot, float flDist );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void Killed( entvars_t *pevAttacker, int iGib );
	void UpdateOnRemove( void );
	void MonsterThink( void );
	void Move( float flInterval = 0.1 );
	void MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval );
	Schedule_t *GetSchedule( void );
	Schedule_t *GetScheduleOfType( int Type );
	CBaseEntity *DropItem( const char *, const Vector &, const Vector & ) { return NULL; }

	CBaseEntity *HullAttack( float flDamage, int iDmgType );

	CUSTOM_SCHEDULES

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	float m_flNextSpitTime;
	float m_flNextAttack2Time;
	float m_flNextMoveLog;
	Vector m_vecLastLogOrigin;
	EHANDLE m_hProxy;
};

LINK_ENTITY_TO_CLASS( monster_friendly, CFriendly )
LINK_ENTITY_TO_CLASS( monster_mrfriendly, CFriendly )

TYPEDESCRIPTION CFriendly::m_SaveData[] =
{
	DEFINE_FIELD( CFriendly, m_flNextSpitTime, FIELD_TIME ),
	DEFINE_FIELD( CFriendly, m_flNextAttack2Time, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CFriendly, CBaseMonster )

//=========================================================
// Schedules
//=========================================================
Task_t tlFriendlyRange1[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_FAIL },
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_FACE_ENEMY, (float)0 },
	{ TASK_RANGE_ATTACK1, (float)0 },
};

Schedule_t slFriendlyRange1[] =
{
	{
		tlFriendlyRange1,
		ARRAYSIZE( tlFriendlyRange1 ),
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD,
		0,
		"Friendly Range Attack1"
	},
};

Task_t tlFriendlyRange2[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_CHASE_ENEMY },
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_FACE_ENEMY, (float)0 },
	{ TASK_RANGE_ATTACK2, (float)0 },
};

Schedule_t slFriendlyRange2[] =
{
	{
		tlFriendlyRange2,
		ARRAYSIZE( tlFriendlyRange2 ),
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD |
		bits_COND_HEAVY_DAMAGE,
		0,
		"Friendly Range Attack2"
	},
};

DEFINE_CUSTOM_SCHEDULES( CFriendly )
{
	slFriendlyRange1,
	slFriendlyRange2,
};

IMPLEMENT_CUSTOM_SCHEDULES( CFriendly, CBaseMonster )

Schedule_t *CFriendly::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_CHASE_ENEMY_FAILED:
		return CBaseMonster::GetScheduleOfType( SCHED_ALERT_STAND );
	case SCHED_RANGE_ATTACK1:
		return slFriendlyRange1;
	case SCHED_RANGE_ATTACK2:
		return slFriendlyRange2;
	default:
		break;
	}
	return CBaseMonster::GetScheduleOfType( Type );
}

Schedule_t *CFriendly::GetSchedule( void )
{
	if( m_MonsterState == MONSTERSTATE_COMBAT )
	{
		if( !HasConditions( bits_COND_ENEMY_DEAD ) )
		{
			if( HasConditions( bits_COND_NEW_ENEMY ) )
				AlertSound();

			if( !HasConditions( bits_COND_SEE_ENEMY ) )
			{
				if( !HasConditions( bits_COND_ENEMY_OCCLUDED ) )
					return GetScheduleOfType( SCHED_COMBAT_FACE );
				if( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
				{
					TREX_Log( "friendly: sched range attack2 (occluded)" );
					return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
				}
				return GetScheduleOfType( SCHED_CHASE_ENEMY );
			}

			if( !HasConditions( bits_COND_CAN_RANGE_ATTACK1 | bits_COND_CAN_MELEE_ATTACK1 ) )
			{
				if( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
				{
					TREX_Log( "friendly: sched range attack2" );
					return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
				}
				return GetScheduleOfType( SCHED_CHASE_ENEMY );
			}
			TREX_Log( "friendly: sched %s", HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) ? "spit" : "bite" );
		}
	}
	return CBaseMonster::GetSchedule();
}

//=========================================================
// Attack checks
//=========================================================
BOOL CFriendly::CheckMeleeAttack1( float flDot, float flDist )
{
	return flDist <= 128.0f && flDot >= 0.7f;
}

BOOL CFriendly::CheckRangeAttack1( float flDot, float flDist )
{
	if( ( IsMoving() && flDist >= 640.0f ) || flDist <= 144.0f || flDist > 784.0f || flDot < 0.5f ||
		gpGlobals->time < m_flNextSpitTime )
		return FALSE;

	if( m_hEnemy != 0 && fabs( pev->origin.z - m_hEnemy->pev->origin.z ) > 512.0f )
		return FALSE;

	m_flNextSpitTime = gpGlobals->time + ( IsMoving() ? 1.0f : 0.5f );
	return TRUE;
}

BOOL CFriendly::CheckRangeAttack2( float flDot, float flDist )
{
	return m_flNextAttack2Time <= gpGlobals->time && flDist <= 512.0f;
}

//=========================================================
// Tasks: range attack 2 plays the special "attack" sequence
//=========================================================
void CFriendly::StartTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_RANGE_ATTACK2 )
	{
		m_iTaskStatus = TASKSTATUS_RUNNING;
		int iSeq = LookupSequence( "attack" );
		TREX_Log( "friendly: attack sequence=%d", iSeq );
		if( iSeq != ACTIVITY_NOT_AVAILABLE )
		{
			pev->sequence = iSeq;
			pev->frame = 0;
			ResetSequenceInfo();
		}
		else
		{
			// no special sequence in the model: use the normal range attack 2 activity
			m_IdealActivity = ACT_RANGE_ATTACK2;
		}
		return;
	}
	CBaseMonster::StartTask( pTask );
}

void CFriendly::RunTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_RANGE_ATTACK2 )
	{
		if( m_fSequenceFinished )
		{
			m_flNextAttack2Time = gpGlobals->time + RANDOM_FLOAT( 5, 9 );
			m_Activity = ACT_RESET;
			if( !HasConditions( bits_COND_TASK_FAILED ) )
				TaskComplete();
		}
		return;
	}
	CBaseMonster::RunTask( pTask );
}

//=========================================================
// Melee helper: hull trace with a fallback (traces miss targets in this port)
//=========================================================
CBaseEntity *CFriendly::HullAttack( float flDamage, int iDmgType )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( 128, (int)flDamage, iDmgType );
	if( pHurt && pHurt->pev->takedamage != DAMAGE_NO )
		return pHurt;

	if( m_hEnemy != 0 && m_hEnemy->pev->takedamage != DAMAGE_NO )
	{
		CBaseEntity *pEnemy = m_hEnemy;
		Vector2D vec2LOS = ( pEnemy->pev->origin - pev->origin ).Make2D();
		float flDist = vec2LOS.Length();
		UTIL_MakeAimVectors( pev->angles );
		float flDot = flDist > 0 ? DotProduct( vec2LOS.Normalize(), gpGlobals->v_forward.Make2D() ) : 1;

		TraceResult tr;
		UTIL_TraceLine( pev->origin + Vector( 0, 0, 32 ), pEnemy->BodyTarget( pev->origin ), ignore_monsters, ENT( pev ), &tr );

		TREX_Log( "friendly: hull fallback dist=%.0f dot=%.2f los=%.2f hull=%s", flDist, flDot, tr.flFraction,
			pHurt ? STRING( pHurt->pev->classname ) : "nothing" );

		if( flDist <= 160 && flDot > 0.3f && tr.flFraction >= 0.95f )
		{
			pEnemy->TakeDamage( pev, pev, flDamage, iDmgType );
			return pEnemy;
		}
	}
	return NULL;
}

void CFriendly::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case FRIENDLY_AE_SPIT:
		{
			if( m_hEnemy == 0 )
				break;

			UTIL_MakeVectors( pev->angles );
			Vector vecStart = pev->origin + gpGlobals->v_forward * 64 + Vector( 0, 0, 32 );
			Vector vecTarget = m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs;
			Vector vecDelta = vecTarget - vecStart;
			float flLen = vecDelta.Length();
			if( flLen < 1.0f )
				break;

			// lob it: constant speed, compensate gravity for the flight time
			float flTime = flLen * 0.00047619f;
			Vector vecVel = vecDelta * ( 1.0f / flTime );
			vecVel.z += flTime * CVAR_GET_FLOAT( "sv_gravity" ) * 0.5f;

			TREX_Log( "friendly: spit event dist=%.0f vel=%.0f", flLen, vecVel.Length() );
			CFriendlySpit::Shoot( pev, vecStart, vecVel );

			// spray of "blood" from the mouth
			Vector vecDir = ( gpGlobals->v_up * 400 + gpGlobals->v_forward * 400 ).Normalize();
			for( int i = 0; i < 4; i++ )
			{
				vecDir.x += RANDOM_FLOAT( -0.05f, 0.05f );
				vecDir.y += RANDOM_FLOAT( -0.05f, 0.05f );
				vecDir.z += RANDOM_FLOAT( -0.05f, 0.05f );
				UTIL_BloodStream( vecStart, vecDir, FRIENDLY_BLOOD_COLOR, 400 );
			}
		}
		break;

	case FRIENDLY_AE_BITE:
		{
			float flDmg = gSkillData.friendlyDmgSlash > 0 ? gSkillData.friendlyDmgSlash : 25.0f;
			CBaseEntity *pHurt = HullAttack( flDmg, DMG_SLASH );
			if( pHurt )
			{
				TREX_Log( "friendly: bite hit %s dmg=%.0f", STRING( pHurt->pev->classname ), flDmg );
				EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, pFriendlyHitSounds[RANDOM_LONG( 0, 2 )], 1.0, 0.8, 0, 100 + RANDOM_LONG( -5, 5 ) );
			}
			else
			{
				TREX_Log( "friendly: bite missed" );
				EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, pFriendlyMissSounds[RANDOM_LONG( 0, 1 )], 1.0, 0.8, 0, 100 + RANDOM_LONG( -5, 5 ) );
			}
		}
		break;

	case FRIENDLY_AE_KILLBITE:
		{
			CBaseEntity *pHurt = HullAttack( 5, DMG_SLASH );
			TREX_Log( "friendly: kill-bite event, target=%s", pHurt ? STRING( pHurt->pev->classname ) : "nothing" );

			if( pHurt && pHurt->pev->takedamage != DAMAGE_NO && pHurt->IsAlive() && thrill_friendly_instakill.value != 0 )
			{
				if( !( pHurt->pev->flags & FL_GODMODE ) )
				{
					TREX_Log( "friendly: instant kill on %s", STRING( pHurt->pev->classname ) );
					pHurt->pev->health = 0;
					pHurt->Killed( pev, GIB_NEVER );
				}
			}
			EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "friendly/fr_attack1.wav", 1.0, 0.8, 0, 100 );
		}
		break;

	default:
		TREX_Log( "friendly: anim event %d", pEvent->event );
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

//=========================================================
// Sounds, damage, misc
//=========================================================
void CFriendly::IdleSound( void )
{
	if( RANDOM_LONG( 0, 1 ) )
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "friendly/fr_idle1.wav", 1.0, ATTN_IDLE, 0, 100 );
	else
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "friendly/fr_idle2.wav", 1.0, ATTN_IDLE, 0, 100 );
}

void CFriendly::AlertSound( void )
{
	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "friendly/fr_alert1.wav", 1.0, 0.8, 0, 100 );
}

void CFriendly::SetYawSpeed( void )
{
	pev->yaw_speed = 120;
}

int CFriendly::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	switch( bitsDamageType )
	{
	case DMG_BULLET:
		flDamage *= 0.3f;
		break;
	case DMG_CLUB:
		flDamage *= 0.7f;
		break;
	case DMG_BLAST:
		flDamage *= 0.6f;
		break;
	case DMG_PARALYZE:
		flDamage = 0;
		break;
	default:
		break;
	}
	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CFriendly::Killed( entvars_t *pevAttacker, int iGib )
{
	TREX_Log( "friendly: killed" );
	HitProxy_Remove( m_hProxy );
	CBaseMonster::Killed( pevAttacker, iGib );
}

void CFriendly::UpdateOnRemove( void )
{
	HitProxy_Remove( m_hProxy );
	CBaseMonster::UpdateOnRemove();
}

//=========================================================
// Movement (optional speed override, see thrill_friendly_speed)
//=========================================================
void CFriendly::Move( float flInterval )
{
	float flSpeed = thrill_friendly_speed.value;
	if( flSpeed > 0 && ( m_movementActivity == ACT_WALK || m_movementActivity == ACT_RUN ) )
		m_flGroundSpeed = flSpeed;
	CBaseMonster::Move( flInterval );
}

void CFriendly::MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval )
{
	if( thrill_friendly_speed.value <= 0 )
	{
		CBaseMonster::MoveExecute( pTargetEnt, vecDir, flInterval );
		return;
	}

	if( m_IdealActivity != m_movementActivity )
		m_IdealActivity = m_movementActivity;

	float flTotal = m_flGroundSpeed * flInterval;
	float flStep;
	while( flTotal > 0.001f )
	{
		flStep = Q_min( 16.0f, flTotal );
		UTIL_MoveToOrigin( ENT( pev ), m_Route[m_iRouteIndex].vecLocation, flStep, MOVE_NORMAL );
		flTotal -= flStep;
	}
}

void CFriendly::MonsterThink( void )
{
	CBaseMonster::MonsterThink();

	if( IsMoving() && gpGlobals->time >= m_flNextMoveLog )
	{
		float flDt = gpGlobals->time - ( m_flNextMoveLog - 1.0f );
		float flReal = flDt > 0 ? ( pev->origin - m_vecLastLogOrigin ).Length2D() / flDt : 0;
		m_flNextMoveLog = gpGlobals->time + 1.0f;
		m_vecLastLogOrigin = pev->origin;
		TREX_Log( "friendly: move act=%d seq=%d groundspeed=%.1f framerate=%.2f realspeed~%.1f",
			(int)m_movementActivity, pev->sequence, m_flGroundSpeed, pev->framerate, flReal );
	}

	HitProxy_Sync( this, m_hProxy );
}

//=========================================================
// Spawn / Precache
//=========================================================
void CFriendly::Spawn( void )
{
	Precache();

	SET_MODEL( ENT( pev ), "models/friendly.mdl" );
	UTIL_SetSize( pev, Vector( -32, -32, 0 ), Vector( 32, 32, 64 ) );

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = FRIENDLY_BLOOD_COLOR;
	pev->effects = 0;
	pev->health = gSkillData.friendlyHealth > 0 ? gSkillData.friendlyHealth : 120;
	m_flFieldOfView = 0.2f;
	m_MonsterState = MONSTERSTATE_NONE;
	m_flNextSpitTime = gpGlobals->time;
	m_flNextAttack2Time = 0;
	m_flNextMoveLog = 0;
	m_vecLastLogOrigin = pev->origin;

	MonsterInit();

	// model walk / run ground speed (for diagnostics)
	{
		int iOldSeq = pev->sequence;
		static const Activity acts[2] = { ACT_WALK, ACT_RUN };
		for( int i = 0; i < 2; i++ )
		{
			int seq = LookupActivity( acts[i] );
			float flRate = 0, flGround = 0;
			pev->sequence = seq;
			GetSequenceInfo( GET_MODEL_PTR( ENT( pev ) ), pev, &flRate, &flGround );
			TREX_Log( "friendly: model %s seq=%d framerate=%.2f groundspeed=%.1f", i ? "run" : "walk", seq, flRate, flGround );
		}
		pev->sequence = iOldSeq;
		TREX_Log( "friendly: attack sequence=%d", LookupSequence( "attack" ) );
	}

	TREX_Log( "friendly: spawned (%s) at %.0f %.0f %.0f health=%.0f spit=%.0f slash=%.0f",
		STRING( pev->classname ), pev->origin.x, pev->origin.y, pev->origin.z, pev->health,
		gSkillData.friendlyDmgSpit, gSkillData.friendlyDmgSlash );
}

void CFriendly::Precache( void )
{
	PRECACHE_MODEL( "models/friendly.mdl" );
	PRECACHE_MODEL( "models/spit.mdl" );

	PRECACHE_SOUND( "bullchicken/bc_acid1.wav" );
	PRECACHE_SOUND( "bullchicken/bc_spithit1.wav" );
	PRECACHE_SOUND( "bullchicken/bc_spithit2.wav" );
	PRECACHE_SOUND( "friendly/fr_alert1.wav" );
	PRECACHE_SOUND( "friendly/fr_attack1.wav" );
	PRECACHE_SOUND( "friendly/fr_idle1.wav" );
	PRECACHE_SOUND( "friendly/fr_idle2.wav" );
	PRECACHE_SOUND_ARRAY( pFriendlyHitSounds );
	PRECACHE_SOUND_ARRAY( pFriendlyMissSounds );
}
