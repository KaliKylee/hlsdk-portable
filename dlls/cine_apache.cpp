//=========================================================
// monster_cine_apache - ThrillEX
// Reconstructed from the decompiled hl.dll (CCineApache).
// A decorative Apache (models/apache_bay.mdl) for cinematics: it does not
// think, cannot be damaged, and plays the rotor sound in a loop.
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"trex_log.h"

class CCineApache : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	int Classify( void ) { return CLASS_NONE; }
};

LINK_ENTITY_TO_CLASS( monster_cine_apache, CCineApache )

void CCineApache::Precache( void )
{
	PRECACHE_MODEL( "models/apache_bay.mdl" );
	PRECACHE_SOUND( "apache/ap_rotor1.wav" );
}

void CCineApache::Spawn( void )
{
	Precache();
	SET_MODEL( ENT( pev ), "models/apache_bay.mdl" );
	// the original box is (4 4 -112) .. (4 4 4); mirrored here so it has a real volume
	UTIL_SetSize( pev, Vector( -4, -4, -112 ), Vector( 4, 4, 4 ) );
	UTIL_SetOrigin( pev, pev->origin );
	EMIT_SOUND_DYN( ENT( pev ), CHAN_STATIC, "apache/ap_rotor1.wav", 1.0, 0.3, 0, 110 );
	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	// not in the original: FL_FLY so step physics does not apply gravity (it fell when placed in the air)
	pev->flags |= FL_FLY;
	pev->effects = 0;
	pev->health = -1;
	pev->yaw_speed = 0;
	pev->sequence = 0;
	pev->frame = 0;
	ResetSequenceInfo();
	pev->framerate = 1.0;
	m_bloodColor = DONT_BLEED;
	TREX_Log( "cine_apache: spawned at (%.0f %.0f %.0f) seq0 frames, rotor sound started", pev->origin.x, pev->origin.y, pev->origin.z );
}
