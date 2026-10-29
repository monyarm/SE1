#include "EdOwnerDraw.h"
#include "EdCommands.h"
#include <wx/dcbuffer.h>
#include <wx/xrc/xmlres.h>

bool CEdOwnerDrawButton::Attach(wxWindow *pwndDialog, const char *strName)
{
  if (IsAttached()) return true;
  wxWindow *pwndContainer = pwndDialog->FindWindow(wxString(strName) + "_container");
  if (pwndContainer == NULL) return false;
  if (!CreateButton(pwndDialog, EdCommandId(strName), wxDefaultSize, strName)) return false;
  // the number at the end of the name, from 1
  const char *pch = strName + strlen(strName);
  while (pch > strName && isdigit((unsigned char)pch[-1])) pch--;
  if (*pch != 0) eodb_iIndex = atoi(pch) - 1;
  // a hidden placeholder is a hidden button (shown and hidden as the old one was)
  const bool bShown = pwndContainer->IsShown();
  if (!wxXmlResource::Get()->AttachUnknownControl(strName, this, pwndDialog)) return false;
  if (!bShown) {
    Hide();
    pwndContainer->Show();
  }
  return true;
}

bool CEdOwnerDrawButton::CreateButton(wxWindow *pwndParent, wxWindowID id, const wxSize &size, const char *strName)
{
  if (IsAttached()) return true;
  if (!wxControl::Create(pwndParent, id, wxDefaultPosition, size,
                         wxBORDER_NONE|wxFULL_REPAINT_ON_RESIZE, wxDefaultValidator, strName)) return false;
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  Bind(wxEVT_PAINT, &CEdOwnerDrawButton::OnPaint, this);
  Bind(wxEVT_LEFT_DOWN, &CEdOwnerDrawButton::OnMouse, this);
  Bind(wxEVT_LEFT_UP, &CEdOwnerDrawButton::OnMouse, this);
  Bind(wxEVT_LEFT_DCLICK, &CEdOwnerDrawButton::OnMouse, this);
  Bind(wxEVT_RIGHT_DOWN, &CEdOwnerDrawButton::OnMouse, this);
  Bind(wxEVT_MOTION, &CEdOwnerDrawButton::OnMouse, this);
  Bind(wxEVT_CONTEXT_MENU, [this](wxContextMenuEvent &ev) { OnContextMenu(ScreenToClient(ev.GetPosition())); });
  m_hWnd = this;
  return true;
}

void CEdOwnerDrawButton::OnPaint(wxPaintEvent &)
{
  wxAutoBufferedPaintDC dc(this);
  DrawItem(dc, wxRect(GetClientSize()));
}

void CEdOwnerDrawButton::OnMouse(wxMouseEvent &ev)
{
  const UINT nFlags = EdMouseFlags(ev);
  const wxPoint point = ev.GetPosition();
  const wxEventType et = ev.GetEventType();
  if (et == wxEVT_LEFT_DOWN) {
    eodb_bPressed = true;
    CaptureMouse();
    OnLButtonDown(nFlags, point);
  } else if (et == wxEVT_LEFT_UP) {
    if (HasCapture()) ReleaseMouse();
    OnLButtonUp(nFlags, point);
    if (eodb_bPressed && wxRect(GetClientSize()).Contains(point)) {
      eodb_bPressed = false;
      OnClicked();
      wxCommandEvent evClick(wxEVT_BUTTON, GetId());
      evClick.SetEventObject(this);
      ProcessWindowEvent(evClick);
    }
    eodb_bPressed = false;
  } else if (et == wxEVT_LEFT_DCLICK) {
    OnLButtonDblClk(nFlags, point);
  } else if (et == wxEVT_RIGHT_DOWN) {
    OnRButtonDown(nFlags, point);
  } else if (et == wxEVT_MOTION) {
    OnMouseMove(nFlags, point);
  }
  ev.Skip(et == wxEVT_RIGHT_DOWN);
}

void CEdOwnerDrawButton::FillSolidRect(wxDC &dc, const wxRect &rc, COLORREF clr)
{
  const wxColour col(clr & 0xFF, (clr >> 8) & 0xFF, (clr >> 16) & 0xFF);
  dc.SetBrush(wxBrush(col));
  dc.SetPen(*wxTRANSPARENT_PEN);
  dc.DrawRectangle(rc);
}

void CEdOwnerDrawButton::DrawEdge(wxDC &dc, const wxRect &rc, EdEdge ee)
{
  const wxColour colLight(255, 255, 255), colDark(64, 64, 64), colMid(128, 128, 128);
  const wxColour &colTopLeft = ee == EE_SUNKEN ? colDark : colLight;
  const wxColour &colBottomRight = ee == EE_SUNKEN ? colLight : colDark;
  dc.SetBrush(*wxTRANSPARENT_BRUSH);
  dc.SetPen(wxPen(colTopLeft));
  dc.DrawLine(rc.GetLeft(), rc.GetBottom(), rc.GetLeft(), rc.GetTop());
  dc.DrawLine(rc.GetLeft(), rc.GetTop(), rc.GetRight(), rc.GetTop());
  dc.SetPen(wxPen(colBottomRight));
  dc.DrawLine(rc.GetRight(), rc.GetTop(), rc.GetRight(), rc.GetBottom());
  dc.DrawLine(rc.GetRight(), rc.GetBottom(), rc.GetLeft(), rc.GetBottom());
  if (ee == EE_BUMP) {
    dc.SetPen(wxPen(colMid));
    dc.DrawRectangle(wxRect(rc).Deflate(1));
  }
}
