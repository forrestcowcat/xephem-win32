/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// CdjTempoPanel_qt.h -- CowKit 0.37.35.55.05 (requested by Forrest Cowcat), from Nestopia Qt's BPM Adjust window
// (1.540.48; its look 1.540.54; ÷2 / ×2 2026-11-17), where it was the port's own code: a tall floating window beside
// the program's main window, laid out and worked like the tempo section of a Pioneer CDJ:
//   * the TEMPO slider: the middle is the normal speed (0 %), up is slower (-), down is faster (+); it moves in the
//     steps of the range in use; the ticks drawn beside it, the middle one blue
//   * TEMPO ±6 / ±10 / ±16 / WIDE: the slider's range (tempoRange) and its step: 0.02 %, 0.05 %, 0.05 %, 0.5 %
//   * TEMPO RESET, left of the slider at its middle
//   * MASTER TEMPO with its red light (the pitch kept)
//   * ÷2 / ×2: WIDE, the slider all the way up / down
//   * above them the song's tempo (big), the tempo it plays at (typed: a ratio of tenths of a BPM) and the percent
// The window: no frame, dark glass with rounded corners (RhiUiQt::paintGlass), the title in yellow, a close button
// (and Esc), it fades in; it stays at the main window's right side (follow()). What the knobs do is the program's:
// the callbacks below; refresh() shows what they say now. The text English only.
// Qt 6 Widgets.
#ifndef COWKIT_ORIGINALS_DJ_CDJ_TEMPO_PANEL_QT_H
#define COWKIT_ORIGINALS_DJ_CDJ_TEMPO_PANEL_QT_H

#include <QString>
#include <QWidget>
#include <functional>

QT_FORWARD_DECLARE_CLASS(QLabel)
QT_FORWARD_DECLARE_CLASS(QDoubleSpinBox)
QT_FORWARD_DECLARE_CLASS(QPushButton)
QT_FORWARD_DECLARE_CLASS(QSlider)

namespace cowkit::originals
{
class CdjTempoPanelQt : public QWidget {
public:
   // the four ranges, as on a CDJ; WIDE is ±100 % (the program may stop the slow end sooner: fnSetTempo)
   struct TempoRange {
      int nPercent;      // ± the slider's ends, in percent
      int nStep;         // its step, in hundredths of a percent
      const char* szName;
   };
   enum { nTempoRanges = 4, nRangeWide = 3 };
   static const TempoRange& tempoRange( int n );

   // pMain: the window it stays beside; soNames: its object names' start (the window soNames + "Adjust", its parts
   // soNames + "Song", "Target", "Tempo", "Range", "MasterTempo", "MasterTempoLight", "Slider", "Reset", "Half",
   // "Double", "Title", "Close"), e.g. "NstBpm"; soTitle: on the glass, e.g. "BPM ADJUST"
   CdjTempoPanelQt( QWidget* pMain, const QString& soNames, const QString& soTitle );

   // what is now: the speed over the normal one; the song's tempo at the normal speed (0: not known); the slowest
   // speed ratio the typed tempo may ask for; the range (0 .. 3); MASTER TEMPO on
   std::function<double()> fnSpeedRatio;
   std::function<double()> fnSongBpm;
   std::function<double()> fnSlowestRatio;
   std::function<int()> fnRange;
   std::function<void( int )> fnSetRange;
   std::function<bool()> fnMasterTempo;
   // what the knobs ask: the slider (hundredths of a percent; ÷2 / ×2: WIDE and -10000 / +10000), the typed tempo
   // (its tenths over the song's tenths), TEMPO RESET, the range button, MASTER TEMPO; the window closed (the
   // program's menu item)
   std::function<void( int )> fnSetTempo;
   std::function<void( unsigned, unsigned )> fnSetRatio;
   std::function<void()> fnTempoReset;
   std::function<void()> fnCycleRange;
   std::function<void( bool )> fnSetMasterTempo;
   std::function<void()> fnClosed;

   // show what the callbacks say now (a speed beyond the range: the range that takes it, through fnSetRange)
   void refresh();
   // at the main window's right side, at least 480 high
   void follow();

protected:
   void closeEvent( QCloseEvent* pEvent ) override;
   void paintEvent( QPaintEvent* pEvent ) override;
   void showEvent( QShowEvent* pEvent ) override;
   void keyPressEvent( QKeyEvent* pEvent ) override;
   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;

private:
   void onTarget( double dBpm );

   QWidget* const pMain_;
   QLabel* pSong_ = nullptr;
   QDoubleSpinBox* pTarget_ = nullptr;
   QLabel* pTempo_ = nullptr;
   QPushButton* pRange_ = nullptr;
   QPushButton* pMasterTempo_ = nullptr;
   QLabel* pLed_ = nullptr;
   QSlider* pSlider_ = nullptr;
};
}  // namespace cowkit::originals

#endif
