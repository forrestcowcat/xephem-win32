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

// CowKit 0.37.35.02 (requested by Forrest Cowcat: "原版 win32 有 qt 没有的东西 你也要收进猫包"): from Nestopia Qt
// 1.540.93 (NstQtDialogUnits, 1.540.07), where it was the port's own code: what the original's Win32 had and Qt has not. The notes
// below are that file's; "the original" is Nestopia 1.40.

// See DialogUnits_qt.h.

#include "DialogUnits_qt.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QtMath>
#include <QLabel>
#include <QLineEdit>
#include <QGroupBox>
#include <QPushButton>
#include <QRadioButton>
#include <QStyle>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVariant>

namespace cowkit::originals
{
	namespace DialogUnits
	{
		int MulDiv(int a,int b,int c)
		{
			// 64-bit intermediate, as in Win32 (a * b may not fit in an int)
			const qint64 v = qint64(a) * b;
			qint64 q = (v < 0 ? -v : v) / c;
			const qint64 r = (v < 0 ? -v : v) % c;

			if (2 * r >= c)
				++q;

			return int(v < 0 ? -q : q);
		}

		QFont DialogFont(const QDialog& dialog)
		{
			const QFont system( QApplication::font() );
			const QString kind( dialog.property("nstFontKind").toString() );

			if (kind == QLatin1String("fixed"))
			{
				// the one Fixedsys dialog (image info): system fixed font, system size
				QFont fixed( QFontDatabase::systemFont( QFontDatabase::FixedFont ) );
				fixed.setPointSizeF( system.pointSizeF() );
				return fixed;
			}

			QFont font( system );
			const int points = dialog.property("nstFontPointSize").toInt();

			// The templates were drawn for an 8 pt font; one asked for 10 pt (the launcher).
			// Keep that ratio on top of whatever size the system font has.
			if (points > 0 && points != 8 && system.pointSizeF() > 0)
				font.setPointSizeF( system.pointSizeF() * points / 8.0 );

			return font;
		}

		Base Measure(const QFont& font)
		{
			const QFontMetrics metrics( font );

			// GdiGetCharDimensions: width of the 52 letters, averaged the way Windows does
			static const QString letters( QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") );
			const int width = metrics.horizontalAdvance( letters );

			Base base;
			base.cx = (width / 26 + 1) / 2;
			base.cy = metrics.height();
			return base;
		}

		QRect Map(const QRect& dlu,Base base)
		{
			return QRect
			(
				MulDiv( dlu.x(),      base.cx, 4 ),
				MulDiv( dlu.y(),      base.cy, 8 ),
				MulDiv( dlu.width(),  base.cx, 4 ),
				MulDiv( dlu.height(), base.cy, 8 )
			);
		}

		int NeededWidth(const QWidget& widget)
		{
			if (const QLabel* const label = qobject_cast<const QLabel*>(&widget))
			{
				// only labels that were a single line in the original (8 DLU high is one line)
				const QRect dlu( label->property("nstDlu").toRect() );

				if (label->text().isEmpty() || label->property("nstIcon").toBool() || dlu.height() >= 16)
					return 0;

				// fractional advances rounded up, so the last letter is never cut
				return qCeil( QFontMetricsF( label->font() ).horizontalAdvance( label->text() ) ) + 2 * (label->frameWidth() + label->margin());
			}

			if (const QAbstractButton* const button = qobject_cast<const QAbstractButton*>(&widget))
			{
				if (button->text().isEmpty())
					return 0;

				// what is drawn: '&&' is one '&', a single '&' only underlines
				QString shown( button->text() );
				shown.replace( QLatin1String("&&"), QLatin1String("\x01") ).remove( QLatin1Char('&') ).replace( QLatin1Char('\x01'), QLatin1Char('&') );

				int need = qCeil( QFontMetricsF( button->font() ).horizontalAdvance( shown ) );
				const QStyle* const style = button->style();

				if (qobject_cast<const QCheckBox*>(button))
				{
					need += style->pixelMetric( QStyle::PM_IndicatorWidth, nullptr, button )
					      + style->pixelMetric( QStyle::PM_CheckBoxLabelSpacing, nullptr, button );
				}
				else if (qobject_cast<const QRadioButton*>(button))
				{
					need += style->pixelMetric( QStyle::PM_ExclusiveIndicatorWidth, nullptr, button )
					      + style->pixelMetric( QStyle::PM_RadioButtonLabelSpacing, nullptr, button );
				}
				else
				{
					// push button: the text may go up to the button's edge area, as in Win32
					need += style->pixelMetric( QStyle::PM_ButtonMargin, nullptr, button );
				}

				return need;
			}

			return 0;
		}

		namespace
		{
			// Widens one caption control into free space (see Apply in the header)
			void Fit(QWidget& widget)
			{
				const int need = NeededWidth( widget );

				if (need <= widget.width() || !widget.parentWidget())
					return;

				const int extra = need - widget.width();
				const QRect bounds( widget.parentWidget()->rect() );

				bool centered = qobject_cast<const QPushButton*>(&widget) != nullptr;

				if (const QLabel* const label = qobject_cast<const QLabel*>(&widget))
				{
					if (label->alignment() & Qt::AlignHCenter)
						centered = true;
					else if (label->alignment() & Qt::AlignRight)
						centered = false;   // grow to the left below
				}

				const QRect now( widget.geometry() );
				QRect tries[3];
				int count = 0;

				if (centered)
					tries[count++] = now.adjusted( -extra / 2, 0, extra - extra / 2, 0 );

				tries[count++] = now.adjusted( 0, 0, extra, 0 );    // to the right
				tries[count++] = now.adjusted( -extra, 0, 0, 0 );   // to the left

				for (int i = 0; i < count; ++i)
				{
					const QRect& r = tries[i];

					if (!bounds.contains( r ))
						continue;

					bool free = true;

					for (QObject* const object : widget.parentWidget()->children())
					{
						if (object == &widget || !object->isWidgetType())
							continue;

						const QWidget* const sibling = static_cast<const QWidget*>(object);

						// a group box the control sits next to counts, its own parent doesn't
						if (!sibling->isHidden() && sibling->geometry().intersects( r ) && !sibling->geometry().intersects( now ))
						{
							free = false;
							break;
						}
					}

					if (free)
					{
						widget.setGeometry( r );
						return;
					}
				}

				// 1.540.86 (requested by Forrest Cowcat: Windows 11's Microsoft YaHei UI 9 pt, IDD_INPUT's "Allow up/down &&
				// left/right simultaneously" needed 271 px, had 254): no room inside the group box the control sits in:
				// the group box grows into free space beside it (to the right, else to the left), the control with it
				if (QGroupBox* const box = qobject_cast<QGroupBox*>(widget.parentWidget()))
				{
					if (QWidget* const outer = box->parentWidget())
					{
						const QRect was( box->geometry() );
						const QRect grown[2] = { was.adjusted( 0, 0, extra, 0 ), was.adjusted( -extra, 0, 0, 0 ) };

						for (const QRect& r : grown)
						{
							if (!outer->rect().contains( r ))
								continue;

							bool free = true;

							for (QObject* const object : outer->children())
							{
								if (object == box || !object->isWidgetType())
									continue;

								const QWidget* const sibling = static_cast<const QWidget*>(object);

								if (!sibling->isHidden() && sibling->geometry().intersects( r ) && !sibling->geometry().intersects( was ))
								{
									free = false;
									break;
								}
							}

							if (free)
							{
								box->setGeometry( r );
								widget.setGeometry( now.adjusted( 0, 0, extra, 0 ) );
								return;
							}
						}
					}
				}
			}

			void FitAll(QWidget& parent)
			{
				for (QObject* const child : parent.children())
				{
					if (child->isWidgetType())
					{
						Fit( *static_cast<QWidget*>(child) );
						FitAll( *static_cast<QWidget*>(child) );
					}
				}
			}

			// ES_UPPERCASE: Windows converts each character as it is typed
			void MakeUpperCase(QLineEdit& edit)
			{
				QObject::connect( &edit, &QLineEdit::textEdited, &edit, [&edit](const QString& text)
				{
					const QString upper( text.toUpper() );

					if (upper != text)
					{
						const int cursor = edit.cursorPosition();
						edit.setText( upper );
						edit.setCursorPosition( cursor );
					}
				});
			}

			void Place(QWidget& widget,const QRect& parentPixels,Base base)
			{
				const QVariant dlu( widget.property("nstDlu") );

				if (!dlu.isValid())
					return;

				// Map the absolute rectangle and subtract the parent's, like Windows maps every
				// control in dialog coordinates (keeps the same 1-pixel rounding as the original)
				const QRect pixels( Map( dlu.toRect(), base ) );
				QRect geometry( pixels.translated( -parentPixels.topLeft() ) );

				if (QComboBox* const combo = qobject_cast<QComboBox*>(&widget))
				{
					// Windows sizes a combo box's selection field from its font, not from the
					// template (whose height includes the drop-down list)
					geometry.setHeight( combo->sizeHint().height() );
				}

				widget.setGeometry( geometry );

				if (QLineEdit* const edit = qobject_cast<QLineEdit*>(&widget))
				{
					if (edit->property("nstNumber").toBool())
						edit->setValidator( new QRegularExpressionValidator( QRegularExpression( QStringLiteral("[0-9]*") ), edit ) );

					if (edit->property("nstUpperCase").toBool())
						MakeUpperCase( *edit );
				}

				for (QObject* const child : widget.children())
				{
					if (child->isWidgetType())
						Place( *static_cast<QWidget*>(child), pixels, base );
				}
			}
		}

		void Apply(QDialog& dialog)
		{
			const QFont font( DialogFont( dialog ) );

			if (font != QApplication::font())
				dialog.setFont( font );

			const Base base( Measure( font ) );

			Qt::WindowFlags flags = Qt::Dialog | Qt::WindowTitleHint | Qt::CustomizeWindowHint;

			if (dialog.property("nstSysMenu").toBool())
				flags |= Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint;

			if (dialog.property("nstMinimizeBox").toBool())
				flags |= Qt::WindowMinimizeButtonHint;

			if (dialog.property("nstMaximizeBox").toBool())
				flags |= Qt::WindowMaximizeButtonHint;

			if (dialog.property("nstToolWindow").toBool())
				flags = (flags & ~Qt::Dialog) | Qt::Tool;

			dialog.setWindowFlags( flags );

			const QRect size( Map( dialog.property("nstDlu").toRect(), base ) );

			for (QObject* const child : dialog.children())
			{
				if (child->isWidgetType())
					Place( *static_cast<QWidget*>(child), QRect(), base );
			}

			if (dialog.property("nstResizable").toBool())
			{
				// WS_THICKFRAME: resizable by its border (no size grip, as in the original)
				dialog.resize( size.size() );
			}
			else
			{
				dialog.setFixedSize( size.size() );
			}

			// after the dialog has its final size, so the free space is known
			FitAll( dialog );
		}
	}
}
