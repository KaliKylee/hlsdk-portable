//=========================================================
// monster_snarknest - ThrillEX
// Reconstructed from the decompiled hl.dll (CSqueakNest).
// A nest of snarks: use it to pick up snarks (weapon_snark), or destroy it
// and it bursts, hurting things around it with acid and releasing 3 snarks.
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"weapons.h"
#include	"player.h"
#include	"gamerules.h"
#include	"decals.h"
#include	"hitproxy.h"
#include	"trex_log.h"

class CSqueakNest : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	int Classify( void ) { return CLASS_NONE; }
	int ObjectCaps( void ) { return FCAP_IMPULSE_USE; }
	int BloodColor( void ) { return 54; }
	void Killed( entvars_t *pevAttacker, int iGib );
	void EXPORT PickupUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void SpawnSnark( const Vector &vecOffset );
	void EXPORT NestThink( void );
	void UpdateOnRemove( void );
	EHANDLE m_hProxy;
};

LINK_ENTITY_TO_CLASS( monster_snarknest, CSqueakNest )

void CSqueakNest::Precache( void )
{
	PRECACHE_MODEL( "models/w_sqknest.mdl" );
	PRECACHE_SOUND( "squeek/sqk_blast1.wav" );
	PRECACHE_SOUND( "items/gunpickup2.wav" );
	UTIL_PrecacheOther( "monster_snark" );
}

void CSqueakNest::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_STEP;
	pev->solid = SOLID_SLIDEBOX;
	SET_MODEL( ENT( pev ), "models/w_sqknest.mdl" );
	// a little taller than the original (8) so bullets/the crosshair can hit it
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 14 ) );
	UTIL_SetOrigin( pev, pev->origin );
	pev->flags |= FL_MONSTER;
	pev->takedamage = DAMAGE_YES;
	pev->health = 15;
	m_bloodColor = 54;
	m_flFieldOfView = 0;
	pev->sequence = 0;
	pev->frame = 0;
	ResetSequenceInfo();
	DROP_TO_FLOOR( ENT( pev ) );
	SetUse( &CSqueakNest::PickupUse );
	SetThink( &CSqueakNest::NestThink );
	pev->nextthink = gpGlobals->time + 0.1;
	TREX_Log( "snarknest: spawned at (%.0f %.0f %.0f)", pev->origin.x, pev->origin.y, pev->origin.z );
}

void CSqueakNest::NestThink( void )
{
	// hit proxy: makes the nest solid for the player and shootable
	HitProxy_Sync( this, m_hProxy );
	pev->nextthink = gpGlobals->time + 0.5;
}

void CSqueakNest::UpdateOnRemove( void )
{
	HitProxy_Remove( m_hProxy );
	CBaseMonster::UpdateOnRemove();
}

void CSqueakNest::PickupUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator || !pActivator->IsPlayer() )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)pActivator;
	if( g_pGameRules->CanHaveAmmo( pPlayer, "Snarks", SNARK_MAX_CARRY ) )
	{
		pPlayer->GiveNamedItem( "weapon_snark" );
		EMIT_SOUND_DYN( ENT( pPlayer->pev ), CHAN_ITEM, "items/gunpickup2.wav", 1.0, 0.8, 0, 100 );
		TREX_Log( "snarknest: picked up by player" );

		CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
		if( pOwner )
			pOwner->DeathNotice( pev );
		UTIL_Remove( this );
	}
	else
		TREX_Log( "snarknest: use ignored (player cannot carry more snarks)" );
}

void CSqueakNest::SpawnSnark( const Vector &vecOffset )
{
	Vector vecOrg = pev->origin + Vector( 0, 0, 16 ) + vecOffset;
	CBaseEntity *pSnark = CBaseEntity::Create( "monster_snark", vecOrg, pev->v_angle, edict() );
	if( pSnark )
		pSnark->pev->velocity = ( vecOrg - pev->origin ) * 4;
	TREX_Log( "snarknest: released snark %s", pSnark ? "ok" : "FAILED" );
}

void CSqueakNest::Killed( entvars_t *pevAttacker, int iGib )
{
	HitProxy_Remove( m_hProxy );
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	pev->deadflag = DEAD_DEAD;
	TREX_Log( "snarknest: killed (gib=%d) attacker=%s", iGib, pevAttacker ? STRING( pevAttacker->classname ) : "none" );

	EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "squeek/sqk_blast1.wav", 0.7, 0.8, 0, 80 + RANDOM_LONG( 0, 39 ) );

	CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
	if( pOwner )
		pOwner->DeathNotice( pev );

	for( int i = 0; i < 6; i++ )
		UTIL_BloodDrips( pev->origin + Vector( 0, 0, 48 ), UTIL_RandomBloodVector(), BloodColor(), RANDOM_LONG( 80, 150 ) );

	::RadiusDamage( pev->origin + Vector( 0, 0, 24 ), pev, pev, 36.0, 90.0, CLASS_ALIEN_BIOWEAPON, DMG_ACID );

	if( ShouldGibMonster( iGib ) )
	{
		TREX_Log( "snarknest: gibbed, no snarks released" );
		SetThink( &CBaseEntity::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1;
	}
	else
	{
		UTIL_MakeVectors( pev->angles );
		SpawnSnark( gpGlobals->v_forward * 16 );
		SpawnSnark( gpGlobals->v_right * 16 );
		SpawnSnark( gpGlobals->v_right * -16 );
		SetThink( &CBaseEntity::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1;
	}
}
