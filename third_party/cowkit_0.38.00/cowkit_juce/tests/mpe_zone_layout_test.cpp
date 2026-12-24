/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file uses only the C++ standard library.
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

#include "cowkit_juce/juce_audio_basics/mpe/MPEZoneLayout.h"

#include <QObject>
#include <QTest>

using cowkit::juce::MPEZoneLayout;
using cowkit::juce::MidiMessage;

namespace {
  // RPN 6 (MPE configuration) with the given number of member channels.
  void sendMcm(MPEZoneLayout& layout, int channel, int num_members) {
    int status = 0xb0 | (channel - 1);
    layout.processNextMidiEvent(MidiMessage(status, 101, 0));
    layout.processNextMidiEvent(MidiMessage(status, 100, 6));
    layout.processNextMidiEvent(MidiMessage(status, 6, num_members));
  }
}

class MPEZoneLayoutTest : public QObject {
  Q_OBJECT

  private slots:
    void initialisation() {
      MPEZoneLayout layout;
      QVERIFY(!layout.getLowerZone().isActive());
      QVERIFY(!layout.getUpperZone().isActive());
      QVERIFY(layout.getLowerZone().isLowerZone());
      QVERIFY(layout.getUpperZone().isUpperZone());
    }

    void lowerZoneChannels() {
      MPEZoneLayout layout;
      layout.setLowerZone(7);
      MPEZoneLayout::Zone lower = layout.getLowerZone();
      QVERIFY(lower.isActive());
      QCOMPARE(lower.getMasterChannel(), 1);
      QCOMPARE(lower.getFirstMemberChannel(), 2);
      QCOMPARE(lower.getLastMemberChannel(), 8);
      QCOMPARE(lower.perNotePitchbendRange, 48);
      QCOMPARE(lower.masterPitchbendRange, 2);
    }

    void upperZoneChannels() {
      MPEZoneLayout layout;
      layout.setUpperZone(3, 24, 12);
      MPEZoneLayout::Zone upper = layout.getUpperZone();
      QCOMPARE(upper.getMasterChannel(), 16);
      QCOMPARE(upper.getFirstMemberChannel(), 15);
      QCOMPARE(upper.getLastMemberChannel(), 13);
      QCOMPARE(upper.perNotePitchbendRange, 24);
      QCOMPARE(upper.masterPitchbendRange, 12);
    }

    void allFifteenToLowerZone() {
      // what Vital's MidiManager does at start-up
      MPEZoneLayout layout;
      layout.setLowerZone(15);
      QCOMPARE(layout.getLowerZone().numMemberChannels, 15);
      QCOMPARE(layout.getLowerZone().getLastMemberChannel(), 16);
      QCOMPARE(layout.getUpperZone().numMemberChannels, -1);
      QVERIFY(!layout.getUpperZone().isActive());
    }

    void zonesShareChannels() {
      MPEZoneLayout layout;
      layout.setLowerZone(5);
      layout.setUpperZone(5);
      QCOMPARE(layout.getLowerZone().numMemberChannels, 5);
      QCOMPARE(layout.getUpperZone().numMemberChannels, 5);
      layout.setUpperZone(10);    // 5 + 10 = 15: lower gets 14 - 10
      QCOMPARE(layout.getLowerZone().numMemberChannels, 4);
      QCOMPARE(layout.getUpperZone().numMemberChannels, 10);
      layout.setLowerZone(0);     // 0 members: upper zone untouched
      QCOMPARE(layout.getUpperZone().numMemberChannels, 10);
    }

    void limits() {
      MPEZoneLayout layout;
      layout.setLowerZone(20, 100, -3);
      QCOMPARE(layout.getLowerZone().numMemberChannels, 15);
      QCOMPARE(layout.getLowerZone().perNotePitchbendRange, 96);
      QCOMPARE(layout.getLowerZone().masterPitchbendRange, 0);
      layout.clearAllZones();
      QVERIFY(!layout.getLowerZone().isActive());
      QVERIFY(!layout.getUpperZone().isActive());
    }

    void configurationMessages() {
      MPEZoneLayout layout;
      sendMcm(layout, 1, 7);
      QCOMPARE(layout.getLowerZone().numMemberChannels, 7);
      sendMcm(layout, 16, 3);
      QCOMPARE(layout.getUpperZone().numMemberChannels, 3);
      sendMcm(layout, 5, 2);      // not a master channel: ignored
      QCOMPARE(layout.getLowerZone().numMemberChannels, 7);
      QCOMPARE(layout.getUpperZone().numMemberChannels, 3);
      sendMcm(layout, 1, 16);     // 16 or more: ignored
      QCOMPARE(layout.getLowerZone().numMemberChannels, 7);
      sendMcm(layout, 1, 0);      // switch the lower zone off
      QVERIFY(!layout.getLowerZone().isActive());
    }

    void configurationResetsPitchbendRanges() {
      MPEZoneLayout layout;
      layout.setLowerZone(4, 12, 7);
      sendMcm(layout, 1, 6);
      QCOMPARE(layout.getLowerZone().perNotePitchbendRange, 48);
      QCOMPARE(layout.getLowerZone().masterPitchbendRange, 2);
    }

    void otherMessagesIgnored() {
      MPEZoneLayout layout;
      layout.processNextMidiEvent(MidiMessage(0x90, 60, 100));
      layout.processNextMidiEvent(MidiMessage(0xb0, 1, 64));
      layout.processNextMidiEvent(MidiMessage(0xb0, 6, 5));   // no RPN number yet
      QVERIFY(!layout.getLowerZone().isActive());
      // NRPN 6 also counts (no NRPN check, as in the class it replaces)
      layout.processNextMidiEvent(MidiMessage(0xb0, 99, 0));
      layout.processNextMidiEvent(MidiMessage(0xb0, 98, 6));
      layout.processNextMidiEvent(MidiMessage(0xb0, 6, 4));
      QCOMPARE(layout.getLowerZone().numMemberChannels, 4);
      // a pitch bend range RPN (RPN 0) does not change the zones
      layout.processNextMidiEvent(MidiMessage(0xb0, 101, 0));
      layout.processNextMidiEvent(MidiMessage(0xb0, 100, 0));
      layout.processNextMidiEvent(MidiMessage(0xb0, 6, 24));
      QCOMPARE(layout.getLowerZone().numMemberChannels, 4);
      QCOMPARE(layout.getLowerZone().masterPitchbendRange, 2);
    }
};

int runMPEZoneLayoutTest(int argc, char** argv) {
  MPEZoneLayoutTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "mpe_zone_layout_test.moc"
