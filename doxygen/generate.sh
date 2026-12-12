#!/bin/sh
# Regenerate the API pages in this branch from a checkout of the master branch.
set -eu
src=$(cd "${1:?usage: generate.sh <checkout of the master branch>}" && pwd)
root=$(cd "$(dirname "$0")/.." && pwd)
[ -d "$src/ATK/common/include/mle" ] || { echo "No sources in $src." >&2; exit 1; }
[ -f "$root/doxygen/Doxyfile" ] || { echo "No Doxyfile in $root/doxygen." >&2; exit 1; }
cd "$root"
find . -mindepth 1 -maxdepth 1 \
    ! -name .git ! -name .nojekyll ! -name README.md ! -name doxygen -exec rm -rf {} +
ATK_SRC="$src/ATK" doxygen doxygen/Doxyfile
find man/man3 -type f -exec sed -i 's/\\fC/\\fR/g' {} +
rm -f man/man3/_[!_]*_.3
tar --owner=0 --group=0 --numeric-owner --sort=name -czf atk-man-pages.tar.gz -C man man3
