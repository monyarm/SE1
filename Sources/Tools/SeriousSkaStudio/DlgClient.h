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

// The tree bar's panels: one for each kind of item the tree can select, from the
// IDD_* templates, and the shader panel, whose controls follow the shader.
#ifndef SE_INCL_SKA_DLGCLIENT_H
#define SE_INCL_SKA_DLGCLIENT_H

#define FIRSTSHADEID 2020
#define LASTSHADEID  2300

#include "TextBox.h"
#include "ColoredButton.h"
#include "DropDown.h"
#include "CheckBox.h"

// the controls of a shader's parameters, in the shader panel's grid
class CTextureControl
{
public:
  void AddControl(CTString strLabelText, INDEX *piItemID);
  CStatic txc_Label;
  CDropDown txc_Combo;
};
class CTexCoordControl
{
public:
  void AddControl(CTString strLabelText, INDEX *piItemID);
  CStatic txcc_Label;
  CDropDown txcc_Combo;
};
class CColorControl
{
public:
  void AddControl(CTString strLabelText, COLOR *pcolColor);
  CStatic cc_Label;
  CColoredButton cc_Button;
};
class CFloatControl
{
public:
  void AddControl(CTString strLabelText, FLOAT *pFloat);
  CStatic fc_Label;
  CTextBox fc_TextBox;
};
class CFlagControl
{
public:
  void AddControl(CTString strLabelText, INDEX iFlagIndex, ULONG ulFlags);
  CCheckBox fc_CheckBox;
};

class CDlgClient : public CEdPropertyPage
{
public:
  // strTemplate NULL: the shader panel
  CDlgClient(const char *strTemplate) : CEdPropertyPage(strTemplate) {}
  bool Create(wxWindow *pwndParent);
  // the shader panel's grid of parameter controls, and its window
  wxWindow *m_pwndShaderControls = NULL;
  wxFlexGridSizer *m_pgsShaderControls = NULL;
  // the shader panel's list of shaders, read when it is shown
  void OnShowPage(void);

	void OnCbCompresion();
	void OnCbSecperframe();
	void OnSelendokCbParentbone();
	void OnSelendokCbParentmodel();
	void OnSelendokCbShader();
	void OnBtConvert();
	void OnBtReloadTexture();
	void OnBtRecreateTexture();
	void OnBtBrowseTexture();
	void OnBtResetColision();
	void OnBtResetOffset();
	void OnBtCalcAllframesBbox();
	ED_DECLARE_COMMANDS()
};

#endif  /* include-once check. */
