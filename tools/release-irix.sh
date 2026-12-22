#!/bin/sh
# Builds the IRIX packages, on IRIX, from a clean checkout:
#   sh tools/release-irix.sh
# makes, in build/release/, from one and the same binary:
#   yiphop-NAME-irix-n32.tar.gz   to unpack anywhere, no root needed
#   yiphop-NAME.tardist           for inst and Software Manager, with a
#                                 desktop icon (needs inst_dev.sw.base here)
#   yiphop-NAME-irix-n32.cksum    checksums of both
#   yiphop-NAME-irix-n32.yiphop   the binary, to read testers' core files with
# NAME is the version if the commit has its tag (v0.1.1), else
# VERSION-COMMIT. The System files are built into the binary, which sets up
# ~/.yiphop itself. Plain sh: IRIX's Bourne shell.
PATH=/usr/bin:/bin:/usr/sbin:/sbin:/usr/bsd:/etc:/usr/freeware/bin:/usr/sgug/bin
export PATH

cd `dirname $0`/.. || exit 1

fail() {
    echo "release-irix.sh: $1" >&2
    exit 1
}

# The package must match a commit exactly.
[ -z "`git status --porcelain --untracked-files=no`" ] ||
    fail "the checkout has changes; commit or reset first"
[ -x /usr/sbin/gendist ] || fail "no gendist: install inst_dev.sw.base"

commit=`git rev-parse --short HEAD`
v() { sed -n "s/^#define YIPHOP_VER_$1 *\([0-9][0-9]*\).*/\1/p" src/core/source/mtStructs.h; }
major=`v MAJOR` minor=`v MINOR` patch=`v PATCH`
[ -n "$major" ] && [ -n "$minor" ] && [ -n "$patch" ] || fail "no version in mtStructs.h"
version=$major.$minor.$patch
# inst compares versions as whole numbers: 0.1.1 is 101, 1.0.0 is 10000.
number=`expr $major \* 10000 + $minor \* 100 + $patch`
if git tag --points-at HEAD | grep "^v$version\$" >/dev/null; then
    base=yiphop-$version
else
    base=yiphop-$version-$commit
fi
name=$base-irix-n32
tardist=$base.tardist # only IRIX has these: no need to say so

echo "clean build of $commit"
rm -rf build/irix-n32
mkdir -p build
gmake -j4 irix-n32 > build/release.log 2>&1 ||
    fail "build failed; see build/release.log"

out=build/release
stage=$out/$name
inst=$out/inst
rm -rf $stage $inst $out/$name.* $out/$tardist
mkdir -p $stage || exit 1

# The program, tagged so that the desktop knows it ("YIPH", as in yiphop.ftr).
cp build/irix-n32/yiphop $stage/ || exit 1
tag 0x59495048 $stage/yiphop || fail "tag failed"
sed "s/VERSION/$version ($commit)/" tools/release/README.txt > $stage/README.txt
cp LICENSE NOTICE.md $stage/ || exit 1
cp $stage/yiphop $out/$name.yiphop || exit 1

# The inst package: the same files where IRIX keeps them, and the icon.
root=$inst/root
mkdir -p $root/usr/bin $root/usr/share/yiphop $root/usr/lib/filetype/local/iconlib $inst/dist || exit 1
cp $stage/yiphop $root/usr/bin/ || exit 1
cp $stage/README.txt LICENSE NOTICE.md $root/usr/share/yiphop/ || exit 1
cp tools/release/irix/yiphop.ftr $root/usr/lib/filetype/local/ || exit 1
cp tools/release/irix/yiphop.fti $root/usr/lib/filetype/local/iconlib/ || exit 1
sed "s/VERSION_NAME/$version/; s/VERSION_NUMBER/$number/" tools/release/irix/yiphop.spec > $inst/yiphop.spec
# gendist wants the list sorted by the 5th and 6th fields. -nostrip: core
# files are read with the symbols.
sort -k 5,6 tools/release/irix/yiphop.idb > $inst/yiphop.idb
gendist -nostrip -sbase $root -idb $inst/yiphop.idb -spec $inst/yiphop.spec \
    -dist $inst/dist > $inst/gendist.log 2>&1 ||
    { cat $inst/gendist.log; fail "gendist failed"; }
for f in yiphop yiphop.idb yiphop.sw; do
    [ -s $inst/dist/$f ] || { cat $inst/gendist.log; fail "gendist made no $f"; }
done
(cd $inst/dist && tar cf - yiphop yiphop.idb yiphop.sw) > $out/$tardist || exit 1

(cd $out && tar cf - $name | gzip -9 > $name.tar.gz) || exit 1
rm -rf $stage
(cd $out && cksum $name.tar.gz $tardist > $name.cksum) || exit 1
ls -l $out/$name.* $out/$tardist
