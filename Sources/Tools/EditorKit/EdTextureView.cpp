#include "EdTextureView.h"
#include <Engine/Graphics/DrawPort.h>
#include <Engine/Graphics/TextureEffects.h>
#include <Engine/Base/Timer.h>
#include <Engine/Base/Statistics.h>

static TIME _tmLastTick = 0;

CEdTextureView::CEdTextureView(wxWindow *pwndParent, wxWindowID id)
  : CEdCanvas(pwndParent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE, "TextureView"),
    etv_tmAnimate(this)
{
  // animation and effects run on the engine's clock: tick it and redraw, 20 times a second
  Bind(wxEVT_TIMER, [this](wxTimerEvent &) {
    const TIME tmNow = _pTimer->GetRealTimeTick();
    if (tmNow > _tmLastTick) {
      _pTimer->SetCurrentTick(tmNow);
      _tmLastTick = tmNow;
    }
    Refresh(false);
  });
  etv_tmAnimate.Start(50);
  Bind(wxEVT_LEFT_DOWN, &CEdTextureView::OnMouse, this);
  Bind(wxEVT_LEFT_UP, &CEdTextureView::OnMouse, this);
  Bind(wxEVT_RIGHT_DOWN, &CEdTextureView::OnMouse, this);
  Bind(wxEVT_MOTION, &CEdTextureView::OnMouse, this);
}

CEdTextureView::~CEdTextureView(void)
{
  etv_tmAnimate.Stop();
  etv_toTexture.SetData(NULL);
  _pTimer->SetCurrentTick(0.0f);
}

void CEdTextureView::Render(CDrawPort *pdp)
{
  CTextureData *ptd = (CTextureData *)etv_toTexture.GetData();
  bool bAlpha = false;
  if (ptd != NULL) {
    PIX pixW = ptd->GetPixWidth(), pixH = ptd->GetPixHeight();
    if (ptd->td_ptegEffect != NULL) {
      pixW = ptd->td_pixBufferWidth;
      pixH = ptd->td_pixBufferHeight;
    }
    etv_fRatio = pixW >= pixH ? FLOAT(pdp->GetWidth())/pixW : FLOAT(pdp->GetHeight())/pixH;
    etv_pixWidth = PIX(pixW*etv_fRatio);
    etv_pixHeight = PIX(pixH*etv_fRatio);
    etv_pixOffsetU = (pdp->GetWidth() - etv_pixWidth)/2;
    etv_pixOffsetV = (pdp->GetHeight() - etv_pixHeight)/2;
    bAlpha = (ptd->td_ulFlags & TEX_ALPHACHANNEL) != 0;
  } else {
    etv_fRatio = 1.0f;
    etv_pixWidth = pdp->GetWidth();
    etv_pixHeight = pdp->GetHeight();
    etv_pixOffsetU = etv_pixOffsetV = 0;
  }
  pdp->Fill(C_GRAY|CT_OPAQUE);
  if (etv_bChequeredAlpha && bAlpha) {
    const PIX pixBox = 16;
    for (INDEX iV = 0; iV < etv_pixHeight/pixBox + 1; iV++) {
      for (INDEX iU = 0; iU < etv_pixWidth/pixBox + 1; iU++) {
        const COLOR col = ((iU + iV) & 1) ? C_lGRAY : C_WHITE;
        pdp->Fill(iU*pixBox + etv_pixOffsetU, iV*pixBox + etv_pixOffsetV, pixBox, pixBox, col|CT_OPAQUE);
      }
    }
  }
  if (ptd != NULL) {
    const PIXaabbox2D box(PIX2D(etv_pixOffsetU, etv_pixOffsetV),
                          PIX2D(etv_pixOffsetU + etv_pixWidth, etv_pixOffsetV + etv_pixHeight));
    pdp->PutTexture(&etv_toTexture, box);
  }
  if (etv_bDrawLine) {
    pdp->DrawLine(etv_pixLineStartU, etv_pixLineStartV, etv_pixLineStopU, etv_pixLineStopV, C_WHITE|CT_OPAQUE, 0xCCCCCCCC);
    pdp->DrawLine(etv_pixLineStartU, etv_pixLineStartV, etv_pixLineStopU, etv_pixLineStopV, C_BLACK|CT_OPAQUE, 0x33333333);
  }
  if (ptd != NULL && ptd->td_ptegEffect != NULL && etv_fnRenderTime) {
    const DOUBLE dMS = ptd->td_ptegEffect->GetRenderingTime()*1000.0;
    if (dMS > 0) etv_fnRenderTime(dMS);
    STAT_Reset();
  }
}

bool CEdTextureView::ToTexture(const wxPoint &ptWindow, PIX &pixU, PIX &pixV) const
{
  const wxPoint pt = ptWindow*GetContentScaleFactor();
  pixU = pt.x - etv_pixOffsetU;
  pixV = pt.y - etv_pixOffsetV;
  if (pixU < 0 || pixU > etv_pixWidth || pixV < 0 || pixV > etv_pixHeight) return false;
  pixU = PIX(pixU/etv_fRatio);
  pixV = PIX(pixV/etv_fRatio);
  return true;
}

void CEdTextureView::OnMouse(wxMouseEvent &ev)
{
  const wxPoint pt = ev.GetPosition()*GetContentScaleFactor();
  PIX pixU, pixV;
  const bool bIn = ToTexture(ev.GetPosition(), pixU, pixV);
  if (ev.LeftDown()) {
    etv_bDrawLine = true;
    etv_pixLineStartU = etv_pixLineStopU = pt.x;
    etv_pixLineStartV = etv_pixLineStopV = pt.y;
    if (bIn && etv_fnLeftDown) etv_fnLeftDown(pixU, pixV);
  } else if (ev.LeftUp()) {
    etv_bDrawLine = false;
    if (bIn && etv_fnLeftUp) etv_fnLeftUp(pixU, pixV);
  } else if (ev.RightDown()) {
    if (bIn && etv_fnRightDown) etv_fnRightDown(pixU, pixV);
  } else if (ev.Dragging()) {
    if (ev.RightIsDown()) {
      if (bIn && etv_fnRightDrag) etv_fnRightDrag(pixU, pixV);
    } else if (ev.LeftIsDown()) {
      etv_pixLineStopU = pt.x;
      etv_pixLineStopV = pt.y;
    }
  }
  ev.Skip();
}
