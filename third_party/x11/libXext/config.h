/* config.h for libXext in the Consed 29 Motif MSVC builds.
 * VcXsrv builds libXext without its own config.h; the sources still include
 * <config.h> under HAVE_CONFIG_H, so this minimal one is provided.
 * Written for the Consed 29 Motif MSVC builds, requested by Forrest Cowcat.
 */
#ifndef CONSED_MSVC_LIBXEXT_CONFIG_H
#define CONSED_MSVC_LIBXEXT_CONFIG_H
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SNPRINTF 1
#endif
