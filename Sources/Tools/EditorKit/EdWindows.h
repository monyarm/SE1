#ifndef SE_INCL_EDWINDOWS_H
#define SE_INCL_EDWINDOWS_H

// Windows only, first in EditorKit.h: wxWidgets includes the whole of windows.h,
// whose names for some types clash with the engine's (its 32-bit ULONG, its own
// COLORREF and WAVEFORMATEX) and with the MFC stand-ins in EditorKit (NMHDR,
// LRESULT, SIZE, MSG). windows.h is read here, before anything else, with those
// names renamed, so the engine and EditorKit declare their own afterwards (the
// engine's Types.h does the same for the trimmed windows.h it reads on its own).
#define ULONG SE1_WIN_ULONG
#define PULONG SE1_WIN_PULONG
#define COLORREF SE1_WIN_COLORREF
#define LPCOLORREF SE1_WIN_LPCOLORREF
#define WAVEFORMATEX SE1_WIN_WAVEFORMATEX
#define NMHDR SE1_WIN_NMHDR
#define LRESULT SE1_WIN_LRESULT
#define SIZE SE1_WIN_SIZE
#define MSG SE1_WIN_MSG
#include <winsock2.h>
#include <ws2tcpip.h>
#include <wx/msw/wrapwin.h>
#undef ULONG
#undef PULONG
#undef COLORREF
#undef LPCOLORREF
#undef WAVEFORMATEX
#undef NMHDR
#undef LRESULT
#undef SIZE
#undef MSG

#endif  /* include-once check. */
