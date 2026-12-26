#!/bin/bash
#
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_originals: Forrest Cowcat's own parts, first written for his Qt port of Consed, where
# they were the port's own code (Consed has nothing of them); no Consed code is used.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# deploy_linux.sh -- CowKit 0.16.12 (requested by Forrest Cowcat): makes a folder with everything a
# Qt 6 program needs to run on another Linux computer, and if asked a .tar.gz of it and a .deb
# installer (Ubuntu / Debian).  Written anew from the Consed Qt port's deploy_linux.sh (29.2.5.57
# to .64); what was Consed's is now in a settings file (deploy.conf, see deploy.conf.example), and
# with Consed's settings it makes the same package (tests/consed_diff/deploy_consed_diff.sh).
#
# Run it in the program's source folder, after building:
#
#   deploy_linux.sh [options]
#
#   -f FILE  the settings (default: ./deploy.conf)
#   -o DIR   the output folder (default: <program>-<version>-linux_<arch>)
#   -e EXE   the program to deploy (default: ./<PROG>)
#   -q QMAKE the qmake of the Qt it was built with (default: the QMAKE line of the Makefile
#            (qmake builds), else qmake6 / qmake on the PATH)
#   -c DIR   the home folder to bundle (HOME_FOLDER: its bin/ and lib/; default: the value of
#            the HOME_VARIABLE variable; without one, none is bundled).  Programs in its bin/ are
#            listed with their CPU
#   -z       also make DIR.tar.gz (unpack anywhere, start ./<PROG>)
#   -d       also make DIR.deb: installs into DEB_DEST, the command <PROG> (/usr/bin), a menu
#            entry and its icon; Depends / Recommends from the system libraries the program and
#            the Qt plugins use (dpkg -S on this computer; a library dpkg does not know -- all
#            of them for an arm64 .deb made on an x86_64 computer (cross build, qemu) -- from
#            the script's own table of Debian / Ubuntu package names), plus DEB_DEPENDS_EXTRA
#            for libraries neither knows.  Install with
#            sudo apt install ./DIR.deb   (apt fetches the dependencies)
#   -h       this help
#
# What goes into the folder:
#   bin/<PROG> and bin/qt.conf; lib/: the Qt libraries (libQt6*) and Qt's ICU (libicu*) that the
#   program and the plugins need, from the Qt it was built with; plugins/: the Qt plugins (xcb
#   and Wayland windows, the platform themes -- the system's own file dialogs through the desktop
#   portal / GTK --, input methods, image formats, icons, TLS, OpenGL on xcb); <HOME_FOLDER>/
#   (with -c); <PROG>, the program to start: it puts lib/ on LD_LIBRARY_PATH, sets
#   HOME_VARIABLE (and <HOME_FOLDER>/bin on the PATH, HOME_FILE_VARIABLES) when <HOME_FOLDER>/ is
#   there, and starts bin/<PROG>; README.txt (README).
# Not bundled: the C library and the system's libraries (OpenGL, X11 / xcb, Wayland, fontconfig
# ...): every Linux desktop has them; the .deb names them.  The program runs on Linux with the
# same or a newer glibc than the computer it was built on; the script prints the version needed.
# Works for an arm64 build too (readelf, not ldd: the CPU of the program does not have to be
# this computer's).

set -e

CONF=./deploy.conf
OUT=
EXE=
QMAKE=
HOMEDIR=
HOMEDIR_GIVEN=0
TGZ=0
DEB=0

usage() { sed -n '/^# deploy_linux.sh/,/^# this computer.s)/p' "$0" | sed 's/^# \{0,1\}//'; exit "${1:-0}"; }

while getopts "f:o:e:q:c:zdh" opt; do
   case $opt in
      f) CONF="$OPTARG" ;;
      o) OUT="$OPTARG" ;;
      e) EXE="$OPTARG" ;;
      q) QMAKE="$OPTARG" ;;
      c) HOMEDIR="$OPTARG"; HOMEDIR_GIVEN=1 ;;
      z) TGZ=1 ;;
      d) DEB=1 ;;
      h) usage 0 ;;
      *) usage 1 ;;
   esac
done

# --- the settings (deploy.conf.example says what each one is)
[ -f "$CONF" ] || { echo "no settings file $CONF (-f FILE; see deploy.conf.example)"; exit 1; }
PROG= VERSION= PRO_FILE= APP_NAME= APP_COMMENT= README= ICON=
HOME_FOLDER= HOME_VARIABLE= HOME_FILE_VARIABLES=
VARIANT_MARKER= VARIANT_SUFFIX=
DEB_PACKAGE= DEB_DEST= DEB_MAINTAINER= DEB_SECTION=misc DEB_CATEGORIES= DEB_DESCRIPTION=
DEB_RECOMMENDS_EXTRA= DEB_DEPENDS_EXTRA=
# shellcheck disable=SC1090
. "$CONF"
for v in PROG APP_NAME; do
   [ -n "${!v}" ] || { echo "$CONF: $v is not set"; exit 1; }
done
if [ $DEB = 1 ]; then
   for v in DEB_PACKAGE DEB_DEST DEB_MAINTAINER DEB_DESCRIPTION; do
      [ -n "${!v}" ] || { echo "$CONF: $v is not set (needed for -d)"; exit 1; }
   done
fi
[ -n "$EXE" ] || EXE="./$PROG"
if [ $HOMEDIR_GIVEN = 0 ] && [ -n "$HOME_VARIABLE" ]; then HOMEDIR="${!HOME_VARIABLE}"; fi

for tool in readelf objdump; do
   command -v $tool >/dev/null || { echo "no $tool: sudo apt install binutils"; exit 1; }
done

if [ -z "$VERSION" ] && [ -n "$PRO_FILE" ]; then
   VERSION=$(sed -n 's/^VERSION *= *//p' "$PRO_FILE" | tr -d '\r')
fi
[ -n "$VERSION" ] || { echo "no version: set VERSION, or PRO_FILE (a qmake .pro with VERSION = ...), in $CONF"; exit 1; }
[ -f "$EXE" ] || { echo "no $EXE -- build first"; exit 1; }
PROG=$(basename "$EXE")

# --- the Qt it was built with
if [ -z "$QMAKE" ] && [ -f Makefile ]; then
   QMAKE=$(sed -n 's/^QMAKE *= *//p' Makefile | head -1)
fi
[ -n "$QMAKE" ] || QMAKE=$(command -v qmake6 || command -v qmake || true)
[ -n "$QMAKE" ] && [ -x "$QMAKE" ] || { echo "qmake not found: -q <the qmake of the Qt $PROG was built with>"; exit 1; }
QTLIBS=$("$QMAKE" -query QT_INSTALL_LIBS)
QTPLUGINS=$("$QMAKE" -query QT_INSTALL_PLUGINS)
QTVERSION=$("$QMAKE" -query QT_VERSION)
echo "== qmake: $QMAKE (Qt $QTVERSION, $QTLIBS)"

# --- the program's CPU
MACHINE=$(readelf -h "$EXE" | sed -n 's/^ *Machine: *//p')
case "$MACHINE" in
   *X86-64*)  ARCH=amd64; LDARCH="x86-64" ;;
   *AArch64*) ARCH=arm64; LDARCH="AArch64" ;;
   *) echo "$EXE: unknown CPU ($MACHINE)"; exit 1 ;;
esac
echo "== $EXE: $ARCH"
readelf -d "$EXE" | grep -q 'NEEDED.*libQt6Core' || echo "   (note: $EXE does not use Qt 6)"

# a build that has VARIANT_MARKER in it (e.g. a line of its version text) gets VARIANT_SUFFIX in
# the package's name: <program>-<version>-linux_<arch><suffix>
SUFFIX=
if [ -n "$VARIANT_MARKER" ] && grep -aqF -- "$VARIANT_MARKER" "$EXE"; then
   SUFFIX="$VARIANT_SUFFIX"; echo "== $EXE: has \"$VARIANT_MARKER\": $SUFFIX"
fi
[ -n "$OUT" ] || OUT="$PROG-$VERSION-linux_$ARCH$SUFFIX"
echo "== $PROG $VERSION -> $OUT"
rm -rf "$OUT"
mkdir -p "$OUT/bin" "$OUT/lib" "$OUT/plugins"
cp "$EXE" "$OUT/bin/"

# --- the Qt plugins
for d in platforms platformthemes platforminputcontexts imageformats iconengines tls \
         xcbglintegrations wayland-decoration-client wayland-graphics-integration-client \
         wayland-shell-integration; do
   if [ -d "$QTPLUGINS/$d" ]; then
      mkdir -p "$OUT/plugins/$d"
      find "$QTPLUGINS/$d" -maxdepth 1 -name '*.so' -exec cp -L {} "$OUT/plugins/$d/" \;
   fi
done
printf '[Paths]\nPrefix=..\nLibraries=lib\nPlugins=plugins\n' > "$OUT/bin/qt.conf"

# --- the Qt libraries (and Qt's ICU) the program and the plugins need, repeated until nothing
# new is found
needed_of() { readelf -d "$1" 2>/dev/null | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p'; }
elf_files() { find "$OUT/bin" "$OUT/lib" "$OUT/plugins" -type f \( -name "$PROG" -o -name '*.so*' \); }
n=1
while [ $n -gt 0 ]; do
   n=0
   for f in $(elf_files); do
      for lib in $(needed_of "$f"); do
         case "$lib" in libQt6*|libicu*) ;; *) continue ;; esac
         [ -f "$OUT/lib/$lib" ] && continue
         if [ -e "$QTLIBS/$lib" ]; then cp -L "$QTLIBS/$lib" "$OUT/lib/"; n=$((n+1)); fi
      done
   done
done
echo "== Qt libraries: $(ls "$OUT/lib" | wc -l) in lib/, plugins: $(find "$OUT/plugins" -name '*.so' | wc -l)"

# --- the home folder
if [ -n "$HOME_FOLDER" ] && [ -n "$HOMEDIR" ] && [ -d "$HOMEDIR" ]; then
   echo "== $HOME_FOLDER: $HOMEDIR"
   mkdir -p "$OUT/$HOME_FOLDER"
   for d in bin lib; do
      [ -d "$HOMEDIR/$d" ] && cp -r "$HOMEDIR/$d" "$OUT/$HOME_FOLDER/"
   done
   if [ -d "$OUT/$HOME_FOLDER/bin" ]; then
      for h in "$OUT/$HOME_FOLDER"/bin/*; do
         [ -f "$h" ] || continue
         hm=$(readelf -h "$h" 2>/dev/null | sed -n 's/^ *Machine: *//p')
         [ -n "$hm" ] && echo "   $(basename "$h"): $hm"
      done
   fi
elif [ -n "$HOME_FOLDER" ]; then
   echo "== no $HOME_FOLDER bundled (-c DIR${HOME_VARIABLE:+, or set $HOME_VARIABLE})"
fi

# --- the program to start
{
   printf '#!/bin/sh\n'
   printf '# %s -- starts %s with its bundled Qt libraries%s\n' "$PROG" "$PROG" "${HOME_VARIABLE:+ (and $HOME_VARIABLE)}"
   printf '# (CowKit deploy_linux.sh)\n'
   printf 'HERE=$(dirname "$(readlink -f "$0")")\n'
   printf 'export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\n'
   if [ -n "$HOME_FOLDER" ] && [ -n "$HOME_VARIABLE" ]; then
      printf 'if [ -d "$HERE/%s" ]; then\n' "$HOME_FOLDER"
      printf '   export %s="$HERE/%s"\n' "$HOME_VARIABLE" "$HOME_FOLDER"
      printf '   [ -d "$HERE/%s/bin" ] && export PATH="$HERE/%s/bin:$PATH"\n' "$HOME_FOLDER" "$HOME_FOLDER"
      for fv in $HOME_FILE_VARIABLES; do   # NAME=relative/path
         printf '   [ -f "$HERE/%s/%s" ] && export %s="$HERE/%s/%s"\n' "$HOME_FOLDER" "${fv#*=}" "${fv%%=*}" "$HOME_FOLDER" "${fv#*=}"
      done
      printf 'fi\n'
   fi
   printf 'exec "$HERE/bin/%s" "$@"\n' "$PROG"
} > "$OUT/$PROG"
chmod 755 "$OUT/$PROG" "$OUT/bin/$PROG"
[ -n "$README" ] && [ -f "$README" ] && cp "$README" "$OUT/README.txt"

# --- the glibc it needs
GLIBC=$(for f in $(elf_files); do objdump -T "$f" 2>/dev/null; done |
        grep -o 'GLIBC_[0-9.]*' | sed 's/GLIBC_//' | sort -V | tail -1)
echo "== needs glibc $GLIBC or newer (ldd --version on the other computer)"

SIZE=$(du -sm "$OUT" | cut -f1)
echo "== $OUT is ready: $SIZE MB"

# --- tar.gz (only the package folder, also when -o DIR is an absolute path)
if [ $TGZ = 1 ]; then
   tar czf "$OUT.tar.gz" -C "$(dirname "$OUT")" "$(basename "$OUT")"
   echo "== $OUT.tar.gz"
fi

# --- .deb
if [ $DEB = 1 ]; then
   command -v dpkg-deb >/dev/null || { echo "no dpkg-deb (Ubuntu / Debian only)"; exit 1; }
   PKG="$DEB_PACKAGE"
   DEST="$DEB_DEST"
   STAGE=$(mktemp -d)
   mkdir -p "$STAGE$DEST" "$STAGE/usr/bin" "$STAGE/usr/share/applications" \
            "$STAGE/usr/share/pixmaps" "$STAGE/DEBIAN"
   cp -a "$OUT/." "$STAGE$DEST/"
   ln -s "$DEST/$PROG" "$STAGE/usr/bin/$PROG"
   [ -n "$ICON" ] && [ -f "$ICON" ] && cp "$ICON" "$STAGE/usr/share/pixmaps/$PKG.png"
   {
      printf '[Desktop Entry]\nType=Application\nName=%s\n' "$APP_NAME"
      [ -n "$APP_COMMENT" ] && printf 'Comment=%s\n' "$APP_COMMENT"
      printf 'Exec=%s/%s\nIcon=%s\nTerminal=false\n' "$DEST" "$PROG" "$PKG"
      [ -n "$DEB_CATEGORIES" ] && printf 'Categories=%s\n' "$DEB_CATEGORIES"
   } > "$STAGE/usr/share/applications/$PKG.desktop"

   # the system libraries -> their packages (on this computer).  Depends: what the program itself
   # and the xcb windows need; Recommends: what only the other plugins need (Wayland, the GTK
   # theme ...), what Qt loads at run time (Vulkan, OpenSSL for HTTPS), and DEB_RECOMMENDS_EXTRA
   pkg_of_lib() {
      local path p pkg
      for path in $(ldconfig -p | awk -v n="$1" -v a="$LDARCH" '$1 == n && index($0, a) { print $NF }'); do
         for p in "$path" "$(readlink -f "$path")" "/usr$path" "/usr$(readlink -f "$path")"; do
            # (CowKit 0.23.1: dpkg -S prints "diversion by <pkg> from: ..." / "local diversion
            # from: ..." / "... to: ..." lines first for a diverted file; skip them)
            pkg=$(dpkg -S "$p" 2>/dev/null | grep -v -E '^(local )?diversion ' | head -1 | cut -d: -f1)
            if [ -n "$pkg" ]; then echo "$pkg"; return 0; fi
         done
      done
      pkg_of_soname "$1"   # not on this computer (e.g. arm64 on x86_64): the table below
   }
   # a system library -> its Debian / Ubuntu package, for when dpkg -S finds nothing on this
   # computer: an arm64 .deb made on an x86_64 computer (cross build, qemu) has none of the arm64
   # libraries installed there (CowKit 0.16.12, requested by Forrest Cowcat).  "a|b": Ubuntu 24.04 / Debian 13
   # renamed some packages (t64); the older name is the alternative.  The libraries of the C
   # library give libc6 (Depends has it with its version already).  (0.37.0: libresolv / libanl /
   # libutil too -- Qt Network brings libresolv, and the merged CowKit's test program has it)
   pkg_of_soname() {
      case "$1" in
         ld-linux-*.so.*|libc.so.6|libm.so.6|libpthread.so.0|libdl.so.2|librt.so.1|libresolv.so.2|libanl.so.1|libutil.so.1) echo libc6 ;;
         libstdc++.so.6) echo libstdc++6 ;;
         libgcc_s.so.1) echo libgcc-s1 ;;
         libz.so.1) echo zlib1g ;;
         libzstd.so.1) echo libzstd1 ;;
         libbrotlidec.so.1|libbrotlicommon.so.1) echo libbrotli1 ;;
         libb2.so.1) echo libb2-1 ;;
         libdouble-conversion.so.3) echo libdouble-conversion3 ;;
         libpcre2-16.so.0) echo libpcre2-16-0 ;;
         libmd4c.so.0) echo libmd4c0 ;;
         libproxy.so.1) echo libproxy1v5 ;;
         libglib-2.0.so.0|libgobject-2.0.so.0|libgio-2.0.so.0|libgmodule-2.0.so.0|libgthread-2.0.so.0) echo 'libglib2.0-0t64|libglib2.0-0' ;;
         libdbus-1.so.3) echo libdbus-1-3 ;;
         libgssapi_krb5.so.2) echo libgssapi-krb5-2 ;;
         libssl.so.3|libcrypto.so.3) echo 'libssl3t64|libssl3' ;;
         libudev.so.1) echo libudev1 ;;
         libmtdev.so.1) echo 'libmtdev1t64|libmtdev1' ;;
         libinput.so.10) echo libinput10 ;;
         libts.so.0) echo 'libts0t64|libts0' ;;
         libcups.so.2) echo 'libcups2t64|libcups2' ;;
         libfontconfig.so.1) echo libfontconfig1 ;;
         libfreetype.so.6) echo libfreetype6 ;;
         libharfbuzz.so.0) echo libharfbuzz0b ;;
         libpng16.so.16) echo 'libpng16-16t64|libpng16-16' ;;
         libjpeg.so.8) echo 'libjpeg-turbo8|libjpeg8' ;;
         libtiff.so.6) echo libtiff6 ;;
         libwebp.so.7) echo libwebp7 ;;
         libwebpdemux.so.2) echo libwebpdemux2 ;;   # (0.37.0: Qt's webp plugin on Ubuntu 24.04)
         libwebpmux.so.3) echo libwebpmux3 ;;
         libGL.so.1) echo libgl1 ;;
         libEGL.so.1) echo libegl1 ;;
         libGLX.so.0) echo libglx0 ;;
         libOpenGL.so.0) echo libopengl0 ;;
         libvulkan.so.1) echo libvulkan1 ;;
         libdrm.so.2) echo libdrm2 ;;
         libgbm.so.1) echo libgbm1 ;;
         libX11.so.6) echo libx11-6 ;;
         libX11-xcb.so.1) echo libx11-xcb1 ;;
         libXext.so.6) echo libxext6 ;;
         libXrender.so.1) echo libxrender1 ;;
         libXi.so.6) echo libxi6 ;;
         libSM.so.6) echo libsm6 ;;
         libICE.so.6) echo libice6 ;;
         libxkbcommon.so.0) echo libxkbcommon0 ;;
         libxkbcommon-x11.so.0) echo libxkbcommon-x11-0 ;;
         libxcb.so.1) echo libxcb1 ;;
         libxcb-cursor.so.0) echo libxcb-cursor0 ;;
         libxcb-glx.so.0) echo libxcb-glx0 ;;
         libxcb-icccm.so.4) echo libxcb-icccm4 ;;
         libxcb-image.so.0) echo libxcb-image0 ;;
         libxcb-keysyms.so.1) echo libxcb-keysyms1 ;;
         libxcb-randr.so.0) echo libxcb-randr0 ;;
         libxcb-render.so.0) echo libxcb-render0 ;;
         libxcb-render-util.so.0) echo libxcb-render-util0 ;;
         libxcb-shape.so.0) echo libxcb-shape0 ;;
         libxcb-shm.so.0) echo libxcb-shm0 ;;
         libxcb-sync.so.1) echo libxcb-sync1 ;;
         libxcb-xfixes.so.0) echo libxcb-xfixes0 ;;
         libxcb-xkb.so.1) echo libxcb-xkb1 ;;
         libxcb-xinput.so.0) echo libxcb-xinput0 ;;
         libxcb-xinerama.so.0) echo libxcb-xinerama0 ;;
         libxcb-util.so.1) echo libxcb-util1 ;;
         libwayland-client.so.0) echo libwayland-client0 ;;
         libwayland-cursor.so.0) echo libwayland-cursor0 ;;
         libwayland-egl.so.1) echo libwayland-egl1 ;;
         libgtk-3.so.0|libgdk-3.so.0) echo 'libgtk-3-0t64|libgtk-3-0' ;;
         libgdk_pixbuf-2.0.so.0) echo libgdk-pixbuf-2.0-0 ;;
         libpango-1.0.so.0) echo libpango-1.0-0 ;;
         libpangocairo-1.0.so.0) echo libpangocairo-1.0-0 ;;
         libcairo.so.2) echo libcairo2 ;;
         libcairo-gobject.so.2) echo libcairo-gobject2 ;;
         libatk-1.0.so.0) echo 'libatk1.0-0t64|libatk1.0-0' ;;
      esac
   }
   libs_of() { for f in "$@"; do needed_of "$f"; done | sort -u; }
   CORE_FILES="$OUT/bin/$PROG $(find "$OUT/lib" -type f) $(find "$OUT/plugins/platforms" -name 'libqxcb.so' 2>/dev/null) $(find "$OUT/plugins/xcbglintegrations" -name '*.so' 2>/dev/null)"
   ALL_FILES=$(elf_files)
   DEPS=; RECS=; MISSING=
   for lib in $(libs_of $CORE_FILES); do
      [ -f "$OUT/lib/$lib" ] && continue
      p=$(pkg_of_lib "$lib")
      if [ -n "$p" ]; then DEPS="$DEPS $p"; else MISSING="$MISSING $lib"; fi
   done
   for lib in $(libs_of $ALL_FILES) libvulkan.so.1 libssl.so.3; do
      [ -f "$OUT/lib/$lib" ] && continue
      p=$(pkg_of_lib "$lib")
      [ -n "$p" ] && RECS="$RECS $p"
   done
   # DEB_DEPENDS_EXTRA (CowKit 0.16.11, requested by Forrest Cowcat): packages written in the
   # settings, for what dpkg -S cannot find on this computer (an arm64 .deb made on x86_64)
   DEPS=$(printf '%s\n' $DEPS $DEB_DEPENDS_EXTRA | sed '/^$/d' | grep -v '^libc6$' | sort -u)
   RECS=$(echo $RECS | tr ' ' '\n' | grep -v '^libc6$' | sort -u | grep -v -x -F "$DEPS" || true)
   RECS=$(printf '%s\n' $RECS $DEB_RECOMMENDS_EXTRA | sed '/^$/d' | sort -u)
   DEPLINE="libc6 (>= $GLIBC)"
   for p in $DEPS; do DEPLINE="$DEPLINE, $p"; done
   RECLINE=$(echo $RECS | sed 's/ /, /g')
   # "a|b" (the table's new and old package name) written as Debian writes it, "a | b"
   DEPLINE=$(echo "$DEPLINE" | sed 's/|/ | /g')
   RECLINE=$(echo "$RECLINE" | sed 's/|/ | /g')
   [ -n "$MISSING" ] && echo "   (not found on this computer nor in the table, not in Depends:$MISSING)"
   HOSTARCH=$(dpkg --print-architecture 2>/dev/null || true)
   if [ -n "$MISSING" ] && [ -z "$DEB_DEPENDS_EXTRA" ]; then
      if [ -n "$HOSTARCH" ] && [ "$HOSTARCH" != "$ARCH" ]; then
         echo "   (the program is $ARCH, this computer is $HOSTARCH: it has no $ARCH system libraries;"
         echo "    write the packages of the libraries above in DEB_DEPENDS_EXTRA)"
      else
         echo "   (write the packages of the libraries above in DEB_DEPENDS_EXTRA if the .deb needs them)"
      fi
   fi

   {
      printf 'Package: %s\nVersion: %s\nArchitecture: %s\nMaintainer: %s\n' "$PKG" "$VERSION" "$ARCH" "$DEB_MAINTAINER"
      printf 'Installed-Size: %s\nDepends: %s\n' "$(du -sk "$STAGE" | cut -f1)" "$DEPLINE"
      [ -n "$RECLINE" ] && printf 'Recommends: %s\n' "$RECLINE"
      printf 'Section: %s\nPriority: optional\n' "$DEB_SECTION"
      # DEB_DESCRIPTION: the first line is the summary, every further line is written with the one
      # space at its start that a .deb description needs
      printf '%s\n' "$DEB_DESCRIPTION" | sed '1s/^/Description: /; 2,$s/^/ /'
   } > "$STAGE/DEBIAN/control"
   dpkg-deb --root-owner-group --build "$STAGE" "$OUT.deb" >/dev/null
   rm -rf "$STAGE"
   case "$OUT" in /*) DEBPATH="$OUT.deb" ;; *) DEBPATH="./$OUT.deb" ;; esac
   echo "== $OUT.deb  (sudo apt install $DEBPATH)"
   echo "   Depends: $DEPLINE"
   echo "   Recommends: $RECLINE"
fi
