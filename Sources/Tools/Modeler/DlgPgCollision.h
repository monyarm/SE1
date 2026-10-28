/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

// DlgPgCollision.h : header file
//
#ifndef DLGPGCOLLISION_H
#define DLGPGCOLLISION_H 1

/////////////////////////////////////////////////////////////////////////////
// CDlgPgCollision dialog

class CDlgPgCollision : public CEdPropertyPage
{
// Construction
public:
	CUpdateable m_udAllValues;
	CDlgPgCollision();
	~CDlgPgCollision();
	BOOL OnIdle(LONG lCount);

// Dialog Data
	float	m_fWidth;
	float	m_fHeight;
	float	m_fLenght;
	float	m_fXCenter;
	float	m_fYDown;
	float	m_fZCenter;
	int		m_EqualityRadio;
	CString	m_strCollisionBoxName;
	CString	m_strCollisionBoxIndex;
	BOOL	m_bCollideAsBox;


// Overrides
	// ClassWizard generate virtual function overrides
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	// Generated message map functions
	void OnChangeEditWidth();
	void OnChangeEditHeight();
	void OnChangeEditLenght();
	void OnChangeEditXCenter();
	void OnChangeEditYDown();
	void OnChangeEditZCenter();
	void OnHEqW();
	void OnLEqW();
	void OnLEqH();
	void OnAddCollisionBox();
	void OnChangeCollisionBoxName();
	void OnNextCollisionBox();
	void OnPreviousCollisionBox();
	void OnRemoveCollisionBox();
	void OnCollideAsBox();
	void OnAllignToSize();
	ED_DECLARE_COMMANDS()

};
#endif // DLGPGCOLLISION_H
