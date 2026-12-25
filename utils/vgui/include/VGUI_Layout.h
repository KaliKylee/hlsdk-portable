//========= Copyright (c) 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef VGUI_LAYOUT_H
#define VGUI_LAYOUT_H

#include<VGUI.h>

namespace vgui
{

class Panel;

class VGUIAPI Layout
{
public:
	Layout();
public:
	virtual void performLayout(Panel* panel);
};

}

#endif