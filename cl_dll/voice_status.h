//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef VOICE_STATUS_H
#define VOICE_STATUS_H
#pragma once


#include "VGUI_Label.h"
#include "VGUI_LineBorder.h"
#include "VGUI_ImagePanel.h"
#include "VGUI_BitmapTGA.h"
#include "VGUI_InputSignal.h"
#include "VGUI_Button.h"
#include "voice_common.h"
#include "cl_entity.h"
#include "voice_banmgr.h"
#include "vgui_checkbutton2.h"
#include "vgui_defaultinputsignal.h"


class CVoiceStatus;


class CVoiceLabel
{
public:
	vgui::Label			*m_pLabel;
	vgui::Label			*m_pBackground;
	vgui::ImagePanel	*m_pIcon;
	int					m_clientindex;
};


class IVoiceStatusHelper
{
public:
	virtual					~IVoiceStatusHelper()	{}

	virtual void			GetPlayerTextColor(int entindex, int color[3]) = 0;

	virtual void			UpdateCursorState() = 0;

	virtual int				GetAckIconHeight() = 0;

	virtual bool			CanShowSpeakerLabels() = 0;
};

class VoiceImagePanel : public vgui::ImagePanel
{
	virtual void paintBackground()
	{
		if (_image!=null)
		{
			vgui::Color col;
			getFgColor(col);
			_image->setColor(col);
			_image->doPaint(this);
		}
	}
};


class CVoiceStatus : public CHudBase, public vgui::CDefaultInputSignal
{
public:
				CVoiceStatus();
	virtual		~CVoiceStatus();

public:

	virtual int Init(
		IVoiceStatusHelper *m_pHelper,
		vgui::Panel **pParentPanel);

	virtual int VidInit();


public:

	void	Frame(double frametime);

	void	UpdateSpeakerStatus(int entindex, qboolean bTalking);

	void	UpdateSpeakerImage(vgui::Label *pLabel, int iPlayer);

	void	CreateEntities();

	void	HandleVoiceMaskMsg(int iSize, void *pbuf);

	void	HandleReqStateMsg(int iSize, void *pbuf);


public:

	void	StartSquelchMode();
	void	StopSquelchMode();
	bool	IsInSquelchMode();

	bool	IsPlayerBlocked(int iPlayerIndex);

	bool    IsPlayerAudible(int iPlayerIndex);

	void	SetPlayerBlockedState(int iPlayerIndex, bool blocked);

public:

	CVoiceLabel*	FindVoiceLabel(int clientindex);
	CVoiceLabel*	GetFreeVoiceLabel();

	void			RepositionLabels();

	void			FreeBitmaps();

	void			UpdateServerState(bool bForce);

	void			UpdateBanButton(int iClient);


public:

	enum			{MAX_VOICE_SPEAKERS=7};

	float			m_LastUpdateServerState;
	int				m_bServerModEnable;

	vgui::Panel		**m_pParentPanel;
	CPlayerBitVec	m_VoicePlayers;

	CPlayerBitVec	m_AudiblePlayers;

	CPlayerBitVec	m_VoiceEnabledPlayers;	

	CPlayerBitVec	m_ServerBannedPlayers;

	cl_entity_s		m_VoiceHeadModels[VOICE_MAX_PLAYERS];

	IVoiceStatusHelper	*m_pHelper;


	double			m_BlinkTimer;
	vgui::BitmapTGA	*m_pScoreboardNeverSpoken;
	vgui::BitmapTGA	*m_pScoreboardNotSpeaking;
	vgui::BitmapTGA	*m_pScoreboardSpeaking;
	vgui::BitmapTGA	*m_pScoreboardSpeaking2;
	vgui::BitmapTGA	*m_pScoreboardSquelch;
	vgui::BitmapTGA	*m_pScoreboardBanned;

	vgui::Label		   *m_pBanButtons[VOICE_MAX_PLAYERS];

	bool				m_bInSquelchMode;

	HLSPRITE			m_VoiceHeadModel;
	float				m_VoiceHeadModelHeight;

	vgui::Image			*m_pSpeakerLabelIcon;

	vgui::BitmapTGA		*m_pLocalBitmap;
	vgui::BitmapTGA		*m_pAckBitmap;
	vgui::ImagePanel	*m_pLocalLabel;

	bool				m_bTalking;
	bool				m_bServerAcked;

public:

	CVoiceBanMgr		m_BanMgr;

public:

	bool				m_bBanMgrInitialized;

	CVoiceLabel			m_Labels[MAX_VOICE_SPEAKERS];

	char *				m_pchGameDir;
};


CVoiceStatus* GetClientVoiceMgr();


#endif
