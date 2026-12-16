#!/usr/bin/env bash
#
# Zip the Release delivery. Run 'scripts/build.sh -d' first.
#
# Usage: scripts/package.sh
#   Creates dist/LostWorld-v<version>-<platform>.zip   (platform: windows or macos)

set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

case "$(uname -s)" in
    Darwin) PLATFORM="macos" ;;
    *)      PLATFORM="windows" ;;
esac

VERSION="$(sed -n 's/^set(CURRENT_VERSION "\(.*\)").*/\1/p' CMakeLists.txt)"
DELIVERY="delivery/${PLATFORM}/Release"
NAME="LostWorld-v${VERSION}-${PLATFORM}"

# Also stops an old delivery from being zipped under a new version number
if ! grep -qx "VERSION=${VERSION}" "${DELIVERY}/BUILD.info" 2>/dev/null; then
    echo "ERROR: no v${VERSION} delivery in ${DELIVERY} - run 'scripts/build.sh -d' first" >&2
    exit 1
fi

# The zip holds one folder, named like the zip
rm -rf "dist/${NAME}" "dist/${NAME}.zip"
mkdir -p dist
cp -R "${DELIVERY}" "dist/${NAME}"
cd dist

if [[ "${PLATFORM}" == "macos" ]]; then
    ditto -c -k --sequesterRsrc --keepParent "${NAME}" "${NAME}.zip"   # keeps the bundles and signatures intact
elif command -v zip >/dev/null 2>&1; then
    zip -qr "${NAME}.zip" "${NAME}"
else
    7z a -tzip -bd -bso0 "${NAME}.zip" "${NAME}"                       # GitHub's Windows runners have no zip
fi

rm -rf "${NAME}"
echo "==> Packaged: dist/${NAME}.zip"
