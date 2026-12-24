#!/bin/bash
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# deploy_linux_test.sh -- CowKit 0.16.9 (0.16.11: DEB_DEPENDS_EXTRA; 0.16.12: the package table; 0.23.1: diverted files): cowkit_originals/deploy/deploy_linux.sh with settings that are
# not Consed's (a program "myapp"), on a real Qt 6 program:
#   deploy_linux_test.sh <cowkit dir> <a Qt 6 program> <qmake>
# Checked: the package's name and files; the program starts from the package with the bundled
# Qt (offscreen); the program to start sets the home folder's variables (seen by a stand-in
# program); the .deb's control fields, menu entry and /usr/bin link; the version from a .pro
# file; the variant suffix; DEB_DEPENDS_EXTRA; an arm64 .deb made on x86_64 (a stand-in ldconfig
# that finds nothing, a dpkg that says arm64): the table gives the same Depends / Recommends as
# dpkg -S, and a library the table lacks (a stand-in readelf adds one) brings the hint; the errors for missing settings; and that nothing of Consed's
# appears anywhere.  Exit code: the number of failed checks.
set -u
COWKIT=$(readlink -f "$1"); PROGRAM=$(readlink -f "$2"); QMAKE="$3"
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
DEPLOY="$COWKIT/cowkit_originals/deploy/deploy_linux.sh"
PASS=0; FAIL=0
ok() { if eval "$2"; then PASS=$((PASS + 1)); else FAIL=$((FAIL + 1)); echo "FAIL: $1"; fi; }

S="$WORK/src"; mkdir -p "$S" "$WORK/home/bin" "$WORK/home/lib"
cp "$PROGRAM" "$S/myapp"
echo "# My App" > "$S/README.md"
printf '\x89PNG\r\n\x1a\n' > "$S/myapp.png"
cp "$(type -P true)" "$WORK/home/bin/helper"
echo settings > "$WORK/home/lib/settings.dat"
sed -e 's/^HOME_FOLDER=""/HOME_FOLDER="myapp_home"/' -e 's/^HOME_VARIABLE=""/HOME_VARIABLE="MYAPP_HOME"/' \
    -e 's|^HOME_FILE_VARIABLES=""|HOME_FILE_VARIABLES="MYAPP_SETTINGS=lib/settings.dat MYAPP_DATA=lib/data.bin"|' \
    -e 's/^DEB_RECOMMENDS_EXTRA=""/DEB_RECOMMENDS_EXTRA="fonts-dejavu-core"/' \
    "$COWKIT/cowkit_originals/deploy/deploy.conf.example" > "$S/deploy.conf"

# ---- the package, with a home folder, .tar.gz and .deb
( cd "$S" && "$DEPLOY" -q "$QMAKE" -c "$WORK/home" -z -d ) > "$WORK/full.log" 2>&1; rc=$?
ok "deploy exit code 0" '[ $rc = 0 ]'
P="$S/myapp-1.0.0-linux_amd64"
ok "package folder" '[ -d "$P" ]'
ok "bin/myapp" '[ -x "$P/bin/myapp" ] && cmp -s "$P/bin/myapp" "$PROGRAM"'
ok "qt.conf" '[ "$(cat "$P/bin/qt.conf")" = "$(printf "[Paths]\nPrefix=..\nLibraries=lib\nPlugins=plugins")" ]'
ok "Qt Core bundled" 'ls "$P/lib" | grep -q "^libQt6Core.so"'
ok "Qt Test bundled (the program needs it)" 'ls "$P/lib" | grep -q "^libQt6Test.so"'
ok "a platform plugin" '[ -n "$(ls "$P/plugins/platforms" 2>/dev/null)" ]'
ok "README.txt" 'cmp -s "$P/README.txt" "$S/README.md"'
ok "home folder bundled" '[ -x "$P/myapp_home/bin/helper" ] && cmp -s "$P/myapp_home/lib/settings.dat" "$WORK/home/lib/settings.dat"'
ok "tar.gz holds only the package folder" '[ "$(tar tzf "$P.tar.gz" | cut -d/ -f1 | sort -u)" = "myapp-1.0.0-linux_amd64" ]'
ok "launcher mode 755" '[ "$(stat -c %a "$P/myapp")" = 755 ]'

# the program starts from the package (bundled Qt, offscreen): its test list
ok "starts from the package" 'QT_QPA_PLATFORM=offscreen "$P/myapp" -functions > "$WORK/functions.txt" 2>&1 && [ -s "$WORK/functions.txt" ]'
ok "uses the bundled Qt" 'QT_QPA_PLATFORM=offscreen LD_DEBUG=libs "$P/myapp" -functions 2>&1 | grep -q "calling init: $P/lib/libQt6Core"'

# what the program to start sets (a stand-in program prints its environment)
cp "$P/bin/myapp" "$WORK/myapp.real"
printf '#!/bin/sh\necho "HOME=$MYAPP_HOME"\necho "SETTINGS=$MYAPP_SETTINGS"\necho "DATA=${MYAPP_DATA-unset}"\necho "PATH1=${PATH%%%%:*}"\necho "LD1=${LD_LIBRARY_PATH%%%%:*}"\necho "ARGS=$*"\n' > "$P/bin/myapp"
OUTP=$(MYAPP_DATA= "$P/myapp" one "two words")
ok "launcher: home variable" '[ "$(echo "$OUTP" | sed -n "s/^HOME=//p")" = "$P/myapp_home" ]'
ok "launcher: file variable that exists" '[ "$(echo "$OUTP" | sed -n "s/^SETTINGS=//p")" = "$P/myapp_home/lib/settings.dat" ]'
ok "launcher: file variable whose file is not there is left alone" '[ "$(echo "$OUTP" | sed -n "s/^DATA=//p")" = "" ]'
ok "launcher: home bin first on PATH" '[ "$(echo "$OUTP" | sed -n "s/^PATH1=//p")" = "$P/myapp_home/bin" ]'
ok "launcher: lib first on LD_LIBRARY_PATH" '[ "$(echo "$OUTP" | sed -n "s/^LD1=//p")" = "$P/lib" ]'
ok "launcher: arguments" '[ "$(echo "$OUTP" | sed -n "s/^ARGS=//p")" = "one two words" ]'
cp "$WORK/myapp.real" "$P/bin/myapp"

# the .deb
D="$P.deb"
ok ".deb made" '[ -f "$D" ]'
ok ".deb Package" '[ "$(dpkg-deb -f "$D" Package)" = myapp ]'
ok ".deb Version" '[ "$(dpkg-deb -f "$D" Version)" = 1.0.0 ]'
ok ".deb Maintainer" '[ "$(dpkg-deb -f "$D" Maintainer)" = "Your Name <you@example.com>" ]'
ok ".deb Section" '[ "$(dpkg-deb -f "$D" Section)" = misc ]'
ok ".deb Depends starts with libc6" 'dpkg-deb -f "$D" Depends | grep -q "^libc6 (>= 2\.[0-9]*)"'
ok ".deb Recommends has the extra" 'dpkg-deb -f "$D" Recommends | grep -q "fonts-dejavu-core"'
ok ".deb Description" '[ "$(dpkg-deb -f "$D" Description)" = "$(printf "My App, a Qt 6 program\n Installed in /opt/myapp; start it with myapp or from the menu.")" ]'
mkdir -p "$WORK/x" && dpkg-deb -x "$D" "$WORK/x"
# (0.23.1: read from the .deb's own listing: some tar programs unpack a link that points outside
# the folder as a plain file)
ok ".deb /usr/bin link" 'dpkg-deb -c "$D" | grep -q -E " \./usr/bin/myapp -> /opt/myapp/myapp$"'
ok ".deb program in /opt/myapp" '[ -x "$WORK/x/opt/myapp/bin/myapp" ]'
ok ".deb icon" '[ -f "$WORK/x/usr/share/pixmaps/myapp.png" ]'
ok ".deb menu entry" '[ "$(cat "$WORK/x/usr/share/applications/myapp.desktop")" = "$(printf "[Desktop Entry]\nType=Application\nName=My App\nComment=What My App does\nExec=/opt/myapp/myapp\nIcon=myapp\nTerminal=false\nCategories=Utility;")" ]'
ok "nothing of Consed's anywhere" '! grep -rIil consed "$P" "$WORK/x" "$WORK/full.log" >/dev/null && ! find "$P" "$WORK/x" | grep -qi consed && ! dpkg-deb -f "$D" | grep -qi consed'

# ---- version from a .pro file; the variant; no home folder settings
S2="$WORK/src2"; mkdir -p "$S2"
printf 'TEMPLATE = app\nVERSION = 2.3.4\n' > "$S2/myapp.pro"
cp "$PROGRAM" "$S2/myapp"; printf 'demo build without GPU\0' >> "$S2/myapp"
sed -e 's/^VERSION=.*/VERSION=""/' -e 's/^#PRO_FILE=/PRO_FILE=/' -e 's/^VARIANT_MARKER=""/VARIANT_MARKER="build without GPU"/' \
    -e 's/^VARIANT_SUFFIX=""/VARIANT_SUFFIX="_nogpu"/' "$COWKIT/cowkit_originals/deploy/deploy.conf.example" > "$S2/deploy.conf"
( cd "$S2" && "$DEPLOY" -q "$QMAKE" ) > "$WORK/s2.log" 2>&1; rc=$?
ok "deploy (.pro version) exit code 0" '[ $rc = 0 ]'
ok "version from the .pro, variant suffix" '[ -d "$S2/myapp-2.3.4-linux_amd64_nogpu" ]'
ok "no home folder: launcher has no home lines" '! grep -q "HOME\|^if" "$S2/myapp-2.3.4-linux_amd64_nogpu/myapp"'

# ---- DEB_DEPENDS_EXTRA (0.16.11); an arm64 .deb made on x86_64, played by a stand-in ldconfig
# that finds no libraries and a dpkg that says it is arm64 (so the program's amd64 differs)
S3="$WORK/src3"; mkdir -p "$S3" "$WORK/fakebin"
cp "$PROGRAM" "$S3/myapp"
sed -e 's/^DEB_DEPENDS_EXTRA=""/DEB_DEPENDS_EXTRA="cowkit-test-dep libc6 zlib1g"/' \
    "$COWKIT/cowkit_originals/deploy/deploy.conf.example" > "$S3/deploy.conf"
( cd "$S3" && "$DEPLOY" -q "$QMAKE" -d ) > "$WORK/s3.log" 2>&1; rc=$?
D3="$S3/myapp-1.0.0-linux_amd64.deb"
ok "deploy (DEB_DEPENDS_EXTRA) exit code 0" '[ $rc = 0 ]'
ok "DEB_DEPENDS_EXTRA in Depends" 'dpkg-deb -f "$D3" Depends | grep -q ", cowkit-test-dep"'
ok "libc6 once in Depends (the versioned one)" '[ "$(dpkg-deb -f "$D3" Depends | tr "," "\n" | grep -c "libc6")" = 1 ]'
ok "zlib1g once in Depends" '[ "$(dpkg-deb -f "$D3" Depends | tr "," "\n" | grep -c -x " *zlib1g")" = 1 ]'
ok "Depends package not also in Recommends" '! dpkg-deb -f "$D3" Recommends | tr "," "\n" | grep -q -x " *cowkit-test-dep"'
printf '#!/bin/sh\necho "0 libs found in cache"\n' > "$WORK/fakebin/ldconfig"
printf '#!/bin/sh\n[ "$1" = --print-architecture ] && { echo arm64; exit 0; }\nexec %s "$@"\n' "$(type -P dpkg)" > "$WORK/fakebin/dpkg"
chmod +x "$WORK/fakebin/ldconfig" "$WORK/fakebin/dpkg"
# the same program packed normally (dpkg -S) and as on a computer of another CPU (the table only)
sed -i 's/^DEB_DEPENDS_EXTRA=.*/DEB_DEPENDS_EXTRA=""/' "$S3/deploy.conf"
( cd "$S3" && "$DEPLOY" -q "$QMAKE" -d -o native ) > "$WORK/s4n.log" 2>&1
( cd "$S3" && PATH="$WORK/fakebin:$PATH" "$DEPLOY" -q "$QMAKE" -d -o cross1 ) > "$WORK/s4.log" 2>&1; rc=$?
pkgs() { dpkg-deb -f "$1" "$2" | tr ',' '\n' | sed 's/^ *//; s/ | .*//' | sort; }
ok "cross: exit code 0" '[ $rc = 0 ]'
# (0.23.1) a library whose file is diverted: dpkg -S prints the diversion lines first
mkdir -p "$WORK/divbin"
printf '#!/bin/sh\nif [ "$1" = -S ]; then echo "local diversion from: $2"; echo "local diversion to: $2.moved"; echo "diversion by somepkg from: $2"; fi\nexec %s "$@"\n' "$(type -P dpkg)" > "$WORK/divbin/dpkg"
chmod +x "$WORK/divbin/dpkg"
( cd "$S3" && PATH="$WORK/divbin:$PATH" "$DEPLOY" -q "$QMAKE" -d -o diverted ) > "$WORK/s4d.log" 2>&1
ok "diverted files: Depends = without diversions" '[ "$(pkgs "$S3/diverted.deb" Depends)" = "$(pkgs "$S3/native.deb" Depends)" ]'
ok "diverted files: no word of a diversion line in Depends" '! pkgs "$S3/diverted.deb" Depends | grep -q -x -E "local|diversion|from|to|somepkg"'
ok "cross: Depends from the table = Depends from dpkg -S" '[ -n "$(pkgs "$S3/native.deb" Depends)" ] && [ "$(pkgs "$S3/cross1.deb" Depends)" = "$(pkgs "$S3/native.deb" Depends)" ]'
ok "cross: Recommends from the table = Recommends from dpkg -S" '[ "$(pkgs "$S3/cross1.deb" Recommends)" = "$(pkgs "$S3/native.deb" Recommends)" ]'
ok "cross: more than libc6" '[ "$(pkgs "$S3/cross1.deb" Depends | wc -l)" -gt 3 ]'
ok "cross: renamed packages with their old name (a | b)" '! dpkg-deb -f "$S3/native.deb" Depends | grep -q libglib2.0-0t64 || dpkg-deb -f "$S3/cross1.deb" Depends | grep -q "libglib2.0-0t64 | libglib2.0-0"'
ok "cross: nothing missing, no hint" '! grep -q "not found\|DEB_DEPENDS_EXTRA" "$WORK/s4.log"'
# a library the table does not know: a stand-in readelf adds it to the program's NEEDED
printf '#!/bin/sh\n%s "$@"; rc=$?\nif [ "$1" = -d ]; then case "$2" in */bin/myapp) echo " 0x0000000000000001 (NEEDED)             Shared library: [libcowkit-unknown.so.1]" ;; esac; fi\nexit $rc\n' "$(type -P readelf)" > "$WORK/fakebin/readelf"
chmod +x "$WORK/fakebin/readelf"
( cd "$S3" && PATH="$WORK/fakebin:$PATH" "$DEPLOY" -q "$QMAKE" -d -o cross2 ) > "$WORK/s5.log" 2>&1; rc=$?
ok "cross, unknown library: exit code 0" '[ $rc = 0 ]'
ok "cross, unknown library: named, with the hint" 'grep -q "nor in the table, not in Depends: libcowkit-unknown.so.1)" "$WORK/s5.log" && grep -q "the program is amd64, this computer is arm64" "$WORK/s5.log" && grep -q "in DEB_DEPENDS_EXTRA" "$WORK/s5.log"'
sed -i 's/^DEB_DEPENDS_EXTRA=.*/DEB_DEPENDS_EXTRA="libcowkit-unknown1"/' "$S3/deploy.conf"
( cd "$S3" && PATH="$WORK/fakebin:$PATH" "$DEPLOY" -q "$QMAKE" -d -o cross3 ) > "$WORK/s6.log" 2>&1; rc=$?
ok "cross with DEB_DEPENDS_EXTRA: in Depends, no hint" '[ $rc = 0 ] && dpkg-deb -f "$S3/cross3.deb" Depends | grep -q ", libcowkit-unknown1" && ! grep -q "this computer is arm64" "$WORK/s6.log"'
ok "same computer: no cross hint" '! grep -q "this computer is" "$WORK/full.log"'

# ---- errors
( cd "$S2" && "$DEPLOY" -f nothing.conf ) > "$WORK/e1.log" 2>&1; r=$?
ok "no settings file: an error" '[ $r != 0 ] && grep -q "no settings file nothing.conf" "$WORK/e1.log"'
sed '/^PROG=/d' "$S2/deploy.conf" > "$S2/noprog.conf"
( cd "$S2" && "$DEPLOY" -f noprog.conf ) > "$WORK/e2.log" 2>&1; r=$?
ok "no PROG: an error" '[ $r != 0 ] && grep -q "PROG is not set" "$WORK/e2.log"'
sed '/^DEB_MAINTAINER=/d' "$S2/deploy.conf" > "$S2/nomaint.conf"
( cd "$S2" && "$DEPLOY" -f nomaint.conf -q "$QMAKE" -d ) > "$WORK/e3.log" 2>&1; r=$?
ok "-d without DEB_MAINTAINER: an error" '[ $r != 0 ] && grep -q "DEB_MAINTAINER is not set" "$WORK/e3.log"'
ok "help" '"$DEPLOY" -h | grep -q "^deploy_linux.sh -- CowKit" && "$DEPLOY" -h | tail -1 | grep -q "this computer"'

echo "Totals: $PASS passed, $FAIL failed"
exit $FAIL
