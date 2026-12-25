/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/

#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

DECLARE_MESSAGE( m_BuyZone, BuyZone );

int CHudBuyZone::Init( void )
{
	HOOK_MESSAGE( BuyZone );
	gHUD.AddHudElem( this );
	m_bShow = false;
	m_flFade = 0.0f;
	m_hIcon = 0;
	return 1;
}

int CHudBuyZone::VidInit( void )
{
	m_hIcon = gHUD.GetSpriteIndex( "buyzone" );
	return 1;
}

int CHudBuyZone::MsgFunc_BuyZone( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iFlags |= HUD_ACTIVE;
	m_flFade = 200.0f;
	int iResult = READ_BYTE();
	m_bShow = (iResult == 1) ? true : false;
	return 1;
}

int CHudBuyZone::Draw( float flTime )
{
	if ( gEngfuncs.GetMaxClients() > 1 )
		return 1;

	if ( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH || gEngfuncs.IsSpectateOnly() )
		return 1;

	if ( !(gHUD.m_iWeaponBits & (1 << WEAPON_SUIT)) )
		return 1;

	if ( !m_bShow )
		return 1;

	int iRed, iGreen, iBlue;
	UnpackRGB( iRed, iGreen, iBlue, RGB_YELLOWISH );

	int iAlpha = (int)V_max( MIN_ALPHA, m_flFade );
	if ( m_flFade > 0.0f )
		m_flFade -= gHUD.m_flTimeDelta * 20.0f;

	ScaleColors( iRed, iGreen, iBlue, iAlpha );

	SPR_Set( gHUD.GetSprite( m_hIcon ), iRed, iGreen, iBlue );
	SPR_DrawAdditive( 0, 32.0f, 32.0f, &gHUD.GetSpriteRect( m_hIcon ) );

	return 1;
}
