#!/usr/bin/env python3
# android_manifest_test.py -- CowKit 0.37.41.00, requested by Forrest Cowcat.  MIT License (see LICENSE);
# CowKit Copyright (c) 2026 Forrest Cowcat.
#
# cowkit_originals/android/tools/make_android_manifest_qt.py against stand-ins for the Qt for Android
# kit's two templates (written here with the placeholders Qt 6.12's have; not Qt's files): every
# change it is asked for is made, nothing else changes, a second kind of build.gradle gets the block
# added, wrong arguments stop it.
#   python3 android_manifest_test.py <path of make_android_manifest_qt.py>
import os
import subprocess
import sys
import tempfile

MANIFEST = '''<?xml version="1.0"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="org.qtproject.example" android:versionName="-- %%INSERT_VERSION_NAME%% --">
    <!-- %%INSERT_PERMISSIONS -->
    <!-- %%INSERT_FEATURES -->
    <application android:name="org.qtproject.qt.android.bindings.QtApplication" android:label="-- %%INSERT_APP_NAME%% --" android:icon="-- %%INSERT_APP_ICON%% --">
        <activity android:name="org.qtproject.qt.android.bindings.QtActivity" android:label="-- %%INSERT_APP_NAME%% --" android:screenOrientation="unspecified">
            <meta-data android:name="android.app.lib_name" android:value="-- %%INSERT_APP_LIB_NAME%% --"/>
        </activity>
    </application>
</manifest>
'''
GRADLE_612 = '''buildscript {
    dependencies {
        classpath 'com.android.tools.build:gradle:8.6.0'
    }
}
android {
    packagingOptions.jniLibs.useLegacyPackaging = legacyPackaging.toBoolean()
}
'''
GRADLE_PLAIN = '''buildscript {
    dependencies {
        classpath 'com.android.tools.build:gradle:7.4.1'
    }
}
android {
    namespace androidPackageName
}
'''

failed = 0
checks = 0


def check(what, ok):
    global failed, checks
    checks += 1
    if not ok:
        failed += 1
        print("FAIL: %s" % what)


def kit_with(root, name, gradle):
    kit = os.path.join(root, name)
    templates = os.path.join(kit, "src", "android", "templates")
    os.makedirs(templates)
    with open(os.path.join(templates, "AndroidManifest.xml"), "w", encoding="utf-8") as f:
        f.write(MANIFEST)
    with open(os.path.join(templates, "build.gradle"), "w", encoding="utf-8") as f:
        f.write(gradle)
    return kit


def run(script, arguments):
    return subprocess.run([sys.executable, script] + arguments, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          universal_newlines=True)


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: python3 android_manifest_test.py <make_android_manifest_qt.py>")
    script = sys.argv[1]
    with tempfile.TemporaryDirectory() as root:
        kit = kit_with(root, "kit612", GRADLE_612)
        icon = os.path.join(root, "my icon.png")
        with open(icon, "wb") as f:
            f.write(b"\x89PNG stand-in")

        # 1. everything asked for
        out = os.path.join(root, "out1", "package")
        r = run(script, [kit, "--out", out, "--label", "My Program", "--package", "com.example.my_program", "--icon", icon,
                         "--orientation", "sensorLandscape", "--permission", "MANAGE_EXTERNAL_STORAGE", "--permission", "VIBRATE",
                         "--unpack-native-libs", "--mark", "[patched] test"])
        check("1: exit 0 (%s)" % r.stdout.strip()[-200:], r.returncode == 0)
        m = read(os.path.join(out, "AndroidManifest.xml"))
        check("1: the two permissions, in the order given, before Qt's placeholder",
              '    <uses-permission android:name="android.permission.MANAGE_EXTERNAL_STORAGE"/>\n'
              '    <uses-permission android:name="android.permission.VIBRATE"/>\n'
              '    <!-- %%INSERT_PERMISSIONS -->' in m)
        check("1: the label in both places", m.count('android:label="My Program"') == 2 and "INSERT_APP_NAME" not in m)
        check("1: the icon", 'android:icon="@drawable/icon"' in m and "INSERT_APP_ICON" not in m)
        with open(os.path.join(out, "res", "drawable", "icon.png"), "rb") as f:
            check("1: the icon's file", f.read() == b"\x89PNG stand-in")
        check("1: the orientation", 'android:screenOrientation="sensorLandscape"' in m and "unspecified" not in m)
        check("1: the package", 'package="com.example.my_program"' in m and "org.qtproject.example" not in m)
        check("1: Qt's other placeholders untouched", "-- %%INSERT_VERSION_NAME%% --" in m and "<!-- %%INSERT_FEATURES -->" in m
              and "-- %%INSERT_APP_LIB_NAME%% --" in m)
        g = read(os.path.join(out, "build.gradle"))
        check("1: build.gradle unpacks the native libraries",
              "useLegacyPackaging = true   // [patched] test: was legacyPackaging.toBoolean()" in g and "= legacyPackaging.toBoolean()" not in g)
        check("1: build.gradle otherwise as the template", g.replace(
              "useLegacyPackaging = true   // [patched] test: was legacyPackaging.toBoolean()",
              "useLegacyPackaging = legacyPackaging.toBoolean()") == GRADLE_612)

        # 2. nothing asked for: the manifest is the template; no build.gradle
        out = os.path.join(root, "out2")
        r = run(script, [kit, "--out", out])
        check("2: exit 0", r.returncode == 0)
        check("2: the manifest is the template", read(os.path.join(out, "AndroidManifest.xml")) == MANIFEST)
        check("2: no build.gradle", not os.path.exists(os.path.join(out, "build.gradle")))

        # 3. a build.gradle without the line: the block is added, named for the plugin's version
        kit7 = kit_with(root, "kit_plain", GRADLE_PLAIN)
        out = os.path.join(root, "out3")
        r = run(script, [kit7, "--out", out, "--unpack-native-libs"])
        g = read(os.path.join(out, "build.gradle"))
        check("3: exit 0", r.returncode == 0)
        check("3: packagingOptions block for Android Gradle plugin 7",
              "android {\n    // CowKit make_android_manifest_qt.py: the native libraries unpacked at install" in g
              and "    packagingOptions {\n        jniLibs {\n            useLegacyPackaging = true\n        }\n    }\n" in g)

        # 4. it stops on what it cannot do
        out = os.path.join(root, "out4")
        check("4: not a kit", run(script, [os.path.join(root, "nokit"), "--out", out]).returncode != 0)
        check("4: a package name that is none", run(script, [kit, "--out", out, "--package", "consed"]).returncode != 0)
        check("4: a permission with its prefix", run(script, [kit, "--out", out, "--permission", "android.permission.VIBRATE"]).returncode != 0)
        check("4: an icon that is not there", run(script, [kit, "--out", out, "--icon", os.path.join(root, "none.png")]).returncode != 0)
        check("4: a label with a quote", run(script, [kit, "--out", out, "--label", 'a "b"']).returncode != 0)
        check("4: nothing written by the refused runs", not os.path.exists(os.path.join(out, "AndroidManifest.xml")))

    print("android_manifest_test: %d checks, %d failed" % (checks, failed))
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
