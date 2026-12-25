//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef VOICE_STATUS_H
#define VOICE_STATUS_H
#pragma once

#include "voice_common.h"
#include "voice_banmgr.h"



class IVoiceStatusHelper
{
public:
	virtual					~IVoiceStatusHelper()	{}

	virtual void			GetPlayerTextColor(int entindex, int color[3]) = 0;

	virtual int				GetAckIconHeight() = 0;

	virtual bool			CanShowSpeakerLabels() = 0;

	virtual const char * GetPlayerLocation(int entindex) { return ""; }
};


class IVoiceStatus
{
public:

	virtual int GetSpeakerStatus(int iPlayer) = 0;
	virtual bool IsTalking() = 0;
	virtual bool ServerAcked() = 0;

};



class IVoiceHud
{
public:

	virtual int Init(IVoiceStatusHelper *pHelper, IVoiceStatus *pStatus)=0;

	virtual int VidInit() = 0;

	virtual void	CreateEntities() = 0;

	virtual void UpdateLocation(int entindex, const char *location) = 0;

	virtual void UpdateSpeakerStatus(int entindex, bool bTalking) = 0;

	virtual void RepositionLabels() = 0;

};


class CVoiceStatus: public IVoiceStatusHelper, public IVoiceStatus
{

public:

	CVoiceStatus();
	~CVoiceStatus();

	void Init(IVoiceStatusHelper *pHelper);

	void	UpdateSpeakerStatus(int entindex, bool bTalking);

	int GetSpeakerStatus(int iPlayer);


	void	HandleVoiceMaskMsg(int iSize, void *pbuf);

	void	HandleReqStateMsg(int iSize, void *pbuf);


	void Frame(double frametime);

	void	StartSquelchMode();
	void	StopSquelchMode();
	bool	IsInSquelchMode();

	bool	IsPlayerBlocked(int iPlayerIndex);

	bool    IsPlayerAudible(int iPlayerIndex);

	void	SetPlayerBlockedState(int iPlayerIndex, bool blocked);

	void			UpdateServerState(bool bForce);

	virtual bool CanShowSpeakerLabels()
	{
		return m_pHelper->CanShowSpeakerLabels();
	}

	virtual void GetPlayerTextColor(int entindex, int color[3])
	{
		m_pHelper->GetPlayerTextColor(entindex,color);
	}

	virtual int	GetAckIconHeight()
	{
		return m_pHelper->GetAckIconHeight();	
	}

	bool IsTalking()
	{
		return m_bTalking;
	}

	bool ServerAcked()
	{
		return m_bServerAcked;
	}

	CVoiceBanMgr *GetBanMgr() { return &m_BanMgr; }



	enum 
	{
		VOICE_TALKING=1,
		VOICE_BANNED,
		VOICE_NEVERSPOKEN,
		VOICE_NOTTALKING,
	};


private:
	float			m_LastUpdateServerState;
	int				m_bServerModEnable;

	CPlayerBitVec	m_VoicePlayers;

	CPlayerBitVec	m_AudiblePlayers;

	CPlayerBitVec	m_VoiceEnabledPlayers;	

	CPlayerBitVec	m_ServerBannedPlayers;


	IVoiceStatusHelper	*m_pHelper;

	bool				m_bInSquelchMode;


	bool				m_bTalking;
	bool				m_bServerAcked;


	CVoiceBanMgr		m_BanMgr;

	bool				m_bBanMgrInitialized;

	char *				m_pchGameDir;



};

CVoiceStatus* GetClientVoice();

IVoiceHud* GetClientVoiceHud();





#endif