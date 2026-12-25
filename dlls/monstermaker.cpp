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
#include "monsters.h"
#include "saverestore.h"

#define	SF_MONSTERMAKER_START_ON	1
#define	SF_MONSTERMAKER_CYCLIC		4
#define SF_MONSTERMAKER_MONSTERCLIP	8

class CMonsterMaker : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData* pkvd);
	void EXPORT ToggleUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT CyclicUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT MakerThink ( void );
	void DeathNotice ( entvars_t *pevChild );
	void MakeMonster( void );

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );

	static	TYPEDESCRIPTION m_SaveData[];

	string_t m_iszMonsterClassname;

	int	 m_cNumMonsters;


	int  m_cLiveChildren;
	int	 m_iMaxLiveChildren;

	float m_flGround;

	BOOL m_fActive;
	BOOL m_fFadeChildren;

	BOOL m_bCopHenry;
	int m_iDesiredBody;
	int m_iDesiredSkin;
	int m_iDesiredTriggerCondition;
	string_t m_sDesiredModel;
	string_t m_sDesiredTriggerTarget;
};

LINK_ENTITY_TO_CLASS( monstermaker, CMonsterMaker );

TYPEDESCRIPTION	CMonsterMaker::m_SaveData[] = 
{
	DEFINE_FIELD( CMonsterMaker, m_iszMonsterClassname, FIELD_STRING ),
	DEFINE_FIELD( CMonsterMaker, m_cNumMonsters, FIELD_INTEGER ),
	DEFINE_FIELD( CMonsterMaker, m_cLiveChildren, FIELD_INTEGER ),
	DEFINE_FIELD( CMonsterMaker, m_flGround, FIELD_FLOAT ),
	DEFINE_FIELD( CMonsterMaker, m_iMaxLiveChildren, FIELD_INTEGER ),
	DEFINE_FIELD( CMonsterMaker, m_fActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( CMonsterMaker, m_fFadeChildren, FIELD_BOOLEAN ),
	DEFINE_FIELD( CMonsterMaker, m_bCopHenry, FIELD_BOOLEAN ),
	DEFINE_FIELD( CMonsterMaker, m_iDesiredBody, FIELD_INTEGER ),
	DEFINE_FIELD( CMonsterMaker, m_iDesiredSkin, FIELD_INTEGER ),
	DEFINE_FIELD( CMonsterMaker, m_iDesiredTriggerCondition, FIELD_INTEGER ),
	DEFINE_FIELD( CMonsterMaker, m_sDesiredModel, FIELD_STRING ),
	DEFINE_FIELD( CMonsterMaker, m_sDesiredTriggerTarget, FIELD_STRING )
};


IMPLEMENT_SAVERESTORE( CMonsterMaker, CBaseMonster );

void CMonsterMaker :: KeyValue( KeyValueData *pkvd )
{

	if ( FStrEq(pkvd->szKeyName, "monstercount") )
	{
		m_cNumMonsters = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq(pkvd->szKeyName, "m_imaxlivechildren") )
	{
		m_iMaxLiveChildren = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq(pkvd->szKeyName, "monstertype") )
	{
		m_iszMonsterClassname = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "m_bCopHenry" ) )
	{
		m_bCopHenry = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "m_iDesiredBody" ) )
	{
		m_iDesiredBody = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "m_iDesiredSkin" ) )
	{
		m_iDesiredSkin = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "m_sDesiredModel" ) )
	{
		m_sDesiredModel = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "m_iDesiredTriggerCondition" ) )
	{
		m_iDesiredTriggerCondition = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq( pkvd->szKeyName, "m_sDesiredTriggerTarget" ) )
	{
		m_sDesiredTriggerTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseMonster::KeyValue( pkvd );
}


void CMonsterMaker :: Spawn( )
{
	pev->solid = SOLID_NOT;

	m_cLiveChildren = 0;
	Precache();
	if ( !FStringNull ( pev->targetname ) )
	{
		if ( pev->spawnflags & SF_MONSTERMAKER_CYCLIC )
		{
			SetUse ( &CMonsterMaker::CyclicUse );
		}
		else
		{
			SetUse ( &CMonsterMaker::ToggleUse );
		}

		if ( FBitSet ( pev->spawnflags, SF_MONSTERMAKER_START_ON ) )
		{
			m_fActive = TRUE;
			SetThink ( &CMonsterMaker::MakerThink );
		}
		else
		{
			m_fActive = FALSE;
			SetThink ( &CMonsterMaker::SUB_DoNothing );
		}
	}
	else
	{
			pev->nextthink = gpGlobals->time + m_flDelay;
			m_fActive = TRUE;
			SetThink ( &CMonsterMaker::MakerThink );
	}

	if ( m_cNumMonsters == 1 )
	{
		m_fFadeChildren = FALSE;
	}
	else
	{
		m_fFadeChildren = TRUE;
	}

	m_flGround = 0;
}

void CMonsterMaker :: Precache( void )
{
	CBaseMonster::Precache();

	UTIL_PrecacheOther( STRING( m_iszMonsterClassname ) );

	if ( !FStringNull( m_sDesiredModel ) )
		PRECACHE_MODEL( (char *)STRING( m_sDesiredModel ) );
}

void CMonsterMaker::MakeMonster( void )
{
	edict_t	*pent;
	entvars_t		*pevCreate;

	if ( m_iMaxLiveChildren > 0 && m_cLiveChildren >= m_iMaxLiveChildren )
	{
		return;
	}

	if ( !m_flGround )
	{
		TraceResult tr;

		UTIL_TraceLine ( pev->origin, pev->origin - Vector ( 0, 0, 2048 ), ignore_monsters, ENT(pev), &tr );
		m_flGround = tr.vecEndPos.z;
	}

	Vector mins = pev->origin - Vector( 34, 34, 0 );
	Vector maxs = pev->origin + Vector( 34, 34, 0 );
	maxs.z = pev->origin.z;
	mins.z = m_flGround;

	CBaseEntity *pList[2];
	int count = UTIL_EntitiesInBox( pList, 2, mins, maxs, FL_CLIENT|FL_MONSTER );
	if ( count && strstr( (char *)STRING( m_iszMonsterClassname ), "monster_" ) )
	{
		return;
	}

	pent = CREATE_NAMED_ENTITY( m_iszMonsterClassname );

	if ( FNullEnt( pent ) )
	{
		ALERT ( at_console, "NULL Ent in MonsterMaker!\n" );
		return;
	}

	if ( !FStringNull ( pev->target ) )
	{
		FireTargets( STRING(pev->target), this, this, USE_TOGGLE, 0 );
	}

	pevCreate = VARS( pent );
	pevCreate->origin = pev->origin;
	pevCreate->angles = pev->angles;
	SetBits( pevCreate->spawnflags, SF_MONSTER_FALL_TO_GROUND );

	if ( pev->spawnflags & SF_MONSTERMAKER_MONSTERCLIP )
		SetBits( pevCreate->spawnflags, SF_MONSTER_HITMONSTERCLIP );

	if ( FStrEq( STRING( m_iszMonsterClassname ), "monster_udcop" ) && m_bCopHenry )
		pevCreate->iuser1 = 1;

	pevCreate->body = m_iDesiredBody;
	pevCreate->skin = m_iDesiredSkin;

	if ( strstr( (char *)STRING( m_iszMonsterClassname ), "monster_" ) )
	{
		CBaseMonster *pMonster = (CBaseMonster *)CBaseEntity::Instance( pevCreate );
		if ( pMonster )
		{
			pMonster->m_iTriggerCondition = m_iDesiredTriggerCondition;
			pMonster->m_iszTriggerTarget = m_sDesiredTriggerTarget;
		}
		else
			ALERT( at_console, "[HR:P] Failed to apply trigger condition/target on spawned NPC!\n" );
	}

	DispatchSpawn( ENT( pevCreate ) );
	pevCreate->owner = edict();

	if ( !FStringNull( m_sDesiredModel ) )
	{
		SET_MODEL( ENT( pevCreate ), STRING( m_sDesiredModel ) );
		UTIL_SetSize( pevCreate, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );
	}

	if ( !FStringNull( pev->netname ) )
	{
		pevCreate->targetname = pev->netname;
	}

	m_cLiveChildren++;
	m_cNumMonsters--;

	if ( m_cNumMonsters == 0 )
	{
		SetThink( NULL );
		SetUse( NULL );
	}
}

void CMonsterMaker::CyclicUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	MakeMonster();
}

void CMonsterMaker :: ToggleUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !ShouldToggle( useType, m_fActive ) )
		return;

	if ( m_fActive )
	{
		m_fActive = FALSE;
		SetThink ( NULL );
	}
	else
	{
		m_fActive = TRUE;
		SetThink ( &CMonsterMaker::MakerThink );
	}

	pev->nextthink = gpGlobals->time;
}

void CMonsterMaker :: MakerThink ( void )
{
	pev->nextthink = gpGlobals->time + m_flDelay;

	MakeMonster();
}


void CMonsterMaker :: DeathNotice ( entvars_t *pevChild )
{
	m_cLiveChildren--;

	if ( !m_fFadeChildren )
	{
		pevChild->owner = NULL;
	}
}


