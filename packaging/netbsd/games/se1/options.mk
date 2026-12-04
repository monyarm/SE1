# $NetBSD$

PKG_OPTIONS_VAR=	PKG_OPTIONS.se1
PKG_SUPPORTED_OPTIONS=	editors
PKG_SUGGESTED_OPTIONS=	editors

.include "../../mk/bsd.options.mk"

.if !empty(PKG_OPTIONS:Meditors)
CMAKE_CONFIGURE_ARGS+=	-DSE1_EDITORS_REQUIRED=ON
.include "../../graphics/assimp/buildlink3.mk"
.include "../../x11/wxGTK32/buildlink3.mk"
.else
CMAKE_CONFIGURE_ARGS+=	-DCMAKE_DISABLE_FIND_PACKAGE_wxWidgets=ON
.endif
