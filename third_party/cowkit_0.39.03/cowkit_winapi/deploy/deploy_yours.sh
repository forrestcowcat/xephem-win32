#!/bin/bash
#
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# YOURS (cowkit_winapi), requested by Forrest Cowcat.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."
#
# deploy_yours.sh -- CowKit 0.39.03, requested by Forrest Cowcat ("现在 是不可以 deploy一下了"): from a finished build of a program that
# stands on YOURS' xcb backend (no Qt, no Wine) a folder, a .tar.gz and a .deb for other Linux computers.  Qt programs:
# cowkit_originals/deploy/deploy_linux.sh; the settings here have the same names where they mean the same.
#
#   deploy_yours.sh [-f FILE] [-o DIR]
#     -f FILE  the settings (default: deploy/deploy_linux.conf); paths in it are from the folder this is started in
#     -o DIR   where the results go (default: dist)
#
#   PROG, VERSION, APP_NAME      the command, the version, the name people read
#   EXE                          the built program
#   FILES                        array "from=to": files and folders to go along; `to` is inside the package, whose program is bin/PROG
#   LICENSES                     array "from=name.txt": into licenses/
#   README                       the text of README.txt
#   ICON                         a .png or .ico (its largest picture; .ico needs ImageMagick)
#   KEEPS_BESIDE=yes             the program writes its settings beside itself.  Installed by the .deb nobody may write there, so it is
#                                started from a copy in ~/.local/share/<package>, renewed when the version changes; settings stay
#   DEB_PACKAGE, DEB_MAINTAINER, DEB_SECTION, DEB_CATEGORIES, DEB_DESCRIPTION, DEB_RECOMMENDS_EXTRA, DEB_HOMEPAGE
#   MIME                         "a/b;c/d;" the program opens (optional)
#
# Nothing of the system is bundled: xcb, FreeType, fontconfig, ALSA, OpenSSL are named by the .deb.  The program runs on the same or a
# newer glibc than this computer's; the one needed is printed.
set -euo pipefail
CONF=deploy/deploy_linux.conf; OUT=dist
while getopts "f:o:h" o; do case $o in f) CONF=$OPTARG;; o) OUT=$OPTARG;; *) sed -n '16,37p' "$0"; exit 0;; esac; done
fail() { echo "deploy_yours: $*" >&2; exit 1; }
[ -f "$CONF" ] || fail "no settings: $CONF"
FILES=(); LICENSES=(); README=""; ICON=""; KEEPS_BESIDE=no; MIME=""; DEB_RECOMMENDS_EXTRA=""; DEB_HOMEPAGE=""; DEB_SECTION=misc; DEB_CATEGORIES="Utility;"
case $CONF in */*) . "$CONF";; *) . "./$CONF";; esac
for v in PROG VERSION APP_NAME EXE DEB_PACKAGE DEB_MAINTAINER DEB_DESCRIPTION; do [ -n "${!v:-}" ] || fail "$v is not set in $CONF"; done
[ -f "$EXE" ] || fail "no $EXE -- build first"
for t in strip objdump dpkg-deb dpkg-shlibdeps; do command -v $t >/dev/null || fail "$t is missing: sudo apt install binutils dpkg-dev"; done
ARCH=$(objdump -f "$EXE" | sed -n 's/^architecture: \([^,]*\).*/\1/p')
case $ARCH in i386:x86-64) CPU=x86_64; DEBCPU=amd64;; aarch64) CPU=aarch64; DEBCPU=arm64;; *) fail "unknown CPU: $ARCH";; esac
if objdump -p "$EXE" | grep -qE 'NEEDED +libQt'; then fail "$EXE uses Qt: that is deploy_linux.sh's"; fi

mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd)
NAME=$DEB_PACKAGE-$VERSION-linux_$CPU; DIR=$OUT/$NAME
if [ -e "$DIR" ]; then [ -f "$DIR/bin/$PROG" ] || fail "$DIR is there and is not one of ours: move it away"; rm -rf -- "${DIR:?}"; fi
mkdir -p "$DIR/bin" "$DIR/licenses"
install -m 755 "$EXE" "$DIR/bin/$PROG"; strip "$DIR/bin/$PROG"
for f in "${FILES[@]}"; do
   from=${f%%=*}; to=$DIR/${f#*=}; [ -e "$from" ] || fail "no $from"
   mkdir -p "$(dirname "$to")"; cp -rL "$from" "$to"
done
for f in "${LICENSES[@]}"; do [ -f "${f%%=*}" ] || fail "no ${f%%=*}"; install -m 644 "${f%%=*}" "$DIR/licenses/${f#*=}"; done
[ -z "$README" ] || printf '%s\n' "$README" > "$DIR/README.txt"
case $ICON in
   "") ;;
   *.ico) command -v convert >/dev/null || fail "convert is missing: sudo apt install imagemagick"
          n=$(identify -format '%w %p\n' "$ICON" | sort -n | tail -1 | cut -d' ' -f2); convert "$ICON[$n]" "$DIR/$PROG.png";;
   *) install -m 644 "$ICON" "$DIR/$PROG.png";;
esac
chmod -R u+rwX,go+rX,go-w "$DIR"
GLIBC=$(objdump -T "$DIR/bin/$PROG" | grep -oE 'GLIBC_[0-9.]+' | sort -Vu | tail -1)
tar -C "$OUT" --owner=0 --group=0 -czf "$DIR.tar.gz" "$NAME"

# ---- the .deb
W=$(mktemp -d); trap 'rm -rf -- "${W:?}"' EXIT
R=$W/root; HOMEDIR=/opt/$DEB_PACKAGE; DOC=$R/usr/share/doc/$DEB_PACKAGE
mkdir -p "$R/opt" "$R/usr/bin" "$R/usr/share/applications" "$DOC" "$R/DEBIAN" "$W/debian"
cp -r "$DIR" "$R$HOMEDIR"
if [ "$KEEPS_BESIDE" = yes ]; then
   cat > "$R/usr/bin/$PROG" <<S
#!/bin/sh
# $APP_NAME keeps its settings beside itself: it runs from a copy of its own for each user (CowKit's deploy_yours.sh)
from=$HOMEDIR
to=\${XDG_DATA_HOME:-\$HOME/.local/share}/$DEB_PACKAGE
if [ "\$(cat "\$to/.version" 2>/dev/null)" != "$VERSION" ]; then
   mkdir -p "\$to" && cp -r --remove-destination "\$from/." "\$to/" && echo "$VERSION" > "\$to/.version" || exit 1
fi
exec "\$to/bin/$PROG" "\$@"
S
else
   printf '#!/bin/sh\nexec %s/bin/%s "$@"\n' "$HOMEDIR" "$PROG" > "$R/usr/bin/$PROG"
fi
chmod 755 "$R/usr/bin/$PROG"
{ echo "[Desktop Entry]"; echo "Type=Application"; echo "Name=$APP_NAME"; echo "Comment=${DEB_DESCRIPTION%%$'\n'*}"
  echo "Exec=/usr/bin/$PROG %f"; [ -z "$ICON" ] || echo "Icon=$HOMEDIR/$PROG.png"
  echo "Terminal=false"; echo "Categories=$DEB_CATEGORIES"; [ -z "$MIME" ] || echo "MimeType=$MIME"; } > "$R/usr/share/applications/$DEB_PACKAGE.desktop"
for f in "$DIR"/licenses/*; do printf '==== %s\n\n' "$(basename "$f")"; cat "$f"; echo; done > "$DOC/copyright"
printf 'Source: %s\n\nPackage: %s\nArchitecture: any\n' "$DEB_PACKAGE" "$DEB_PACKAGE" > "$W/debian/control"
DEPENDS=$(cd "$W" && dpkg-shlibdeps -O "$R$HOMEDIR/bin/$PROG" 2>"$W/deps.log" | sed -n 's/^shlibs:Depends=//p') || { cat "$W/deps.log" >&2; fail "dpkg-shlibdeps"; }
[ -n "$DEPENDS" ] || fail "no Depends found"
{ echo "Package: $DEB_PACKAGE"; echo "Version: $VERSION"; echo "Architecture: $DEBCPU"; echo "Maintainer: $DEB_MAINTAINER"
  echo "Installed-Size: $(du -sk "$R" | cut -f1)"; echo "Depends: $DEPENDS"
  [ -z "$DEB_RECOMMENDS_EXTRA" ] || echo "Recommends: $(echo $DEB_RECOMMENDS_EXTRA | sed 's/ /, /g')"
  echo "Section: $DEB_SECTION"; echo "Priority: optional"; [ -z "$DEB_HOMEPAGE" ] || echo "Homepage: $DEB_HOMEPAGE"
  echo "Description: ${DEB_DESCRIPTION%%$'\n'*}"
  case $DEB_DESCRIPTION in *$'\n'*) printf '%s\n' "${DEB_DESCRIPTION#*$'\n'}" | sed 's/^$/./; s/^/ /';; esac; } > "$R/DEBIAN/control"
chmod -R u+rwX,go+rX,go-w "$R"
dpkg-deb --root-owner-group -b "$R" "$DIR.deb" >/dev/null
echo "ready: $DIR"
for f in "$DIR.tar.gz" "$DIR.deb"; do echo "ready: $f ($(du -k "$f" | cut -f1) KB)"; done
echo "needs: $GLIBC or newer; $DEPENDS"
