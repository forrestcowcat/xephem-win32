#!/bin/bash
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# deploy_consed_diff.sh -- CowKit 0.16.9: Consed's own deploy_linux.sh (from the Consed tree given to
# CMake as COWKIT_CONSED_DIR) beside CowKit's cowkit_originals/deploy/deploy_linux.sh with Consed's
# settings, run on the same program, home folder and options: the same package.
#   deploy_consed_diff.sh <consed dir> <cowkit dir> <a Qt 6 program> <qmake> [--negative]
# Compared, in five cases (-z -d with a home folder; the variant build; no home folder; an
# absolute -o; only the folder): every file of the package folder (name, mode, contents), the
# .tar.gz's list, the .deb's control fields and its list of files (name, mode, size, link), and
# the menu entry.  The program to start is compared without its two comment lines (they say who
# wrote it).  Consed's Maintainer line and .deb description are read from Consed's script, not
# kept in CowKit (CowKit 0.16.10).
#   --negative: CowKit's settings lose PHRED_PARAMETER_FILE (and get Section misc); the program to start differs in every
#   case
# Exit code: the number of differences (--negative: 0 when they showed where they must).
set -u
CONSED=$(readlink -f "$1"); COWKIT=$(readlink -f "$2"); PROGRAM=$(readlink -f "$3"); QMAKE="$4"
NEGATIVE=0; [ "${5:-}" = "--negative" ] && NEGATIVE=1
WORK=$(mktemp -d); [ -n "${KEEP:-}" ] || trap 'rm -rf "$WORK"' EXIT; [ -n "${KEEP:-}" ] && echo "work: $WORK"
CHECKS=0; DIFFS=0; CASEDIFFS=0; CASES_WITHOUT=0

check() {   # name, file a, file b
   CHECKS=$((CHECKS + 1))
   if ! cmp -s "$2" "$3"; then
      DIFFS=$((DIFFS + 1)); CASEDIFFS=$((CASEDIFFS + 1))
      if [ $NEGATIVE = 0 ] && [ $DIFFS -le 5 ]; then echo "DIFF $1:"; diff "$2" "$3" | head -10; fi
   fi
}

# the program's source folder as deploy_linux.sh sees it
make_source() {   # dir
   mkdir -p "$1"
   cp "$CONSED/skeleton.pro" "$CONSED/INTEGRATION_README.md" "$1/"
   [ -f "$CONSED/app_icon.png" ] && cp "$CONSED/app_icon.png" "$1/"
   cp "$PROGRAM" "$1/consed_qt6"
   cp "$CONSED/deploy_linux.sh" "$1/consed_deploy_linux.sh"
   cp "$COWKIT/cowkit_originals/deploy/deploy_linux.sh" "$1/cowkit_deploy_linux.sh"
   chmod 755 "$1/consed_deploy_linux.sh" "$1/cowkit_deploy_linux.sh"
   cp "$WORK/consed.conf" "$1/deploy.conf"
}

# Consed's settings (what Consed's script has written in it)
MAINTAINER=$(sed -n 's/^Maintainer: //p' "$CONSED/deploy_linux.sh" | head -1)
# Consed's .deb description, as its script writes it ($DEST and $PROG named as CowKit's settings
# name them), so that none of Consed's text is kept in CowKit
DESCRIPTION=$(sed -n '/^Description: /,/^CONTROL$/p' "$CONSED/deploy_linux.sh" | sed '$d' |
              sed '1s/^Description: //; 2,$s/^ //' | sed 's/\$DEST/$DEB_DEST/g; s/\$PROG/consed_qt6/g')
cat > "$WORK/consed.conf" <<EOF
PROG="consed_qt6"
PRO_FILE="skeleton.pro"
APP_NAME="Consed 29 (Qt 6)"
APP_COMMENT="Consed assembly viewer and editor -- Qt port"
README="INTEGRATION_README.md"
ICON="app_icon.png"
HOME_FOLDER="consed_home"
HOME_VARIABLE="CONSED_HOME"
HOME_FILE_VARIABLES="PHRED_PARAMETER_FILE=lib/phredpar.dat"
VARIANT_MARKER=" Qt6 build"
VARIANT_SUFFIX="_norhi"
DEB_PACKAGE="consed29-qt6"
DEB_DEST="/opt/consed29_qt6"
DEB_MAINTAINER="$MAINTAINER"
DEB_SECTION="science"
DEB_CATEGORIES="Science;Biology;"
DEB_DESCRIPTION="$DESCRIPTION"
DEB_RECOMMENDS_EXTRA="fonts-noto-color-emoji"
EOF
[ $NEGATIVE = 1 ] && sed -i 's/^HOME_FILE_VARIABLES=.*/HOME_FILE_VARIABLES=""/; s/^DEB_SECTION=.*/DEB_SECTION="misc"/' "$WORK/consed.conf"

# a home folder: a helper program and the parameter file
mkdir -p "$WORK/home/bin" "$WORK/home/lib"
cp "$(type -P true)" "$WORK/home/bin/phred"
echo "parameters" > "$WORK/home/lib/phredpar.dat"

# what a package is, written as text files that can be compared
describe() {   # package folder (without .deb / .tar.gz), out dir
   local p="$1" d="$2"
   mkdir -p "$d"
   ( cd "$p" && find . -type f ! -path ./consed_qt6 -printf '%P %m\n' | sort | while read -r f m; do echo "$f $m $(md5sum < "$f" | cut -c1-32)"; done ) > "$d/files"
   ( cd "$p" && find . -type l -printf '%P -> %l\n' | sort ) > "$d/links"
   sed '2,3d' "$p/consed_qt6" > "$d/launcher"
   stat -c '%a' "$p/consed_qt6" >> "$d/launcher"
   if [ -f "$p.tar.gz" ]; then tar tzf "$p.tar.gz" | sort > "$d/tgz"; else echo none > "$d/tgz"; fi
   if [ -f "$p.deb" ]; then
      dpkg-deb -f "$p.deb" | grep -v '^Installed-Size:' > "$d/control"
      dpkg-deb -c "$p.deb" | awk '{ n = $6; for (i = 7; i <= NF; i++) n = n " " $i; print $1, ($6 ~ /consed_qt6$/ && $6 !~ /bin\// ? "-" : $3), n }' | sort -k3 > "$d/deblist"
      mkdir -p "$d/x" && dpkg-deb -x "$p.deb" "$d/x"
      cat "$d/x/usr/share/applications/"*.desktop > "$d/desktop" 2>/dev/null || echo none > "$d/desktop"
      rm -rf "$d/x"
   else echo none > "$d/control"; echo none > "$d/deblist"; echo none > "$d/desktop"; fi
}

run_case() {   # name, options..., (program variant via $VARIANT)
   local name="$1"; shift
   CASEDIFFS=0
   for side in consed cowkit; do
      local s="$WORK/$name/$side"
      make_source "$s"
      [ "${VARIANT:-0}" = 1 ] && printf '29.2.5.64 Qt6 build via GCC\0' >> "$s/consed_qt6"
      local opts=("$@") out
      out=$(printf '%s\n' "${opts[@]}" | sed -n 's/^OUT=//p')
      local args=(); for o in "${opts[@]}"; do case "$o" in OUT=*) args+=(-o "$s/${o#OUT=}") ;; *) args+=("$o") ;; esac; done
      ( cd "$s" && if [ $side = consed ]; then CONSED_HOME= ./consed_deploy_linux.sh -q "$QMAKE" "${args[@]}"
                   else CONSED_HOME= ./cowkit_deploy_linux.sh -q "$QMAKE" "${args[@]}"; fi ) > "$WORK/$name.$side.log" 2>&1
      echo "exit $?" > "$WORK/$name/$side.exit"
      local pkg; pkg=$(cd "$s" && ls -d consed_qt6-*/ 2>/dev/null | head -1); pkg=${pkg%/}
      [ -n "$out" ] && pkg="$out"
      describe "$s/$pkg" "$WORK/$name/$side.d"
      echo "$pkg" > "$WORK/$name/$side.d/name"
   done
   for f in name files links launcher tgz control deblist desktop; do
      check "$name: $f" "$WORK/$name/consed.d/$f" "$WORK/$name/cowkit.d/$f"
   done
   check "$name: exit code" "$WORK/$name/consed.exit" "$WORK/$name/cowkit.exit"
   [ $NEGATIVE = 1 ] && echo "negative: $(printf '%-12s' "$name") $CASEDIFFS differences"
   [ $CASEDIFFS = 0 ] && CASES_WITHOUT=$((CASES_WITHOUT + 1))
}

VARIANT=0 run_case "full" -c "$WORK/home" -z -d
VARIANT=1 run_case "variant" -c "$WORK/home" -z -d
VARIANT=0 run_case "no-home" -z -d
VARIANT=0 run_case "absolute-o" -c "$WORK/home" -z OUT=pkg_out
VARIANT=0 run_case "folder-only" -c "$WORK/home"

echo "$CHECKS checks, $([ $NEGATIVE = 1 ] && echo 0 || echo $DIFFS) differences"
if [ $NEGATIVE = 1 ]; then
   # the program to start loses its PHRED_PARAMETER_FILE line in every case
   [ $CASES_WITHOUT = 0 ] && exit 0 || exit 1
fi
exit $DIFFS
