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

#ifndef SCRIPTVIEW_H
#define SCRIPTVIEW_H 1

// The text of a script document, with the commands that build a model from it.
class CScriptView : public wxStyledTextCtrl, public CEdCommandTarget
{
public:
  CScriptView(wxWindow *pwndParent, CScriptDoc *pDoc);
  CScriptDoc *GetDocument(void) { return m_pDoc; }
  CScriptDoc *m_pDoc;
	void OnScriptMakeModel();
	void OnScriptUpdateMipmodels();
	void OnScriptUpdateAnimations();
	ED_DECLARE_COMMANDS()
};

#endif // SCRIPTVIEW_H
