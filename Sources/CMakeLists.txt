cmake_minimum_required(VERSION 3.7)
project(SeriousEngine)

# Unified tree root (was the SamTFE/SamTSE directory upstream).
get_filename_component(SERIOUS_TREE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# In-game build identity: VERSION ("0.2.0"), and for a development version
# ("0.2.0-dev") the checkout's short commit hash after it; -DSE1_BUILD_ID=...
# overrides it (where there is no checkout).
find_program(GIT_EXECUTABLE git)
if(NOT SE1_BUILD_ID)
  file(STRINGS ${SERIOUS_TREE_ROOT}/VERSION SE1_VERSION LIMIT_COUNT 1)
  set(SE1_BUILD_ID "${SE1_VERSION}")
  if(SE1_VERSION MATCHES "-dev$")
    set(_se1_bhash "")
    if(GIT_EXECUTABLE)
      execute_process(COMMAND ${GIT_EXECUTABLE} -C ${SERIOUS_TREE_ROOT} rev-parse --short=7 HEAD
                      OUTPUT_VARIABLE _se1_bhash OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    endif()
    if(_se1_bhash)
      set(SE1_BUILD_ID "${SE1_VERSION}-${_se1_bhash}")
    endif()
  endif()
endif()
message(STATUS "SE1 build id: ${SE1_BUILD_ID}")

# set minimal standart
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Unified Sources tree is compiled as C++17.
if(MSVC)
  message(FATAL_ERROR "Windows builds use MinGW (GCC); MSVC is not supported")
endif()
# (C++ only: clang refuses a C++ standard for C, such as the vendored Lua)
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-std=c++17>)

# Set @rpath for Mac OS X shared library install names.
#cmake_policy(SET CMP0042 NEW)

# Use system SDL2 is on by default
option(USE_CCACHE "Set to ON to use ccache if present in the system" ${USE_CCACHE})
option(USE_SYSTEM_INSTALL "Install to systems directories" Off)

# fallback for cmake versions without add_compile_options # RAKE! Borrowed from dhewm3 project
if(NOT COMMAND add_compile_options)
	function(add_compile_options)
		foreach(arg ${ARGN})
			set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${arg}" PARENT_SCOPE)
			set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${arg}" PARENT_SCOPE)
		endforeach()
	endfunction()
endif()

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${SERIOUS_TREE_ROOT}/Sources/cmake")
include(CheckCXXCompilerFlag)

# SeriousSam expects the libs to be in Debug/
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/Debug)

if(USE_CCACHE)
    find_program(CCACHE_FOUND ccache)
    if(CCACHE_FOUND)
        set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
        set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
    endif()
endif()


find_package(SDL2 REQUIRED)
# The engine links SDL2 by absolute path when it comes from a prefix (as in Nix), so
# SDL2's directory is not in the programs' RUNPATH; the unit tests run with only the
# engine's directory on their library path and would not find it (see below).
get_filename_component(SE1_SDL2_LIBDIR "${SDL2_LIBRARY}" DIRECTORY)
include_directories(${SDL2_INCLUDE_DIR})

find_package(ZLIB REQUIRED)
include_directories(${ZLIB_INCLUDE_DIRS})

# (32-bit MinGW gets the portable C: the inline assembly names C symbols without the
# underscore Win32 gives them, and assumes MMX)
if(MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  option(USE_ASM "Use ASM code" FALSE)
else()
  option(USE_ASM "Use ASM code" TRUE)
endif()
if (USE_ASM)
    MESSAGE(STATUS "Using assembler code (when available)")
else()
    add_definitions(-DUSE_PORTABLE_C=1)
    MESSAGE(STATUS "Using portable C instead of all ASM")
endif()

###############################################################
##### Serious Sam Classic The First Encounter definitions #####
#####                                                     #####
###############################################################

# The active game selects the internal name (drives module suffix, data dir and
# which entity/game overlay is layered on top of the shared base tree).
if(SERIOUS_GAME STREQUAL "tse")
  set(INTERNAL_NAME "serioussamse")
  set(ENT_DIR "Entities/Sam1/TSE")
else()
  set(INTERNAL_NAME "serioussam")
  set(ENT_DIR "Entities")
endif()

###############################################################
###############################################################
###############################################################

# Define Target install dir
# Unified tree: the source set always lives in Sources/ under the tree root.
set(CMAKE_ADD_TARGET_DIR "${SERIOUS_TREE_ROOT}/Sources")
message(STATUS "Using CMakeLists.txt from unified Sources tree")

# Source overlay stack (Entities/ <- Entities/Sam1/ <- Entities/Sam1/<GAME>).
# A later layer shadows a same-named file from an earlier layer (last wins);
# files living in an overlay subdirectory are never picked up by an earlier
# layer's glob, so base files are not compiled twice.
function(serious_overlay_sources BASE_DIR OUT_VAR GAME)
  set(_files)
  set(_seen)
  # Add one layer's file by name, replacing an earlier layer's same-named file.
  macro(_overlay_add _path _name)
    list(FIND _seen "${_name}" _idx)
    if(_idx GREATER -1)
      list(REMOVE_AT _files ${_idx})
      list(REMOVE_AT _seen ${_idx})
    endif()
    list(APPEND _files "${_path}")
    list(APPEND _seen "${_name}")
  endmacro()
  # 1. base layer: the whole tree except the overlay subdirectories
  file(GLOB_RECURSE _base_files RELATIVE "${BASE_DIR}" "${BASE_DIR}/*")
  foreach(f IN LISTS _base_files)
    if(f MATCHES "^Sam1/" OR f MATCHES "(^|/)variants/")
      continue()
    endif()
    get_filename_component(_name "${f}" NAME)
    _overlay_add("${BASE_DIR}/${f}" "${_name}")
  endforeach()
  # 2. franchise layer: files directly in Sam1/
  if(EXISTS "${BASE_DIR}/Sam1")
    file(GLOB _sam1_files RELATIVE "${BASE_DIR}/Sam1" "${BASE_DIR}/Sam1/*")
    foreach(f IN LISTS _sam1_files)
      if(IS_DIRECTORY "${BASE_DIR}/Sam1/${f}")
        continue()
      endif()
      get_filename_component(_name "${f}" NAME)
      _overlay_add("${BASE_DIR}/Sam1/${f}" "${_name}")
    endforeach()
  endif()
  # 3. game layer: everything under Sam1/<GAME>/
  if(GAME)
    string(TOUPPER "${GAME}" _game_dir)
    if(EXISTS "${BASE_DIR}/Sam1/${_game_dir}")
      file(GLOB_RECURSE _game_files RELATIVE "${BASE_DIR}/Sam1/${_game_dir}"
           "${BASE_DIR}/Sam1/${_game_dir}/*")
      foreach(f IN LISTS _game_files)
        if(f MATCHES "(^|/)variants/")
          continue()
        endif()
        get_filename_component(_name "${f}" NAME)
        _overlay_add("${BASE_DIR}/Sam1/${_game_dir}/${f}" "${_name}")
      endforeach()
    endif()
  endif()
  set(${OUT_VAR} "${_files}" PARENT_SCOPE)
endfunction()

option(TFE "Compile a The First Encounter version" FALSE)

# Both games' module sets are built in one configure (see se1_build_game_modules
# below). There is no compile-time game define: the shared parts (engine/exe/
# tools/shaders) build once, and per-game game/entity code lives in layer files
# (base vs the TSE overlay) rather than behind FIRST_ENCOUNTER.
if(INTERNAL_NAME STREQUAL "serioussam")
 set(MP "TFE")
 message(STATUS "Building Serious Sam Classic The First Encounter (primary)")
else()
 set(MP "TSE")
 message(STATUS "Building Serious Sam Classic The Second Encounter (primary)")
endif()

###############################################################
###############################################################
###############################################################

# Set up some sanity stuff...
# Note:
# "-rpath,$ORIGIN" allows you not to use LD_LIBRARY_PATH and is well suited for local installation
# "-rpath,$ORIGIN" don't like new versions of clang + ninja and crashes during linking of the Engine library
# (with Ninja, as on the BSDs, the search path is CMake's own, $ORIGIN, instead)
# Windows has no rpath (a DLL is found beside the exe); the flag only has to be a
# valid one, as -Wl,${RPATH_SETTINGS} goes on every link
if(MINGW)
    set(RPATH_SETTINGS "--enable-auto-import")
endif()
# The installed layout, which the search paths above and beneath a system install
# follow: the Unix packages have the programs in bin/ and the engine with its modules
# in lib/se1/ (SE1 finds them there); packaging/install.sh adds the game data in
# share/se1/games/, which is in the repository, not here. Windows keeps one Bin/,
# beside the exe, which is the folder its zip ships.
if(MINGW)
    set(SE1_INSTALL_BIN "Bin")
    set(SE1_INSTALL_LIB "Bin")
else()
    set(SE1_INSTALL_BIN "bin")
    set(SE1_INSTALL_LIB "lib/se1")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME MATCHES "GNU")
    set(LINUX TRUE)
    message(STATUS "Set GNU Linux TRUE")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-reorder -Wno-unused-but-set-variable -Wno-maybe-uninitialized -Wno-class-memaccess -Wno-unused-function")
    # beside the program (a folder install), and <prefix>/lib/se1 (an installed
    # system: <prefix>/bin/SE1). With Ninja the search path is CMake's, as its shell
    # would empty a $ORIGIN in the link flags
    if(CMAKE_GENERATOR STREQUAL "Ninja")
      set(CMAKE_INSTALL_RPATH "$ORIGIN;$ORIGIN/../lib/se1")
      set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
      set(RPATH_SETTINGS "-O1")
    else()
      set(RPATH_SETTINGS "-rpath,$ORIGIN:$ORIGIN/../lib/se1")
    endif()
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" OR CMAKE_SYSTEM_NAME STREQUAL "OpenBSD" OR CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-unused-but-set-variable -Wno-uninitialized -Wno-unused-function")
    set(FREEBSD TRUE)
    if(CMAKE_GENERATOR STREQUAL "Unix Makefiles")                                  # for local instal
      if(CMAKE_SYSTEM_PROCESSOR MATCHES "i386|i686|x86|amd64|AMD64" AND CMAKE_SIZEOF_VOID_P EQUAL 4)
        if(USE_ASM)
          set(RPATH_SETTINGS "-z,notext,-rpath,$ORIGIN:$ORIGIN/../lib/se1")
          message(STATUS "Arch i386 using -Wl,-z,notext LD flags")
        else()
          set(RPATH_SETTINGS "-rpath,$ORIGIN:$ORIGIN/../lib/se1")
          message(STATUS "Arch i386 portable C instead of all ASM")
        endif()
      else()
        set(RPATH_SETTINGS "-rpath,$ORIGIN:$ORIGIN/../lib/se1")
      endif()
      message(STATUS "Using cmake generator 'Unix Makefiles'")
    elseif(CMAKE_GENERATOR STREQUAL "Ninja")                                       # defalt for install to the system
      # The search path is CMake's here: Ninja's shell would empty a $ORIGIN in the
      # link flags, which CMake escapes for it. (This was -rpath=/tmp, a directory
      # with nothing in it: SE1 couldn't find libEngine beside it.)
      set(CMAKE_INSTALL_RPATH "$ORIGIN;$ORIGIN/../lib/se1")
      set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
      if(CMAKE_SYSTEM_PROCESSOR MATCHES "i386|i686|x86|amd64|AMD64" AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND USE_ASM)
        set(RPATH_SETTINGS "-z,notext")
        message(STATUS "Arch i386 using -Wl,-z,notext LD flags")
      else()
        # (a valid flag: -Wl,${RPATH_SETTINGS} goes on every link)
        set(RPATH_SETTINGS "-O1")
      endif()
      message(STATUS "Using cmake generator 'Ninja'")
    else()
        message(FATAL_ERROR "Unknown cmake generator")
    endif()
endif()

if(APPLE)
    set(MACOSX TRUE)
    # Apple's linker: its $ORIGIN is @loader_path, and it takes no -rpath=<dir>
    set(RPATH_SETTINGS "-rpath,@loader_path")
    # a library is named @rpath/<file>, so its users find it beside them (Bin/)
    # through that search path; not under the directory it was built for (Nix sets
    # that to $out/lib, where nothing is)
    set(CMAKE_INSTALL_NAME_DIR "@rpath")
endif()

if(MINGW)
    set(WINDOWS TRUE)
endif()

# RAKE! Where to install the binaries.
if(CMAKE_INSTALL_PREFIX STREQUAL "/usr/local" OR CMAKE_INSTALL_PREFIX STREQUAL "") # Only works for linux since I don't
                                                                                   # know what default is for windows/macos/freebsd.
    set(CMAKE_INSTALL_PREFIX "${SERIOUS_TREE_ROOT}")                               # set install path to project root directory since
                                                                                   # since one wasn't set during config
    if(NOT USE_SYSTEM_INSTALL)
        set(LOCAL_INSTALL TRUE)
        message(STATUS "Using LOCAL Install")
    endif() 
endif()
if(CMAKE_INSTALL_PREFIX STREQUAL "/usr" OR USE_SYSTEM_INSTALL)
    set(LOCAL_INSTALL FALSE)
    message(STATUS "Using SYSTEM Install")
    if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" OR CMAKE_SYSTEM_NAME STREQUAL "OpenBSD")
        set(CMAKE_INSTALL_PREFIX "/usr/local")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
        set(CMAKE_INSTALL_PREFIX "/usr/pkg")
    else()
        set(CMAKE_INSTALL_PREFIX "/usr")  
    endif()
endif()

# ImageMagic needed for SYSTEM INSTALL
if(NOT LOCAL_INSTALL)
	find_package(ImageMagick COMPONENTS convert)
    if(ImageMagick_convert_FOUND)
        #message(STATUS "ImageMagick convert found: ${ImageMagick_convert_EXECUTABLE}")
    else()
        message(FATAL_ERROR "Error! LOCAL_INSTAL is set but neccessary ImageMagick convert are missing")
    endif()
endif()

# remove clang spam.
if(MACOSX)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-enum-constexpr-conversion -Wno-nullability-completeness -Wno-deprecated")
	# room to rewrite the libraries' paths when the .app is made (packaging/macos)
	add_link_options(-Wl,-headerpad_max_install_names)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "None Debug Release RelWithDebInfo MinSizeRel" FORCE)
endif()
set(DEBUG FALSE)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(DEBUG TRUE)
endif()

if(LINUX)
    set(CMAKE_OS_NAME "GNU/Linux" CACHE STRING "Operating system name" FORCE)
    ## Check for Debian GNU/Linux
    find_file(DEBIAN_FOUND debian_version debconf.conf
        PATHS /etc
    )
    if(DEBIAN_FOUND)
        set(CMAKE_OS_NAME "Debian" CACHE STRING "Operating system name" FORCE)
    endif(DEBIAN_FOUND)
    ##  Check for Fedora
    find_file(FEDORA_FOUND fedora-release
        PATHS /etc
    )
    if(FEDORA_FOUND)
        set(CMAKE_OS_NAME "Fedora" CACHE STRING "Operating system name" FORCE)
    endif(FEDORA_FOUND)
    ##  Check for RedHat
    find_file(REDHAT_FOUND redhat-release inittab.RH
        PATHS /etc
    )
    if(REDHAT_FOUND)
        set(CMAKE_OS_NAME "RedHat" CACHE STRING "Operating system name" FORCE)
    endif(REDHAT_FOUND)
    ##  Check for Gentoo
    find_file(OS_Release_FOUND os-release
        PATHS /usr/lib
    )
    if (OS_Release_FOUND)
        ## Scan contents of file
        file(STRINGS ${OS_Release_FOUND} Gentoo_FOUND
            REGEX Gentoo
        )
        ## Check result of string search
        if(Gentoo_FOUND)
            set(CMAKE_OS_NAME "Gentoo" CACHE STRING "Operating system name" FORCE)
            set(DEBIAN_FOUND FALSE)
        endif(Gentoo_FOUND)
    endif(OS_Release_FOUND)
    ## Extra check for Ubuntu    
    if(DEBIAN_FOUND)
      ## At its core Ubuntu is a Debian system, with
      ## a slightly altered configuration; hence from
      ## a first superficial inspection a system will
      ## be considered as Debian, which signifies an
      ## extra check is required.
      find_file(UBUNTU_EXTRA legal issue
        PATHS /etc
      )
      if(UBUNTU_EXTRA)
        ## Scan contents of file
        file(STRINGS ${UBUNTU_EXTRA} UBUNTU_FOUND
          REGEX Ubuntu
        )
        ## Check result of string search
        if(UBUNTU_FOUND)
          set(CMAKE_OS_NAME "Ubuntu" CACHE STRING "Operating system name" FORCE)
          set(DEBIAN_FOUND FALSE)
        endif(UBUNTU_FOUND)
      endif(UBUNTU_EXTRA)      
    endif(DEBIAN_FOUND)
endif(LINUX)

message(STATUS "Operating system name: ${CMAKE_OS_NAME}")

set(CMAKE_ARCH_BITS 32)
set(CMAKE_INSTALL_LIBDIR "/usr/lib")
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CMAKE_ARCH_BITS 64)
    set(CMAKE_INSTALL_LIBDIR "/usr/lib64")
endif()

if(FREEBSD)
    set(CMAKE_INSTALL_LIBDIR "/usr/local/lib")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
  include_directories("/usr/pkg/include")
  set(CMAKE_INSTALL_LIBDIR "/usr/pkg/lib")
endif()

message(STATUS "Arch bits: ${CMAKE_ARCH_BITS}")

if(DEBIAN_FOUND OR UBUNTU_FOUND)
    #set libdir for debian based OS
    if(${CMAKE_SYSTEM_PROCESSOR} MATCHES "riscv64")
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/riscv64-linux-gnu")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm.*|ARM.*)")  # 32bit)
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/arm-linux-gnueabihf")
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64.*|AARCH64.*)")
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/aarch64-linux-gnu")
        if(NOT "${CMAKE_SIZEOF_VOID_P}" EQUAL "8")
            message(FATAL_ERROR "invalid pointer size")
        endif()
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(powerpc|ppc)64")
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/powerpc64-linux-gnu")
    elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL s390x)
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/s390x-linux-gnu")
    elseif((CMAKE_SYSTEM_PROCESSOR MATCHES "i386|i686|x86|amd64|AMD64") AND (CMAKE_SIZEOF_VOID_P EQUAL 4))
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/i386-linux-gnu")
    elseif((CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|amd64|AMD64") AND (CMAKE_SIZEOF_VOID_P EQUAL 8))
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/x86_64-linux-gnu")
    elseif((CMAKE_SYSTEM_PROCESSOR MATCHES "i386") AND (CMAKE_SIZEOF_VOID_P EQUAL 8) AND (APPLE))
        set(CMAKE_INSTALL_LIBDIR "/usr/lib/i386-linux-gnu")
    else()
        message(FATAL_ERROR "Unknown architecture")
    endif()
endif()

message(STATUS "Installed libraries dir: ${CMAKE_INSTALL_LIBDIR}")

## ** RAKE! start compiler specific flags section **
## ** RAKE! Borrowed from dhewm3 project, need to **
## ** RAKE! clean up for SeriousEngine use. Also  **
## ** RAKE! need to make this pandora safe.	  **
# compiler specific flags
if(CMAKE_COMPILER_IS_GNUCC OR CMAKE_C_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "AppleClang")
	# This section and the like are for flags/defines that can be shared between 
	# c and c++ compile options
	add_compile_options(-Wall)
	# Floats must come out the same in every build: multiplayer runs the simulation in
	# lockstep on each machine, and demos and saves compare it exactly, so a Linux and
	# a Windows build (or two compiler versions) must agree to the last bit.
	# -ffast-math broke that (it reorders and approximates as the compiler sees fit),
	# so it is off, and so is FMA contraction, which some CPUs and compilers do and
	# others don't. -fno-math-errno and -fno-trapping-math are kept: they change no
	# result, they only let sqrt and friends inline. The libm functions gameplay uses
	# (sin, cos, pow ...) are musl's, built from source (Sources/External/musl-math),
	# since each platform's C library can differ in the last bit.
	# If multiplayer ever stops being lockstep (e.g. server-authoritative state with
	# client prediction), -ffast-math could be looked at again; that is for later.
	add_compile_options(-ffp-contract=off -fno-math-errno -fno-trapping-math)
	# 32-bit x86 does float math in SSE2 too, as x86-64 does: the x87 FPU rounds
	# intermediates to 80 bits and wouldn't match the other builds. This requires an
	# SSE2 CPU (Pentium 4, Athlon 64 and later); older ones would need a build of
	# their own (TODO.md).
	if(CMAKE_SYSTEM_PROCESSOR MATCHES "i386|i586|i686|x86|amd64|AMD64" AND CMAKE_SIZEOF_VOID_P EQUAL 4)
		add_compile_options(-msse2 -mfpmath=sse)
	endif()
	# FixInt.h names constructors with a template-id (FixInt<iInt,iFrac>); that
	# idiom is valid pre-C++20 but ill-formed in C++20, so -Wall's template-id-cdtor
	# warns about it under -std=c++17. Silence the forward-compat warning.
	add_compile_options(-Wno-template-id-cdtor)
# On (a build for this machine): tuned for, and only runs on, the building machine's
# CPU. Packages turn it off (Nix, packaging/: they run on other machines' CPUs), and
# so does a cross build.
if(CMAKE_CROSSCOMPILING)
  option(SE1_NATIVE_CPU "compile for this machine's CPU (-march=native)" OFF)
else()
  option(SE1_NATIVE_CPU "compile for this machine's CPU (-march=native)" ON)
endif()
	add_compile_options(-pipe)
	add_compile_options(-fPIC)
	add_compile_options(-fms-extensions)
	# clang's -fms-extensions makes __wchar_t a keyword (MSVC's wide character), and
	# OpenBSD's libc headers declare a type by that name: theirs is renamed
	if(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		add_compile_definitions(__wchar_t=__se1_libc_wchar_t)
	endif()
	if(NOT PANDORA AND NOT PYRA AND NOT RPI4 AND NOT (MACOSX AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64"))
		if(${CMAKE_SYSTEM_PROCESSOR} MATCHES "riscv64")
			add_compile_options(-march=rv64gc)
		    add_compile_options(-ftree-vectorize)
		    add_compile_options(-fomit-frame-pointer)
			message(STATUS "Architecture RISCV64, -march=rv64gc")
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(powerpc|ppc)64")
			add_compile_options(-mpowerpc64)
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "loongarch64")
			add_compile_options(-march=loongarch64)
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "mips|mips64|mipsel|mips64el")
			add_compile_options(-march=mips32r2)
		elseif(SE1_NATIVE_CPU)
			add_compile_options(-march=native)
		endif()
	endif()
	if((PYRA OR PANDORA)  AND (CMAKE_SYSTEM_PROCESSOR MATCHES "^arm.*"))
		if(PYRA)
		add_compile_options(-mfpu=neon-vfpv4)
		add_compile_options(-mcpu=cortex-a15)
		add_compile_options(-mfloat-abi=hard)
		add_compile_options(-marm)
                elseif(NOT (MACOSX AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64"))
                    add_compile_options(-mfpu=neon)
		elseif(PANDORA)
		add_compile_options(-mfpu=neon)
		endif()
		add_compile_options(-fsigned-char)
	endif()
    if(NOT PYRA AND NOT PANDORA AND ${CMAKE_HOST_SYSTEM_PROCESSOR} MATCHES "arm*")
        # (Apple's 64-bit ARM is "arm64", so 32-bit is told apart by pointer size)
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm.*|ARM.*)" AND CMAKE_SIZEOF_VOID_P EQUAL 4)  # 32bit
            add_compile_options(-march=armv8-a+crc)
		    add_compile_options(-mfpu=neon-fp-armv8)
            if(RPI4) 
		        add_compile_options(-mcpu=cortex-a72)
            endif()
		    add_compile_options(-mfloat-abi=hard)
		    add_compile_options(-ftree-vectorize)
		    add_compile_options(-fomit-frame-pointer)
            message(STATUS "ARM 32bit, -march=armv8-a+crc, adding -mfpu=neon-fp-armv8")
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64.*|AARCH64.*|arm64)")  # NEON is implied on aarch64
            if(NOT "${CMAKE_SIZEOF_VOID_P}" EQUAL "8")
                message(FATAL_ERROR "invalid pointer size")
            endif()
            # (Apple's compiler targets its own CPUs by default, newer than this)
            if(NOT MACOSX)
                add_compile_options(-march=armv8-a+crc+fp+simd)
            endif()
            if(RPI4) 
		        add_compile_options(-mcpu=cortex-a72)
            endif()
		    add_compile_options(-ftree-vectorize)
		    add_compile_options(-fomit-frame-pointer)
            message(STATUS "AARCH64, -march=armv8-a+crc+fp+simd")
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "loongarch64")
            message(STATUS "Loongsoon 3 5000 series processor")
        else()
            message(FATAL_ERROR "Unknown ARM processor '${CMAKE_SYSTEM_PROCESSOR}'")
        endif()
    endif()
    add_compile_options(-fno-strict-aliasing)
	add_definitions(-D_REENTRANT=1)
	add_definitions(-D_MT=1)

	## Add your custom C and CXX flags on the command line aka -DCMAKE_C_FLAGS=-std=c98 or -DCMAKE_CXX_FLAGS=-std=c++11

	## For C flags
        set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS} -g -D_DEBUG=1 -DDEBUG=1 -O0")
        if(PANDORA)
            set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -faligned-new")
            set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3  -faligned-new")
            set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -Os")
        elseif(PYRA)
            set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -marm -faligned-new")
            set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -marm -faligned-new")
            set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -Os -marm")
        elseif(MACOSX AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
            set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O0 -fno-unsafe-math-optimizations")
            set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O0 -fno-unsafe-math-optimizations")
            set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -O0 -fno-unsafe-math-optimizations")
        else()
            set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -fno-delete-null-pointer-checks -fno-unsafe-math-optimizations")
            set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -fno-delete-null-pointer-checks -fno-unsafe-math-optimizations")
            set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -Os -fno-delete-null-pointer-checks -fno-unsafe-math-optimizations")
        endif()

	## For C++ flags
        set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS} -g -D_DEBUG=1 -DDEBUG=1 -O0")
        if(PANDORA)
            set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -O3  -faligned-new")
            set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3  -faligned-new")
            set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -Os")
        elseif(PYRA)
            set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -O3 -marm -faligned-new")
            set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -marm -faligned-new")
            set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -Os -marm")
        elseif(MACOSX AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
            set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -O0 -fno-unsafe-math-optimizations")
            set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O0 -fno-unsafe-math-optimizations") ## RAKE! Does -DNDEBUG=1 and -D_NDEBUG=1 mess with RelWithDebInfo?
            set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -O0 -fno-unsafe-math-optimizations")
        else()
            set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -O3 -fno-delete-null-pointer-checks -fno-unsafe-math-optimizations")
            set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -g -O3 -fno-delete-null-pointer-checks -fno-unsafe-math-optimizations") ## RAKE! Does -DNDEBUG=1 and -D_NDEBUG=1 mess with RelWithDebInfo?
            set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS} -DNDEBUG=1 -D_NDEBUG=1 -Os -fno-delete-null-pointer-checks -fno-unsafe-math-optimizations")
        endif()

	# TODO fix these warnings
	add_compile_options(-Wno-format-security)
	add_compile_options(-Wno-switch)
	add_compile_options(-Wno-char-subscripts)
	add_compile_options(-Wno-unknown-pragmas)
	add_compile_options(-Wno-unused-variable) # TODO: maybe only enable this for Entities
	add_compile_options(-Wno-unused-value)    # same here (the Scripts generate tons of unused variables and values)
	add_compile_options(-Wno-missing-braces)
	add_compile_options(-Wno-overloaded-virtual)
	add_compile_options(-Wno-invalid-offsetof)
	#MESSAGE(WARNING, "re-enable some of the warnings some day!")

	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "AppleClang")
		# !!! FIXME: turn a bunch of these off, this is just for now. I hope.  --ryan.
		add_compile_options(-Wno-c++11-compat-deprecated-writable-strings)
	endif()

	if(MACOSX)
		add_definitions(-DPLATFORM_UNIX=1)
    		add_definitions(-DPLATFORM_MACOSX=1)
    		add_definitions(-DPRAGMA_ONCE=1)
    		include_directories("/usr/local/include")
		include_directories("/usr/X11/include/")
	elseif(WINDOWS AND MINGW)
		# the SDL port, as everywhere (Engine/Base/Base.h)
		add_definitions(-DPLATFORM_UNIX=1 -DPLATFORM_MINGW=1)
    		add_definitions(-DPRAGMA_ONCE=1)
	elseif(LINUX)
	    	set(CMAKE_SKIP_RPATH ON CACHE BOOL "Skip RPATH" FORCE)
    		add_definitions(-DPLATFORM_UNIX=1)
    		add_definitions(-D_FILE_OFFSET_BITS=64)
    		add_definitions(-D_LARGEFILE_SOURCE=1)
    		add_definitions(-DPRAGMA_ONCE=1)
	elseif(FREEBSD)
    		set(CMAKE_SKIP_RPATH ON CACHE BOOL "Skip RPATH" FORCE)
    		add_definitions(-DPLATFORM_UNIX=1)
    		add_definitions(-DPLATFORM_FREEBSD=1)
    		add_definitions(-D_FILE_OFFSET_BITS=64)
    		add_definitions(-D_LARGEFILE_SOURCE=1)
    		add_definitions(-DPRAGMA_ONCE=1)
    		include_directories("/usr/local/include")
	endif()
	
        if(MACOSX OR LINUX OR FREEBSD OR MINGW)
		add_compile_options(-pthread)
                add_compile_options(-fsigned-char)
	endif()

	if(CMAKE_COMPILER_IS_GNUCC)
	    	# !!! FIXME: turn a bunch of these off, this is just for now. I hope.  --ryan.
    		add_compile_options(-Wno-invalid-offsetof)
	endif()

else()
	message(FATAL_ERROR "Unsupported compiler")
endif()

## ** RAKE! end compiler specific flags section **

if(DEBUG)
    set(DEBUGSUFFIX "D")
else()
    set(DEBUGSUFFIX "")
endif()

option(USE_I386_NASM_ASM "Use i386 nasm ASM code" FALSE)

if (USE_ASM AND USE_I386_NASM_ASM)
    # You need the Netwide Assembler (NASM) to build this on Intel systems.
    #   http://nasm.sf.net/
    add_definitions(-DUSE_I386_NASM_ASM=1)
    if (MACOSX)
        set(ASMOBJFMT "macho")
        list(APPEND ASMFLAGS --prefix _)
    elseif(WINDOWS)
        set(ASMOBJFMT "win32")
    else()
        set(ASMOBJFMT "elf")
    endif()
    MESSAGE(STATUS "Using i386 nasm ASM")
else()
    MESSAGE(STATUS "Not using i386 nasm ASM")
endif()

option(PANDORA "Compile for Pandora" FALSE)
if (PANDORA)
    add_definitions(-DPLATFORM_PANDORA=1)
endif()

option(PYRA "Compile for Pyra" FALSE)
if (PYRA)
    add_definitions(-DPLATFORM_PYRA=1)
endif()

option(RPI4 "Raspberry PI 4" FALSE)
if(RPI4)
    add_definitions(-DPLATFORM_RPI4=1)
endif()

option(USE_TREMOR "Use Tremor instead of Vorbis" FALSE)
if (USE_TREMOR)
    add_definitions(-DUSE_TREMOR=1)
endif()

option(XPLUS "Compile a XPLUS modification" FALSE)

# !!! FIXME: I currently force this, but you shouldn't _have_ to.
option(USE_SINGLE_THREAD "Use Single Threaded version" FALSE)
if(USE_SINGLE_THREAD)
 add_definitions(-DSINGLE_THREADED=1)
endif()


include_directories(
    .
    ${SERIOUS_TREE_ROOT}/Sources/External
    ${SERIOUS_TREE_ROOT}/Sources/External/sol2
    # the model headers the entities include as <Models/...> and <ModelsMP/...>
    ${SERIOUS_TREE_ROOT}/Sources/Entities/ModelHeaders
)

# The parts this configure builds. Nix builds each part in a derivation of its own,
# from only the files it needs; a part left out comes prebuilt from SE1_PREBUILT
# (its install prefix). ECC is given with -DECC=<path> the same way.
#   engine  libEngine, its safe-math half, libShaders and (PUC Lua) libse1lua51
#   game    each game's Entities and Game modules
#   exe     the SE1 executable
#   tools   MakeFONT, TEXConv and Depend
#   editors the wxWidgets editors (needs wxWidgets 3.2+ and assimp; skipped without
#           them unless SE1_EDITORS_REQUIRED)
#   tests   the unit test programs (Sources/Tests), for CTest; not installed
set(SE1_PARTS "engine;game;exe;tools;editors;tests" CACHE STRING "parts to build: engine;game;exe;tools;editors;tests")
set(SE1_PREBUILT "" CACHE PATH "install prefix of the parts not built here")
# ... and found where they are when a part runs: Nix's linker wrapper adds a linked
# library's directory itself on Linux and the BSDs, but not on macOS (install names).
# There the installed files get the search paths from CMake (install_name_tool):
# beside themselves, and the prebuilt parts' Bin/
if(APPLE)
  set(CMAKE_INSTALL_RPATH "@loader_path;@loader_path/../lib/se1")
  if(SE1_PREBUILT)
    list(APPEND CMAKE_INSTALL_RPATH "${SE1_PREBUILT}/${SE1_INSTALL_LIB}")
  endif()
endif()
option(SE1_EDITORS_REQUIRED "fail when the editors' libraries are missing" OFF)
foreach(_part engine game exe tools editors tests)
  string(TOUPPER "${_part}" _PART)
  if("${_part}" IN_LIST SE1_PARTS)
    set(SE1_PART_${_PART} TRUE)
  else()
    set(SE1_PART_${_PART} FALSE)
  endif()
endforeach()
# a prebuilt library from SE1_PREBUILT, under the name the targets link
function(se1_prebuilt_library NAME)
  add_library(${NAME} SHARED IMPORTED GLOBAL)
  if(MINGW)
    # a DLL is linked through its import library
    set_target_properties(${NAME} PROPERTIES
      IMPORTED_LOCATION "${SE1_PREBUILT}/Bin/${CMAKE_SHARED_LIBRARY_PREFIX}${NAME}${CMAKE_SHARED_LIBRARY_SUFFIX}"
      IMPORTED_IMPLIB "${SE1_PREBUILT}/lib/${CMAKE_IMPORT_LIBRARY_PREFIX}${NAME}${CMAKE_IMPORT_LIBRARY_SUFFIX}")
  else()
    set_target_properties(${NAME} PROPERTIES IMPORTED_LOCATION
      "${SE1_PREBUILT}/${SE1_INSTALL_LIB}/${CMAKE_SHARED_LIBRARY_PREFIX}${NAME}${CMAKE_SHARED_LIBRARY_SUFFIX}")
  endif()
endfunction()

# Lua: LuaJIT when it is available for this target, else the vendored PUC Lua
# 5.1.5. Both run the same Lua 5.1 language; only Engine/Script/Se1LuaBackend.cpp
# knows which one is built.
set(SE1_LUA "auto" CACHE STRING "Lua VM: auto (LuaJIT if found), luajit, lua51")
set(SE1_LUA_VM "")
set(SE1_LUA_LIBS "")
if(NOT SE1_LUA STREQUAL "lua51")
  find_package(PkgConfig QUIET)
  if(PKG_CONFIG_FOUND)
    pkg_check_modules(LUAJIT QUIET luajit)
  endif()
  if(LUAJIT_FOUND)
    set(SE1_LUA_VM "luajit")
    include_directories(${LUAJIT_INCLUDE_DIRS})
    set(SE1_LUA_LIBS ${LUAJIT_LINK_LIBRARIES})
    add_definitions(-DSE1_LUA_LUAJIT=1 -DSOL_LUAJIT=1)
  elseif(SE1_LUA STREQUAL "luajit")
    message(FATAL_ERROR "SE1_LUA=luajit but pkg-config finds no luajit")
  endif()
endif()
if(SE1_LUA_VM STREQUAL "")
  set(SE1_LUA_VM "lua51")
  set(_lua51 ${SERIOUS_TREE_ROOT}/Sources/External/lua51)
  if(SE1_PART_ENGINE)
  add_library(se1lua51 SHARED
    ${_lua51}/lapi.c ${_lua51}/lcode.c ${_lua51}/ldebug.c ${_lua51}/ldo.c ${_lua51}/ldump.c
    ${_lua51}/lfunc.c ${_lua51}/lgc.c ${_lua51}/llex.c ${_lua51}/lmem.c ${_lua51}/lobject.c
    ${_lua51}/lopcodes.c ${_lua51}/lparser.c ${_lua51}/lstate.c ${_lua51}/lstring.c
    ${_lua51}/ltable.c ${_lua51}/ltm.c ${_lua51}/lundump.c ${_lua51}/lvm.c ${_lua51}/lzio.c
    ${_lua51}/lauxlib.c ${_lua51}/lbaselib.c ${_lua51}/ldblib.c ${_lua51}/liolib.c
    ${_lua51}/lmathlib.c ${_lua51}/loslib.c ${_lua51}/ltablib.c ${_lua51}/lstrlib.c
    ${_lua51}/loadlib.c ${_lua51}/linit.c ${_lua51}/bit.c
  )
  set_target_properties(se1lua51 PROPERTIES LINKER_LANGUAGE C)
  if(NOT WIN32)
    target_compile_definitions(se1lua51 PRIVATE LUA_USE_POSIX)
    target_link_libraries(se1lua51 m)
  else()
    target_link_options(se1lua51 PRIVATE "-Wl,--export-all-symbols")
  endif()
  else()
    se1_prebuilt_library(se1lua51)
  endif()
  include_directories(BEFORE ${_lua51})
  set(SE1_LUA_LIBS se1lua51)
  add_definitions(-DSE1_LUA_PUC=1)
endif()
message(STATUS "SE1 Lua VM: ${SE1_LUA_VM}")
if(USE_TREMOR)
if(PANDORA)
    include_directories(/mnt/utmp/codeblocks/usr/include/tremor)
else()
    # !!!Do something here!
endif()
else()
    # the system's vorbisfile headers (the library itself is loaded at runtime)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(VORBISFILE REQUIRED vorbisfile)
    include_directories(${VORBISFILE_INCLUDE_DIRS})
endif()

# MP3 decoding (libmpg123, LGPL-2.1, from the system)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MPG123 REQUIRED libmpg123)
include_directories(${MPG123_INCLUDE_DIRS})

# Layered entity include roots. Every source uses ONE "Entities/..." prefix; each
# game's targets are given its layers highest-first, so a layer's header shadows the
# base and the base is the fallback. (Replaces the old single EntitiesMP/ symlink.)
#   none -> [base]            tfe -> [Sam1, base]         tse -> [Sam1/TSE, Sam1, base]
function(se1_entity_include_layers GAME OUT_VAR)
  set(_base "${SERIOUS_TREE_ROOT}/Sources/Entities")
  set(_root "${CMAKE_CURRENT_BINARY_DIR}/se1-include/${GAME}")
  set(_layers)
  if(GAME STREQUAL "tse")
    list(APPEND _layers "Sam1/TSE")
  endif()
  if(NOT GAME STREQUAL "none")
    list(APPEND _layers "Sam1")
  endif()
  list(APPEND _layers ".")   # base layer, searched last
  set(_dirs)
  set(_i 0)
  foreach(_l IN LISTS _layers)
    set(_d "${_root}/l${_i}")
    file(MAKE_DIRECTORY "${_d}")
    file(REMOVE "${_d}/Entities")
    if(_l STREQUAL ".")
      set(_target "${_base}")
    else()
      set(_target "${_base}/${_l}")
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} -E create_symlink
        "${_target}" "${_d}/Entities")
    list(APPEND _dirs "${_d}")
    math(EXPR _i "${_i}+1")
  endforeach()
  set(${OUT_VAR} "${_dirs}" PARENT_SCOPE)
endfunction()

include_directories(${SERIOUS_TREE_ROOT}/Sources/Game)
# The engine, executable and GameGUI are built once for the primary
# game, so they get that game's layers.
se1_entity_include_layers("${SERIOUS_GAME}" _se1_primary_ent_inc)
include_directories(BEFORE ${_se1_primary_ent_inc})

# We build ECC, then use it to generate C++ code for the game entities...
macro(add_parser_and_scanner _PARSER _SCANNER)
    # DEPENDS, not MAIN_DEPENDENCY: the latter is only a Makefile-generator ordering
    # hint and does not order the copy step below after bison runs.
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/${_SCANNER}.cpp"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${_SCANNER}.l"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND flex
        ARGS -o${_SCANNER}.cpp ${_SCANNER}.l
    )

    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/${_PARSER}.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/${_PARSER}.hpp"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${_PARSER}.y"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND bison
        ARGS -o${_PARSER}.cpp ${_PARSER}.y -d
    )

    # Depend on the .cpp (the command's primary output), not the .hpp: for a
    # multi-output custom command the Makefile generator turns every extra output
    # into a `touch_nocreate` stub, so depending on the .hpp runs a no-op and the
    # copy below then fails with a missing .hpp.
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/${_PARSER}.h"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${_PARSER}.cpp"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND ${CMAKE_COMMAND}
        ARGS -E copy ${_PARSER}.hpp ${_PARSER}.h
    )
endmacro()

# Build ECC from source if there wasn't a prebuilt-one specified on the command line.
#  Normally we build it here, but we might need a prebuilt, native binary if
#  we're cross-compiling the rest of the game.
if(NOT ECC)
    add_parser_and_scanner("Tools/Ecc/Parser" "Tools/Ecc/Scanner")
    add_executable(ecc Tools/Ecc/Main.cpp Tools/Ecc/Parser.cpp Tools/Ecc/Parser.h Tools/Ecc/Scanner.cpp)
    set(ECC "ecc")
endif()

macro(entity _NAME)
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}.h" "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}_tables.h"
        MAIN_DEPENDENCY "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}.es"
        DEPENDS ${ECC}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND ${ECC}
        ARGS "${_NAME}.es"
    )
    list(APPEND ENTITIES_CPP "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}.cpp")
    list(APPEND ENTITIES_H "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}.h")
    list(APPEND ENTITIES_H "${CMAKE_CURRENT_SOURCE_DIR}/${_NAME}_tables.h")
endmacro()

# Engine entity classes are game-agnostic: generate them once, before both
# per-game module passes, so a single set of custom commands is defined.
set(ENTITIES_CPP "")
set(ENTITIES_H "")
entity(Engine/Classes/BaseEvents)
entity(Engine/Classes/MovableBrushEntity)
entity(Engine/Classes/MovableEntity)
entity(Engine/Classes/MovableModelEntity)
entity(Engine/Classes/PlayerEntity)
set(ENGINE_ENTITIES_CPP ${ENTITIES_CPP})
set(ENGINE_ENTITIES_H ${ENTITIES_H})
# One shared target generates the engine entity classes exactly once; the two
# per-game parse targets depend on it instead of each listing the same custom
# command outputs (which would run ECC twice, concurrently, on one file).
add_custom_target(ParseEngineEntities DEPENDS ${ENGINE_ENTITIES_H})

# Game entity classes: generate EVERY layer's .es exactly once, up front. Each
# game's module then compiles the layer-resolved set (see se1_build_game_modules),
# so a shared class that exists in several layers is generated once per layer but
# never generated twice by two games (which would race ECC on the same output).
macro(gen_entity _REL)
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/${_REL}.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/${_REL}.h" "${CMAKE_CURRENT_SOURCE_DIR}/${_REL}_tables.h"
        MAIN_DEPENDENCY "${CMAKE_CURRENT_SOURCE_DIR}/${_REL}.es"
        DEPENDS ${ECC}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND ${ECC}
        ARGS "${_REL}.es"
    )
endmacro()
file(GLOB_RECURSE _se1_ent_es RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
     "${CMAKE_CURRENT_SOURCE_DIR}/Entities/*.es")
set(SE1_ALL_ENT_H "")
foreach(_rel IN LISTS _se1_ent_es)
    if(_rel MATCHES "(^|/)variants/")
        continue()
    endif()
    get_filename_component(_fn "${_rel}" NAME)
    if(_fn STREQUAL "GhostBusterRay.es")   # dead code (removed GhostBuster weapon)
        continue()
    endif()
    string(REGEX REPLACE "\\.es$" "" _rel "${_rel}")
    gen_entity("${_rel}")
    list(APPEND SE1_ALL_ENT_H "${CMAKE_CURRENT_SOURCE_DIR}/${_rel}.h"
                              "${CMAKE_CURRENT_SOURCE_DIR}/${_rel}_tables.h")
endforeach()
# A single target owns every generated entity header, so each .es is ECC'd once
# even though several games' modules compile from overlapping layers.
add_custom_target(ParseGameEntities DEPENDS ${SE1_ALL_ENT_H})

# Build one game's module set (Entities + Game) from its overlay source stack.
# Called once per game so a single configure emits both suffixes' modules; the
# executable then loads the set named by the resolved profile's module suffix.
function(se1_build_game_modules GAME)
  # Per-game identities.
  if(GAME STREQUAL "tse")
    set(INTERNAL_NAME "serioussamse")
    set(MP "TSE")
    set(ENT_DIR "Entities/Sam1/TSE")
  else()
    set(INTERNAL_NAME "serioussam")
    set(MP "TFE")
    set(ENT_DIR "Entities")
  endif()

  # PlayerWeapons.es is the canonical (classic) file. The XPLUS HD alternate is
  # parked in variants/ (glob-skipped) pending the full de-hardcoding.

  # This game's entity classes: the layer-resolved set (base <- Sam1 <- <GAME>).
  # Generation of each .es happened once above; here the module just compiles the
  # winning layer's generated sources.
  serious_overlay_sources("${SERIOUS_TREE_ROOT}/Sources/Entities" _se1_ent_stack "${GAME}")
  set(ENTITIES_CPP "")
  set(ENTITIES_H "")
  foreach(_f IN LISTS _se1_ent_stack)
    if(NOT _f MATCHES "\\.es$")
      continue()
    endif()
    get_filename_component(_fn "${_f}" NAME)
    if(_fn STREQUAL "GhostBusterRay.es")
      continue()
    endif()
    string(REGEX REPLACE "\\.es$" "" _base "${_f}")
    list(APPEND ENTITIES_CPP "${_base}.cpp")
    list(APPEND ENTITIES_H "${_base}.h" "${_base}_tables.h")
  endforeach()

add_custom_target(ParseEntities${MP})
add_dependencies(ParseEntities${MP} ParseGameEntities ParseEngineEntities)

set(ENTITIESMPLIB "Entities${MP}${DEBUGSUFFIX}")
set(GAMEMPLIB "Game${MP}${DEBUGSUFFIX}")
if(SE1_PART_GAME)
if(INTERNAL_NAME STREQUAL "serioussam")
 add_library(${ENTITIESMPLIB} SHARED
     ${ENTITIES_CPP}
     Entities/Common/Common.cpp
     Entities/Common/Debris.cpp
     Entities/Common/Particles.cpp
     Entities/Common/Stats.cpp
     Entities/Common/PathFinding.cpp
     Entities/Common/HUD.cpp
     Entities/Common/Ammo.cpp
     Entities/Common/Weapons.cpp
     Entities/Common/Projectiles.cpp
     Entities/Common/Hooks.cpp
     Entities/Common/DemoTest.cpp
     Entities/Common/WeaponData.cpp
 )
else()
 add_library(${ENTITIESMPLIB} SHARED
     ${ENTITIES_CPP}
     ${ENT_DIR}/Common/Common.cpp
  	 ${ENT_DIR}/Common/Particles.cpp
  	 ${ENT_DIR}/Common/EmanatingParticles.cpp
  	 ${ENT_DIR}/Common/PathFinding.cpp
  	 Entities/Common/HUD.cpp
  	 Entities/Common/Ammo.cpp
  	 Entities/Common/Weapons.cpp
  	 Entities/Common/Projectiles.cpp
  	 Entities/Common/Hooks.cpp
  	 Entities/Common/DemoTest.cpp
  	 Entities/Common/WeaponData.cpp
 )
endif()

if(MACOSX)
    target_link_libraries(${ENTITIESMPLIB} "-undefined dynamic_lookup")
endif()
if(MINGW)
    # (the entities call Lua through sol2 themselves)
    target_link_libraries(${ENTITIESMPLIB} Engine${DEBUGSUFFIX} ${SE1_LUA_LIBS})
endif()
add_dependencies(${ENTITIESMPLIB} ParseEntities${MP})

# Base game logic, shared by both games: formerly-divergent top-level files
# branch on the resolved game at runtime (or read per-game data), so there is no
# longer any per-game overlay source here.
set(GAME_BASE_SOURCES
    Game/Camera.cpp
    Game/CompMessage.cpp
    Game/CompModels.cpp
    Game/Computer.cpp
    Game/Console.cpp
    Game/Controls.cpp
    Game/Game.cpp
    Game/LCDDrawing.cpp
    Game/LoadingHook.cpp
    Game/Map.cpp
    Game/SessionProperties.cpp
    Game/WEDInterface.cpp
)
set(GAME_SOURCES ${GAME_BASE_SOURCES})
add_library(${GAMEMPLIB} SHARED
    ${GAME_SOURCES}
)
if(MACOSX)
    target_link_libraries(${GAMEMPLIB} "-undefined dynamic_lookup")
endif()
if(MINGW)
    # (the game reads the player's controls size from its entities)
    target_link_libraries(${GAMEMPLIB} Engine${DEBUGSUFFIX} ${ENTITIESMPLIB})
endif()
add_dependencies(${GAMEMPLIB} ParseEntities${MP})

  # Give this game's entity + game libs its own layer stack (highest first).
  se1_entity_include_layers("${GAME}" _se1_ent_inc)
  target_include_directories(${ENTITIESMPLIB} BEFORE PRIVATE ${_se1_ent_inc})
  target_include_directories(${GAMEMPLIB} BEFORE PRIVATE ${_se1_ent_inc})
  set(SE1_MODULE_LIBS "${SE1_MODULE_LIBS}" "${GAMEMPLIB}" "${ENTITIESMPLIB}" PARENT_SCOPE)
endif()  # SE1_PART_GAME

  # Expose this game's library names and accumulate the module set for install
  # (the primary pass runs last, so INTERNAL_NAME/MP match the executable).
  set(INTERNAL_NAME "${INTERNAL_NAME}" PARENT_SCOPE)
  set(MP "${MP}" PARENT_SCOPE)
  set(ENTITIESMPLIB "${ENTITIESMPLIB}" PARENT_SCOPE)
  set(GAMEMPLIB "${GAMEMPLIB}" PARENT_SCOPE)
endfunction()

# One configure emits BOTH module suffixes: the primary game (SERIOUS_GAME) is
# built last so its identity drives the engine, executable and install.
set(SE1_MODULE_LIBS "")
if(SERIOUS_GAME STREQUAL "tse")
    se1_build_game_modules("tfe")
else()
    se1_build_game_modules("tse")
endif()
se1_build_game_modules("${SERIOUS_GAME}")

set(SHADERSLIB "Shaders${DEBUGSUFFIX}")
if(NOT XPLUS AND SE1_PART_ENGINE)
add_library(${SHADERSLIB} SHARED
    Shaders/AddShader.cpp
    Shaders/AddShaderDS.cpp
    Shaders/BaseShader.cpp
    Shaders/BaseShaderDS.cpp
    Shaders/BaseTransparent.cpp
    Shaders/BaseTransparentDS.cpp
    Shaders/ColorShader.cpp
    Shaders/Common.cpp
    Shaders/DetailShader.cpp
    Shaders/DisplaceShader.cpp
    Shaders/InvisibleShader.cpp
    Shaders/MultiLayerShader.cpp
    Shaders/Reflection.cpp
    Shaders/ReflectionDS.cpp
    Shaders/ReftectionAndSpecular.cpp
    Shaders/ReftectionAndSpecularDS.cpp
    Shaders/Specular.cpp
    Shaders/SpecularDS.cpp
    Shaders/Translucent.cpp
)
if(MACOSX)
    target_link_libraries(${SHADERSLIB} "-undefined dynamic_lookup")
endif()
if(MINGW)
    # a DLL resolves its imports when it is linked
    target_link_libraries(${SHADERSLIB} Engine${DEBUGSUFFIX})
endif()
add_dependencies(${SHADERSLIB} ParseEngineEntities)
endif() # NOT XPLUS

set(ENGINELIB "Engine${DEBUGSUFFIX}")
if(SE1_PART_ENGINE)
add_parser_and_scanner("Engine/Base/Parser" "Engine/Base/Scanner")
# flex 2.7 names the buffer struct yy_c_buffer_state in a C scanner built as C++;
# ParsingSymbols.h declares it by its old name, yy_buffer_state (older flex ignores this)
set_source_files_properties(Engine/Base/Scanner.cpp PROPERTIES
  COMPILE_DEFINITIONS "YY_C_BUFFER_STATE_TAG=yy_buffer_state")
add_parser_and_scanner("Engine/Ska/smcPars" "Engine/Ska/smcScan")
endif()

if(NOT XPLUS)
if(NOT SE1_PART_ENGINE)
  se1_prebuilt_library(${ENGINELIB})
  # as the built engine passes SDL on to what links it (a DLL's users need it at link time)
  set_property(TARGET ${ENGINELIB} PROPERTY INTERFACE_LINK_LIBRARIES "${SDL2_LIBRARY}")
else()
if (USE_I386_NASM_ASM)
    add_custom_command(
        OUTPUT "SoundMixer386.o"
        MAIN_DEPENDENCY "${CMAKE_CURRENT_SOURCE_DIR}/Engine/Sound/SoundMixer386.asm"
        COMMAND nasm
        ARGS ${ASMFLAGS} -f ${ASMOBJFMT} -o SoundMixer386.o ${CMAKE_CURRENT_SOURCE_DIR}/Engine/Sound/SoundMixer386.asm
    )
    list(APPEND ADDITIONAL_ENGINE_SRCS SoundMixer386.o)
endif()

if(USE_SINGLE_THREAD)
 set(SYNCHRO_SRCS
    Engine/Base/NullSynchronization.cpp  # single threaded.
 )
else()
 set(SYNCHRO_SRCS
    Engine/Base/Unix/UnixSynchronization.cpp  # multithreaded Unix.
    #Engine/Base/SDL/SDLSynchronization.cpp
    #Engine/Base/SDL/SDLThreadLocalStorage.cpp  # multithreaded Unix.
 )
endif()


set(ENGINE_SAFEMATH_SRCS
    Engine/Brushes/Brush.cpp
    Engine/Brushes/BrushPolygon.cpp
    Engine/Brushes/BrushSector.cpp
    Engine/Entities/Entity.cpp
    Engine/Entities/EntityClass.cpp
    Engine/Entities/EntityCollision.cpp
    Engine/Entities/PlayerCharacter.cpp
    Engine/Terrain/TerrainMisc.cpp
    Engine/Terrain/TerrainRayCasting.cpp
    Engine/World/WorldCSG.cpp
    Engine/World/WorldRayCasting.cpp
    Engine/World/WorldCollision.cpp
    Engine/World/WorldCollisionGrid.cpp

    Engine/Math/Projection_Simple_DOUBLE.cpp
    Engine/Math/Geometry_DOUBLE.cpp
)
# (objects, built into the engine only: a static library's objects would also go to
# what links the engine, and a Windows exe can't take them)
add_library(engine_safemath OBJECT
    ${ENGINE_SAFEMATH_SRCS}
)
set_target_properties(engine_safemath PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(engine_safemath PRIVATE "-fno-unsafe-math-optimizations")
if(PANDORA)
    target_compile_options(engine_safemath PRIVATE "-mfpu=vfpv3")
endif()
add_dependencies(engine_safemath ParseEngineEntities)

# the portable libm gameplay math uses: musl's, built from source everywhere so it
# gives the same bits on every platform (Sources/External/musl-math/README.md)
set(_se1m ${SERIOUS_TREE_ROOT}/Sources/External/musl-math)
set(SE1M_SRCS
    ${_se1m}/sin.c ${_se1m}/cos.c ${_se1m}/tan.c ${_se1m}/asin.c ${_se1m}/acos.c
    ${_se1m}/atan.c ${_se1m}/atan2.c ${_se1m}/exp.c ${_se1m}/log.c ${_se1m}/pow.c
    ${_se1m}/__sin.c ${_se1m}/__cos.c ${_se1m}/__tan.c ${_se1m}/__rem_pio2.c
    ${_se1m}/__rem_pio2_large.c ${_se1m}/exp_data.c ${_se1m}/log_data.c ${_se1m}/pow_data.c
    ${_se1m}/__math_xflow.c ${_se1m}/__math_uflow.c ${_se1m}/__math_oflow.c
    ${_se1m}/__math_divzero.c ${_se1m}/__math_invalid.c
)
# (musl's own code, warnings and all)
set_source_files_properties(${SE1M_SRCS} PROPERTIES COMPILE_OPTIONS "-w")
# GCC 12 (Debian 12, what the Linux tarball builds with) refuses toml++'s always-inline
# virtual functions at -O3 ("function not considered for inlining"; 13 doesn't): the
# files that read TOML build at -O2 there
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13)
  set_source_files_properties(Engine/Game/Se1Config.cpp Tools/EditorKit/EdPrefs.cpp
    PROPERTIES COMPILE_OPTIONS "-O2")
endif()

set(ENGINE_SRCS
    ${ENGINE_ENTITIES_CPP}
    Engine/Engine.cpp
    Engine/Game/Se1GameInfo.cpp
    Engine/Game/Se1Startup.cpp
    Engine/Game/Se1Vfs.cpp
    Engine/Game/Se1Config.cpp
    Engine/Script/Se1Lua.cpp
    Engine/Script/Se1LuaBackend.cpp
    Engine/Base/Anim.cpp
    Engine/Base/CRC.cpp
    Engine/Base/CRCTable.cpp
    Engine/Base/Changeable.cpp
    Engine/Base/Console.cpp
    Engine/Base/Directory.cpp
    Engine/Base/ErrorReporting.cpp
    Engine/Base/FileName.cpp
    Engine/Base/Input.cpp
    Engine/Base/Lists.cpp
    Engine/Base/Memory.cpp
    Engine/Base/Profiling.cpp
    Engine/Base/ProgressHook.cpp
    Engine/Base/Protection.cpp
    Engine/Base/Relations.cpp
    Engine/Base/ReplaceFile.cpp
    Engine/Base/Serial.cpp
    Engine/Base/Shell.cpp
    Engine/Base/ShellTypes.cpp
    Engine/Base/Statistics.cpp
    Engine/Base/Stream.cpp
    Engine/Base/Timer.cpp
    Engine/Base/Translation.cpp
    Engine/Base/Unzip.cpp
    Engine/Base/Updateable.cpp
    Engine/Base/CTString.cpp
    Engine/Base/Scanner.cpp
    Engine/Base/Parser.cpp
    Engine/Base/Parser.h
    Engine/Base/Rumble.cpp
    Engine/Base/iconvlite.cpp
    Engine/Base/Unix/UnixFileSystem.cpp
    Engine/Base/Unix/UnixDynamicLoader.cpp
    Engine/Base/SDL/SDLTimer.cpp
    Engine/Base/SDL/SDLInput.cpp
    Engine/Base/SDL/SDLEvents.cpp
    ${SYNCHRO_SRCS}
    Engine/Brushes/BrushIO.cpp
    Engine/Brushes/BrushShadows.cpp
    Engine/Brushes/BrushTriangularize.cpp
    Engine/Brushes/BrushArchive.cpp
    Engine/Brushes/BrushImport.cpp
    Engine/Brushes/BrushMip.cpp
    Engine/Brushes/BrushExport.cpp
    Engine/Entities/NearestPolygon.cpp
    Engine/Entities/EntityProperties.cpp
    Engine/Entities/FieldBSPTesting.cpp
    Engine/Entities/EntityCopying.cpp
    Engine/Entities/LastPositions.cpp
    Engine/Math/Projection_Isometric.cpp
    Engine/Math/Object3D.cpp
    Engine/Math/Projection_Parallel.cpp
    Engine/Math/Projection_Perspective.cpp
    Engine/Math/Float.cpp
    Engine/Math/Object3D_CSG.cpp
    Engine/Math/Projection_Simple.cpp
    Engine/Math/Functions.cpp
    Engine/Math/ObjectSector.cpp
    Engine/Math/Placement.cpp
    Engine/Math/TextureMapping.cpp
    Engine/Math/Geometry.cpp
    Engine/Math/Projection.cpp
    Engine/Math/Object3D_IO.cpp
    Engine/Models/EditModel.cpp
    Engine/Models/Model.cpp
    Engine/Models/RenderModel_View.cpp
    Engine/Models/Normals.cpp
    Engine/Models/VertexGetting.cpp
    Engine/Models/RenderModel.cpp
    Engine/Models/MipMaker.cpp
    Engine/Models/ModelProfile.cpp
    Engine/Models/RenderModel_Mask.cpp
    Engine/Light/LayerMaker.cpp
    Engine/Light/LayerMixer.cpp
    Engine/Light/LightSource.cpp
    Engine/Graphics/Adapter.cpp
    Engine/Graphics/Raster.cpp
    Engine/Graphics/GfxLibrary.cpp
    Engine/Graphics/Benchmark.cpp
    Engine/Graphics/GfxProfile.cpp
    Engine/Graphics/Color.cpp
    Engine/Graphics/ShadowMap.cpp
    Engine/Graphics/DepthCheck.cpp
    Engine/Graphics/Texture.cpp
    Engine/Graphics/DisplayMode.cpp
    Engine/Graphics/Gfx_OpenGL.cpp
    Engine/Graphics/Gfx_OpenGL_Textures.cpp
    Engine/Graphics/TextureEffects.cpp
    Engine/Graphics/DrawPort.cpp
    Engine/Graphics/Gfx_wrapper.cpp
    Engine/Graphics/DrawPort_Particles.cpp
    Engine/Graphics/Graphics.cpp
    Engine/Graphics/ViewPort.cpp
    Engine/Graphics/DrawPort_RenderScene.cpp
    Engine/Graphics/ImageInfo.cpp
    Engine/Graphics/Fog.cpp
    Engine/Graphics/Font.cpp
    Engine/Graphics/Shader.cpp
    Engine/Graphics/Stereo.cpp
    Engine/Graphics/SDL/SDLOpenGL.cpp
    Engine/Graphics/SDL/SDLAdapter.cpp
    Engine/Network/ActionBuffer.cpp
    Engine/Network/NetworkMessage.cpp
    Engine/Network/Server.cpp
    Engine/Network/Buffer.cpp
    Engine/Network/NetworkProfile.cpp
    Engine/Network/SessionState.cpp
    Engine/Network/PlayerBuffer.cpp
    Engine/Network/MessageDispatcher.cpp
    Engine/Network/PlayerSource.cpp
    Engine/Network/Compression.cpp
    Engine/Network/Network.cpp
    Engine/Network/PlayerTarget.cpp
    Engine/Network/CPacket.cpp
    Engine/Network/ClientInterface.cpp
    Engine/Network/CommunicationInterface.cpp
    Engine/Network/Diff.cpp
    Engine/Terrain/ArrayHolder.cpp
    Engine/Terrain/Terrain.cpp
    Engine/Terrain/TerrainArchive.cpp
    Engine/Terrain/TerrainEditing.cpp
    Engine/Terrain/TerrainLayer.cpp
    Engine/Terrain/TerrainRender.cpp
    Engine/Terrain/TerrainTile.cpp
    Engine/Rendering/Render.cpp
    Engine/Rendering/RenderProfile.cpp
    Engine/Rendering/SelectOnRender.cpp
    Engine/Ska/AnimSet.cpp
    Engine/Ska/RMRender.cpp
    Engine/Ska/Skeleton.cpp
    Engine/Ska/ModelInstance.cpp
    Engine/Ska/StringTable.cpp
    Engine/Ska/Mesh.cpp
    Engine/Ska/RMRenderMask.cpp
    Engine/Ska/smcPars.cpp
    Engine/Ska/smcPars.h
    Engine/Ska/smcScan.cpp
    Engine/Sound/SoundDecoder.cpp
    Engine/Sound/SoundObject.cpp
    Engine/Sound/SoundLibrary.cpp
    Engine/Sound/SoundProfile.cpp
    Engine/Sound/SoundData.cpp
    Engine/Sound/Wave.cpp
    Engine/Sound/SoundMixer.cpp
    Engine/Templates/Stock_CAnimData.cpp
    Engine/Templates/Stock_CAnimSet.cpp
    Engine/Templates/Stock_CEntityClass.cpp
    Engine/Templates/Stock_CMesh.cpp
    Engine/Templates/Stock_CModelData.cpp
    Engine/Templates/Stock_CSkeleton.cpp
    Engine/Templates/Stock_CSoundData.cpp
    Engine/Templates/Stock_CTextureData.cpp
    Engine/Templates/Stock_CShader.cpp
    Engine/Templates/NameTable_CTFileName.cpp
    Engine/Templates/NameTable_CTranslationPair.cpp
    Engine/Templates/BSP.cpp
    Engine/World/PhysicsProfile.cpp
    Engine/World/World.cpp
    Engine/World/WorldEditingProfile.cpp
    Engine/World/WorldIO.cpp
    ${ADDITIONAL_ENGINE_SRCS}
    ${SE1M_SRCS}
)
add_library(${ENGINELIB} SHARED
     ${ENGINE_SRCS}
)
if(MACOSX)
    target_link_libraries(${ENGINELIB} "-undefined dynamic_lookup")
endif()
add_dependencies(${ENGINELIB} ParseEngineEntities)
target_link_libraries(${ENGINELIB} engine_safemath ${SE1_LUA_LIBS} ${MPG123_LINK_LIBRARIES})
if(FREEBSD)
target_link_libraries(${ENGINELIB} ${SDL2_LIBRARY})
target_link_libraries(${ENGINELIB} ${ZLIB_LIBRARIES})
endif()
if(MACOSX)
    target_link_libraries(${ENGINELIB} ${SDL2_LIBRARY})
target_link_libraries(${ENGINELIB} ${ZLIB_LIBRARIES})
endif()
if(PANDORA)
    target_link_libraries(${ENGINELIB} "rt")
endif()
if(RPI4)
    target_link_libraries(${ENGINELIB} "rt")
endif()
if(MINGW)
    target_link_libraries(${ENGINELIB} ${SDL2_LIBRARY} ${ZLIB_LIBRARIES} ws2_32 winmm pthread)
    # every symbol, as the other platforms' shared objects have them (a module uses
    # what it likes of the engine)
    target_link_options(${ENGINELIB} PRIVATE "-Wl,--export-all-symbols")
endif()
set_target_properties(${ENGINELIB} PROPERTIES ENABLE_EXPORTS ON LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
endif()  # SE1_PART_ENGINE

if(SE1_PART_EXE)
add_executable(SeriousSam
    #${ENGINE_SRCS}
    SeriousSam/LevelInfo.cpp
    SeriousSam/CmdLine.cpp
    SeriousSam/SeriousSam.cpp
    SeriousSam/Dedicated.cpp
    SeriousSam/VarList.cpp
    SeriousSam/Credits.cpp
    SeriousSam/GLSettings.cpp
    SeriousSam/LCDDrawing.cpp
    SeriousSam/SplashScreen.cpp
    SeriousSam/MainWindow.cpp
    SeriousSam/Menu.cpp
    SeriousSam/MenuGadgets.cpp
    SeriousSam/MenuPrinting.cpp
)
if(MINGW)
    # SDL's main: SDL2main gives Windows the entry point and calls SE1's main
    get_filename_component(_sdl2_libdir "${SDL2_LIBRARY}" DIRECTORY)
    target_link_libraries(SeriousSam mingw32 "${_sdl2_libdir}/libSDL2main.a")
endif()
target_link_libraries(SeriousSam ${ENGINELIB} ${SE1_LUA_LIBS})
add_dependencies(SeriousSam ParseEntities${MP})
# Make symbols in the main executable available to dynamic objects
set_target_properties(SeriousSam PROPERTIES ENABLE_EXPORTS ON)
target_compile_definitions(SeriousSam PRIVATE "SE1_BUILD_ID=\"${SE1_BUILD_ID}\"")
endif()  # SE1_PART_EXE
# !!! FIXME: this is an option because you have to recompile the entire engine twice.
# !!! FIXME:  If we can put the engine in a static library and not lose symbols,
# !!! FIXME:  that's a better plan and we can remove the toggle here.

option(BUILD_MAKEFONT "Compile the MakeFONT, too" TRUE)
if(NOT SE1_PART_TOOLS)
  set(BUILD_MAKEFONT FALSE)
endif()
if(BUILD_MAKEFONT)
    add_executable(MakeFONT Tools/MakeFONT/MakeFONT.cpp)
    target_link_libraries(MakeFONT ${ENGINELIB})
    add_dependencies(MakeFONT ParseEntities${MP})
    # Make symbols in the main executable available to dynamic objects
    set_target_properties(MakeFONT PROPERTIES ENABLE_EXPORTS ON)
endif()

option(BUILD_TEXConv "Compile the TEXConv, too" TRUE)
if(NOT SE1_PART_TOOLS)
  set(BUILD_TEXConv FALSE)
endif()
if(BUILD_TEXConv)
    add_executable(TEXConv Tools/TEXConv/TEXConv.cpp)
    target_link_libraries(TEXConv ${ENGINELIB})
    add_dependencies(TEXConv ParseEntities${MP})
    # Make symbols in the main executable available to dynamic objects
    set_target_properties(TEXConv PROPERTIES ENABLE_EXPORTS ON)
endif()

if(SE1_PART_TOOLS)
    add_executable(Depend Tools/Depend/UtilityDepend.cpp Tools/Depend/Dependency.cpp)
    target_link_libraries(Depend ${ENGINELIB})
    add_dependencies(Depend ParseEntities${MP})
    set_target_properties(Depend PROPERTIES ENABLE_EXPORTS ON)
endif()

# The unit tests (CTest label `unit`): se1-tests, doctest's test cases from every
# file in Sources/Tests. The Nix engine part runs them for its target (natively, or
# under qemu-user when only the CPU differs).
if(SE1_PART_TESTS)
    file(GLOB _se1_test_srcs ${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp)
    add_executable(se1-tests ${_se1_test_srcs})
    # (what the engine leaves to the executable, as SE1 links it)
    target_link_libraries(se1-tests ${ENGINELIB} ${SDL2_LIBRARY} ${ZLIB_LIBRARIES})
    if(UNIX AND NOT APPLE AND NOT MINGW)
        target_link_libraries(se1-tests m pthread ${CMAKE_DL_LIBS})
        set_target_properties(se1-tests PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
    endif()
    # installed to tests/ (Nix moves it to an output of its own), finding the engine
    # in the prefix's lib/se1. At link time: an install-time rewrite needs a
    # build-time search path to rewrite, which Nix's builds have none of
    set_target_properties(se1-tests PROPERTIES INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${SE1_INSTALL_LIB}")
    if(UNIX AND NOT MINGW)
        target_link_options(se1-tests PRIVATE "LINKER:-rpath,${CMAKE_INSTALL_PREFIX}/${SE1_INSTALL_LIB}")
    endif()
    install(TARGETS se1-tests RUNTIME DESTINATION "tests")
endif()

# The editors: wxWidgets 3.2 or newer (gl, aui, propgrid, stc, xrc) and assimp for the 3D
# model import. se1_wx is the toolkit as one target, from wxWidgets' own CMake
# package when it installed one, else from wx-config (FindwxWidgets).
if(SE1_PART_EDITORS)
  set(_wx_components gl aui propgrid stc xrc html xml core base)
  # (wx's own CMake package links OpenGL::GL and OpenGL::GLU without creating them)
  find_package(OpenGL QUIET)
  find_package(wxWidgets 3.2 CONFIG QUIET COMPONENTS ${_wx_components})
  if(wxWidgets_FOUND)
    add_library(se1_wx INTERFACE)
    foreach(_c ${_wx_components})
      target_link_libraries(se1_wx INTERFACE wx::${_c})
    endforeach()
  else()
    find_package(wxWidgets 3.2 QUIET COMPONENTS ${_wx_components})
    if(wxWidgets_FOUND)
      add_library(se1_wx INTERFACE)
      target_include_directories(se1_wx SYSTEM INTERFACE ${wxWidgets_INCLUDE_DIRS})
      target_compile_definitions(se1_wx INTERFACE ${wxWidgets_DEFINITIONS})
      target_compile_options(se1_wx INTERFACE ${wxWidgets_CXX_FLAGS})
      target_link_libraries(se1_wx INTERFACE ${wxWidgets_LIBRARIES})
    endif()
  endif()
  # wx's GL canvas header includes the system's GL/gl.h
  if(TARGET se1_wx AND NOT WIN32 AND NOT APPLE)
    find_path(SE1_GL_INCLUDE_DIR GL/gl.h)
    if(SE1_GL_INCLUDE_DIR)
      target_include_directories(se1_wx SYSTEM INTERFACE "${SE1_GL_INCLUDE_DIR}")
    else()
      message(STATUS "editors: no GL/gl.h")
      set(_wx_no_gl TRUE)
    endif()
  endif()
  find_package(assimp CONFIG QUIET)
  if(NOT TARGET se1_wx OR NOT assimp_FOUND OR _wx_no_gl)
    if(SE1_EDITORS_REQUIRED)
      message(FATAL_ERROR "editors: wxWidgets 3.2+ and assimp are required")
    endif()
    message(STATUS "editors: wxWidgets 3.2+ or assimp not found, not built")
    set(SE1_PART_EDITORS FALSE)
  endif()
endif()
if(SE1_PART_EDITORS)
  # what every editor links: the engine and its system libraries; NOINSTALL keeps it
  # out of the install
  function(se1_editor_link TARGET)
    cmake_parse_arguments(_ed "NOINSTALL" "" "" ${ARGN})
    target_link_libraries(${TARGET} ${ENGINELIB} se1_wx ${SDL2_LIBRARY} ${ZLIB_LIBRARIES})
    add_dependencies(${TARGET} ParseEntities${MP})
    set_target_properties(${TARGET} PROPERTIES ENABLE_EXPORTS ON)
    if(LINUX OR FREEBSD)
      set_target_properties(${TARGET} PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
      target_link_libraries(${TARGET} m dl pthread)
    endif()
    if(WIN32)
      set_target_properties(${TARGET} PROPERTIES WIN32_EXECUTABLE ON)
    endif()
    if(NOT _ed_NOINSTALL)
      set_property(GLOBAL APPEND PROPERTY SE1_EDITOR_TARGETS ${TARGET})
    endif()
  endfunction()
  # embeds files (XRC dialogs, PNG icons) in TARGET: SE1Embed_<NAME>() adds each
  # to wx's memory file system as "memory:<NAME>/<file name>" (cmake/se1_embed.cmake);
  # HELP <dir> adds an HTML help book's pages and images as "memory:<NAME>/help/<path>"
  function(se1_embed TARGET NAME)
    cmake_parse_arguments(_emb "" "HELP" "" ${ARGN})
    set(_files ${_emb_UNPARSED_ARGUMENTS})
    if(_emb_HELP)
      file(GLOB_RECURSE _help CONFIGURE_DEPENDS "${_emb_HELP}/*.hhp" "${_emb_HELP}/*.hhc" "${_emb_HELP}/*.hhk"
                                                "${_emb_HELP}/*.html" "${_emb_HELP}/*.jpg" "${_emb_HELP}/*.png")
      list(APPEND _files ${_help})
    endif()
    set(_out "${CMAKE_CURRENT_BINARY_DIR}/embed_${NAME}.cpp")
    add_custom_command(OUTPUT "${_out}"
      COMMAND ${CMAKE_COMMAND} "-DNAME=${NAME}" "-DOUT=${_out}" "-DFILES=${_files}" "-DHELP=${_emb_HELP}"
        -P "${SERIOUS_TREE_ROOT}/Sources/cmake/se1_embed.cmake"
      DEPENDS ${_files} "${SERIOUS_TREE_ROOT}/Sources/cmake/se1_embed.cmake" VERBATIM)
    target_sources(${TARGET} PRIVATE "${_out}")
  endfunction()

  # EditorKit (Tools/EditorKit): the application base, GL canvas, preferences and
  # helpers every editor shares
  add_library(EditorKit STATIC
    Tools/EditorKit/EdApp.cpp
    Tools/EditorKit/EdCanvas.cpp
    Tools/EditorKit/EdCommands.cpp
    Tools/EditorKit/EdDialog.cpp
    Tools/EditorKit/EdToolBar.cpp
    Tools/EditorKit/EdKeys.cpp
    Tools/EditorKit/EdOwnerDraw.cpp
    Tools/EditorKit/EdColoredButton.cpp
    Tools/EditorKit/EdCtrlEditBoolean.cpp
    Tools/EditorKit/EdSkyFloat.cpp
    Tools/EditorKit/EdTreeCtrl.cpp
    Tools/EditorKit/EdMfcWindow.cpp
    Tools/EditorKit/EdListCtrl.cpp
    Tools/EditorKit/EdPropertySheet.cpp
    Tools/EditorKit/EdDragDrop.cpp
    Tools/EditorKit/EdEngineInput.cpp
    Tools/EditorKit/EdHelp.cpp
    Tools/EditorKit/EdRecentFiles.cpp
    Tools/EditorKit/EdCtrl.cpp
    Tools/EditorKit/Ed3DImport.cpp
    Tools/EditorKit/EdContent.cpp
    Tools/EditorKit/EdPrefs.cpp
    Tools/EditorKit/EdUtil.cpp
    Tools/EditorKit/EdTextureView.cpp
    Tools/EditorKit/EdFileRequester.cpp
    Tools/EditorKit/EngineGui.cpp
  )
  se1_embed(EditorKit EngineGui "${SERIOUS_TREE_ROOT}/Sources/Tools/EditorKit/EngineGui.xrc")
  target_include_directories(EditorKit PUBLIC "${SERIOUS_TREE_ROOT}/Sources/Tools")
  target_link_libraries(EditorKit PUBLIC se1_wx ${ENGINELIB} PRIVATE assimp::assimp)
  target_compile_definitions(EditorKit PRIVATE "SE1_BUILD_ID=\"${SE1_BUILD_ID}\"")
  add_dependencies(EditorKit ParseEntities${MP})
  if(WIN32)
    # the common-controls manifest and wx's own resources
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/editors.rc" "#include \"wx/msw/wx.rc\"\n")
    set(SE1_EDITORS_RC "${CMAKE_CURRENT_BINARY_DIR}/editors.rc")
  endif()

  # EditorKit's own check: two GL canvases, rendered and read back (not installed)
  add_executable(EdKitTest Tools/EditorKit/EdKitTest.cpp ${SE1_EDITORS_RC})
  target_link_libraries(EdKitTest EditorKit)
  se1_editor_link(EdKitTest NOINSTALL)

  # the Modeler: model documents (.mdl from .scr scripts), their views and dialogs
  file(GLOB _modeler_png "${SERIOUS_TREE_ROOT}/Sources/Tools/Modeler/res/png/*.png")
  add_executable(Modeler
    Tools/Modeler/AnimComboBox.cpp
    Tools/Modeler/ChoosedColorButton.cpp
    Tools/Modeler/CtrlEditBoolean.cpp
    Tools/Modeler/DlgAutoMipModeling.cpp
    Tools/Modeler/DlgChooseAnim.cpp
    Tools/Modeler/DlgCreateReflectionTexture.cpp
    Tools/Modeler/DlgCreateSpecularTexture.cpp
    Tools/Modeler/DlgExportForSkinning.cpp
    Tools/Modeler/DlgInfoFrame.cpp
    Tools/Modeler/DlgInfoPgAnim.cpp
    Tools/Modeler/DlgInfoPgGlobal.cpp
    Tools/Modeler/DlgInfoPgMip.cpp
    Tools/Modeler/DlgInfoPgNone.cpp
    Tools/Modeler/DlgInfoPgPos.cpp
    Tools/Modeler/DlgInfoPgRendering.cpp
    Tools/Modeler/DlgInfoSheet.cpp
    Tools/Modeler/DlgMarkLinkedSurfaces.cpp
    Tools/Modeler/DlgMultiplyMapping.cpp
    Tools/Modeler/DlgNewProgress.cpp
    Tools/Modeler/DlgPgCollision.cpp
    Tools/Modeler/DlgPgInfoAttachingPlacement.cpp
    Tools/Modeler/DlgPgInfoAttachingSound.cpp
    Tools/Modeler/DlgPleaseWait.cpp
    Tools/Modeler/DlgPreferences.cpp
    Tools/Modeler/LinkedSurfaceList.cpp
    Tools/Modeler/MainFrm.cpp
    Tools/Modeler/Modeler.cpp
    Tools/Modeler/ModelerDoc.cpp
    Tools/Modeler/ModelerView.cpp
    Tools/Modeler/PaletteButton.cpp
    Tools/Modeler/PaletteDialog.cpp
    Tools/Modeler/PatchPalette.cpp
    Tools/Modeler/PatchPaletteButton.cpp
    Tools/Modeler/ScriptDoc.cpp
    Tools/Modeler/ScriptView.cpp
    Tools/Modeler/StainsComboBox.cpp
    Tools/Modeler/TextureComboBox.cpp
    ${SE1_EDITORS_RC})
  target_include_directories(Modeler PRIVATE "${SERIOUS_TREE_ROOT}/Sources/Tools/Modeler")
  target_link_libraries(Modeler EditorKit)
  se1_editor_link(Modeler)
  se1_embed(Modeler Modeler "${SERIOUS_TREE_ROOT}/Sources/Tools/Modeler/Modeler.xrc" ${_modeler_png})

  # SeriousSkaStudio: SKA model instances (.smc), their meshes, skeletons and
  # animations, converted from the ASCII files its own parser reads
  add_parser_and_scanner("Tools/SeriousSkaStudio/Parser" "Tools/SeriousSkaStudio/Scanner")
  file(GLOB _ska_png "${SERIOUS_TREE_ROOT}/Sources/Tools/SeriousSkaStudio/res/png/*.png")
  add_executable(SeriousSkaStudio
    Tools/SeriousSkaStudio/CheckBox.cpp
    Tools/SeriousSkaStudio/ColoredButton.cpp
    Tools/SeriousSkaStudio/DlgBarTreeView.cpp
    Tools/SeriousSkaStudio/DlgClient.cpp
    Tools/SeriousSkaStudio/DropDown.cpp
    Tools/SeriousSkaStudio/MainFrm.cpp
    Tools/SeriousSkaStudio/ModelTreeCtrl.cpp
    Tools/SeriousSkaStudio/SeriousSkaStudio.cpp
    Tools/SeriousSkaStudio/SeriousSkaStudioDoc.cpp
    Tools/SeriousSkaStudio/SeriousSkaStudioView.cpp
    Tools/SeriousSkaStudio/TexView.cpp
    Tools/SeriousSkaStudio/TextBox.cpp
    Tools/SeriousSkaStudio/Parser.cpp
    Tools/SeriousSkaStudio/Parser.h
    Tools/SeriousSkaStudio/Scanner.cpp
    ${SE1_EDITORS_RC})
  target_include_directories(SeriousSkaStudio PRIVATE "${SERIOUS_TREE_ROOT}/Sources/Tools/SeriousSkaStudio")
  target_link_libraries(SeriousSkaStudio EditorKit)
  se1_editor_link(SeriousSkaStudio)
  se1_embed(SeriousSkaStudio SeriousSkaStudio "${SERIOUS_TREE_ROOT}/Sources/Tools/SeriousSkaStudio/SeriousSkaStudio.xrc" ${_ska_png})

  # WorldEditor (with GameGUI's dialogs built in)
  file(GLOB _we_png "${SERIOUS_TREE_ROOT}/Sources/Tools/WorldEditor/res/png/*.png"
                    "${SERIOUS_TREE_ROOT}/Sources/Tools/GameGUIMP/res/png/*.png")
  add_executable(WorldEditor
    Tools/WorldEditor/ActiveTextureWnd.cpp
    Tools/WorldEditor/BrowseWindow.cpp
    Tools/WorldEditor/Browser.cpp
    Tools/WorldEditor/BrushPaletteWnd.cpp
    Tools/WorldEditor/CSGDesitnationCombo.cpp
    Tools/WorldEditor/ChildFrm.cpp
    Tools/WorldEditor/ColorPaletteWnd.cpp
    Tools/WorldEditor/ColoredButton.cpp
    Tools/WorldEditor/CtlTipOfTheDayText.cpp
    Tools/WorldEditor/CtrlAxisRadio.cpp
    Tools/WorldEditor/CtrlBrowseFile.cpp
    Tools/WorldEditor/CtrlEditBoolean.cpp
    Tools/WorldEditor/CtrlEditFlags.cpp
    Tools/WorldEditor/CtrlEditFloat.cpp
    Tools/WorldEditor/CtrlEditString.cpp
    Tools/WorldEditor/CtrlEnumCombo.cpp
    Tools/WorldEditor/CustomComboWnd.cpp
    Tools/WorldEditor/DlgAllignVertices.cpp
    Tools/WorldEditor/DlgAutTexturize.cpp
    Tools/WorldEditor/DlgAutoDeltaCSG.cpp
    Tools/WorldEditor/DlgBrowseByClass.cpp
    Tools/WorldEditor/DlgComment.cpp
    Tools/WorldEditor/DlgCreateVirtualDirectory.cpp
    Tools/WorldEditor/DlgDisplaceMapSize.cpp
    Tools/WorldEditor/DlgEditFloat.cpp
    Tools/WorldEditor/DlgEditTerrainBrush.cpp
    Tools/WorldEditor/DlgEditTerrainLayer.cpp
    Tools/WorldEditor/DlgFilterPolygonSelection.cpp
    Tools/WorldEditor/DlgFilterVertexSelection.cpp
    Tools/WorldEditor/DlgGenerateFBM.cpp
    Tools/WorldEditor/DlgLightAnimationEditor.cpp
    Tools/WorldEditor/DlgLinkTree.cpp
    Tools/WorldEditor/DlgMirrorAndStretch.cpp
    Tools/WorldEditor/DlgPgGlobal.cpp
    Tools/WorldEditor/DlgPgPolygon.cpp
    Tools/WorldEditor/DlgPgPosition.cpp
    Tools/WorldEditor/DlgPgPrimitive.cpp
    Tools/WorldEditor/DlgPgRenderingStatistics.cpp
    Tools/WorldEditor/DlgPgSector.cpp
    Tools/WorldEditor/DlgPgShadow.cpp
    Tools/WorldEditor/DlgPgTerrain.cpp
    Tools/WorldEditor/DlgPgTexture.cpp
    Tools/WorldEditor/DlgPreferences.cpp
    Tools/WorldEditor/DlgProgress.cpp
    Tools/WorldEditor/DlgRenderingPreferences.cpp
    Tools/WorldEditor/DlgSelectByName.cpp
    Tools/WorldEditor/DlgSnapVertex.cpp
    Tools/WorldEditor/DlgStretchChildOffset.cpp
    Tools/WorldEditor/DlgTEOperationSettings.cpp
    Tools/WorldEditor/DlgTerrainProperties.cpp
    Tools/WorldEditor/DlgTipOfTheDay.cpp
    Tools/WorldEditor/DlgTreeShortcuts.cpp
    Tools/WorldEditor/DlgWorldSettings.cpp
    Tools/WorldEditor/EditMipSwitchDistance.cpp
    Tools/WorldEditor/EntitySelectionListBox.cpp
    Tools/WorldEditor/InfoFrame.cpp
    Tools/WorldEditor/InfoSheet.cpp
    Tools/WorldEditor/MainFrm.cpp
    Tools/WorldEditor/PrimitiveHistoryCombo.cpp
    Tools/WorldEditor/PropertyComboBar.cpp
    Tools/WorldEditor/PropertyComboBox.cpp
    Tools/WorldEditor/TerrainEditing.cpp
    Tools/WorldEditor/TerrainInterface.cpp
    Tools/WorldEditor/ToolTipWnd.cpp
    Tools/WorldEditor/TriangularisationCombo.cpp
    Tools/WorldEditor/ViewSplitter.cpp
    Tools/WorldEditor/ViewTexture.cpp
    Tools/WorldEditor/Viewers.cpp
    Tools/WorldEditor/VirtualTreeCtrl.cpp
    Tools/WorldEditor/VirtualTreeNode.cpp
    Tools/WorldEditor/WndAnimationFrames.cpp
    Tools/WorldEditor/WndDisplayTexture.cpp
    Tools/WorldEditor/WndTerrainTilePalette.cpp
    Tools/WorldEditor/WndTestAnimation.cpp
    Tools/WorldEditor/WorldEditor.cpp
    Tools/WorldEditor/WorldEditorDoc.cpp
    Tools/WorldEditor/WorldEditorView.cpp
    Tools/GameGUIMP/ActionsListControl.cpp
    Tools/GameGUIMP/AxisListCtrl.cpp
    Tools/GameGUIMP/ConsoleSymbolsCombo.cpp
    Tools/GameGUIMP/DlgAudioQuality.cpp
    Tools/GameGUIMP/DlgConsole.cpp
    Tools/GameGUIMP/DlgEditButtonAction.cpp
    Tools/GameGUIMP/DlgPlayerAppearance.cpp
    Tools/GameGUIMP/DlgPlayerControls.cpp
    Tools/GameGUIMP/DlgPlayerSettings.cpp
    Tools/GameGUIMP/DlgRenameControls.cpp
    Tools/GameGUIMP/DlgSelectPlayer.cpp
    Tools/GameGUIMP/DlgVideoQuality.cpp
    Tools/GameGUIMP/EditConsole.cpp
    Tools/GameGUIMP/GameGUI.cpp
    Tools/GameGUIMP/LocalPlayersList.cpp
    Tools/GameGUIMP/PressKeyEditControl.cpp
    ${SE1_EDITORS_RC})
  target_include_directories(WorldEditor PRIVATE "${SERIOUS_TREE_ROOT}/Sources/Tools/WorldEditor"
                                                 "${SERIOUS_TREE_ROOT}/Sources/Tools/GameGUIMP")
  target_link_libraries(WorldEditor EditorKit)
  se1_editor_link(WorldEditor)
  se1_embed(WorldEditor WorldEditor "${SERIOUS_TREE_ROOT}/Sources/Tools/WorldEditor/WorldEditor.xrc"
            "${SERIOUS_TREE_ROOT}/Sources/Tools/GameGUIMP/GameGUI.xrc" ${_we_png}
            HELP "${SERIOUS_TREE_ROOT}/Sources/Tools/WorldEditor/hlp")

  add_executable(RCon Tools/RCon/RCon.cpp ${SE1_EDITORS_RC})
  target_link_libraries(RCon EditorKit)
  se1_editor_link(RCon)
  se1_embed(RCon RCon "${SERIOUS_TREE_ROOT}/Sources/Tools/RCon/RCon.xrc")

  # se1-editors: the window that starts an editor (the editor AppImage's default);
  # plain wxWidgets, no engine
  add_executable(se1-editors Tools/EditorPicker/EditorPicker.cpp)
  target_link_libraries(se1-editors se1_wx)
  target_compile_definitions(se1-editors PRIVATE SE1_BUILD_ID="${SE1_BUILD_ID}")
  if(WIN32)
    set_target_properties(se1-editors PROPERTIES WIN32_EXECUTABLE ON)
  endif()
  set_property(GLOBAL APPEND PROPERTY SE1_EDITOR_TARGETS se1-editors)
endif()

if(MACOSX AND TARGET SeriousSam)
    target_link_libraries(SeriousSam ${ZLIB_LIBRARIES})
    target_link_libraries(SeriousSam ${SDL2_LIBRARY})
    
endif()

if(LINUX)
  if(TARGET SeriousSam)
    set_target_properties(SeriousSam PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
    target_link_libraries(SeriousSam "m")
    target_link_libraries(SeriousSam "dl")
    target_link_libraries(SeriousSam "pthread")
    target_link_libraries(SeriousSam ${SDL2_LIBRARY})
    target_link_libraries(SeriousSam ${ZLIB_LIBRARIES})
  endif()
    if(BUILD_MAKEFONT)
        set_target_properties(MakeFONT PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
        target_link_libraries(MakeFONT "m")
        target_link_libraries(MakeFONT "dl")
        target_link_libraries(MakeFONT "pthread")
	    target_link_libraries(MakeFONT ${SDL2_LIBRARY})
        target_link_libraries(MakeFONT ${ZLIB_LIBRARIES})
    endif()
    if(BUILD_TEXConv)
        set_target_properties(TEXConv PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
        target_link_libraries(TEXConv "m")
        target_link_libraries(TEXConv "dl")
        target_link_libraries(TEXConv "pthread")
	    target_link_libraries(TEXConv ${SDL2_LIBRARY})
        target_link_libraries(TEXConv ${ZLIB_LIBRARIES})
    endif()
    if(TARGET Depend)
        set_target_properties(Depend PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
        target_link_libraries(Depend m dl pthread ${SDL2_LIBRARY} ${ZLIB_LIBRARIES})
    endif()
endif()

if(FREEBSD AND TARGET SeriousSam)
    set_target_properties(SeriousSam PROPERTIES LINK_FLAGS "-Wl,${RPATH_SETTINGS}")
    target_link_libraries(SeriousSam "m")
    target_link_libraries(SeriousSam "pthread")
    target_link_libraries(SeriousSam ${SDL2_LIBRARY})
    target_link_libraries(SeriousSam ${ZLIB_LIBRARIES})
endif()

# Output names
foreach(_t SeriousSam MakeFONT TEXConv)
  if(TARGET ${_t})
    if(_t STREQUAL "SeriousSam")
      set_target_properties(SeriousSam PROPERTIES OUTPUT_NAME "SE1")
    endif()
  endif()
endforeach()
endif() # NOT XPLUS

# Install: the programs into bin/, the engine and its modules into lib/se1/ (or
# everything into Bin/ on Windows), the layout SE1 runs from. An XPLUS build installs
# only its modules, into Mods/XPLUS/Bin.
set(_se1_install "")
get_property(SE1_EDITOR_TARGETS GLOBAL PROPERTY SE1_EDITOR_TARGETS)
foreach(_t SeriousSam MakeFONT TEXConv Depend ${SE1_EDITOR_TARGETS} ${ENGINELIB} ${SHADERSLIB} se1lua51 ${SE1_MODULE_LIBS})
  if(TARGET ${_t})
    get_target_property(_imported ${_t} IMPORTED)
    if(NOT _imported)
      list(APPEND _se1_install ${_t})
    endif()
  endif()
endforeach()
if(XPLUS)
  install(TARGETS ${SE1_MODULE_LIBS} LIBRARY DESTINATION "Mods/XPLUS/Bin")
elseif(_se1_install)
  install(TARGETS ${_se1_install} RUNTIME DESTINATION "${SE1_INSTALL_BIN}"
    LIBRARY DESTINATION "${SE1_INSTALL_LIB}" ARCHIVE DESTINATION "lib")
endif()

# Tests (tools/tests/): `ctest` runs them all, `ctest -L lint` one label, and
# `ctest -LE data` everything that needs no installed game. Labels:
#   lint    the shipped scripts and data, no build needed
#   source  the generated entity tables
#   binary  SE1's self-check flags
#   unit    the unit test programs (Sources/Tests), on every target that can run them
#   editors each editor's --version and --self-test (on a private Xvfb)
#   data    smoke, demo and save runs against the installed games (skipped without
#           SE1_TFE_DATA / SE1_TSE_DATA)
set(_se1_tests "${SERIOUS_TREE_ROOT}/tools/tests")
function(se1_test NAME LABEL)
  add_test(NAME ${NAME} COMMAND bash ${ARGN})
  set(_env "SE1_ROOT=${SERIOUS_TREE_ROOT}" "SE1_TABLES_ROOT=${SERIOUS_TREE_ROOT}")
  if(TARGET SeriousSam)
    list(APPEND _env "SE1=$<TARGET_FILE:SeriousSam>" "SE1_LIBDIR=$<TARGET_FILE_DIR:${ENGINELIB}>")
  endif()
  set_tests_properties(${NAME} PROPERTIES LABELS ${LABEL} SKIP_RETURN_CODE 77 ENVIRONMENT "${_env}")
endfunction()
se1_test(lua-lint lint ${_se1_tests}/lua-lint.sh)
se1_test(ui-data lint ${_se1_tests}/ui-data.sh)
se1_test(no-game-names lint ${_se1_tests}/no-game-names.sh)
se1_test(include-case lint ${_se1_tests}/include-case.sh)
se1_test(rnd-order lint ${_se1_tests}/rnd-order.sh)
if(SE1_PART_GAME)
  se1_test(golden-ids source ${_se1_tests}/golden-ids.sh)
endif()
# each TEST_CASE("...") in Sources/Tests is its own CTest test, read from the
# sources (nothing runs at build time, so cross builds register them too)
if(TARGET se1-tests)
  # (the tests run with only the engine's directory on their library path, so SDL2's
  # comes along when it is not the system's: the engine links it by absolute path)
  if(SE1_SDL2_LIBDIR)
    set(_se1_test_ld "$<TARGET_FILE_DIR:${ENGINELIB}>:${SE1_SDL2_LIBDIR}")
  else()
    set(_se1_test_ld "$<TARGET_FILE_DIR:${ENGINELIB}>")
  endif()
  foreach(_src IN LISTS _se1_test_srcs)
    file(STRINGS ${_src} _cases REGEX "^TEST_CASE\\(\"[^\"]+\"")
    foreach(_case IN LISTS _cases)
      string(REGEX REPLACE "^TEST_CASE\\(\"([^\"]+)\".*" "\\1" _name "${_case}")
      # (a CTest name of plain characters; doctest gets the exact case name)
      string(REGEX REPLACE "[^A-Za-z0-9_]+" "-" _slug "${_name}")
      add_test(NAME "unit-${_slug}" COMMAND se1-tests "--test-case=${_name}" --no-intro)
      set_tests_properties("unit-${_slug}" PROPERTIES LABELS unit
        ENVIRONMENT "LD_LIBRARY_PATH=${_se1_test_ld}")
    endforeach()
  endforeach()
endif()
if(TARGET SeriousSam AND TARGET ${ENGINELIB})
  foreach(_g tfe tse)
    se1_test(print-game-info-${_g} binary ${_se1_tests}/selfcheck.sh --game ${_g} --print-game-info)
    se1_test(list-content-${_g} binary ${_se1_tests}/selfcheck.sh --game ${_g} --list-content)
    se1_test(check-data-${_g} binary ${_se1_tests}/selfcheck.sh --game ${_g} --check-data)
  endforeach()
  se1_test(dump-config binary ${_se1_tests}/selfcheck.sh --dump-config)
  se1_test(lua-selftest binary ${_se1_tests}/selfcheck.sh --lua-selftest)
  se1_test(render-selftest binary ${_se1_tests}/render-selftest.sh)
  se1_test(startup binary ${_se1_tests}/startup.sh)
  if(TARGET Depend)
    se1_test(depend binary ${_se1_tests}/depend.sh $<TARGET_FILE:Depend>)
  endif()
  # each editor starts, renders its views on a private Xvfb and quits
  foreach(_ed EdKitTest RCon se1-editors)
    if(TARGET ${_ed})
      se1_test(editor-${_ed} editors ${_se1_tests}/editors.sh $<TARGET_FILE:${_ed}>)
    endif()
  endforeach()
  # the Modeler on each game's content: a model from a LightWave object, saved and loaded
  if(TARGET Modeler)
    foreach(_g tfe tse)
      se1_test(editor-Modeler-${_g} data ${_se1_tests}/modeler.sh $<TARGET_FILE:Modeler> ${_g})
    endforeach()
    # and on Croteam's tutorial model: frames, mips and DEFINE_MAPPING
    foreach(_g tfe tse)
      se1_test(editor-Modeler-headman-${_g} data ${_se1_tests}/headman.sh $<TARGET_FILE:Modeler> ${_g})
    endforeach()
  endif()
  # the WorldEditor on each game's first level: rendered, played, saved and loaded
  if(TARGET WorldEditor)
    foreach(_g tfe tse)
      se1_test(editor-WorldEditor-${_g} data ${_se1_tests}/worldeditor.sh $<TARGET_FILE:WorldEditor> ${_g})
    endforeach()
  endif()
  # SeriousSkaStudio on TSE's SKA models: one opened, saved and parsed again
  if(TARGET SeriousSkaStudio)
    se1_test(editor-SeriousSkaStudio-tse data ${_se1_tests}/skastudio.sh $<TARGET_FILE:SeriousSkaStudio>)
  endif()
  # EditorKit on each game's content: the file requester's tree, the texture dialogs
  if(TARGET EdKitTest)
    foreach(_g tfe tse)
      se1_test(editor-EdKitTest-${_g} data ${_se1_tests}/editors.sh $<TARGET_FILE:EdKitTest> ${_g})
    endforeach()
  endif()
  se1_test(dump-config-bogus binary ${_se1_tests}/dump-config-bogus.sh)
  se1_test(ui-presets binary ${_se1_tests}/ui-presets.sh)
  # the data runs one at a time: each starts the game on a private X server
  foreach(_g tfe tse)
    se1_test(smoke-${_g} data ${_se1_tests}/smoke.sh ${_g})
    se1_test(save-${_g} data ${_se1_tests}/save.sh ${CMAKE_BINARY_DIR} ${_g})
    se1_test(demo-${_g} data ${_se1_tests}/smoke.sh ${_g} se1-${_g})
    set_tests_properties(smoke-${_g} save-${_g} demo-${_g} PROPERTIES RUN_SERIAL TRUE)
  endforeach()
endif()

# end of CMakeLists.txt ...
