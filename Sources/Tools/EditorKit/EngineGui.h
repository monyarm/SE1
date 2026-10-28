#ifndef SE_INCL_ENGINEGUI_H
#define SE_INCL_ENGINEGUI_H

// The engine's shared editor dialogs (the old EngineGui DLL), now part of EditorKit:
// display mode selection, creating textures and the file requester with
// thumbnails. Same API as before, so the editors' call sites only change the include.
#include "EditorKit.h"

class CEngineGUI
{
public:
  // the full-screen mode for test-play, kept in the editor's preferences
  void GetFullScreenModeFromRegistry( CTString strSectionName, CDisplayMode &dm, GfxAPIType &gat);
  void SetFullScreenModeToRegistry(   CTString strSectionName, CDisplayMode  dm, GfxAPIType  gat);
  // the select mode dialog
  void SelectMode( CDisplayMode &dm, GfxAPIType &gat);

  // the create texture dialogs; with a texture, recreates it from its source
  CTFileName CreateTexture( CTFileName fnTexFileToRecreate = CTString(""),
                            CDynamicArray<CTFileName> *pafnCreatedTextures=NULL);

/* Preference keys of the directories the requesters remember */
#define KEY_NAME_REQUEST_FILE_DIR "Request file directory"
#define KEY_NAME_DETAIL_TEXTURE_DIR "Detail texture directory"
#define KEY_NAME_BASE_TEXTURE_DIR   "Base texture directory"
#define KEY_NAME_CREATE_TEXTURE_DIR "Create texture directory"
#define KEY_NAME_CREATE_ANIMATED_TEXTURE_DIR "Create animated texture directory"
#define KEY_NAME_CREATE_EFFECT_TEXTURE_DIR "Create effect texture directory"
#define KEY_NAME_BACKGROUND_TEXTURE_DIR "Background texture directory"
#define KEY_NAME_REPLACE_TEXTURE_DIR "Replace texture directory"
#define KEY_NAME_SCREEN_SHOT_DIR "Screen shots directory"

/* File filters for the file requester: "description\0patterns\0" pairs, ended by
   FILTER_END (as the Windows file dialog took them) */
#define FILTER_ALL            "All files (*.*)\0*.*\0"
#define FILTER_PICTURES       "Pictures (*.pcx;*.tga)\0*.pcx;*.tga\0"
#define FILTER_3DOBJ          "3D object\0*.lwo;*.obj;*.3ds\0"
#define FILTER_LWO            "Lightwave object (*.lwo)\0*.lwo\0"
#define FILTER_OBJ            "Alias Wavefront Object (*.obj)\0*.obj\0"
#define FILTER_3DS            "3DS object (*.3ds)\0*.3ds\0"
#define FILTER_SCR            "Scripts (*.scr)\0*.scr\0"
#define FILTER_PCX            "PCX files (*.pcx)\0*.pcx\0"
#define FILTER_TGA            "TGA files (*.tga)\0*.tga\0"
#define FILTER_TEX            "Textures (*.tex)\0*.tex\0"
#define FILTER_TBN            "Thumbnails (*.tbn)\0*.tbn\0"
#define FILTER_MDL            "Models (*.mdl)\0*.mdl\0"
#define FILTER_WLD            "Worlds (*.wld)\0*.wld\0"
#define FILTER_WAV            "Sounds (*.wav)\0*.wav\0"
#define FILTER_ANI            "Animations (*.ani)\0*.ani\0"
#define FILTER_TXT            "Text files (*.txt)\0*.txt\0"
#define FILTER_LST            "List files (*.lst)\0*.lst\0"
#define FILTER_SMC            "SMC files (*.smc)\0*.smc\0"
#define FILTER_END            "\0"

  // The file requester: browses the game's content (every folder and archive of
  // the load order, merged) and returns a game-relative path, or "". With
  // pafnSelectedFiles it allows several files, adds them there and returns
  // "Multiple files selected". Shows a thumbnail of textures, models and worlds.
  CTFileName FileRequester( const char *pchrTitle="Choose file",
                            const char *pchrFilters=FILTER_ALL FILTER_END,
                            const char *pchrRegistry=KEY_NAME_REQUEST_FILE_DIR,
                            CTString strDefaultDir="", CTString strFileSelectedByDefault="",
                            CDynamicArray<CTFileName> *pafnSelectedFiles=NULL,
                            BOOL bIfOpen=TRUE);

  // the file requester for textures
  CTFileName BrowseTexture(CTFileName fnDefaultSelected=CTString(""),
    const char *pchrIniKeyName=KEY_NAME_REQUEST_FILE_DIR,
    const char *pchrWindowTitle="Choose texture",
    BOOL bIfOpen=TRUE);
};

// copies a file of the content (the temporary texture of a dialog) to fnmTo, where
// the engine writes, through the engine's streams
void EdCopyContentFile_t(const CTFileName &fnmFrom, const CTFileName &fnmTo);

// the one engine GUI object
extern CEngineGUI _EngineGUI;

// --self-test: makes every dialog (unshown) and checks its controls, and lists the
// content as the file requester does; 0 passes
int EdEngineGuiSelfTest(void);

#endif  /* include-once check. */
