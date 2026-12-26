/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// gui_main.cpp -- CowKit 0.5.0: runs every cowkit_juce _qt test class (a QApplication; offscreen
// unless QT_QPA_PLATFORM says otherwise). The exit code is the number of classes with failures.

#include <QApplication>

int runPathFunctionsTest(int argc, char** argv);
int runDrawableTest(int argc, char** argv);
int runComponentColoursTest(int argc, char** argv);
int runColourFunctionsTest(int argc, char** argv);
int runGlyphArrangementTest(int argc, char** argv);
int runLookAndFeelTest(int argc, char** argv);
int runSliderTest(int argc, char** argv);
int runButtonTest(int argc, char** argv);
int runListenerListTest(int argc, char** argv);
int runGraphicsFunctionsTest(int argc, char** argv);
int runStringFunctionsTest(int argc, char** argv);
int runComponentHierarchyTest(int argc, char** argv);
int runViewportTest(int argc, char** argv);
int runComponentBoundsConstrainerTest(int argc, char** argv);
int runFileFunctionsTest(int argc, char** argv);
int runMouseInputSourceTest(int argc, char** argv);
int runCallOutBoxTest(int argc, char** argv);
int runFileDragAndDropTargetTest(int argc, char** argv);
int runMemoryBlockFunctionsTest(int argc, char** argv);
int runURLTest(int argc, char** argv);
int runKeyPressTest(int argc, char** argv);
int runWidgetsTest(int argc, char** argv);
#if defined(COWKIT_TEST_AUDIO_DEVICES)
int runAudioDeviceManagerTest(int argc, char** argv);
int runAudioDeviceSelectorTest(int argc, char** argv);
#endif
int runZipFileTest(int argc, char** argv);

int main(int argc, char** argv) {
  if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "offscreen");
#ifdef _WIN32
  // CowKit 0.10.2 (requested by Forrest Cowcat): on Windows the offscreen platform looks for fonts only in
  // Qt's own lib/fonts folder, which Qt no longer fills, so it had none and drew no text
  // ("QFontDatabase: Cannot find font directory"); it is pointed at Windows' fonts. (On Linux it uses
  // fontconfig, the system's fonts.) The offscreen platform stays, so that the pictures do not depend
  // on the screen's scaling, as on Linux.
  if (!qEnvironmentVariableIsSet("QT_QPA_FONTDIR") && qEnvironmentVariableIsSet("WINDIR"))
    qputenv("QT_QPA_FONTDIR", (qEnvironmentVariable("WINDIR") + QStringLiteral("\\Fonts")).toLocal8Bit());
#endif
  QApplication app(argc, argv);
  int failed = 0;
  failed += runPathFunctionsTest(argc, argv) != 0;
  failed += runDrawableTest(argc, argv) != 0;
  failed += runComponentColoursTest(argc, argv) != 0;
  failed += runColourFunctionsTest(argc, argv) != 0;
  failed += runGlyphArrangementTest(argc, argv) != 0;
  failed += runLookAndFeelTest(argc, argv) != 0;
  failed += runSliderTest(argc, argv) != 0;
  failed += runButtonTest(argc, argv) != 0;
  failed += runListenerListTest(argc, argv) != 0;
  failed += runGraphicsFunctionsTest(argc, argv) != 0;
  failed += runStringFunctionsTest(argc, argv) != 0;
  failed += runComponentHierarchyTest(argc, argv) != 0;
  failed += runViewportTest(argc, argv) != 0;
  failed += runComponentBoundsConstrainerTest(argc, argv) != 0;
  failed += runFileFunctionsTest(argc, argv) != 0;
  failed += runMouseInputSourceTest(argc, argv) != 0;
  failed += runCallOutBoxTest(argc, argv) != 0;
  failed += runFileDragAndDropTargetTest(argc, argv) != 0;
  failed += runMemoryBlockFunctionsTest(argc, argv) != 0;
  failed += runURLTest(argc, argv) != 0;
  failed += runKeyPressTest(argc, argv) != 0;
  failed += runWidgetsTest(argc, argv) != 0;
#if defined(COWKIT_TEST_AUDIO_DEVICES)
  failed += runAudioDeviceManagerTest(argc, argv) != 0;
  failed += runAudioDeviceSelectorTest(argc, argv) != 0;
#endif
  failed += runZipFileTest(argc, argv) != 0;
  return failed;
}
