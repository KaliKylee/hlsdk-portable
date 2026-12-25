//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef VGUI_GRID_H
#define VGUI_GRID_H
#ifdef _WIN32
#pragma once
#endif


#include "VGUI_Panel.h"


namespace vgui
{

class CGrid : public Panel
{
public:
						CGrid();
	virtual				~CGrid();

	bool				SetDimensions(int xCols, int yRows);
	void				Term();

	Panel*				GetEntry(int x, int y);
	bool				SetEntry(int x, int y, Panel *pPanel);

	int					GetXSpacing();
	int					GetYSpacing();
	void				SetSpacing(int xSpacing, int ySpacing);

	bool				SetColumnWidth(int iColumn, int width);
	bool				SetRowHeight(int iRow, int height);

	int					GetColumnWidth(int iColumn);
	int					GetRowHeight(int iRow);

	int					CalcFitColumnWidth(int iColumn);
	int					CalcFitRowHeight(int iRow);

	int					CalcDrawHeight();

	void				AutoSetRowHeights();

	bool				GetEntryBox(
		int col, int row, int &x, int &y, int &w, int &h);

	bool				CopyColumnWidths(CGrid *pOther);

	void				RepositionContents();

	void				SetRowUnderline(int row, bool enabled, int offset, int r, int g, int b, int a);

	bool					getCellAtPoint(int worldX, int worldY, int &row, int &col);

public:

	virtual void		paint();
	virtual void		paintBackground();

protected:

	class CGridEntry
	{
	public:
				CGridEntry();
				~CGridEntry();

		Panel	*m_pPanel;

		bool	m_bUnderline;
		short	m_UnderlineColor[4];
		int		m_iUnderlineOffset;
	};

	void				Clear();
	CGridEntry*			GridEntry(int x, int y);

	void				CalcColOffsets(int iStart);
	void				CalcRowOffsets(int iStart);


protected:

	bool		m_bDirty;

	int			m_xCols;
	int			m_yRows;

	int			m_xSpacing;
	int			m_ySpacing;

	int			*m_Widths;
	int			*m_Heights;
	int			*m_ColOffsets;
	int			*m_RowOffsets;

	CGridEntry	*m_GridEntries;

};

};


#endif
