// ThrillEX HUD (port of the original client's hud_style 2/3 drawing code)
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "ammohistory.h"
#include <string.h>

extern WeaponsResource gWR;

static cvar_t *g_pThrillViewSize = NULL;
static cvar_t *g_pThrillCrosshair = NULL;

int CHudThrill::Init( void )
{
	m_bActive = false;
	m_fHealthFade = 0.0f;
	m_iLastHealth = -1;
	m_pStyle = CVAR_CREATE( "hud_style", "3", FCVAR_ARCHIVE );
	g_pThrillViewSize = CVAR_CREATE( "scr_viewsize", "120", FCVAR_ARCHIVE );
	g_pThrillCrosshair = CVAR_CREATE( "thrill_crosshair", "1", FCVAR_ARCHIVE );
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem( this );
	return 1;
}

int CHudThrill::VidInit( void )
{
	// style 2 uses Hud1_* sprites, style 3 (default) uses Hud2_*
	m_iNum[0]      = gHUD.GetSpriteIndex( "Hud1_Num0" );
	m_iNum[1]      = gHUD.GetSpriteIndex( "Hud2_Num0" );
	m_iANum[0]     = gHUD.GetSpriteIndex( "Hud1_ANum0" );
	m_iANum[1]     = gHUD.GetSpriteIndex( "Hud2_ANum0" );
	m_iBatEmpty[0] = gHUD.GetSpriteIndex( "Hud1_Battery_Empty" );
	m_iBatEmpty[1] = gHUD.GetSpriteIndex( "Hud2_Battery_Empty" );
	m_iBatFull[0]  = gHUD.GetSpriteIndex( "Hud1_Battery_Full" );
	m_iBatFull[1]  = gHUD.GetSpriteIndex( "Hud2_Battery_Full" );
	m_iDivider[0]  = gHUD.GetSpriteIndex( "Hud1_Divider" );
	m_iDivider[1]  = gHUD.GetSpriteIndex( "Hud2_Divider" );

	// only take over the HUD if the mod's sprites are really there
	m_bActive = m_iNum[1] >= 0 && m_iANum[1] >= 0 && m_iBatEmpty[0] >= 0 && m_iBatFull[0] >= 0;
	m_fHealthFade = 0.0f;
	m_iLastHealth = -1;
	return 1;
}

// DHN flags: 1 = draw zero, 4 = at least 3 digits. Leading/zero digits are drawn at half brightness.
int CHudThrill::DrawNumber( int x, int y, int flags, int value, int r, int g, int b, int alpha, int idx )
{
	int w = gHUD.GetSpriteRect( idx ).right - gHUD.GetSpriteRect( idx ).left;
	int br = r, bg = g, bb = b;
	int dr = r, dg = g, db = b;
	ScaleColors( br, bg, bb, alpha );
	ScaleColors( dr, dg, db, alpha / 2 );

#define THR_DRAW( digit, cr, cg, cb ) \
	do { \
		SPR_Set( gHUD.GetSprite( idx + ( digit ) ), cr, cg, cb ); \
		SPR_DrawAdditive( 0, x, y, &gHUD.GetSpriteRect( idx + ( digit ) ) ); \
	} while( 0 )

	if( value > 0 )
	{
		if( value >= 100 )
		{
			THR_DRAW( value / 100, br, bg, bb );
			x += w;
		}
		else if( flags & 4 )
		{
			THR_DRAW( 0, dr, dg, db );
			x += w;
		}

		if( value < 10 )
		{
			if( flags & 6 )
			{
				THR_DRAW( 0, dr, dg, db );
				x += w;
			}
		}
		else
		{
			THR_DRAW( ( value % 100 ) / 10, br, bg, bb );
			x += w;
		}

		THR_DRAW( value % 10, br, bg, bb );
		return x + w;
	}

	if( !( flags & 1 ) )
		return x;

	if( flags & 4 )
	{
		THR_DRAW( 0, dr, dg, db );
		x += w;
	}
	if( flags & 6 )
	{
		THR_DRAW( 0, dr, dg, db );
		x += w;
	}
	THR_DRAW( 0, dr, dg, db );
	return x + w;
#undef THR_DRAW
}

int CHudThrill::Draw( float flTime )
{
	// ThrillEX draws its own crosshair (opaque, SPR_DrawHoles) instead of the engine one
	if( !gEngfuncs.IsSpectateOnly() && !gHUD.m_inScope &&
		!( gHUD.m_iHideHUDDisplay & ( HIDEHUD_WEAPONS | HIDEHUD_ALL ) ) )
	{
		WEAPON *pw = gHUD.m_Ammo.GetCurrentWeapon();
		if( pw && g_pThrillCrosshair && g_pThrillCrosshair->value != 0 )
		{
			// Absolute Zero style crosshair: a small gold cross (thrill_crosshair 0 = weapon's own crosshair)
			int len = ScreenHeight / 64;	// total length of the vertical bar
			int th = ScreenHeight / 540;	// bar thickness
			int hl = ( len * 2 ) / 3;	// horizontal bar a bit shorter
			if( len < 7 ) len = 7;
			if( th < 1 ) th = 1;
			if( hl < 5 ) hl = 5;
			int cx = ScreenWidth / 2;
			int cy = ScreenHeight / 2;
			FillRGBA( cx - th / 2, cy - len / 2, th, len, 255, 200, 40, 255 );
			FillRGBA( cx - hl / 2, cy - th / 2, hl, th, 255, 200, 40, 255 );
		}
		else if( pw && pw->hCrosshair )
		{
			int cw = pw->rcCrosshair.right - pw->rcCrosshair.left;
			int ch = pw->rcCrosshair.bottom - pw->rcCrosshair.top;
			SPR_Set( pw->hCrosshair, 255, 255, 255 );
			SPR_DrawHoles( 0, ScreenWidth / 2 - cw / 2, ScreenHeight / 2 - ch / 2, &pw->rcCrosshair );
		}
	}

	if( !m_bActive || gEngfuncs.IsSpectateOnly() )
		return 1;

	int style = m_pStyle ? (int)m_pStyle->value : 3;
	int s = ( style == 2 ) ? 0 : 1; // 0 = Hud1 sprites, 1 = Hud2 sprites
	int viewsize = 120;
	if( g_pThrillViewSize )
		viewsize = (int)g_pThrillViewSize->value;

	// --- health + battery ---
	if( !( gHUD.m_iHideHUDDisplay & ( HIDEHUD_HEALTH | HIDEHUD_ALL ) ) )
	{
		int health = gHUD.m_Health.m_iHealth;
		int armor = gHUD.m_Battery.GetBat();
		if( armor > 100 )
			armor = 100;
		if( armor < 0 )
			armor = 0;

		if( m_iLastHealth != health )
		{
			if( m_iLastHealth >= 0 )
				m_fHealthFade = 255.0f;
			m_iLastHealth = health;
		}

		int alpha = (int)m_fHealthFade;
		if( alpha < ( s ? 128 : 144 ) )
			alpha = s ? 128 : 144;
		m_fHealthFade -= (float)gHUD.m_flTimeDelta * 100.0f;
		if( m_fHealthFade < 0.0f )
			m_fHealthFade = 0.0f;

		// health color: red when low, towards green when healthy
		int hr, hg, hb = 0;
		int v = health;
		if( v <= 25 )
		{
			hr = 250;
			hg = 0;
		}
		else
		{
			hg = 255 * ( v - 25 ) / 100;
			hr = 255 - hg;
		}

		int numH = gHUD.GetSpriteRect( m_iNum[s] ).bottom - gHUD.GetSpriteRect( m_iNum[s] ).top;
		int y = ScreenHeight - numH - 20;

		if( viewsize < 150 )
			DrawNumber( 14, y, 5, health, hr, hg, hb, alpha, m_iNum[s] );

		if( viewsize < 130 && ( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) ) )
		{
			const wrect_t &emp = gHUD.GetSpriteRect( m_iBatEmpty[0] );
			int batW = emp.right - emp.left;
			int batH = emp.bottom - emp.top;
			int by = y - 12 - batH;

			int cr = hr, cg = hg, cb = hb;
			ScaleColors( cr, cg, cb, alpha );

			SPR_Set( gHUD.GetSprite( m_iBatEmpty[s] ), cr, cg, cb );
			SPR_DrawAdditive( 0, 14, by, &gHUD.GetSpriteRect( m_iBatEmpty[s] ) );

			wrect_t full = gHUD.GetSpriteRect( m_iBatFull[0] );
			full.right = (int)( (double)full.right - (double)( 100 - armor ) * 0.01 * (double)batW );
			if( full.right > full.left )
			{
				SPR_Set( gHUD.GetSprite( m_iBatFull[s] ), cr, cg, cb );
				SPR_DrawAdditive( 0, s ? 19 : 18, by + ( s ? 5 : 4 ), &full );
			}
		}
	}

	// --- ammo ---
	if( viewsize < 140 && !gHUD.m_fPlayerDead && !( gHUD.m_iHideHUDDisplay & ( HIDEHUD_WEAPONS | HIDEHUD_ALL ) ) )
	{
		WEAPON *pw = gHUD.m_Ammo.GetCurrentWeapon();
		if( pw )
		{
			const wrect_t &an = gHUD.GetSpriteRect( m_iANum[1] );
			int aw = an.right - an.left;
			int ah = an.bottom - an.top;
			int x = ScreenWidth - 3 * aw - 16;
			int y = ScreenHeight - ah - 33;
			int alpha = 224;

			if( pw->iAmmoType >= 0 )
			{
				int ammo = gWR.CountAmmo( pw->iAmmoType );
				if( pw->iClip < 0 )
				{
					DrawNumber( x, y, 5, ammo, 5, 125, 5, alpha, m_iANum[s] );
				}
				else
				{
					DrawNumber( x, y, 5, ammo, 5, 125, 5, alpha, m_iANum[s] );
					int dx = x - aw;
					int cr = 5, cg = 125, cb = 5;
					ScaleColors( cr, cg, cb, alpha );
					if( m_iDivider[s] >= 0 )
					{
						SPR_Set( gHUD.GetSprite( m_iDivider[s] ), cr, cg, cb );
						SPR_DrawAdditive( 0, dx, y, &gHUD.GetSpriteRect( m_iDivider[s] ) );
					}
					DrawNumber( dx - 3 * aw, y, 5, pw->iClip, 5, 125, 5, alpha, m_iANum[s] );
				}
			}

			if( pw->iAmmo2Type > 0 && gWR.CountAmmo( pw->iAmmo2Type ) >= 0 )
			{
				DrawNumber( ScreenWidth - 3 * aw - 32, ScreenHeight - ah - 6, 5, gWR.CountAmmo( pw->iAmmo2Type ), 5, 125, 5, alpha, m_iANum[s] );
			}
		}
	}

	return 1;
}


// ---------------------------------------------------------------------------
// ThrillEX apparatus panel. Messages carry a 2-byte value. Note the original maps
// RadPickup -> "antidote" slot and AntPickup -> "radiation" slot (client table order).
DECLARE_MESSAGE( m_Apparatus, RadPickup )
DECLARE_MESSAGE( m_Apparatus, AntPickup )
DECLARE_MESSAGE( m_Apparatus, AdrPickup )
DECLARE_MESSAGE( m_Apparatus, Airtank )
DECLARE_MESSAGE( m_Apparatus, LonJumBat )

int CHudApparatus::Init( void )
{
	HOOK_MESSAGE( RadPickup );
	HOOK_MESSAGE( AntPickup );
	HOOK_MESSAGE( AdrPickup );
	HOOK_MESSAGE( Airtank );
	HOOK_MESSAGE( LonJumBat );
	m_pCvar = CVAR_CREATE( "hud_apparatus", "1", FCVAR_ARCHIVE );
	Reset();
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem( this );
	return 1;
}

void CHudApparatus::Reset( void )
{
	for( int i = 0; i < AP_COUNT; i++ )
	{
		m_iValue[i] = 0;
		m_bSeen[i] = false;
	}
}

int CHudApparatus::VidInit( void )
{
	m_iSpr[AP_AIRTANK] = gHUD.GetSpriteIndex( "airtank" );
	m_iSpr[AP_LONGJUMP] = gHUD.GetSpriteIndex( "longjump" );
	m_iSpr[AP_ANTIDOTE] = gHUD.GetSpriteIndex( "antidote" );
	m_iSpr[AP_RADIATION] = gHUD.GetSpriteIndex( "radiation" );
	m_iSpr[AP_ADRENALINE] = gHUD.GetSpriteIndex( "adrenaline" );
	m_iSmall1 = gHUD.GetSpriteIndex( "small_1" );
	m_iFlashOn = gHUD.GetSpriteIndex( "flash_on" );
	m_iFlashOff = gHUD.GetSpriteIndex( "flash_off" );
	return 1;
}

int CHudApparatus::MsgFunc_RadPickup( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iValue[AP_ANTIDOTE] = READ_SHORT();
	return 1;
}

int CHudApparatus::MsgFunc_AntPickup( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iValue[AP_RADIATION] = READ_SHORT();
	return 1;
}

int CHudApparatus::MsgFunc_AdrPickup( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iValue[AP_ADRENALINE] = READ_SHORT();
	return 1;
}

int CHudApparatus::MsgFunc_Airtank( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iValue[AP_AIRTANK] = READ_SHORT();
	return 1;
}

int CHudApparatus::MsgFunc_LonJumBat( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iValue[AP_LONGJUMP] = READ_SHORT();
	if( m_iValue[AP_LONGJUMP] > -1 )
		m_bSeen[AP_LONGJUMP] = true;	// stays visible (as an empty bar) once the longjump was picked up
	return 1;
}

void CHudApparatus::DrawBox( int x, int y, int size, int idx, int value, int maxValue, bool bar, bool number )
{
	// dark green box; bars fill from the bottom
	if( bar && maxValue > 0 && value > 0 )
	{
		if( value > maxValue ) value = maxValue;
		int h = size * value / maxValue;
		FillRGBA( x, y, size, size, 5, 125, 5, 16 );
		FillRGBA( x, y + size - h, size, h, 5, 125, 5, 32 );
	}
	else
		FillRGBA( x, y, size, size, 5, 125, 5, bar ? 16 : 48 );

	if( idx >= 0 )
	{
		wrect_t rc = gHUD.GetSpriteRect( idx );
		int w = rc.right - rc.left, h = rc.bottom - rc.top;
		SPR_Set( gHUD.GetSprite( idx ), 5, 125, 5 );
		SPR_DrawAdditive( 0, x, y, &rc );
	}
	if( number && value > 0 )
	{
		// original: single small digit sprite (small_1..small_9) at the bottom-left of the box
		if( m_iSmall1 >= 0 )
		{
			int d = value > 5 ? 5 : value;	// hud.txt only defines small_1..small_5
			wrect_t rc = gHUD.GetSpriteRect( m_iSmall1 + d - 1 );
			SPR_Set( gHUD.GetSprite( m_iSmall1 + d - 1 ), 5, 125, 5 );
			SPR_DrawAdditive( 0, x, y + size - ( rc.bottom - rc.top ), &rc );
		}
		else
			gHUD.DrawHudNumber( x + 2, y + size - gHUD.m_iFontHeight, 0, value, 5, 125, 5 );
	}
}

int CHudApparatus::Draw( float flTime )
{
	if( !m_pCvar || m_pCvar->value == 0 )
		return 1;
	if( gEngfuncs.IsSpectateOnly() || ( gHUD.m_iHideHUDDisplay & ( HIDEHUD_ALL | HIDEHUD_HEALTH ) ) )
		return 1;

	int size = ScreenWidth >= 640 ? 60 : 30;
	int gap = ScreenWidth >= 640 ? 8 : 4;
	int x = ScreenWidth - ( ScreenWidth >= 640 ? 70 : 50 );
	int y = gap;

	for( int i = 0; i < AP_COUNT; i++ )
	{
		bool always = ( i == AP_LONGJUMP && m_bSeen[i] );
		if( m_iValue[i] <= 0 && !always )
			continue;
		bool bar = ( i == AP_LONGJUMP || i == AP_AIRTANK );
		int maxValue = ( i == AP_LONGJUMP ) ? 5 : 100;
		DrawBox( x, y, size, m_iSpr[i], m_iValue[i], maxValue, bar, !bar );
		y += size + gap;
	}

	// flashlight box ("ON"/"OFF")
	if( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) )
	{
		bool on = gHUD.m_Flash.IsOn();
		int idx = on ? m_iFlashOn : m_iFlashOff;
		FillRGBA( x, y, size, size, on ? 5 : 255, on ? 125 : 16, on ? 5 : 16, 48 );
		if( idx >= 0 )
		{
			wrect_t rc = gHUD.GetSpriteRect( idx );
			int w = rc.right - rc.left, h = rc.bottom - rc.top;
			SPR_Set( gHUD.GetSprite( idx ), on ? 5 : 255, on ? 125 : 16, on ? 5 : 16 );
			SPR_DrawAdditive( 0, x + ( size - w ) / 2, y + ( size - h ) / 2, &rc );
		}
	}
	return 1;
}
