# Master copy: packaging/freebsd in the SE1 repository.
PORTNAME=	se1
DISTVERSIONPREFIX=	v
DISTVERSION=	@VERSION@
CATEGORIES=	games

MAINTAINER=	ports@FreeBSD.org
COMMENT=	Serious Engine 1 for Serious Sam Classic and its mods
WWW=		https://github.com/monyarm/SE1

LICENSE=	GPLv2

BUILD_DEPENDS=	bash:shells/bash
LIB_DEPENDS=	libluajit-5.1.so:lang/luajit \
		libmpg123.so:audio/mpg123 \
		libvorbisfile.so:audio/libvorbis

USES=		bison cmake pkgconfig sdl
USE_GITHUB=	yes
GH_ACCOUNT=	monyarm
GH_PROJECT=	SE1
USE_SDL=	sdl2

CMAKE_ARGS=	-DLOCAL_INSTALL=ON -DSE1_NATIVE_CPU=OFF

OPTIONS_DEFINE=		EDITORS
OPTIONS_DEFAULT=	EDITORS
EDITORS_DESC=		WorldEditor, Modeler, SeriousSkaStudio and RCon (wxWidgets)
EDITORS_USES=		gl
EDITORS_USE=		GL=gl WX=3.2
EDITORS_LIB_DEPENDS=	libassimp.so:multimedia/assimp
EDITORS_CMAKE_ON=	-DSE1_EDITORS_REQUIRED=ON -DwxWidgets_CONFIG_EXECUTABLE=${WX_CONFIG}
EDITORS_CMAKE_OFF=	-DCMAKE_DISABLE_FIND_PACKAGE_wxWidgets=ON

do-install:
	${LOCALBASE}/bin/bash ${WRKSRC}/packaging/install.sh ${BUILD_WRKSRC} \
		${STAGEDIR} ${PREFIX} ${DISTVERSION}

# the files install.sh put there (the game profiles change between versions)
post-install:
	cd ${STAGEDIR}${PREFIX} && ${FIND} bin lib/se1 share/applications share/doc/se1 \
		share/icons share/licenses/se1 share/metainfo share/se1 \
		\( -type f -o -type l \) | ${SORT} >> ${TMPPLIST}

.include <bsd.port.mk>
