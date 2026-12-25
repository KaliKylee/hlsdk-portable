//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef VOICE_LISTBOX_H
#define VOICE_LISTBOX_H
#ifdef _WIN32
#pragma once
#endif


#include "VGUI_Panel.h"
#include "VGUI_IntChangeSignal.h"

#include "vgui_slider2.h"
#include "vgui_scrollbar2.h"


namespace vgui
{

class CListBox : public Panel
{
public:

					CListBox();
					~CListBox();

	void			Init();
	void			Term();

	void			AddItem(Panel *pPanel);

	int				GetNumItems();

	int				GetItemWidth();

	int				GetScrollPos();
	void			SetScrollPos(int pos);

	void			SetScrollRange(int maxScroll);

	int				GetScrollMax();

public:

	virtual void	setPos(int x, int y);
	virtual void	setSize(int wide,int tall);
	virtual void	setPixelScroll(int value);
	virtual void	paintBackground();


protected:

	class LBItem
	{
	public:
		Panel	*m_pPanel;
		LBItem	*m_pPrev, *m_pNext;
	};

	class ListBoxSignal : public IntChangeSignal
	{
	public:
		void intChanged(int value,Panel* panel)
		{
			m_pListBox->setPixelScroll(-value);
		}

		vgui::CListBox	*m_pListBox;
	};


protected:

	void			InternalLayout();


protected: 

	LBItem			m_Items;

	Panel			m_ItemsPanel;

	int				m_ItemOffset;
	Slider2			m_Slider;
	ScrollBar2		m_ScrollBar;
	ListBoxSignal	m_Signal;

	int				m_iScrollMax;
};

}


#endif
