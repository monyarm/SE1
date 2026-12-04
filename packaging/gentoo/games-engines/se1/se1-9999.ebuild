# Copyright 2026 SE1 contributors
# Distributed under the terms of the GNU General Public License v2
# Master copy: packaging/gentoo in the SE1 repository. A release's ebuild is this
# file renamed to se1-<version>.ebuild.

EAPI=8

WX_GTK_VER="3.2-gtk3"
inherit cmake wxwidgets xdg

DESCRIPTION="Serious Engine 1 for Serious Sam Classic and its mods"
HOMEPAGE="https://github.com/monyarm/SE1"
if [[ ${PV} == 9999 ]]; then
	inherit git-r3
	EGIT_REPO_URI="https://github.com/monyarm/SE1.git"
else
	SRC_URI="https://github.com/monyarm/SE1/archive/refs/tags/v${PV}.tar.gz -> ${P}.tar.gz"
	S="${WORKDIR}/SE1-${PV}"
	KEYWORDS="~amd64 ~arm64"
fi

LICENSE="GPL-2 MIT BSD"
SLOT="0"
IUSE="+editors"

DEPEND="
	dev-lang/luajit:2
	media-libs/libsdl2[opengl]
	media-libs/libvorbis
	media-sound/mpg123
	sys-libs/zlib
	editors? (
		media-libs/assimp
		virtual/opengl
		x11-libs/wxGTK:${WX_GTK_VER}[opengl]
	)
"
RDEPEND="${DEPEND}"
BDEPEND="
	sys-devel/bison
	sys-devel/flex
	virtual/pkgconfig
"

src_configure() {
	use editors && setup-wxwidgets
	local mycmakeargs=(
		-DLOCAL_INSTALL=ON
		-DSE1_NATIVE_CPU=OFF
		-DSE1_PARTS="engine;game;exe;tools$(usex editors ';editors' '')"
		-DSE1_EDITORS_REQUIRED=$(usex editors)
	)
	cmake_src_configure
}

src_install() {
	"${S}"/packaging/install.sh "${BUILD_DIR}" "${D}" "${EPREFIX}/usr" "${PV}" || die
	# Gentoo keeps the licence texts in the tree
	rm -r "${ED}"/usr/share/licenses || die
	dodoc README.md LICENSE.md
}
