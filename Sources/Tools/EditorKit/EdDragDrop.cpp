#include "EdDragDrop.h"

// the editors' own format: game-relative names, one a line
static const wxDataFormat &ContentFormat(void)
{
  static wxDataFormat df("application/x-se1-content-files");
  return df;
}

void EdDragFiles(wxWindow *pwndSource, const std::vector<CTFileName> &afnm)
{
  std::string strNames;
  wxFileDataObject *pdoFiles = new wxFileDataObject;
  for (const CTFileName &fnm : afnm) {
    strNames += (const char *)fnm;
    strNames += "\n";
    CTFileName fnmFull;
    if (ExpandFilePath(EFP_READ|EFP_NOZIPS, fnm, fnmFull) == EFP_FILE) pdoFiles->AddFile(EdWx(fnmFull));
  }
  wxCustomDataObject *pdoContent = new wxCustomDataObject(ContentFormat());
  pdoContent->SetData(strNames.size(), strNames.data());
  wxDataObjectComposite doc;
  doc.Add(pdoContent, true);
  doc.Add(pdoFiles);
  wxDropSource ds(doc, pwndSource);
  ds.DoDragDrop(wxDrag_CopyOnly);
}

CEdFileDropTarget::CEdFileDropTarget(wxWindow *pwnd, const std::function<void(const std::vector<CTFileName> &, wxPoint)> &fnDrop)
  : efdt_pwnd(pwnd), efdt_fnDrop(fnDrop)
{
  efdt_pdo = new wxDataObjectComposite;
  efdt_pdoContent = new wxCustomDataObject(ContentFormat());
  efdt_pdoFiles = new wxFileDataObject;
  efdt_pdo->Add(efdt_pdoContent, true);
  efdt_pdo->Add(efdt_pdoFiles);
  SetDataObject(efdt_pdo);
}

wxDragResult CEdFileDropTarget::OnData(wxCoord x, wxCoord y, wxDragResult def)
{
  if (!GetData()) return wxDragNone;
  std::vector<CTFileName> afnm;
  if (efdt_pdo->GetReceivedFormat() == ContentFormat()) {
    const std::string strNames((const char *)efdt_pdoContent->GetData(), efdt_pdoContent->GetSize());
    size_t iStart = 0;
    while (iStart < strNames.size()) {
      size_t iEnd = strNames.find('\n', iStart);
      if (iEnd == std::string::npos) iEnd = strNames.size();
      if (iEnd > iStart) afnm.push_back(CTString(strNames.substr(iStart, iEnd-iStart).c_str()));
      iStart = iEnd+1;
    }
  } else {
    for (const wxString &str : efdt_pdoFiles->GetFilenames()) {
      CTFileName fnm = EdCT(str);
      try { fnm.RemoveApplicationPath_t(); } catch (const char *) {}
      afnm.push_back(fnm);
    }
  }
  if (afnm.empty()) return wxDragNone;
  // the target window's client pixels
  wxWindow *pwnd = efdt_pwnd;
  const wxPoint pt = pwnd != NULL ? wxPoint(x, y)*pwnd->GetContentScaleFactor() : wxPoint(x, y);
  efdt_fnDrop(afnm, pt);
  return wxDragCopy;
}

void EdAcceptFiles(wxWindow *pwnd, const std::function<void(const wxArrayString &)> &fnDrop)
{
  pwnd->SetDropTarget(new CEdFileDropTarget(pwnd, [fnDrop](const std::vector<CTFileName> &afnm, wxPoint) {
    wxArrayString astr;
    for (const CTFileName &fnm : afnm) astr.Add(EdWx(fnm));
    fnDrop(astr);
  }));
}
