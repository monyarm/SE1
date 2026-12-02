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

#include "Engine/StdH.h"

#include <Engine/Sound/SoundDecoder.h>
#include <Engine/Base/Stream.h>
#include <Engine/Base/Console.h>
#include <Engine/Base/ErrorReporting.h>
#include <Engine/Base/FileName.h>
#include <Engine/Base/Unzip.h>
#include <Engine/Base/Translation.h>
#include <Engine/Math/Functions.h>
#include <Engine/Base/DynamicLoader.h>

// generic function called if a dll function is not found
static void FailFunction_t(const char *strName) {
  ThrowF_t(TRANS("Function %s not found."), strName);
}


// ------------------------------------ MPEG audio (libmpg123)
#include <mpg123.h>

__extern BOOL _bMPG123Enabled = FALSE;

class CDecodeData_MPEG {
public:
  FILE *mpeg_fFile;          // the stdio file the mp3 is in
  SLONG mpeg_slOffset;       // where the mp3 starts in the file (!=0 for mp3s in a zip)
  SLONG mpeg_slSize;         // its size in the file
  mpg123_handle *mpeg_pmh;   // the decoder
  FLOAT mpeg_fSecondsLen;    // length of sound in seconds
  WAVEFORMATEX mpeg_wfeFormat; // format of sound
};

// mpg123 reads the mp3 through these, as a file of its own inside the archive
static mpg123_ssize_t mpeg_read_func(void *pvData, void *pvBuffer, size_t ctBytes)
{
  CDecodeData_MPEG *pmpeg = (CDecodeData_MPEG *)pvData;
  const SLONG slLeft = pmpeg->mpeg_slOffset + pmpeg->mpeg_slSize - ftell(pmpeg->mpeg_fFile);
  if (slLeft <= 0) return 0;
  return fread(pvBuffer, 1, Min((SLONG)ctBytes, slLeft), pmpeg->mpeg_fFile);
}

static off_t mpeg_seek_func(void *pvData, off_t offset, int whence)
{
  CDecodeData_MPEG *pmpeg = (CDecodeData_MPEG *)pvData;
  SLONG slPos = (SLONG)offset;
  if (whence == SEEK_CUR) slPos += ftell(pmpeg->mpeg_fFile) - pmpeg->mpeg_slOffset;
  else if (whence == SEEK_END) slPos += pmpeg->mpeg_slSize;
  slPos = Clamp(slPos, (SLONG)0, pmpeg->mpeg_slSize);
  if (fseek(pmpeg->mpeg_fFile, pmpeg->mpeg_slOffset + slPos, SEEK_SET) != 0) return -1;
  return slPos;
}


// ------------------------------------ Ogg Vorbis
#ifdef USE_TREMOR
#include <tremor/ivorbisfile.h>  // we define needed stuff ourselves, and ignore the rest
#else
#include <vorbis/vorbisfile.h>  // we define needed stuff ourselves, and ignore the rest
#endif

// vorbis vars
__extern BOOL _bOVEnabled = FALSE;
static CDynamicLoader *_hOV = NULL;

class CDecodeData_OGG {
public:
  FILE *ogg_fFile;      // the stdio file that ogg is in
  SLONG ogg_slOffset;   // offset where the ogg starts in the file (!=0 for oggs in zip)
  SLONG ogg_slSize;     // size of ogg in the file (!=filesize for oggs in zip)
  OggVorbis_File *ogg_vfVorbisFile;  // the decoder file
  WAVEFORMATEX ogg_wfeFormat; // format of sound
};

// define vorbis function pointers
#define DLLFUNCTION(dll, output, name, inputs, params, required) \
  output (__cdecl *p##name) inputs = NULL;
#include "ov_functions.h"
#undef DLLFUNCTION

static void OV_SetFunctionPointers_t(void) {
  const char *strName;
  // get vo function pointers

  #define DLLFUNCTION(dll, output, name, inputs, params, required) \
    strName = #name ;  \
    p##name = (output (__cdecl *) inputs) _hOV->FindSymbol(strName); \
    if(p##name == NULL) FailFunction_t(strName);
  #include "ov_functions.h"
  #undef DLLFUNCTION
}
static void OV_ClearFunctionPointers(void) {
  // clear vo function pointers
  #define DLLFUNCTION(dll, output, name, inputs, params, required) p##name = NULL;
  #include "ov_functions.h"
  #undef DLLFUNCTION
}

// ogg file reading callbacks
//

static size_t ogg_read_func  (void *ptr, size_t size, size_t nmemb, void *datasource)
{
  CDecodeData_OGG *pogg = (CDecodeData_OGG *)datasource;
  // calculate how much can be read at most
  SLONG slToRead = size*nmemb;
  SLONG slCurrentPos = ftell(pogg->ogg_fFile)-pogg->ogg_slOffset;
  SLONG slSizeLeft = ClampDn(pogg->ogg_slSize-slCurrentPos, (SLONG)0);
  slToRead = ClampUp(slToRead, slSizeLeft);

  // rounded down to the block size
  slToRead/=size;
  slToRead*=size;
  // if there is nothing to read
  if (slToRead<=0) {
    return 0;
  }
  return fread(ptr, size, slToRead/size, pogg->ogg_fFile);
}

static int ogg_seek_func  (void *datasource, ogg_int64_t offset, int whence)
{
  return -1;
/*  !!!! seeking is evil with vorbisfile 1.0RC2
  CDecodeData_OGG *pogg = (CDecodeData_OGG *)datasource;
  SLONG slCurrentPos = ftell(pogg->ogg_fFile)-pogg->ogg_slOffset;
  if (whence==SEEK_CUR) {
    return fseek(pogg->ogg_fFile, offset, SEEK_CUR);
  } else if (whence==SEEK_END) {
    return fseek(pogg->ogg_fFile, pogg->ogg_slOffset+pogg->ogg_slSize-offset, SEEK_SET);
  } else {
    ASSERT(whence==SEEK_SET);
    return fseek(pogg->ogg_fFile, pogg->ogg_slOffset+offset, SEEK_SET);
  }
*/
}

static int ogg_close_func (void *datasource)
{
  return 0;
/* !!!! closing is evil with vorbisfile 1.0RC2
  CDecodeData_OGG *pogg = (CDecodeData_OGG *)datasource;
  fclose(pogg->ogg_fFile);
  */
}
static long ogg_tell_func  (void *datasource)
{
  return -1;
/*  !!!! seeking is evil with vorbisfile 1.0RC2
  CDecodeData_OGG *pogg = (CDecodeData_OGG *)datasource;
  ftell(pogg->ogg_fFile)-pogg->ogg_slOffset;
  */
}

static ov_callbacks ovcCallbacks = {
  ogg_read_func,
  ogg_seek_func,
  ogg_close_func,
  ogg_tell_func,
};


// initialize/end the decoding support engine(s)
void CSoundDecoder::InitPlugins(void)
{
  try {
    // load vorbis
    if (_hOV==NULL) {
       #if (defined PLATFORM_MINGW)
         // (MinGW's DLL carries its ABI number: libvorbisfile-3.dll)
         #define VORBISLIB "libvorbisfile-3"
       #elif ((defined PLATFORM_WIN32) && (defined NDEBUG))
         #define VORBISLIB "libvorbisfile"
       #else
         #ifdef USE_TREMOR
          #define VORBISLIB "vorbisidec"
         #else
          #define VORBISLIB "vorbisfile"
         #endif
       #endif
       _hOV = CDynamicLoader::GetInstance(VORBISLIB);
       if( _hOV->GetError() != NULL) {
         ThrowF_t(TRANS("Cannot load " VORBISLIB " shared library: %s."), _hOV->GetError());
       }
    }

    // prepare function pointers
    OV_SetFunctionPointers_t();

    // if all successful, enable mpx playing
    _bOVEnabled = TRUE;
    CPrintF(TRANSV("  " VORBISLIB " shared library loaded, ogg playing enabled\n"));
  } catch (const char *strError) {  // !!! FIXME: should be const char* ?
    CPrintF(TRANSV("OGG playing disabled: %s\n"), strError);
  }

#if MPG123_API_VERSION < 46
  mpg123_init();   // needed before 1.27
#endif
  _bMPG123Enabled = TRUE;
  CPrintF(TRANSV("  libmpg123 %d, mp3 playing enabled\n"), (int)MPG123_API_VERSION);
}

void CSoundDecoder::EndPlugins(void)
{
  _bMPG123Enabled = FALSE;

  // cleanup vorbis when not needed anymore
  if (_bOVEnabled) {
    OV_ClearFunctionPointers();
    delete _hOV;
    _hOV = NULL;
    _bOVEnabled = FALSE;
  }
}

// decoder that streams from file
CSoundDecoder::CSoundDecoder(const CTFileName &fnm)
{
  sdc_pogg = NULL;
  sdc_pmpeg = NULL;

  CTFileName fnmExpanded;
  INDEX iFileType = ExpandFilePath(EFP_READ, fnm, fnmExpanded);

  // if ogg
  if (fnmExpanded.FileExt()==".ogg") {
    if (!_bOVEnabled) {
      return;
    }

    sdc_pogg = new CDecodeData_OGG;
    sdc_pogg->ogg_fFile = NULL;
    sdc_pogg->ogg_vfVorbisFile = NULL;
    sdc_pogg->ogg_slOffset = 0;
    sdc_pogg->ogg_slSize = 0;
    INDEX iZipHandle = 0;

    try {
      // if in zip
      if (iFileType==EFP_BASEZIP || iFileType==EFP_MODZIP) {
        // open it
        iZipHandle = UNZIPOpen_t(fnmExpanded);

        CTFileName fnmZip;
        SLONG slOffset;
        SLONG slSizeCompressed;
        SLONG slSizeUncompressed;
        BOOL bCompressed;
        UNZIPGetFileInfo(iZipHandle, fnmZip, slOffset, slSizeCompressed, slSizeUncompressed, bCompressed);

        // if compressed
        if (bCompressed) {
          ThrowF_t(TRANS("encoded audio in archives must not be compressed!\n"));
        }
        // open ogg file
        sdc_pogg->ogg_fFile = fopen(fnmZip, "rb");
        // if error
        if (sdc_pogg->ogg_fFile==0) {
          ThrowF_t(TRANS("cannot open archive '%s'"), (const char*)fnmZip);
        }
        // remember offset and size
        sdc_pogg->ogg_slOffset = slOffset;
        sdc_pogg->ogg_slSize = slSizeUncompressed;
        fseek(sdc_pogg->ogg_fFile, slOffset, SEEK_SET);

      // if not in zip
      } else if (iFileType==EFP_FILE) {
        // open ogg file
        sdc_pogg->ogg_fFile = fopen(fnmExpanded, "rb");
        // if error
        if (sdc_pogg->ogg_fFile==0) {
          ThrowF_t(TRANS("cannot open encoded audio file"));
        }
        // remember offset and size
        sdc_pogg->ogg_slOffset = 0;

        fseek(sdc_pogg->ogg_fFile, 0, SEEK_END);
        sdc_pogg->ogg_slSize = ftell(sdc_pogg->ogg_fFile);
        fseek(sdc_pogg->ogg_fFile, 0, SEEK_SET);
      // if not found
      } else {
        ThrowF_t(TRANS("file not found"));
      }

      // initialize decoder
      sdc_pogg->ogg_vfVorbisFile = new OggVorbis_File;
      int iRes = pov_open_callbacks(sdc_pogg, sdc_pogg->ogg_vfVorbisFile, NULL, 0, ovcCallbacks);

      // if error
      if (iRes!=0) {
        ThrowF_t(TRANS("cannot open ogg decoder"));
      }

      // get info on the file
      vorbis_info *pvi = pov_info(sdc_pogg->ogg_vfVorbisFile, -1);

      // remember it's format
      WAVEFORMATEX form;
      form.wFormatTag=WAVE_FORMAT_PCM;
      form.nChannels=pvi->channels;
      form.nSamplesPerSec=pvi->rate;
      form.wBitsPerSample=16;
      form.nBlockAlign=form.nChannels*form.wBitsPerSample/8;
      form.nAvgBytesPerSec=form.nSamplesPerSec*form.nBlockAlign;
      form.cbSize=0;

      // check for stereo
      if (pvi->channels!=2) {
        ThrowF_t(TRANS("not stereo"));
      }
    
      sdc_pogg->ogg_wfeFormat = form;

    } catch (const char*strError) {
      CPrintF(TRANSV("Cannot open encoded audio '%s' for streaming: %s\n"), (const char*)fnm, (const char*)strError);
      if (sdc_pogg->ogg_vfVorbisFile!=NULL) {
        delete sdc_pogg->ogg_vfVorbisFile;
        sdc_pogg->ogg_vfVorbisFile = NULL;
      }
      if (sdc_pogg->ogg_fFile!=NULL) {
        fclose(sdc_pogg->ogg_fFile);
        sdc_pogg->ogg_fFile = NULL;
      }
      if (iZipHandle!=0) {
        UNZIPClose(iZipHandle);
      }
      Clear();
      return;
    }
    if (iZipHandle!=0) {
      UNZIPClose(iZipHandle);
    }

  // if mp3
  } else if (fnmExpanded.FileExt()==".mp3") {

    if (!_bMPG123Enabled) {
      return;
    }

    sdc_pmpeg = new CDecodeData_MPEG;
    sdc_pmpeg->mpeg_fFile = NULL;
    sdc_pmpeg->mpeg_slOffset = 0;
    sdc_pmpeg->mpeg_slSize = 0;
    sdc_pmpeg->mpeg_pmh = NULL;
    INDEX iZipHandle = 0;

    try {
      // if in zip
      if (iFileType==EFP_BASEZIP || iFileType==EFP_MODZIP) {
        iZipHandle = UNZIPOpen_t(fnmExpanded);
        CTFileName fnmZip;
        SLONG slOffset;
        SLONG slSizeCompressed;
        SLONG slSizeUncompressed;
        BOOL bCompressed;
        UNZIPGetFileInfo(iZipHandle, fnmZip, slOffset, slSizeCompressed, slSizeUncompressed, bCompressed);
        if (bCompressed) {
          ThrowF_t(TRANS("encoded audio in archives must not be compressed!\n"));
        }
        sdc_pmpeg->mpeg_fFile = fopen(fnmZip, "rb");
        if (sdc_pmpeg->mpeg_fFile==NULL) {
          ThrowF_t(TRANS("cannot open archive '%s'"), (const char*)fnmZip);
        }
        sdc_pmpeg->mpeg_slOffset = slOffset;
        sdc_pmpeg->mpeg_slSize = slSizeUncompressed;

      // if not in zip
      } else if (iFileType==EFP_FILE) {
        sdc_pmpeg->mpeg_fFile = fopen(fnmExpanded, "rb");
        if (sdc_pmpeg->mpeg_fFile==NULL) {
          ThrowF_t(TRANS("cannot open mp3 file"));
        }
        fseek(sdc_pmpeg->mpeg_fFile, 0, SEEK_END);
        sdc_pmpeg->mpeg_slSize = ftell(sdc_pmpeg->mpeg_fFile);
      } else {
        ThrowF_t(TRANS("file not found"));
      }
      fseek(sdc_pmpeg->mpeg_fFile, sdc_pmpeg->mpeg_slOffset, SEEK_SET);

      // open the decoder on our reader, 16-bit samples only
      int iErr = MPG123_OK;
      sdc_pmpeg->mpeg_pmh = mpg123_new(NULL, &iErr);
      if (sdc_pmpeg->mpeg_pmh==NULL) {
        ThrowF_t(TRANS("cannot open mp3 decoder: %s"), mpg123_plain_strerror(iErr));
      }
      mpg123_handle *pmh = sdc_pmpeg->mpeg_pmh;
      mpg123_format_none(pmh);
      const long *alRates; size_t ctRates;
      mpg123_rates(&alRates, &ctRates);
      for (size_t i = 0; i < ctRates; i++) mpg123_format(pmh, alRates[i], MPG123_STEREO, MPG123_ENC_SIGNED_16);
      if (mpg123_replace_reader_handle(pmh, &mpeg_read_func, &mpeg_seek_func, NULL) != MPG123_OK
       || mpg123_open_handle(pmh, sdc_pmpeg) != MPG123_OK) {
        ThrowF_t(TRANS("not a valid mpeg audio file: %s"), mpg123_strerror(pmh));
      }
      long lRate; int iChannels, iEncoding;
      if (mpg123_getformat(pmh, &lRate, &iChannels, &iEncoding) != MPG123_OK) {
        ThrowF_t(TRANS("not a valid mpeg audio file: %s"), mpg123_strerror(pmh));
      }
      // check for stereo
      if (iChannels!=2) {
        ThrowF_t(TRANS("not stereo"));
      }

      // remember its format
      WAVEFORMATEX form;
      form.wFormatTag=WAVE_FORMAT_PCM;
      form.nChannels=2;
      form.nSamplesPerSec=lRate;
      form.wBitsPerSample=16;
      form.nBlockAlign=form.nChannels*form.wBitsPerSample/8;
      form.nAvgBytesPerSec=form.nSamplesPerSec*form.nBlockAlign;
      form.cbSize=0;
      sdc_pmpeg->mpeg_wfeFormat = form;

      mpg123_scan(pmh);   // exact length (Xing/Info frames are not always there)
      const off_t ctSamples = mpg123_length(pmh);
      sdc_pmpeg->mpeg_fSecondsLen = ctSamples > 0 ? (FLOAT)ctSamples/lRate : 0.0f;
    } catch (const char*strError) {
      CPrintF(TRANSV("Cannot open mp3 '%s' for streaming: %s\n"), (const char*)fnm, (const char*)strError);
      if (iZipHandle!=0) {
        UNZIPClose(iZipHandle);
      }
      Clear();
      return;
    }

    if (iZipHandle!=0) {
      UNZIPClose(iZipHandle);
    }
  }
}

CSoundDecoder::~CSoundDecoder(void)
{
  Clear();
}

void CSoundDecoder::Clear(void)
{
  if (sdc_pmpeg!=NULL) {
    if (sdc_pmpeg->mpeg_pmh!=NULL) mpg123_delete(sdc_pmpeg->mpeg_pmh);
    if (sdc_pmpeg->mpeg_fFile!=NULL) fclose(sdc_pmpeg->mpeg_fFile);
    delete sdc_pmpeg;
    sdc_pmpeg = NULL;

  } else if (sdc_pogg!=NULL) {

    if (sdc_pogg->ogg_vfVorbisFile!=NULL) {
      pov_clear(sdc_pogg->ogg_vfVorbisFile);
      delete sdc_pogg->ogg_vfVorbisFile;
      sdc_pogg->ogg_vfVorbisFile = NULL;
    }
    if (sdc_pogg->ogg_fFile!=NULL) {
      fclose(sdc_pogg->ogg_fFile);
      sdc_pogg->ogg_fFile = NULL;
    }
    delete sdc_pogg;
    sdc_pogg = NULL;
  }
}

// reset decoder to start of sample
void CSoundDecoder::Reset(void)
{
  if (sdc_pmpeg!=NULL) {
    mpg123_seek(sdc_pmpeg->mpeg_pmh, 0, SEEK_SET);
  } else if (sdc_pogg!=NULL) {
    // so instead, we reinit
    pov_clear(sdc_pogg->ogg_vfVorbisFile);
    fseek(sdc_pogg->ogg_fFile, sdc_pogg->ogg_slOffset, SEEK_SET);
    pov_open_callbacks(sdc_pogg, sdc_pogg->ogg_vfVorbisFile, NULL, 0, ovcCallbacks);
  }
}

BOOL CSoundDecoder::IsOpen(void) 
{
  if (sdc_pmpeg!=NULL && sdc_pmpeg->mpeg_pmh!=NULL) {
    return TRUE;
  } else if (sdc_pogg!=NULL && sdc_pogg->ogg_vfVorbisFile!=0) {
    return TRUE;
  } else {
    return FALSE;
  }
}

void CSoundDecoder::GetFormat(WAVEFORMATEX &wfe)
{
  if (sdc_pmpeg!=NULL) {
    wfe = sdc_pmpeg->mpeg_wfeFormat;

  } else if (sdc_pogg!=NULL) {
    wfe = sdc_pogg->ogg_wfeFormat;

  } else {
    NOTHING;
  }
}

// decode a block of bytes
INDEX CSoundDecoder::Decode(void *pvDestBuffer, INDEX ctBytesToDecode)
{
  // if ogg
  if (sdc_pogg!=NULL && sdc_pogg->ogg_vfVorbisFile!=0) {
    // decode ogg
    static int iCurrrentSection = -1; // we don't care about this
    char *pch = (char *)pvDestBuffer;
    INDEX ctDecoded = 0;
    while (ctDecoded<ctBytesToDecode) {
      #ifdef USE_TREMOR
      long iRes = pov_read(sdc_pogg->ogg_vfVorbisFile, pch, ctBytesToDecode-ctDecoded, &iCurrrentSection);
      #else
      long iRes = pov_read(sdc_pogg->ogg_vfVorbisFile, pch, ctBytesToDecode-ctDecoded, 
        0, 2, 1, &iCurrrentSection);
      #endif
      if (iRes<=0) {
        return ctDecoded;
      }
      ctDecoded+=iRes;
      pch+=iRes;
    }
    return ctDecoded;

  // if mpeg
  } else if (sdc_pmpeg!=NULL && sdc_pmpeg->mpeg_pmh!=NULL) {
    // decode mpeg
    UBYTE *pub = (UBYTE *)pvDestBuffer;
    INDEX ctDecoded = 0;
    while (ctDecoded<ctBytesToDecode) {
      size_t ctDone = 0;
      const int iRes = mpg123_read(sdc_pmpeg->mpeg_pmh, pub+ctDecoded, ctBytesToDecode-ctDecoded, &ctDone);
      ctDecoded += (INDEX)ctDone;
      if (iRes!=MPG123_OK || ctDone==0) break;
    }
    return ctDecoded;

  // if no decoder
  } else {
    // play all zeroes
    memset(pvDestBuffer, 0, ctBytesToDecode);
    return ctBytesToDecode;
  }
}
