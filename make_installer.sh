#!/usr/bin/env bash
# make_installer.sh — full build + installer + version.json in one step.
# Run from the repo root inside an MSYS2 MinGW64 terminal:
#   bash make_installer.sh [version]
# Example:
#   bash make_installer.sh 0.2.0

set -euo pipefail

# ── Paths ─────────────────────────────────────────────────────────────────────
REPO_ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$REPO_ROOT/build"
INSTALLER_DIR="$REPO_ROOT/installer"
RELEASE_DIR="$REPO_ROOT/release"          # output folder: installer + version.json
MINGW_BIN="/c/msys64/mingw64/bin"
MINGW_PLUGINS="/c/msys64/mingw64/share/qt6/plugins"
NSIS_EXE="/c/Program Files (x86)/NSIS/makensis.exe"

# ── Read release.cfg ──────────────────────────────────────────────────────────
CFG="$REPO_ROOT/release.cfg"
UPDATE_URL=""
DOWNLOAD_BASE_URL=""
if [[ -f "$CFG" ]]; then
    UPDATE_URL=$(grep '^UPDATE_URL=' "$CFG" | cut -d= -f2-)
    DOWNLOAD_BASE_URL=$(grep '^DOWNLOAD_BASE_URL=' "$CFG" | cut -d= -f2-)
fi

# ── Version ───────────────────────────────────────────────────────────────────
# Use argument if given, otherwise read VERSION file
if [[ $# -ge 1 ]]; then
    VERSION="$1"
    echo "$VERSION" > "$REPO_ROOT/VERSION"
    echo "  Version bumped to $VERSION"
else
    VERSION=$(cat "$REPO_ROOT/VERSION" | tr -d '[:space:]')
fi

echo "========================================="
echo " Orbit Browser — Building v${VERSION}"
echo "========================================="
echo "  Update URL    : ${UPDATE_URL:-<not set>}"
echo "  Download base : ${DOWNLOAD_BASE_URL:-<not set>}"
echo ""

# Warn if release.cfg has placeholder values
if [[ "$UPDATE_URL" == *"YOUR_USERNAME"* ]] || [[ -z "$UPDATE_URL" ]]; then
    echo "  WARNING: release.cfg not configured."
    echo "  Updates will be disabled in this build."
    echo "  Edit release.cfg and set UPDATE_URL and DOWNLOAD_BASE_URL."
    echo ""
fi

# ── 1. Set PATH so MSYS2 tools shadow Git-for-Windows ─────────────────────────
export PATH="$MINGW_BIN:/c/msys64/usr/bin:$PATH"

# ── 2. CMake configure ────────────────────────────────────────────────────────
echo "[1/6] Configuring CMake..."
cmake -S "$REPO_ROOT" -B "$BUILD_DIR" -G "Ninja"

# ── 3. Fix ninja path escaping (space in "My Drive") ─────────────────────────
echo "[2/6] Patching build.ninja paths..."
sed -i 's|G:/My Drive/|G\$:/My\$ Drive/|g' "$BUILD_DIR/build.ninja"

# ── 4. Compile ────────────────────────────────────────────────────────────────
echo "[3/6] Building..."
cmake --build "$BUILD_DIR" --parallel

# ── 5. Copy runtime DLLs into build dir ───────────────────────────────────────
echo "[4/6] Copying runtime DLLs..."

for dll in Qt6Core Qt6Gui Qt6Widgets Qt6Network Qt6Svg Qt6SvgWidgets; do
    src="$MINGW_BIN/${dll}.dll"
    [[ -f "$src" ]] && cp -u "$src" "$BUILD_DIR/" && echo "    + ${dll}.dll"
done

for dll in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
    src="$MINGW_BIN/$dll"
    [[ -f "$src" ]] && cp -u "$src" "$BUILD_DIR/" && echo "    + $dll"
done

mkdir -p "$BUILD_DIR/platforms"
[[ -f "$MINGW_PLUGINS/platforms/qwindows.dll" ]] && \
    cp -u "$MINGW_PLUGINS/platforms/qwindows.dll" "$BUILD_DIR/platforms/" && \
    echo "    + platforms/qwindows.dll"

mkdir -p "$BUILD_DIR/iconengines"
[[ -f "$MINGW_PLUGINS/iconengines/qsvgicon.dll" ]] && \
    cp -u "$MINGW_PLUGINS/iconengines/qsvgicon.dll" "$BUILD_DIR/iconengines/" && \
    echo "    + iconengines/qsvgicon.dll"

mkdir -p "$BUILD_DIR/imageformats"
for dll in "$MINGW_PLUGINS"/imageformats/q{svg,png,jpeg,ico,gif}.dll; do
    [[ -f "$dll" ]] && cp -u "$dll" "$BUILD_DIR/imageformats/" && echo "    + imageformats/$(basename "$dll")"
done

# ── 6. Build NSIS installer ───────────────────────────────────────────────────
echo "[5/6] Building installer..."

# Patch version in setup.nsi
sed -i "s/!define APP_VERSION.*/!define APP_VERSION      \"${VERSION}\"/" \
    "$INSTALLER_DIR/setup.nsi"

if [[ -f "$NSIS_EXE" ]]; then
    "$NSIS_EXE" "$INSTALLER_DIR/setup.nsi"
elif command -v makensis &>/dev/null; then
    makensis "$INSTALLER_DIR/setup.nsi"
else
    echo ""
    echo "  ERROR: NSIS not found at '$NSIS_EXE'"
    echo "  Install NSIS from https://nsis.sourceforge.io and retry."
    exit 1
fi

INSTALLER_FILE="$INSTALLER_DIR/OrbitBrowserSetup-${VERSION}.exe"
if [[ ! -f "$INSTALLER_FILE" ]]; then
    echo "  ERROR: Installer not produced at expected path: $INSTALLER_FILE"
    exit 1
fi

# ── 7. Generate version.json ──────────────────────────────────────────────────
echo "[6/6] Generating version.json..."

SHA256=$(sha256sum "$INSTALLER_FILE" | awk '{print $1}')
DOWNLOAD_URL="${DOWNLOAD_BASE_URL}/v${VERSION}/OrbitBrowserSetup-${VERSION}.exe"

mkdir -p "$RELEASE_DIR"

# Copy installer to release/
cp "$INSTALLER_FILE" "$RELEASE_DIR/"

# Write version.json to release/ AND repo root (repo root = what gets committed to GitHub)
VERSION_JSON=$(cat <<EOF
{
  "version": "${VERSION}",
  "download": "${DOWNLOAD_URL}",
  "sha256": "${SHA256}"
}
EOF
)

echo "$VERSION_JSON" > "$RELEASE_DIR/version.json"
echo "$VERSION_JSON" > "$REPO_ROOT/version.json"

# ── Done ──────────────────────────────────────────────────────────────────────
echo ""
echo "========================================="
echo " Done!  v${VERSION} built successfully."
echo "========================================="
echo ""
echo "  Installer : $INSTALLER_FILE"
echo "  SHA256    : $SHA256"
echo ""
echo "  To publish this update:"
echo ""
if [[ "$UPDATE_URL" == *"YOUR_USERNAME"* ]] || [[ -z "$UPDATE_URL" ]]; then
    echo "  1. Edit release.cfg — set YOUR_USERNAME and YOUR_REPO"
    echo "  2. Re-run this script to regenerate version.json with real URLs"
else
    echo "  1. Create a GitHub release tagged v${VERSION}"
    echo "     https://github.com/${UPDATE_URL#*github.com/*/*/*/*/}/releases/new"
    echo ""
    echo "  2. Upload the installer as a release asset:"
    echo "     $INSTALLER_FILE"
    echo ""
    echo "  3. Commit and push version.json (repo root) to GitHub:"
    echo "     git add version.json && git commit -m 'release v${VERSION}'"
    echo "     git push"
    echo ""
    echo "  Running browsers will detect the update within ~1 hour."
fi
echo ""
