# $NetBSD$
# Master copy: packaging/netbsd in the SE1 repository. Before use: `make makesum`.

DISTNAME=	SE1-@VERSION@
PKGNAME=	se1-@VERSION@
CATEGORIES=	games
MASTER_SITES=	${MASTER_SITE_GITHUB:=monyarm/}
GITHUB_PROJECT=	SE1
GITHUB_TAG=	v${PKGVERSION_NOREV}

MAINTAINER=	pkgsrc-users@NetBSD.org
HOMEPAGE=	https://github.com/monyarm/SE1
COMMENT=	Serious Engine 1 for Serious Sam Classic and its mods
LICENSE=	gnu-gpl-v2

USE_LANGUAGES=		c c++
USE_CXX_FEATURES=	c++17
USE_TOOLS+=		bash bison flex pkg-config

CMAKE_CONFIGURE_ARGS+=	-DLOCAL_INSTALL=ON -DSE1_NATIVE_CPU=OFF

# the files install.sh put there (the game profiles change between versions)
GENERATE_PLIST+=	cd ${DESTDIR}${PREFIX} && ${FIND} bin lib/se1 share/applications \
			share/doc/se1 share/icons share/licenses/se1 share/metainfo \
			share/se1 \( -type f -o -type l \) | ${SORT};

do-install:
	${TOOLS_PATH.bash} ${WRKSRC}/packaging/install.sh ${WRKSRC}/${CMAKE_BUILD_DIR} \
		${DESTDIR} ${PREFIX} ${PKGVERSION_NOREV}

.include "options.mk"
.include "../../devel/cmake/build.mk"
.include "../../audio/libvorbis/buildlink3.mk"
.include "../../audio/mpg123/buildlink3.mk"
.include "../../devel/SDL2/buildlink3.mk"
.include "../../lang/LuaJIT2/buildlink3.mk"
.include "../../mk/bsd.pkg.mk"
