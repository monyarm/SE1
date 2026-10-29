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

#include "StdH.h"
#include "ViewSplitter.h"

CViewSplitter::CViewSplitter(wxWindow *pwndParent, const std::function<wxWindow *(wxWindow *)> &fnNewView)
  : wxPanel(pwndParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE),
    vs_fnNewView(fnNewView)
{
  vs_apwnd[0][0] = vs_fnNewView(this);
  Bind(wxEVT_SIZE, [this](wxSizeEvent &ev) { RecalcLayout(); ev.Skip(); });
  Bind(wxEVT_LEFT_DOWN, &CViewSplitter::OnMouse, this);
  Bind(wxEVT_LEFT_UP, &CViewSplitter::OnMouse, this);
  Bind(wxEVT_MOTION, &CViewSplitter::OnMouse, this);
  Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent &) { vs_iDrag = 0; });
}

wxWindow *CViewSplitter::GetPane(int iRow, int iColumn) const
{
  if (iRow < 0 || iRow >= vs_ctRows || iColumn < 0 || iColumn >= vs_ctColumns) return NULL;
  return vs_apwnd[iRow][iColumn];
}

void CViewSplitter::SplitColumn(int pixX)
{
  if (vs_ctColumns == 2) return;
  const wxSize sz = GetClientSize();
  vs_fX = sz.x > 0 ? Clamp(FLOAT(pixX)/sz.x, 0.05f, 0.95f) : 0.5f;
  vs_ctColumns = 2;
  for (int iRow = 0; iRow < vs_ctRows; iRow++) vs_apwnd[iRow][1] = vs_fnNewView(this);
  RecalcLayout();
}

void CViewSplitter::SplitRow(int pixY)
{
  if (vs_ctRows == 2) return;
  const wxSize sz = GetClientSize();
  vs_fY = sz.y > 0 ? Clamp(FLOAT(pixY)/sz.y, 0.05f, 0.95f) : 0.5f;
  vs_ctRows = 2;
  for (int iColumn = 0; iColumn < vs_ctColumns; iColumn++) vs_apwnd[1][iColumn] = vs_fnNewView(this);
  RecalcLayout();
}

void CViewSplitter::DeleteColumn(int iColumn)
{
  if (vs_ctColumns < 2 || iColumn < 0 || iColumn > 1) return;
  for (int iRow = 0; iRow < vs_ctRows; iRow++) {
    vs_apwnd[iRow][iColumn]->Destroy();
    vs_apwnd[iRow][0] = vs_apwnd[iRow][1-iColumn];
    vs_apwnd[iRow][1] = NULL;
  }
  vs_ctColumns = 1;
  RecalcLayout();
}

void CViewSplitter::DeleteRow(int iRow)
{
  if (vs_ctRows < 2 || iRow < 0 || iRow > 1) return;
  for (int iColumn = 0; iColumn < vs_ctColumns; iColumn++) {
    vs_apwnd[iRow][iColumn]->Destroy();
    vs_apwnd[0][iColumn] = vs_apwnd[1-iRow][iColumn];
    vs_apwnd[1][iColumn] = NULL;
  }
  vs_ctRows = 1;
  RecalcLayout();
}

void CViewSplitter::RecalcLayout(void)
{
  const wxSize sz = GetClientSize();
  const int pixSash = Sash();
  int aiX[3] = {0, sz.x, sz.x}, aiY[3] = {0, sz.y, sz.y};
  if (vs_ctColumns == 2) { aiX[1] = int(sz.x*vs_fX) - pixSash/2; }
  if (vs_ctRows == 2) { aiY[1] = int(sz.y*vs_fY) - pixSash/2; }
  for (int iRow = 0; iRow < vs_ctRows; iRow++) {
    for (int iColumn = 0; iColumn < vs_ctColumns; iColumn++) {
      const int x0 = iColumn == 0 ? 0 : aiX[1] + pixSash;
      const int x1 = (iColumn == 0 && vs_ctColumns == 2) ? aiX[1] : sz.x;
      const int y0 = iRow == 0 ? 0 : aiY[1] + pixSash;
      const int y1 = (iRow == 0 && vs_ctRows == 2) ? aiY[1] : sz.y;
      if (vs_apwnd[iRow][iColumn] != NULL) vs_apwnd[iRow][iColumn]->SetSize(x0, y0, Max(x1-x0, 1), Max(y1-y0, 1));
    }
  }
}

int CViewSplitter::HitSash(const wxPoint &pt) const
{
  const wxSize sz = GetClientSize();
  int iHit = 0;
  if (vs_ctColumns == 2 && abs(pt.x - int(sz.x*vs_fX)) <= Sash()) iHit |= 1;
  if (vs_ctRows == 2 && abs(pt.y - int(sz.y*vs_fY)) <= Sash()) iHit |= 2;
  return iHit;
}

void CViewSplitter::OnMouse(wxMouseEvent &ev)
{
  const wxSize sz = GetClientSize();
  const int iHit = HitSash(ev.GetPosition());
  if (ev.GetEventType() == wxEVT_LEFT_DOWN && iHit != 0) {
    vs_iDrag = iHit;
    CaptureMouse();
  } else if (ev.GetEventType() == wxEVT_LEFT_UP && vs_iDrag != 0) {
    vs_iDrag = 0;
    if (HasCapture()) ReleaseMouse();
  } else if (ev.GetEventType() == wxEVT_MOTION) {
    if (vs_iDrag & 1 && sz.x > 0) vs_fX = Clamp(FLOAT(ev.GetX())/sz.x, 0.05f, 0.95f);
    if (vs_iDrag & 2 && sz.y > 0) vs_fY = Clamp(FLOAT(ev.GetY())/sz.y, 0.05f, 0.95f);
    if (vs_iDrag != 0) RecalcLayout();
    const int iCursor = vs_iDrag != 0 ? vs_iDrag : iHit;
    SetCursor(iCursor == 3 ? wxCursor(wxCURSOR_SIZING) : iCursor == 1 ? wxCursor(wxCURSOR_SIZEWE)
            : iCursor == 2 ? wxCursor(wxCURSOR_SIZENS) : wxNullCursor);
  }
  ev.Skip();
}
