# Master copy: packaging/homebrew in the SE1 repository; the release job fills in
# the version and checksum.
cask "se1" do
  version "@VERSION@"
  sha256 "@SHA256@"

  url "https://github.com/monyarm/SE1/releases/download/v#{version}/SE1-#{version}-macos-aarch64.dmg"
  name "SE1"
  desc "Serious Engine 1 for Serious Sam Classic and its mods, with the editors"
  homepage "https://github.com/monyarm/SE1"

  depends_on arch: :arm64

  livecheck do
    url :url
    strategy :github_latest
  end

  app "SE1.app"
  app "SE1 WorldEditor.app"
  app "SE1 Modeler.app"
  app "SE1 SeriousSkaStudio.app"
  app "SE1 RCon.app"

  zap trash: "~/.config/SE1"

  caveats <<~EOS
    SE1 needs an installed copy of Serious Sam Classic: The First Encounter or
    The Second Encounter; see the README in the disk image.

    The apps aren't signed. If macOS refuses to open one, run:
      xattr -dr com.apple.quarantine "/Applications/SE1.app"
  EOS
end
