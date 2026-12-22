#!/bin/sh
# Writes DIR/buildinfo.c for yiphop --version: the branch and commit
# ("branch@commit", "+" after it when there are uncommitted changes;
# "unknown" outside a git checkout), the time, and user@host (not the
# source folder, which would give away the builder's paths). Run by the
# link rule in GNUmakefile at every link. Plain sh: runs on IRIX too.
#   tools/buildinfo.sh build/macos-arm64
git=unknown
commit=`git rev-parse --short=7 HEAD 2>/dev/null`
if [ -n "$commit" ]; then
    branch=`git symbolic-ref --short -q HEAD 2>/dev/null`
    [ -n "$branch" ] || branch=detached
    dirty=
    [ -z "`git status --porcelain --untracked-files=no 2>/dev/null`" ] || dirty=+
    git="$branch@$commit$dirty"
fi
user=`id -un 2>/dev/null || whoami 2>/dev/null || echo unknown`
host=`hostname 2>/dev/null || uname -n`
{
    echo "const char yiphopGitInfo[] = \"$git\";"
    echo "const char yiphopBuildDate[] = \"`date '+%Y-%m-%d %H:%M:%S %Z'`\";"
    echo "const char yiphopBuildWhere[] = \"$user@$host\";"
} > "$1/buildinfo.c"
