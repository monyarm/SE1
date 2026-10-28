#include "EdContent.h"
#include "EdApp.h"
#include <wx/rearrangectrl.h>
#include <Engine/Game/Se1Vfs.h>
#include <Engine/Game/Se1GameInfo.h>
#include <algorithm>

static wxString EntryLabel(int i)
{
  if (SE_VfsIsSeparator(i)) return "-- " + EdWx(SE_VfsEntry(i)) + " --";
  wxString str = EdWx(SE_VfsEntry(i));
  if (SE_VfsIsFolder(i)) str += "/";
  return str;
}

bool EdShowContentDialog(wxWindow *pwndParent)
{
  // the base game's entries are fixed; the rest can move and be turned off
  const int ctBase = SE_VfsBaseCount();
  const int ctMovable = SE_VfsCount() - ctBase;
  wxArrayString astrItems;
  wxArrayInt aiOrder;
  for (int k = 0; k < ctMovable; k++) {
    astrItems.Add(EntryLabel(ctBase + k));
    aiOrder.Add(SE_VfsEnabled(ctBase + k) || SE_VfsIsSeparator(ctBase + k) ? k : ~k);
  }
  wxString strMessage = wxString::Format(
    "Content of %s, in load order: a later entry wins over an earlier one.\n"
    "The base game comes first. Changes apply on the next start.",
    EdWx(SE_GameConfigName()));
  if (ctBase > 0) strMessage += "\nBase game: " + EntryLabel(0) + (ctBase > 1 ? wxString::Format(" and %d more", ctBase - 1) : "");
  wxRearrangeDialog dlg(pwndParent, strMessage, "Content", aiOrder, astrItems);
  if (dlg.ShowModal() != wxID_OK) return false;

  // move each entry to its new place, keeping track of where the others went
  const wxArrayInt aiNew = dlg.GetOrder();
  std::vector<int> aiNow(ctMovable);
  for (int k = 0; k < ctMovable; k++) aiNow[k] = k;
  for (int p = 0; p < (int)aiNew.size(); p++) {
    const int k = aiNew[p] >= 0 ? aiNew[p] : ~aiNew[p];
    const int iAt = (int)(std::find(aiNow.begin(), aiNow.end(), k) - aiNow.begin());
    if (iAt != p) {
      SE_VfsMove(ctBase + iAt, ctBase + p);
      aiNow.erase(aiNow.begin() + iAt);
      aiNow.insert(aiNow.begin() + p, k);
    }
    if (!SE_VfsIsSeparator(ctBase + p)) SE_VfsSetEnabled(ctBase + p, aiNew[p] >= 0);
  }
  if (!SE_VfsSaveOrder(SE_GameConfigName())) {
    EdMessageBox("Could not save the content order.", wxOK|wxICON_ERROR);
    return false;
  }
  EdMessageBox("Saved. Restart to load the content in its new order.");
  return true;
}
