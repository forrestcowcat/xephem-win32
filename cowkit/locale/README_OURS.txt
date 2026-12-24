locale -- Xlib's locale data (Consed 29 Motif MSVC, m5b_04)
Requested by Forrest Cowcat, 2026-12-16.

Why: copy / paste between Consed and Windows did not work in either direction
(x86 and x64, Xming and our own server). tests/xseltest showed the cause:
XSupportsLocale() failed even for the "C" locale, because Xlib needs
locale.dir and C/XLC_LOCALE for every locale, "C" included, and looked for them
in a folder "locale" under the current folder (Consed's edit_dir), where there
is none. Without a locale Motif's XmeGetEncodingAtom() returns None, a None atom
appears among its selection targets (the X server logged "Null atom in item
list"), and no text can be converted for a selection.

Fix: libX11's xlocaledir() (src/xlibi18n/lcFile.c, [patched]) looks in the
"locale" folder next to the program; the build copies this folder next to
consed.exe and the test programs (target x11_locale).

Contents, from X.Org libX11's locale data (libx11-data 1.8.7, MIT/X11 licences,
see COPYING):
  C/            XLC_LOCALE, Compose   the locale Consed runs in
  en_US.UTF-8/  XLC_LOCALE, Compose   for a later UTF-8 build
  iso8859-1/    XLC_LOCALE, Compose   Latin-1 locales
  locale.dir, compose.dir   trimmed to the entries for these three folders
  locale.alias              unchanged
