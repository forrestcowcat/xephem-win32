#!/usr/bin/env python3
# make_android_manifest_qt.py -- CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23: the Android
# line's own parts join CowKit).  MIT License (see LICENSE); CowKit Copyright (c) 2026 Forrest Cowcat.
#
# The AndroidManifest.xml and build.gradle of a Qt for Android program, made from the Qt kit's own
# templates, so they always match that Qt.  From the Android build of his Qt port of Consed
# (android_qt/make_android_manifest_qt.py, 29.2.5.53 - 29.3.0.20), where the program's name, package,
# icon and permissions were written into the script; here they are arguments.  It changes in Qt's
# templates only what is asked, prints each change, and stops if a template does not look as expected.
#
#   python3 make_android_manifest_qt.py ~/Qt/6.12.0/android_arm64_v8a --out android/package \
#       --label "My Program" --package com.example.myprogram --icon icon.png \
#       --orientation sensorLandscape --permission MANAGE_EXTERNAL_STORAGE --permission VIBRATE \
#       --unpack-native-libs
#
#   --out DIR              where the two files go (qmake: ANDROID_PACKAGE_SOURCE_DIR; CMake:
#                          QT_ANDROID_PACKAGE_SOURCE_DIR)
#   --label NAME           the program's name on the phone (Qt's template: the program file's name)
#   --package ID           the app's id on the phone (Qt's template: org.qtproject.example, the same
#                          for every Qt program)
#   --icon PNG             copied to DIR/res/drawable/icon.png and named in the manifest
#   --orientation VALUE    android:screenOrientation, e.g. sensorLandscape (Qt's template: unspecified)
#   --permission NAME      android.permission.NAME, any number of times.  The Android parts need:
#                          MANAGE_EXTERNAL_STORAGE for androidStartup_qt's "All files access" (leave it
#                          out with AndroidConfig::bAllFilesAccess = false), VIBRATE for the middle
#                          button's click (androidInput_qt: androidHapticClick_qt)
#   --unpack-native-libs   build.gradle: jniLibs useLegacyPackaging = true -- the native libraries
#                          unpacked at install, which programs carried as lib<name>.so need
#                          (androidTools_qt.h: Android runs programs only from the app's
#                          native-library folder, and puts files there only when they are unpacked)
# With Consed's values -- "Consed", com.forrestcowcat.consed, its icon, sensorLandscape, the two
# permissions, --unpack-native-libs -- the two files are the ones Consed's own script writes
# (cowkit_originals/tests: checked by comparing them).

import argparse
import os
import re
import shutil
import sys


def permission_line(name):
    return '<uses-permission android:name="android.permission.%s"/>' % name


def make_manifest(kit, args):
    template = os.path.join(kit, "src", "android", "templates", "AndroidManifest.xml")
    if not os.path.isfile(template):
        sys.exit("ERROR: %s not found (is %s the Qt for Android kit?)" % (template, kit))
    with open(template, encoding="utf-8") as f:
        text = f.read()
    print("template: %s" % template)

    # the permissions: where Qt's template puts its own (its placeholder), or else right before
    # <application; each further one right after the one before it
    last = None
    for name in args.permission:
        line = permission_line(name)
        if line in text:
            print("permission %s: already there" % name)
        elif last is not None:
            text = text.replace(last, last + "\n    " + line, 1)
            print("permission %s: added" % name)
        elif "<!-- %%INSERT_PERMISSIONS -->" in text:
            text = text.replace("<!-- %%INSERT_PERMISSIONS -->", line + "\n    <!-- %%INSERT_PERMISSIONS -->", 1)
            print("permission %s: added before Qt's %%%%INSERT_PERMISSIONS placeholder" % name)
        elif "<application" in text:
            text = text.replace("<application", line + "\n    <application", 1)
            print("permission %s: added before <application" % name)
        else:
            sys.exit("ERROR: no <application in Qt's template")
        last = line

    # the name on the phone
    if args.label is not None:
        if '"' in args.label or "<" in args.label or "&" in args.label:
            sys.exit('ERROR: --label with a ", < or & in it (write it as XML would, e.g. &amp;amp;, by hand in the result)')
        n = text.count('android:label="-- %%INSERT_APP_NAME%% --"')
        text = text.replace('android:label="-- %%INSERT_APP_NAME%% --"', 'android:label="%s"' % args.label)
        print("label: \"%s\" in %d place(s)" % (args.label, n))

    # the icon (Qt's template: a placeholder androiddeployqt fills or drops)
    if args.icon is not None:
        if not os.path.isfile(args.icon):
            sys.exit("ERROR: --icon %s not found" % args.icon)
        if 'android:icon="-- %%INSERT_APP_ICON%% --"' in text:
            text = text.replace('android:icon="-- %%INSERT_APP_ICON%% --"', 'android:icon="@drawable/icon"', 1)
            print("icon: Qt's %%INSERT_APP_ICON%% placeholder -> @drawable/icon")
        elif "android:icon=" in text:
            print("icon: Qt's template already names an icon; left as it is")
        else:
            if "<application" not in text:
                sys.exit("ERROR: no <application in Qt's template")
            text = text.replace("<application", '<application android:icon="@drawable/icon"', 1)
            print("icon: android:icon=\"@drawable/icon\" on <application")

    # the orientation
    if args.orientation is not None:
        if not re.match(r"^[A-Za-z]+$", args.orientation):
            sys.exit("ERROR: --orientation %s is not one of Android's words" % args.orientation)
        if 'android:screenOrientation="unspecified"' in text:
            text = text.replace('android:screenOrientation="unspecified"',
                                'android:screenOrientation="%s"' % args.orientation, 1)
            print("orientation: %s (was unspecified)" % args.orientation)
        elif "android:screenOrientation=" in text:
            sys.exit("ERROR: Qt's template has a screenOrientation other than \"unspecified\"")
        elif "<activity" in text:
            text = text.replace("<activity", '<activity android:screenOrientation="%s"' % args.orientation, 1)
            print("orientation: %s (added to <activity)" % args.orientation)
        else:
            sys.exit("ERROR: no <activity in Qt's template")

    # the package name
    if args.package is not None:
        if not re.match(r"^[A-Za-z][A-Za-z0-9_]*(\.[A-Za-z][A-Za-z0-9_]*)+$", args.package):
            sys.exit("ERROR: --package %s is not an Android package name (like com.example.program)" % args.package)
        if 'package="org.qtproject.example"' in text:
            text = text.replace('package="org.qtproject.example"', 'package="%s"' % args.package, 1)
            print("package: %s (was org.qtproject.example)" % args.package)
        else:
            print("package: Qt's template has no package=\"org.qtproject.example\"; left as it is")

    if args.icon is not None:
        drawable = os.path.join(args.out, "res", "drawable")
        os.makedirs(drawable, exist_ok=True)
        shutil.copyfile(args.icon, os.path.join(drawable, "icon.png"))
        print("icon: %s -> %s/icon.png" % (os.path.basename(args.icon), drawable))

    os.makedirs(args.out, exist_ok=True)
    out = os.path.join(args.out, "AndroidManifest.xml")
    with open(out, "w", encoding="utf-8") as f:
        f.write(text)
    print("written: %s" % out)


# build.gradle from the kit's template; the only change: native libraries unpacked at install
def make_build_gradle(kit, args):
    template = os.path.join(kit, "src", "android", "templates", "build.gradle")
    if not os.path.isfile(template):
        sys.exit("ERROR: %s not found (Qt's build.gradle template)" % template)
    with open(template, encoding="utf-8") as f:
        text = f.read()
    print("template: %s" % template)
    m = re.search(r"com\.android\.tools\.build:gradle:(\d+)", text)
    agp = int(m.group(1)) if m else 8
    # Qt 6.12's template: "useLegacyPackaging = legacyPackaging.toBoolean()", legacyPackaging from
    # gradle.properties, which androiddeployqt writes from the deployment settings'
    # "android-legacy-packaging" -- only CMake projects can set that, qmake's settings file has no
    # such entry (Qt's mkspecs/features/android/android_deployment_settings.prf)
    if re.search(r"useLegacyPackaging\s*=\s*legacyPackaging\.toBoolean\(\)", text):
        text = re.sub(r"useLegacyPackaging\s*=\s*legacyPackaging\.toBoolean\(\)",
                      "useLegacyPackaging = true   // %s: was legacyPackaging.toBoolean()" % args.mark,
                      text)
        print("build.gradle: useLegacyPackaging = true (Qt's template: legacyPackaging.toBoolean())")
    elif re.search(r"useLegacyPackaging\s*(=\s*)?false", text):
        text = re.sub(r"useLegacyPackaging(\s*)(=\s*)?false", r"useLegacyPackaging\1\2true", text)
        print("build.gradle: useLegacyPackaging false -> true (Qt's template had it)")
    elif re.search(r"useLegacyPackaging\s*(=\s*)?true", text):
        print("build.gradle: Qt's template already has useLegacyPackaging true")
    else:
        lines = text.split("\n")
        for n, line in enumerate(lines):
            if re.match(r"^android\s*\{", line):
                block = "packaging" if agp >= 8 else "packagingOptions"
                lines[n + 1:n + 1] = [
                    "    // %s: the native libraries unpacked at install: the programs carried as" % args.mark,
                    "    // lib<name>.so run from the app's native-library folder",
                    "    %s {" % block,
                    "        jniLibs {",
                    "            useLegacyPackaging = true",
                    "        }",
                    "    }",
                ]
                text = "\n".join(lines)
                print("build.gradle: %s.jniLibs.useLegacyPackaging = true added (Android Gradle plugin %d)" % (block, agp))
                break
        else:
            sys.exit("ERROR: no \"android {\" block in Qt's build.gradle template")
    os.makedirs(args.out, exist_ok=True)
    out = os.path.join(args.out, "build.gradle")
    with open(out, "w", encoding="utf-8") as f:
        f.write(text)
    print("written: %s" % out)


def main():
    parser = argparse.ArgumentParser(description="AndroidManifest.xml and build.gradle from the Qt for Android kit's templates")
    parser.add_argument("kit", help="the Qt for Android kit, e.g. ~/Qt/6.12.0/android_arm64_v8a")
    parser.add_argument("--out", required=True, help="the folder the files go to")
    parser.add_argument("--label")
    parser.add_argument("--package")
    parser.add_argument("--icon")
    parser.add_argument("--orientation")
    parser.add_argument("--permission", action="append", default=[])
    parser.add_argument("--unpack-native-libs", action="store_true")
    parser.add_argument("--mark", default="CowKit make_android_manifest_qt.py",
                        help="the words put before a change's note in build.gradle")
    args = parser.parse_args()
    for name in args.permission:
        if not re.match(r"^[A-Z_]+$", name):
            sys.exit("ERROR: --permission %s: the name only, in capitals (e.g. VIBRATE)" % name)
    kit = os.path.expanduser(args.kit)
    make_manifest(kit, args)
    if args.unpack_native_libs:
        make_build_gradle(kit, args)


if __name__ == "__main__":
    main()
