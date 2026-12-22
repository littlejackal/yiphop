#!/bin/sh
# Builds the tester package on IRIX, from a clean checkout:
#   sh tools/release-irix.sh
# makes build/release/yiphop-VERSION-COMMIT-irix-n32.tar.gz, holding the
# binary, README.txt, LICENSE and NOTICE.md. The System files are built
# into the binary, which sets up ~/.yiphop itself. A copy of the exact binary stays in build/release/ beside the
# package, to read testers' core files with. Plain sh: IRIX's Bourne shell.
PATH=/usr/bin:/bin:/usr/sbin:/sbin:/usr/bsd:/etc:/usr/freeware/bin:/usr/sgug/bin
export PATH

cd `dirname $0`/.. || exit 1

# The package must match a commit exactly.
if [ -n "`git status --porcelain --untracked-files=no`" ]; then
    echo "release-irix.sh: the checkout has changes; commit or reset first" >&2
    exit 1
fi
commit=`git rev-parse --short HEAD`
v() { sed -n "s/^#define YIPHOP_VER_$1 *\([0-9][0-9]*\).*/\1/p" src/core/source/mtStructs.h; }
version=`v MAJOR`.`v MINOR`.`v PATCH`
[ "$version" != ".." ] || version=0.0.0

echo "clean build of $commit"
rm -rf build/irix-n32
gmake -j4 irix-n32 > build/release.log 2>&1 || {
    echo "release-irix.sh: build failed; see build/release.log" >&2
    exit 1
}

name=yiphop-$version-$commit-irix-n32
out=build/release
stage=$out/$name
rm -rf $stage
mkdir -p $stage || exit 1
cp build/irix-n32/yiphop $stage/ || exit 1
sed "s/VERSION/$version ($commit)/" tools/release/README.txt > $stage/README.txt
cp LICENSE NOTICE.md $stage/

# The binary as shipped, to debug testers' cores with (dbx yiphop core).
cp build/irix-n32/yiphop $out/$name.yiphop

(cd $out && tar cf - $name | gzip -9 > $name.tar.gz) || exit 1
rm -rf $stage
ls -l $out/$name.tar.gz
echo "release: $out/$name.tar.gz"
