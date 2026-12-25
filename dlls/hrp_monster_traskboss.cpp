/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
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

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "hrp_entity_bernard_puke.h"
#include "hrp_monster_base_shooter.h"
#include "monsters.h"
#include "saverestore.h"
#include "soundent.h"
#include "weapons.h"

class CTraskboss : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );

	int Classify( void ) { return CLASS_ALIEN_MONSTER; }
	void SetYawSpeed( void );

	BOOL CheckMeleeAttack1( float flDot, float flDist );
	BOOL CheckMeleeAttack2( float flDot, float flDist ) { return FALSE; }
	BOOL CheckRangeAttack1( float flDot, float flDist );
	BOOL CheckRangeAttack2( float flDot, float flDist ) { return FALSE; }

	void HandleAnimEvent( MonsterEvent_t *pEvent );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void Killed( entvars_t *pevAttacker, int iGib );
	void EXPORT RealKill( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	void DeathSound( void );

	Schedule_t *GetSchedule( void );
	Schedule_t *GetScheduleOfType( int Type );

	void RunTask( Task_t *pTask );
	void StartTask( Task_t *pTask );

	int Save( CSave &save );
	int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	CUSTOM_SCHEDULES;
private:
	BOOL m_bLastAttackCheck;
	float m_flCheckAttackTime;
};
LINK_ENTITY_TO_CLASS( monster_traskboss, CTraskboss );

TYPEDESCRIPTION CTraskboss::m_SaveData[] = 
{
	DEFINE_FIELD( CTraskboss, m_bLastAttackCheck, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTraskboss, m_flCheckAttackTime, FIELD_TIME )
};
IMPLEMENT_SAVERESTORE( CTraskboss, CBaseMonster );

Task_t tlTraskbossHurt[] =
{
	{ TASK_STOP_MOVING,					(float)0 },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,	(float)ACT_SMALL_FLINCH },
	{ TASK_EAT,							(float)0 }
};

Schedule_t slTraskbossHurt[] =
{
	{
		tlTraskbossHurt,
		ARRAYSIZE( tlTraskbossHurt ),
		0,
		0,
		"Traskboss Hurt"
	},
};

DEFINE_CUSTOM_SCHEDULES( CTraskboss )
{
	slTraskbossHurt
};
IMPLEMENT_CUSTOM_SCHEDULES( CTraskboss, CBaseMonster );

void CTraskboss::Spawn( void )
{
	Precache();
	if ( pev->model )
		SET_MODEL( ENT( pev ), STRING( pev->model ) );
	else
		SET_MODEL( ENT( pev ), "models/traskboss.mdl" );

	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );
	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_FLY;
	m_bloodColor		= BLOOD_COLOR_RED;
	if ( pev->health == 0 )
		pev->health		= 1;

	pev->view_ofs		= VEC_VIEW;
	m_flFieldOfView		= VIEW_FIELD_FULL;
	m_MonsterState		= MONSTERSTATE_NONE;
	m_afCapability		= bits_CAP_HEAR;

	MonsterInit();
}

void CTraskboss::Precache( void )
{
	if ( pev->model )
		PRECACHE_MODEL( (char *)STRING( pev->model ) );
	else
		PRECACHE_MODEL( "models/traskboss.mdl" );

	PRECACHE_SOUND( "bernard/bern_puke.wav" );
	PRECACHE_SOUND( "traskboss/tboss_die.wav" );
	PRECACHE_SOUND( "traskboss/tboss_pain.wav" );

	UTIL_PrecacheOther( "bernard_puke" );
}

void CTraskboss::SetYawSpeed( void )
{
	pev->yaw_speed = 512;
}

BOOL CTraskboss::CheckMeleeAttack1( float flDot, float flDist )
{
	if ( flDist <= 192.0f && flDot >= 0.7f && m_hEnemy != NULL )
		return TRUE;

	return FALSE;
}

BOOL CTraskboss::CheckRangeAttack1( float flDot, float flDist )
{
	if ( flDot >= 0.5f )
	{
		if ( gpGlobals->time > m_flCheckAttackTime )
		{
			TraceResult pTr;
			Vector vecShootOrigin = pev->origin + Vector( 0.0f, 0.0f, 55.0f );
			CBaseEntity *pEnemy = m_hEnemy;
			Vector vecShootTarget = (pEnemy->BodyTarget( vecShootOrigin ) - pEnemy->pev->origin) + m_vecEnemyLKP;
			UTIL_TraceLine( vecShootOrigin, vecShootTarget, dont_ignore_monsters, ENT( pev ), &pTr );
			if ( pTr.flFraction == 1.0f || (pTr.pHit != NULL && CBaseEntity::Instance( pTr.pHit ) == pEnemy) )
				m_bLastAttackCheck = TRUE;
			else
				m_bLastAttackCheck = FALSE;

			m_flCheckAttackTime = gpGlobals->time + 1.5f;
		}
		return m_bLastAttackCheck;
	}
	return FALSE;
}

void CTraskboss::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch ( pEvent->event )
	{
		case 2:
		{
			CBaseEntity *pHurt = CheckTraceHullAttack( 192.0f, gSkillData.zombieDmgBothSlash, DMG_CLUB );
			if ( pHurt )
			{
				if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
				{
					pHurt->pev->punchangle.x = 10.0f;
					pHurt->pev->velocity = pHurt->pev->velocity + gpGlobals->v_forward * -100;
				}
			}

		}
		break;
		case AE_SHOOT:
		{
			Vector vecPukeOrg;
			Vector vecUseless;

			GetAttachment( 0, vecPukeOrg, vecUseless );
			vecPukeOrg = vecPukeOrg + gpGlobals->v_forward * 32.0f;

			Vector vecPukeDir = ((m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs) - vecPukeOrg).Normalize();
			vecPukeDir = vecPukeDir + Vector( 0.0f, 0.0f, 0.075f );

			CBernardPuke::Shoot( pev, vecPukeOrg, vecPukeDir * 2048.0f );
			EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bernard/bern_puke.wav", 1.0f, ATTN_NORM, 0, 100 + RANDOM_LONG( -5, 5 ) );
		}
		break;
		default: CBaseMonster::HandleAnimEvent( pEvent ); break;
	}
}

int CTraskboss::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if ( !(bitsDamageType & DMG_POISON) )
		flDamage = 0.00f;
	else
	{
		SetActivity( ACT_SMALL_FLINCH );
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "traskboss/tboss_pain.wav", 1.0f, ATTN_NORM, 0, 100 + RANDOM_LONG( -5, 5 ) );
	}

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CTraskboss::Killed( entvars_t *pevAttacker, int iGib )
{
	SetActivity( ACT_DIESIMPLE );
	SetThink( &CTraskboss::RealKill );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CTraskboss::RealKill( void )
{
	if ( m_fSequenceFinished )
		UTIL_Remove( this );

	pev->nextthink = gpGlobals->time + 0.1f;
}

void CTraskboss::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	TakeDamage( pCaller->pev, pActivator->pev, 1.0f, DMG_POISON );
}

void CTraskboss::DeathSound( void )
{
	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "traskboss/tboss_die.wav", 1.0f, ATTN_NORM, 0, 100 + RANDOM_LONG( -5, 5 ) );
}

Schedule_t *CTraskboss::GetSchedule( void )
{
	return (m_Activity == ACT_SMALL_FLINCH) ? GetScheduleOfType( SCHED_COWER ) : CBaseMonster::GetSchedule();
}

Schedule_t *CTraskboss::GetScheduleOfType( int Type )
{
	return (Type == SCHED_COWER) ? slTraskbossHurt : CBaseMonster::GetScheduleOfType( Type );
}

void CTraskboss::RunTask( Task_t *pTask )
{
	if ( pTask->iTask == TASK_EAT )
	{
		m_IdealActivity = ACT_IDLE;
		TaskComplete();
	}
	else
		CBaseMonster::RunTask( pTask );
}

void CTraskboss::StartTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_EAT:
		break;
	default:
		CBaseMonster::StartTask( pTask );
		break;
	}
}
