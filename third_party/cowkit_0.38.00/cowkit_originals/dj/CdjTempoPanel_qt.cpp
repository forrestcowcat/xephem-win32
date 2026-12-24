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

// CdjTempoPanel_qt.cpp -- see CdjTempoPanel_qt.h. CowKit 0.37.35.55.05, requested by Forrest Cowcat; the code as it was
// in Nestopia Qt 1.540.48-103's BpmAdjust::Panel (NstQtBpmAdjust.cpp), the calls to its owner now the callbacks.

#include <cowkit_originals/dj/CdjTempoPanel_qt.h>
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>   // RhiUiQt::paintGlass

#include <QCloseEvent>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace cowkit::originals
{
namespace
{
const CdjTempoPanelQt::TempoRange s_aRanges_qt[CdjTempoPanelQt::nTempoRanges] = {
   {   6,  2, "\u00B16%"  },
   {  10,  5, "\u00B110%" },
   {  16,  5, "\u00B116%" },
   { 100, 50, "WIDE"      }
};

QLabel* caption_qt( const QString& so, QWidget* pParent, Qt::Alignment align = Qt::AlignCenter )
{
   QLabel* pLabel = new QLabel( so, pParent );
   pLabel->setAlignment( align );
   return pLabel;
}
}  // namespace


const CdjTempoPanelQt::TempoRange& CdjTempoPanelQt :: tempoRange( int n )
{
   return s_aRanges_qt[std::max( 0, std::min( int( nTempoRanges ) - 1, n ) )];
}


CdjTempoPanelQt :: CdjTempoPanelQt( QWidget* pMain, const QString& soNames, const QString& soTitle )
   : QWidget( pMain, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint ),   // glass, no frame
     pMain_( pMain )
{
   const auto name = [&soNames]( const char* sz ) { return soNames + QLatin1String( sz ); };
   const QString soWindow = name( "Adjust" );
   setObjectName( soWindow );
   setWindowTitle( QStringLiteral( "BPM" ) );
   setAttribute( Qt::WA_TranslucentBackground );   // the rounded glass (see paintEvent)

   // its parts in the glass's colors (the window's own sheet: over the Glass Theme's and the system's)
   const QString soSheet = QStringLiteral(
      "#W QLabel { color: #dee6f0; background: transparent; }"
      "#W QLabel#WTitle { color: #ffdc00; font-weight: bold; }"
      "#W QPushButton { color: #dee6f0; background: rgba(255,255,255,16); border: 1px solid rgba(110,200,255,110); border-radius: 6px; padding: 4px 6px; }"
      "#W QPushButton:hover { background: rgba(110,200,255,45); border-color: rgba(110,200,255,210); }"
      "#W QPushButton:pressed { background: rgba(110,200,255,85); }"
      "#W QPushButton:checked { background: rgba(160,32,240,95); border-color: rgba(200,130,255,230); }"
      "#W QPushButton:disabled { color: rgba(222,230,240,90); border-color: rgba(110,200,255,50); }"
      "#W QPushButton#WClose { border: none; background: transparent; padding: 0px 5px; font-size: 15px; }"
      "#W QPushButton#WClose:hover { color: #ffffff; background: rgba(255,70,70,110); border-radius: 5px; }"
      "#W QDoubleSpinBox { color: #dee6f0; background: rgba(0,0,0,90); border: 1px solid rgba(110,200,255,110); border-radius: 6px; padding: 3px; selection-background-color: rgba(110,200,255,120); }"
      "#W QDoubleSpinBox:disabled { color: rgba(222,230,240,110); border-color: rgba(110,200,255,50); }"
      "#W QSlider::groove:vertical { width: 6px; background: rgba(0,0,0,130); border: 1px solid rgba(110,200,255,100); border-radius: 3px; }"
      "#W QSlider::handle:vertical { height: 14px; margin: 0px -9px; border-radius: 4px; background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6ec8ff, stop:1 #a020f0); }"
      "#W QSlider::handle:vertical:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #9adcff, stop:1 #c070ff); }" );
   setStyleSheet( QString( soSheet ).replace( QLatin1String( "#WTitle" ), QLatin1Char( '#' ) + name( "Title" ) )
                     .replace( QLatin1String( "#WClose" ), QLatin1Char( '#' ) + name( "Close" ) )
                     .replace( QLatin1String( "#W " ), QLatin1Char( '#' ) + soWindow + QLatin1Char( ' ' ) ) );

   pSong_ = new QLabel( this );
   pTarget_ = new QDoubleSpinBox( this );
   pTempo_ = new QLabel( this );
   pRange_ = new QPushButton( this );
   pMasterTempo_ = new QPushButton( QStringLiteral( "MASTER TEMPO" ), this );
   pLed_ = new QLabel( this );
   pSlider_ = new QSlider( Qt::Vertical, this );

   QFont fontBig = font();
   fontBig.setPointSizeF( fontBig.pointSizeF() * 2.2 );
   fontBig.setBold( true );
   pSong_->setObjectName( name( "Song" ) );
   pSong_->setFont( fontBig );
   pSong_->setAlignment( Qt::AlignCenter );
   pSong_->setToolTip( QStringLiteral( "The tempo detected in the music, at the normal speed" ) );

   QPushButton* pHalf = new QPushButton( QStringLiteral( "\u00F72" ), this );    // ÷2
   QPushButton* pTwice = new QPushButton( QStringLiteral( "\u00D72" ), this );   // ×2
   pHalf->setObjectName( name( "Half" ) );
   pTwice->setObjectName( name( "Double" ) );
   pHalf->setToolTip( QStringLiteral( "Half the speed: WIDE, the slider at the top" ) );
   pTwice->setToolTip( QStringLiteral( "Twice the speed: WIDE, the slider at the bottom" ) );

   pRange_->setObjectName( name( "Range" ) );
   pRange_->setToolTip( QStringLiteral( "TEMPO: the slider's range, \u00B16 / \u00B110 / \u00B116 % or WIDE" ) );

   pMasterTempo_->setObjectName( name( "MasterTempo" ) );
   pMasterTempo_->setCheckable( true );
   pMasterTempo_->setToolTip( QStringLiteral( "On (red): the pitch stays when the tempo changes. Off: it goes with the tempo" ) );

   pLed_->setObjectName( name( "MasterTempoLight" ) );
   pLed_->setFixedSize( 14, 14 );

   pTarget_->setObjectName( name( "Target" ) );
   pTarget_->setDecimals( 1 );
   pTarget_->setSingleStep( 0.1 );
   pTarget_->setKeyboardTracking( false );
   pTarget_->setAlignment( Qt::AlignCenter );
   pTarget_->setButtonSymbols( QAbstractSpinBox::NoButtons );   // typed, or the slider (the glass has no room for the arrows)
   pTarget_->setSuffix( QStringLiteral( " BPM" ) );
   pTarget_->setToolTip( QStringLiteral( "The tempo it plays at: type it, or move the slider" ) );

   pTempo_->setObjectName( name( "Tempo" ) );
   pTempo_->setAlignment( Qt::AlignCenter );
   QFont fontMid = font();
   fontMid.setPointSizeF( fontMid.pointSizeF() * 1.4 );
   fontMid.setBold( true );
   pTempo_->setFont( fontMid );

   // the slider: the middle is 0 %, - at the top, + at the bottom, as on a CDJ
   pSlider_->setObjectName( name( "Slider" ) );
   pSlider_->setInvertedAppearance( true );   // the larger value (faster) at the bottom
   pSlider_->setInvertedControls( true );     // and the up key moves it up
   pSlider_->setTickPosition( QSlider::TicksLeft );
   pSlider_->setMinimumHeight( 240 );
   pSlider_->setToolTip( QStringLiteral( "TEMPO: the middle is the normal speed; up slower, down faster" ) );

   QPushButton* pReset = new QPushButton( QStringLiteral( "TEMPO\nRESET" ), this );
   pReset->setObjectName( name( "Reset" ) );
   pReset->setToolTip( QStringLiteral( "Back to the normal speed (0 %)" ) );

   // the layout, top to bottom
   QHBoxLayout* pHalfDouble = new QHBoxLayout;
   pHalfDouble->addWidget( pHalf );
   pHalfDouble->addWidget( pTwice );

   QHBoxLayout* pMaster = new QHBoxLayout;
   pMaster->addWidget( pMasterTempo_, 1 );
   pMaster->addWidget( pLed_ );

   // TEMPO RESET at the slider's middle, its left; the scale - 0 + between them
   QGridLayout* pFader = new QGridLayout;
   pFader->addWidget( pReset, 1, 0, Qt::AlignVCenter );
   pFader->addWidget( caption_qt( QStringLiteral( "\u2013" ), this, Qt::AlignRight | Qt::AlignTop ), 0, 1 );
   pFader->addWidget( caption_qt( QStringLiteral( "0" ), this, Qt::AlignRight | Qt::AlignVCenter ), 1, 1 );
   pFader->addWidget( caption_qt( QStringLiteral( "+" ), this, Qt::AlignRight | Qt::AlignBottom ), 2, 1 );
   pFader->addWidget( pSlider_, 0, 2, 3, 1, Qt::AlignHCenter );
   pFader->setRowStretch( 0, 1 );
   pFader->setRowStretch( 2, 1 );

   // no title bar: the title (in the yellow, as the HDR panel's) and a close button on the glass
   QLabel* pTitle = new QLabel( soTitle, this );
   pTitle->setObjectName( name( "Title" ) );
   QPushButton* pClose = new QPushButton( QStringLiteral( "\u00D7" ), this );   // ×
   pClose->setObjectName( name( "Close" ) );
   pClose->setToolTip( QStringLiteral( "Close (Esc)" ) );
   pClose->setCursor( Qt::PointingHandCursor );
   QHBoxLayout* pHead = new QHBoxLayout;
   pHead->addWidget( pTitle, 1 );
   pHead->addWidget( pClose );
   connect( pClose, &QPushButton::clicked, this, &QWidget::close );

   QVBoxLayout* pLayout = new QVBoxLayout( this );
   pLayout->setContentsMargins( 14, 10, 14, 14 );
   pLayout->addLayout( pHead );
   pLayout->addSpacing( 4 );
   pLayout->addWidget( caption_qt( QStringLiteral( "Song BPM" ), this ) );
   pLayout->addWidget( pSong_ );
   pLayout->addSpacing( 6 );
   pLayout->addWidget( caption_qt( QStringLiteral( "TEMPO" ), this ) );
   pLayout->addWidget( pRange_ );
   pLayout->addLayout( pMaster );
   pLayout->addLayout( pHalfDouble );
   pLayout->addSpacing( 6 );
   pLayout->addWidget( pTarget_ );
   pLayout->addWidget( pTempo_ );
   pLayout->addLayout( pFader, 1 );

   setFixedWidth( 180 );

   connect( pSlider_, &QSlider::valueChanged, this, [this]( int n ) { if ( fnSetTempo ) fnSetTempo( n ); } );
   connect( pTarget_, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), this, [this]( double d ) { onTarget( d ); } );
   connect( pHalf, &QPushButton::clicked, this, [this]() {
      if ( fnSetRange ) fnSetRange( nRangeWide );
      if ( fnSetTempo ) fnSetTempo( -10000 );
   } );
   connect( pTwice, &QPushButton::clicked, this, [this]() {
      if ( fnSetRange ) fnSetRange( nRangeWide );
      if ( fnSetTempo ) fnSetTempo( 10000 );
   } );
   connect( pReset, &QPushButton::clicked, this, [this]() { if ( fnTempoReset ) fnTempoReset(); } );
   connect( pRange_, &QPushButton::clicked, this, [this]() { if ( fnCycleRange ) fnCycleRange(); } );
   connect( pMasterTempo_, &QPushButton::toggled, this, [this]( bool bOn ) {
      if ( fnSetMasterTempo ) fnSetMasterTempo( bOn );
      refresh();
   } );

   if ( pMain_ ) pMain_->installEventFilter( this );
}


void CdjTempoPanelQt :: closeEvent( QCloseEvent* pEvent )
{
   pEvent->accept();
   if ( fnClosed ) fnClosed();
}


// the window looks as the "HDR Unavailable" panel; the slider's ticks drawn here (a styled slider draws none)
void CdjTempoPanelQt :: paintEvent( QPaintEvent* )
{
   QPainter painter( this );
   painter.setRenderHint( QPainter::Antialiasing );
   RhiUiQt::paintGlass( painter, QRectF( rect() ).adjusted( 1.5, 1.5, -1.5, -1.5 ) );

   const QRect rectSlider = pSlider_->geometry();
   const int nHandle = 14;                          // the style sheet's handle height
   const int nX = rectSlider.center().x() - 13;     // left of the groove
   for ( int k = 0; k <= 8; ++k ) {
      const double dY = rectSlider.top() + nHandle / 2.0 + ( rectSlider.height() - nHandle ) * k / 8.0;
      painter.setPen( QPen( k == 4 ? QColor( 110, 200, 255, 230 ) : QColor( 222, 230, 240, 110 ), k == 4 ? 2.0 : 1.0 ) );
      painter.drawLine( QPointF( nX - ( k == 4 ? 8 : 5 ), dY ), QPointF( nX, dY ) );
   }
}


void CdjTempoPanelQt :: showEvent( QShowEvent* pEvent )
{
   QWidget::showEvent( pEvent );
   QPropertyAnimation* pFade = new QPropertyAnimation( this, "windowOpacity", this );
   pFade->setDuration( 220 );
   pFade->setStartValue( 0.0 );
   pFade->setEndValue( 1.0 );
   pFade->setEasingCurve( QEasingCurve::InOutQuad );
   pFade->start( QAbstractAnimation::DeleteWhenStopped );
}


void CdjTempoPanelQt :: keyPressEvent( QKeyEvent* pEvent )
{
   if ( pEvent->key() == Qt::Key_Escape ) close();
   else QWidget::keyPressEvent( pEvent );
}


bool CdjTempoPanelQt :: eventFilter( QObject* pObject, QEvent* pEvent )
{
   // it stays at the main window's right side
   if ( pObject == pMain_ && isVisible() ) {
      switch ( pEvent->type() ) {
      case QEvent::Move:
      case QEvent::Resize:
      case QEvent::WindowStateChange:
         follow();
         break;
      default:
         break;
      }
   }
   return QWidget::eventFilter( pObject, pEvent );
}


void CdjTempoPanelQt :: onTarget( double dBpm )
{
   // the tempo typed: the speed is that over the song's tempo, both to a tenth of a BPM
   const double dSongBpm = fnSongBpm ? fnSongBpm() : 0.0;
   if ( dSongBpm <= 0 || !fnSetRatio ) return;
   // (a tempo beyond the range: refresh switches to one that takes it, as a DJ would)
   const long nTyped = std::lround( dBpm * 10 ), nSong10 = std::lround( dSongBpm * 10 );
   fnSetRatio( unsigned( nTyped ), unsigned( nSong10 ) );
}


void CdjTempoPanelQt :: follow()
{
   if ( !pMain_ ) return;
   const QRect rectFrame = pMain_->frameGeometry();
   resize( width(), std::max( 480, pMain_->geometry().height() ) );
   move( rectFrame.right() + 1, pMain_->geometry().top() );
}


void CdjTempoPanelQt :: refresh()
{
   const double dRatio = fnSpeedRatio ? fnSpeedRatio() : 1.0;
   const double dSongBpm = fnSongBpm ? fnSongBpm() : 0.0;

   const QSignalBlocker blockSlider( pSlider_ ), blockTarget( pTarget_ ), blockMaster( pMasterTempo_ );

   // a speed beyond the range (typed, or set elsewhere): the range that takes it
   int nRange = fnRange ? fnRange() : 1;
   while ( nRange < nRangeWide && std::abs( dRatio - 1 ) * 100 > tempoRange( nRange ).nPercent + 1e-9 ) ++nRange;
   if ( fnRange && nRange != fnRange() && fnSetRange ) fnSetRange( nRange );

   const TempoRange& range = tempoRange( nRange );
   pRange_->setText( QString::fromUtf8( range.szName ) );
   pSlider_->setRange( -range.nPercent * 100, range.nPercent * 100 );
   pSlider_->setSingleStep( range.nStep );
   pSlider_->setPageStep( range.nStep * 10 );
   pSlider_->setTickInterval( range.nPercent * 100 / 4 );
   pSlider_->setValue( int( std::lround( ( dRatio - 1 ) * 10000 ) ) );

   const bool bLocked = fnMasterTempo && fnMasterTempo();
   pMasterTempo_->setChecked( bLocked );
   pLed_->setStyleSheet( bLocked ? QStringLiteral( "border-radius: 7px; background: #ff2a2a; border: 1px solid #801010;" )
                                 : QStringLiteral( "border-radius: 7px; background: #3a1010; border: 1px solid #201010;" ) );

   if ( dSongBpm > 0 ) {
      pSong_->setText( QString::number( dSongBpm, 'f', 1 ) );
      pTarget_->setSpecialValueText( QString() );
      pTarget_->setEnabled( isEnabled() );
      pTarget_->setRange( dSongBpm * ( fnSlowestRatio ? fnSlowestRatio() : 0.5 ), dSongBpm * 2 );
      pTarget_->setValue( dSongBpm * dRatio );
   }
   else {
      pSong_->setText( QStringLiteral( "---" ) );
      pTarget_->setEnabled( false );
      pTarget_->setRange( 0, 0 );
      pTarget_->setSpecialValueText( QStringLiteral( "listening..." ) );
   }

   const double dPercent = ( dRatio - 1 ) * 100;
   pTempo_->setText( ( dPercent > 0 ? QStringLiteral( "+" ) : QString() ) + QString::number( dPercent, 'f', 2 ) + QStringLiteral( " %" ) );
}
}  // namespace cowkit::originals
