#ifndef SE_INCL_HOSTSURFACE_H
#define SE_INCL_HOSTSURFACE_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Types.h>

// A surface the host application draws on with its own GL context, such as an
// editor's GL widget, used in place of an SDL window. The host owns that one
// context and shares it between all of its surfaces (see CGfxLibrary::SetHostGL).
class ENGINE_API CHostSurface {
public:
  virtual ~CHostSurface(void) {}
  // the drawable size in pixels
  virtual void GetSize(PIX &pixWidth, PIX &pixHeight) = 0;
  // makes the host's context current on this surface
  virtual void MakeCurrent(void) = 0;
  // presents the back buffer
  virtual void Swap(void) = 0;
};

#endif  /* include-once check. */
