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

// DlgClient.cpp : implementation file
//

#include "StdH.h"
#include "DlgClient.h"
#include "resource.h"
#include "ModelTreeCtrl.h"
#include "SeriousSkaStudio.h"


#define DLGSHADER theApp.m_dlgBarTreeView->m_dlgShader
INDEX iCustomControlID;

// a row of the shader panel's grid: a label and its control
static void AddRow(CStatic *plbl, CTString strLabelText, wxWindow *pwndControl)
{
  wxWindow *pwndParent = DLGSHADER.m_pwndShaderControls;
  if(plbl!=NULL) {
    plbl->m_hWnd = new wxStaticText(pwndParent, wxID_ANY, EdWx(strLabelText+": "));
    DLGSHADER.m_pgsShaderControls->Add(plbl->m_hWnd, 0, wxALIGN_RIGHT|wxALIGN_CENTER_VERTICAL);
    DLGSHADER.m_pgsShaderControls->Add(pwndControl, 1, wxEXPAND);
  } else {
    DLGSHADER.m_pgsShaderControls->Add(pwndControl, 0, wxALIGN_CENTER_VERTICAL);
    DLGSHADER.m_pgsShaderControls->AddSpacer(0);
  }
}

void CTextureControl::AddControl(CTString strLabelText, INDEX *piItemID)
{
  iCustomControlID+=2;
  txc_Combo.Create(DLGSHADER.m_pwndShaderControls);
  txc_Combo.RememberIDs();
  txc_Combo.SetDataPtr(piItemID);
  txc_Combo.m_strID = strLabelText;
  AddRow(&txc_Label, strLabelText, txc_Combo.m_hWnd);
}

void CTexCoordControl::AddControl(CTString strLabelText, INDEX *piItemID)
{
  iCustomControlID+=2;
  txcc_Combo.Create(DLGSHADER.m_pwndShaderControls);
  txcc_Combo.SetDataPtr(piItemID);
  txcc_Combo.m_strID = strLabelText;
  AddRow(&txcc_Label, strLabelText, txcc_Combo.m_hWnd);
}

void CColorControl::AddControl(CTString strLabelText, COLOR *pcolColor)
{
  iCustomControlID+=2;
  cc_Button.CreateButton(DLGSHADER.m_pwndShaderControls, wxID_ANY, DLGSHADER.m_pwndShaderControls->FromDIP(wxSize(80, 19)));
  cc_Button.SetColor(*pcolColor);
  cc_Button.m_strID = strLabelText;
  AddRow(&cc_Label, strLabelText, &cc_Button);
}

void CFloatControl::AddControl(CTString strLabelText, FLOAT *pFloat)
{
  INDEX iCtrlID = iCustomControlID;
  iCustomControlID+=2;
  fc_TextBox.Create(DLGSHADER.m_pwndShaderControls, iCtrlID+1);
  fc_TextBox.SetDataPtr(pFloat);
  fc_TextBox.m_strID = strLabelText;
  AddRow(&fc_Label, strLabelText, fc_TextBox.m_hWnd);
}

void CFlagControl::AddControl(CTString strLabelText, INDEX iFlagIndex, ULONG ulFlags)
{
  iCustomControlID+=2;
  fc_CheckBox.Create(DLGSHADER.m_pwndShaderControls, strLabelText);
  fc_CheckBox.SetIndex(iFlagIndex,ulFlags);
  fc_CheckBox.m_strID = strLabelText;
  AddRow(NULL, strLabelText, fc_CheckBox.m_hWnd);
}

bool CDlgClient::Create(wxWindow *pwndParent)
{
  if(ed_strTemplate!=NULL) return LoadTemplate(pwndParent);
  // the shader panel: the shader, then its parameters in a scrolled grid
  wxPanel::Create(pwndParent, wxID_ANY);
  SetName("IDD_SHADER");
  wxBoxSizer *psz = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *pszShader = new wxBoxSizer(wxHORIZONTAL);
  pszShader->Add(new wxStaticText(this, wxID_ANY, "Shader: "), 0, wxALIGN_CENTER_VERTICAL);
  pszShader->Add(new wxChoice(this, EdCommandId("IDC_CB_SHADER"), wxDefaultPosition, wxDefaultSize, 0, NULL, wxCB_SORT, wxDefaultValidator, "IDC_CB_SHADER"), 1);
  psz->Add(pszShader, 0, wxEXPAND|wxALL, FromDIP(4));
  wxScrolledWindow *pwndScroll = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
  pwndScroll->SetScrollRate(0, FromDIP(8));
  m_pgsShaderControls = new wxFlexGridSizer(2, FromDIP(2), FromDIP(4));
  m_pgsShaderControls->AddGrowableCol(1);
  pwndScroll->SetSizer(m_pgsShaderControls);
  m_pwndShaderControls = pwndScroll;
  psz->Add(pwndScroll, 1, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, FromDIP(4));
  SetSizer(psz);
  EdBindCommands(this);
  return true;
}

ED_BEGIN_COMMANDS(CDlgClient)
	ED_COMMAND(IDC_CB_COMPRESION, OnCbCompresion)
	ED_COMMAND(IDC_CB_SECPERFRAME, OnCbSecperframe)
	ED_SELCHANGE(IDC_CB_PARENTBONE, OnSelendokCbParentbone)
	ED_SELCHANGE(IDC_CB_PARENTMODEL, OnSelendokCbParentmodel)
	ED_SELCHANGE(IDC_CB_SHADER, OnSelendokCbShader)
	ED_COMMAND(IDC_BT_CONVERT, OnBtConvert)
	ED_COMMAND(IDC_BT_RELOAD_TEXTURE, OnBtReloadTexture)
	ED_COMMAND(IDC_BT_RECREATE_TEXTURE, OnBtRecreateTexture)
	ED_COMMAND(IDC_BT_BROWSE_TEXTURE, OnBtBrowseTexture)
	ED_COMMAND(IDC_BT_RESET_COLISION, OnBtResetColision)
	ED_COMMAND(IDC_BT_RESET_OFFSET, OnBtResetOffset)
	ED_COMMAND(IDC_BT_CALC_ALLFRAMES_BBOX, OnBtCalcAllframesBbox)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgClient message handlers
#define m_Tree (theApp.m_dlgBarTreeView->m_TreeCtrl)
// turn compression on or off
void CDlgClient::OnCbCompresion() 
{
  //#define m_Tree (theApp.m_dlgBarTreeView->m_TreeCtrl)
  INDEX iCompresion = EdCtl(GetDlgItem(IDC_CB_COMPRESION)).GetCheck();
  // get selected item and his parent
  HTREEITEM hSelected = m_Tree.GetSelectedItem();
  if(hSelected == NULL) return;
  INDEX iSelected = m_Tree.GetNode(hSelected);
  NodeInfo &niSelected = theApp.aNodeInfo[iSelected];
  HTREEITEM hParent = m_Tree.GetParentItem(hSelected);
  if(hParent == NULL) return;
  INDEX iParent = m_Tree.GetNode(hParent);
  NodeInfo &niParent = theApp.aNodeInfo[iParent];
  // get type of selected item
  ASSERT(niSelected.ni_iType==NT_ANIMATION);

  CAnimSet *pas = (CAnimSet*)niParent.ni_pPtr;
  Animation *pan = (Animation*)niSelected.ni_pPtr;
  BOOL bAnimCompresion = pan->an_bCompresed;
  // set animation compression
  pan->an_bCompresed = iCompresion;
  // convert only one animation in animset
  if(!theApp.ConvertAnimationInAnimSet(pas,pan)) {
    pan->an_bCompresed = bAnimCompresion;
  }

  // update model instance
  theApp.UpdateRootModelInstance();
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  pDoc->MarkAsChanged();
}

// enable custom speed
void CDlgClient::OnCbSecperframe() 
{
  INDEX iCustomSpeed = EdCtl(GetDlgItem(IDC_CB_SECPERFRAME)).GetCheck();
  EdCtl(GetDlgItem(IDC_EB_SECPERFRAME)).EnableWindow(iCustomSpeed);
  // get selected item and his parent
  HTREEITEM hSelected = m_Tree.GetSelectedItem();
  if(hSelected == NULL) return;
  INDEX iSelected = m_Tree.GetNode(hSelected);
  NodeInfo &niSelected = theApp.aNodeInfo[iSelected];
  HTREEITEM hParent = m_Tree.GetParentItem(hSelected);
  if(hParent == NULL) return;
  INDEX iParent = m_Tree.GetNode(hParent);
  NodeInfo &niParent = theApp.aNodeInfo[iParent];
  // get type of selected item
  ASSERT(niSelected.ni_iType==NT_ANIMATION);

  CAnimSet *pas = (CAnimSet*)niParent.ni_pPtr;
  Animation *pan = (Animation*)niSelected.ni_pPtr;
  BOOL bCustomSpeed = iCustomSpeed;
  // set animation compression
  pan->an_bCustomSpeed = iCustomSpeed;
  // convert only one animation in animset
  if(!theApp.ConvertAnimationInAnimSet(pas,pan)) {
    pan->an_bCustomSpeed = bCustomSpeed;
  }

  // update model instance
  theApp.UpdateRootModelInstance();
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  pDoc->MarkAsChanged();
}

// change parent bone of model instance
void CDlgClient::OnSelendokCbParentbone() 
{
  CEdCtrl cbParentBone_ctl = EdCtl(GetDlgItem(IDC_CB_PARENTBONE)); CComboBox *cbParentBone = &cbParentBone_ctl;
  if(pmiSelected==NULL) return;

  CTString strParentName = cbParentBone->GetLBText(cbParentBone->GetCurSel());
  INDEX iNewBoneParent = ska_GetIDFromStringTable(strParentName);
  if(iNewBoneParent != pmiSelected->mi_iParentBoneID)
  {
    pmiSelected->SetParentBone(iNewBoneParent);
    // pmiSelected->mi_iParentBoneID = iNewBoneParent;
    // save parent model instance file
    //theApp.SaveSmcParent(*pmiSelected,TRUE);
    // update model instance
    theApp.UpdateRootModelInstance();
    CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
    pDoc->MarkAsChanged();
  }
}
// change parent of model instance
void CDlgClient::OnSelendokCbParentmodel() 
{
  CEdCtrl cbParentModel_ctl = EdCtl(GetDlgItem(IDC_CB_PARENTMODEL)); CComboBox *cbParentModel = &cbParentModel_ctl;

  INDEX iCurSelected = cbParentModel->GetCurSel();
  // no selection
  if(iCurSelected < 0)
    return;
  // curent selected in combo box has pointer of model instance that is selected
  CModelInstance *pmiNewParent = (CModelInstance*)cbParentModel->GetItemDataPtr(iCurSelected);
  // get curent parent of this model instance
  CModelInstance *pmiOldParent = pmiSelected->GetParent(theApp.GetDocument()->m_ModelInstance);
  // if no parent
  if(pmiOldParent == NULL)
  {
    theApp.ErrorMessage("Can't move root object!");
    return;
  }
  // old parent is same as new parent
  if(pmiNewParent == pmiOldParent)
  {
    theApp.ErrorMessage("New parent is same as old one");
    return;
  }
  // new parent is same as selected model instance
  if(pmiNewParent == pmiSelected)
  {
    theApp.ErrorMessage("Can't attach object to himself!");
    return;
  }

  // check if pmiNewParent if child of pmiSelected
  if(pmiNewParent->GetParent(pmiSelected) != NULL)
  {
    theApp.ErrorMessage("Can't attach object to his child!");
    return;
  }
  CSkeleton *psklParent = pmiNewParent->mi_psklSkeleton;
  SkeletonLOD *psklodParent = NULL;
  INDEX iParentBoneID = 0;
  if(psklParent != NULL)
  {
    // if parent has skeleton lods
    INDEX ctslod = psklParent->skl_aSkeletonLODs.Count();
    if(ctslod > 0)
    {
      psklodParent = &psklParent->skl_aSkeletonLODs[0];
      INDEX ctsb = psklodParent->slod_aBones.Count();
      // if parent has any bones
      if(ctsb > 0)
      {
        SkeletonBone &sb = psklodParent->slod_aBones[0];
        iParentBoneID = sb.sb_iID;
      }
    }
  }
  // change parent of model instance (pmiSelected)
  pmiSelected->ChangeParent(pmiOldParent,pmiNewParent);
  pmiSelected->mi_iParentBoneID = iParentBoneID;
  // if pmiSelected wasn't added as include of parent
  if(pmiSelected->mi_fnSourceFile == pmiOldParent->mi_fnSourceFile)
  {
    pmiSelected->mi_fnSourceFile = pmiNewParent->mi_fnSourceFile;
  }
  // update model instance
  theApp.UpdateRootModelInstance();
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  pDoc->MarkAsChanged();
}
// change shader for current surface
void CDlgClient::OnSelendokCbShader() 
{
  CEdCtrl cbShader_ctl = EdCtl(DLGSHADER.GetDlgItem(IDC_CB_SHADER)); CComboBox *cbShader = &cbShader_ctl;
  ASSERT(cbShader!=NULL);
  // get selected item and his parent
  HTREEITEM hSelected = m_Tree.GetSelectedItem();
  if(hSelected == NULL) return;
  INDEX iSelected = m_Tree.GetNode(hSelected);
  NodeInfo &niSelected = theApp.aNodeInfo[iSelected];
  ASSERT(niSelected.ni_iType==NT_MESHSURFACE);
  MeshSurface *pmsrf = (MeshSurface*)niSelected.ni_pPtr;

  // get text of current seleceted item in combo
  CTString strName = cbShader->GetLBText(cbShader->GetCurSel());
  CTString strNewShaderName = CTString("Shaders\\") + strName + ".sha";
  // change shader for all selected mesh surfaces
  theApp.m_dlgBarTreeView->ChangeShaderOnSelectedSurfaces(strNewShaderName);
  // show new controls for new shader
  theApp.m_dlgBarTreeView->SelItemChanged(hSelected);
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  pDoc->MarkAsChanged();
}

// the shaders there are, each time the shader panel is shown
void CDlgClient::OnShowPage(void)
{
  if(GetName()!="IDD_SHADER") return;
  CEdCtrl cbShader = EdCtl(GetDlgItem(IDC_CB_SHADER));
  CTString strSelected = cbShader.GetLBText(cbShader.GetCurSel());
  CDynamicStackArray<CTFileName> afnShaders;
  MakeDirList( afnShaders, CTString("Shaders\\"), CTString("*.sha"), 0);
  cbShader.ResetContent();
  for(INDEX ifn=0; ifn<afnShaders.Count(); ifn++)
  {
    CTFileName fnShader = afnShaders[ifn];
    cbShader.AddString(fnShader.FileName());
  }
  if(strSelected!="") cbShader.FindStringExact(-1,strSelected)>=0 ? cbShader.SetCurSel(cbShader.FindStringExact(-1,strSelected)) : (void)0;
}

void CDlgClient::OnBtConvert() 
{
  HTREEITEM hSelected = m_Tree.GetSelectedItem();
  // just in case that no item is seleceted
  if(hSelected==NULL) {
    return;
  }

  NodeInfo &niSelected = theApp.m_dlgBarTreeView->GetNodeInfo(hSelected);
  // if selected type is mesh list
  if(niSelected.ni_iType == NT_MESHLODLIST) {

    MeshInstance *pmshi = (MeshInstance*)niSelected.ni_pPtr;
    CTString fnMesh = pmshi->mi_pMesh->GetName();
    // save and convert mesh instance
    if(theApp.SaveMeshListFile(*pmshi,TRUE)) {
      theApp.NotificationMessage("Mesh list file '%s' converted",(const char*)fnMesh);
      theApp.UpdateRootModelInstance();
    } else {
      theApp.ErrorMessage("Cannot convert mesh file '%s'",(const char*)fnMesh);
    }
  // if selected type is skeleton list
  } else if(niSelected.ni_iType == NT_SKELETONLODLIST) {
    // Get pointer to skeleton
    CSkeleton *pskl = (CSkeleton*)niSelected.ni_pPtr;
    CTString fnSkeleton = pskl->GetName();
    // save and convert mesh instance
    if(theApp.SaveSkeletonListFile(*pskl,TRUE)) {
      theApp.NotificationMessage("Skeleton list file '%s' converted",(const char*)fnSkeleton);
      theApp.UpdateRootModelInstance();
    } else {
      theApp.ErrorMessage("Cannot convert skeleton list file '%s'",(const char*)fnSkeleton);
    }
  // if selected type is animset
  } else if(niSelected.ni_iType == NT_ANIMSET) {
    // Get pointer to animset
    CAnimSet *pas = (CAnimSet*)niSelected.ni_pPtr;
    CTString fnAnimSet = pas->GetName();
    // save and convert mesh instance
    if(theApp.SaveAnimSetFile(*pas,TRUE)) {
      theApp.NotificationMessage("AnimSet file '%s' converted",(const char*)fnAnimSet);
      theApp.UpdateRootModelInstance();
    } else {
      theApp.ErrorMessage("Cannot convert animset file '%s'",(const char*)fnAnimSet);
    }
  }
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  pDoc->MarkAsChanged();
}

void CDlgClient::OnBtReloadTexture() 
{
  HTREEITEM hSelected = m_Tree.GetSelectedItem();
  // just in case that no item is seleceted
  if(hSelected==NULL) {
    return;
  }
  
  NodeInfo &niSelected = theApp.m_dlgBarTreeView->GetNodeInfo(hSelected);
  // is selected item texture instance
  if(niSelected.ni_iType == NT_TEXINSTANCE) {
    TextureInstance *pti = (TextureInstance*)niSelected.ni_pPtr;
    CTextureData *pTexData = (CTextureData*)pti->ti_toTexture.GetData();
    pTexData->Reload();
    theApp.m_dlgBarTreeView->SelItemChanged(hSelected);
  }
}

void CDlgClient::OnBtRecreateTexture() 
{
  HTREEITEM hSelected = m_Tree.GetSelectedItem();
  // just in case that no item is seleceted
  if(hSelected==NULL) {
    return;
  }
  NodeInfo &niSelected = theApp.m_dlgBarTreeView->GetNodeInfo(hSelected);
  // is selected item texture instance
  if(niSelected.ni_iType == NT_TEXINSTANCE) {
    TextureInstance *pti = (TextureInstance*)niSelected.ni_pPtr;
    CTextureData *pTexData = (CTextureData*)pti->ti_toTexture.GetData();
    CTFileName fnTextureName = pTexData->GetName();
    // call (re)create texture dialog
    _EngineGUI.CreateTexture(fnTextureName);
  }
  OnBtReloadTexture();
}

void CDlgClient::OnBtBrowseTexture() 
{
	CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  if(pDoc==NULL) {
    ASSERT(FALSE);
    return;
  }

  HTREEITEM hSelected = m_Tree.GetSelectedItem();;
  if(hSelected==NULL) {
    ASSERT(FALSE);
    return;
  }
  HTREEITEM hParent = m_Tree.GetParentItem(hSelected);
  if(hParent==NULL) {
    ASSERT(FALSE);
    return;
  }

  
  NodeInfo &ni = theApp.m_dlgBarTreeView->GetNodeInfo(hSelected);
  NodeInfo &niParent = theApp.m_dlgBarTreeView->GetNodeInfo(hParent);
  // is selected item texture instance
  if(ni.ni_iType == NT_TEXINSTANCE) {
    // get pointers to texture and mesh instances
    TextureInstance *pti = (TextureInstance*)ni.ni_pPtr;
    MeshInstance *pmshi = (MeshInstance*)niParent.ni_pPtr;
    CModelInstance *pmi = (CModelInstance*)ni.pmi;
    ASSERT(pmi!=NULL);
    ASSERT(pti!=NULL);
    ASSERT(pmshi!=NULL);

    // browse texture
    //CDynamicArray<CTFileName> afnTexture;
    CTFileName fnTexture = _EngineGUI.FileRequester( "Open texture files", 
      FILTER_TEXTURE, "Open directory", "Models\\", "", NULL);
    if(fnTexture=="") {
      return;
    }

    INDEX iTexID = pti->GetID();
    CTextureObject *pto = &pti->ti_toTexture;
    CTString strTexID = ska_GetStringFromTable(iTexID);
    pmi->RemoveTexture(pti,pmshi);
    pmi->AddTexture_t(fnTexture,strTexID,pmshi);

    // update root model instance
    theApp.UpdateRootModelInstance();
    pDoc->MarkAsChanged();
  }
}

void CDlgClient::OnBtResetColision() 
{
	CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  NodeInfo &ni = theApp.m_dlgBarTreeView->GetSelectedNodeInfo();
  if(ni.ni_iType == NT_COLISIONBOX) {
    ColisionBox &cb = *(ColisionBox*)ni.ni_pPtr;
    cb.SetMax(FLOAT3D(0.5,2,0.5));
    cb.SetMin(FLOAT3D(-0.5,0,-0.5));
  } else {
    ASSERT(FALSE);
  }

  theApp.ReselectCurrentItem();
  pDoc->MarkAsChanged();
}

void CDlgClient::OnBtResetOffset() 
{
	CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  NodeInfo &ni = theApp.m_dlgBarTreeView->GetSelectedNodeInfo();
  if(ni.ni_iType == NT_MODELINSTANCE) {
    CModelInstance &mi = *(CModelInstance*)ni.ni_pPtr;
    FLOAT fOffset[6] = {0,0,0,0,0,0};
    mi.SetOffset(fOffset);
  } else {
    ASSERT(FALSE);
  }

  theApp.ReselectCurrentItem();
  pDoc->MarkAsChanged();
}

static FLOATaabbox3D AddAllVerticesToBBox(CModelInstance &mi)
{
  FLOATmatrix3D mat;
  FLOAT3D vPos = FLOAT3D(0,0,0);
  mat.Diagonal(1);
  CStaticStackArray<FLOAT3D> avVertices;
  mi.GetModelVertices(avVertices,mat,vPos,0,0);

  INDEX ctvtx = avVertices.Count();
  // if at least one vertex exists
  FLOATaabbox3D bbox;
  if(ctvtx>0) {
    bbox = FLOATaabbox3D(avVertices[0]);
    // for each vertex after first one
    for(INDEX ivx=1;ivx<ctvtx;ivx++) {
      // add this vertex position to all frames bbox
      bbox |= FLOATaabbox3D(avVertices[ivx]);
    }
  }
  return bbox;
}

static void ClearAnimQueue(CModelInstance &mi)
{
  INDEX ctal = mi.mi_aqAnims.aq_Lists.Count();
  for(INDEX ial=0;ial<ctal;ial++) {
    AnimList &al = mi.mi_aqAnims.aq_Lists[ial];
    al.al_PlayedAnims.Clear();
  }
  mi.mi_aqAnims.aq_Lists.Clear();
}
// Recalculate all frames bounding box for current model
void CDlgClient::OnBtCalcAllframesBbox() 
{
	CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  CModelInstance *pmi = pmiSelected;
  if(pmi == NULL) return;
  FLOATaabbox3D bbox;
  // AnimQueue aqOld = pmi->mi_aqAnims;

  ClearAnimQueue(*pmi);
  pmi->NewClearState(0.0f);
  bbox = AddAllVerticesToBBox(*pmi);
  // for each animset in model instance
  INDEX ctas = pmi->mi_aAnimSet.Count();
  for(INDEX ias=0;ias<ctas;ias++) {
    CAnimSet &as = pmi->mi_aAnimSet[ias];
    // for each animation in animset
    INDEX ctan = as.as_Anims.Count();
    for(INDEX ian=0;ian<ctan;ian++) {
      Animation &an = as.as_Anims[ian];
      AnimQueue &aq = pmi->mi_aqAnims;
      FLOAT fSecPerFrame = an.an_fSecPerFrame;
      INDEX ctFrames = an.an_iFrames;
      ClearAnimQueue(*pmi);
      pmi->NewClearState(0.0f);
      pmi->AddAnimation(an.an_iID,AN_NOGROUP_SORT,1,0);
      ASSERT(aq.aq_Lists.Count()==1);
      FLOAT fNow = aq.aq_Lists[0].al_fStartTime - fSecPerFrame*ctFrames;

      // for each frame in animation
      for(INDEX ifr=0;ifr<ctFrames;ifr++) {
        AnimList &an = aq.aq_Lists[0];
        ASSERT(an.al_PlayedAnims.Count()==1);
        PlayedAnim &pa = an.al_PlayedAnims[0];
        an.al_fStartTime=fNow;
        pa.pa_fStartTime=fNow;
        fNow+=fSecPerFrame;
        bbox |= AddAllVerticesToBBox(*pmi);
      }
    }
  }
  
  pmi->NewClearState(0.0f);
  ClearAnimQueue(*pmi);
  // pmi->mi_aqAnims = aqOld;

  
  // Set bbox in model instance
  FLOAT3D vMin = bbox.Min();
  FLOAT3D vMax = bbox.Max();
  pmi->mi_cbAllFramesBBox.SetMin(vMin);
  pmi->mi_cbAllFramesBBox.SetMax(vMax);

  theApp.ReselectCurrentItem();
  pDoc->MarkAsChanged();
  theApp.NotificationMessage("All frames bounding box recalculated.");
}
