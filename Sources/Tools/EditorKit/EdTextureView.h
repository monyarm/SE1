#ifndef SE_INCL_EDTEXTUREVIEW_H
#define SE_INCL_EDTEXTUREVIEW_H

#include "EdCanvas.h"
#include <Engine/Graphics/Texture.h>
#include <functional>
#include <wx/timer.h>

// A view of one texture, fitted to the view and animated (the old
// CWndDisplayTexture): a chequered background under alpha, and the mouse in
// texture pixels for the effect texture editor.
class CEdTextureView : public CEdCanvas {
public:
  CEdTextureView(wxWindow *pwndParent, wxWindowID id = wxID_ANY);
  ~CEdTextureView(void);

  CTextureObject etv_toTexture;
  bool etv_bChequeredAlpha = true;
  bool etv_bForce32 = false;
  // in texture pixels; a left drag draws a line while held
  std::function<void(PIX, PIX)> etv_fnLeftDown, etv_fnLeftUp, etv_fnRightDown, etv_fnRightDrag;
  // called after each frame of an effect texture with its rendering time (ms)
  std::function<void(double)> etv_fnRenderTime;

protected:
  void Render(CDrawPort *pdp) override;

private:
  wxTimer etv_tmAnimate;
  FLOAT etv_fRatio = 1.0f;
  PIX etv_pixWidth = 0, etv_pixHeight = 0, etv_pixOffsetU = 0, etv_pixOffsetV = 0;
  bool etv_bDrawLine = false;
  PIX etv_pixLineStartU, etv_pixLineStartV, etv_pixLineStopU, etv_pixLineStopV;
  // a window point in texture pixels; false when outside the texture
  bool ToTexture(const wxPoint &pt, PIX &pixU, PIX &pixV) const;
  void OnMouse(wxMouseEvent &ev);
};

#endif  /* include-once check. */
