//========= Copyright � 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef VOICE_STATUS_HUD_H
#define VOICE_STATUS_HUD_H
#pragma once

#include <UtlVector.h>
#include <vgui_controls/Panel.h>
#include <vgui_controls/Label.h>
#include <vgui_controls/ImagePanel.h>
#include <color.h>
#include <vgui/IScheme.h>
#include <vgui_controls/Controls.h>

#ifdef CZERO
#include "vgui/hl_base/iviewport.h"
#else
#include <game_controls/iviewport.h>
#endif

#include "voice_common.h"
#include "cl_entity.h"
#include "voice_banmgr.h"


class CVoiceLabel
{
public:
	CVoiceLabel() 
	{
		m_pLabel = new VoiceVGUILabel( NULL, "VoiceLabel", "");
		m_pLabel->SetParent( gViewPortInterface->GetViewPortPanel() );
		m_pLabel->SetProportional(true);
		m_pLabel->SetScheme("ClientScheme");
		vgui::SETUP_PANEL(m_pLabel);
		m_clientindex = -1;
		m_locationString = NULL;
		m_playerName = NULL;
	}

	~CVoiceLabel()
	{
		m_pLabel->MarkForDeletion();
	}

	void SetFgColor( Color c ) { m_pLabel->SetFgColor( c ); }
	void SetBgColor( Color c ) { m_pLabel->SetBgColor( c ); }
	void SetVisible( bool state ) { m_pLabel->SetVisible( state ); }
	bool GetVisible() { return m_pLabel->IsVisible(); }

	void GetContentSize( int &wide, int &tall ) { m_pLabel->GetContentSize( wide, tall ); if( tall < 32 ) tall =32; }
	void SetBounds( int x, int y ) { 
		m_pLabel->SetPos( x, y );
		int wide, tall;
		m_pLabel->GetContentSize( wide, tall );
		m_pLabel->SetSize( wide, tall );
	}

	void SetClientIndex( int in ) { m_clientindex = in; }
	int  GetClientIndex() { return m_clientindex; }

	void SetLocation( const char *location );
	void SetPlayerName( const char *name );

private:

	class VoiceVGUILabel : public vgui::Label
	{
	public:
		VoiceVGUILabel( vgui::Panel *parent, const char *name, const char *text): Label(parent, name, text) {}


	private:
		virtual void ApplySchemeSettings(vgui::IScheme *pScheme)
		{
			Label::ApplySchemeSettings(pScheme);
			SetTextImageIndex(1);
			SetImagePreOffset( 1, 2);
			SetImageAtIndex( 0, vgui::scheme()->GetImage( "gfx/vgui/speaker4", false), 1 );
		}

	};

	void RebuildLabelText();

	VoiceVGUILabel		*m_pLabel;
	int					m_clientindex;
	wchar_t				*m_locationString;
	char				*m_playerName;
};



class CVoiceStatusHud : public IVoiceHud, public CHudBase 
{
public:
				CVoiceStatusHud();
	virtual		~CVoiceStatusHud();

	virtual int Init(IVoiceStatusHelper *pHelper, IVoiceStatus *pStatus);

	virtual int VidInit();

	void	CreateEntities();

	void UpdateLocation(int entindex, const char *location);

	void UpdateSpeakerStatus(int entindex, bool bTalking);


	CVoiceLabel*	FindVoiceLabel(int clientindex);
	CVoiceLabel*	GetFreeVoiceLabel();
	void			RepositionLabels();


private:

	cl_entity_s		m_VoiceHeadModels[VOICE_MAX_PLAYERS];
	HLSPRITE			m_VoiceHeadModel;
	float				m_VoiceHeadModelHeight;

	IVoiceStatusHelper *m_pHelper;
	IVoiceStatus *m_pStatus;

	CUtlVector<CVoiceLabel *> m_Labels;

	vgui::ImagePanel *m_pLocalPlayerTalkIcon;
};



#endif
