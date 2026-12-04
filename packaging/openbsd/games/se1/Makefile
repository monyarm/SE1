# Master copy: packaging/openbsd in the SE1 repository. Before use: `make makesum`,
# `make update-plist`, and WANTLIB from `make port-lib-depends-check`.
V =		@VERSION@
COMMENT =	Serious Engine 1 for Serious Sam Classic and its mods
DIST_TUPLE =	github monyarm SE1 v${V} .
PKGNAME =	se1-${V}
CATEGORIES =	games
HOMEPAGE =	https://github.com/monyarm/SE1

# GPLv2
PERMIT_PACKAGE =	Yes

MODULES =	devel/cmake
COMPILER =	base-clang ports-gcc

BUILD_DEPENDS =	devel/bison \
		shells/bash
LIB_DEPENDS =	audio/libvorbis \
		audio/mpg123 \
		devel/sdl2 \
		graphics/assimp \
		lang/luajit \
		x11/wxWidgets

CONFIGURE_ARGS =	-DLOCAL_INSTALL=ON -DSE1_NATIVE_CPU=OFF

do-install:
	${LOCALBASE}/bin/bash ${WRKSRC}/packaging/install.sh ${WRKBUILD} \
		${DESTDIR} ${PREFIX} ${V}

.include <bsd.port.mk>
