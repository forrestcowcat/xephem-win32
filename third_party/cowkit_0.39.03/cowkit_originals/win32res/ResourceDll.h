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

// CowKit 0.37.35.03 (requested by Forrest Cowcat: "原版 win32 有 qt 没有的东西 你也要收进猫包"): from Nestopia Qt
// 1.540.94 (NstQtLanguagePack, 1.540.14), where it was the port's own code: Windows' resource loader (LoadLibrary +
// FindResource) for a resource-only DLL, read from the file itself. What stays in Nestopia (its LanguagePack, a
// ResourceDll): putting a dialog's text and layout on its .ui dialogs, and its own changes to the packs' text.
//
// Reads a resource-only Windows DLL (a language plug-in, Nestopia's language\*.nlg ...): its dialogs (DIALOGEX), menus
// (MENU), string table and version resource. It reads the file's resource section itself (PE format), so:
//   * a 64-bit program can read a 32-bit DLL (LoadLibrary would refuse it), and the other way round,
//   * it works the same on every platform,
//   * no code in the file is ever run.
// Formats: Microsoft PE/COFF specification; DLGTEMPLATEEX / DLGITEMTEMPLATEEX; MENUITEMTEMPLATE; string tables in blocks
// of 16. Every read is bounds-checked; a damaged file is reported (Error()), not trusted. Qt Core only.

#pragma once

#include <vector>
#include <QByteArray>
#include <QHash>
#include <QRect>
#include <QString>

namespace cowkit::originals
{
	class ResourceDll
	{
	public:

		bool Load(const QString& file); // false: see Error()
		void Clear();

		struct DialogControl
		{
			quint32 id;          // IDC_xxx; 0xFFFF / 0xFFFFFFFF = IDC_STATIC (-1)
			quint16 classAtom;   // 0x80 button, 0x81 edit, 0x82 static, 0x83 list box, 0x84 scroll bar, 0x85 combo box; 0 = named class
			QString className;   // when classAtom is 0 (msctls_trackbar32, SysListView32 ...)
			QString text;        // the translated caption ("" if it is a resource ordinal)
			QRect dlu;           // position and size in dialog units, as the translator laid it out
			quint32 style;
			quint32 exStyle;
		};

		struct Dialog
		{
			QString caption;
			QString fontName;    // as written in the pack (宋体 9, 新細明體 9, MS Shell Dlg 8 ...); the port still uses the system font
			quint16 pointSize;
			QRect dlu;
			quint32 style;
			std::vector<DialogControl> controls; // in template order (= tab order)
		};

		enum MenuKind : unsigned char // (Nestopia: the same values as its QtPort::Menus::Kind)
		{
			MENU_POPUP,
			MENU_COMMAND,
			MENU_SEPARATOR
		};

		struct MenuEntry
		{
			unsigned char depth;
			MenuKind kind;
			quint16 id;
			QString text;
		};

		bool GetDialog(unsigned int id,Dialog&) const;                 // id = IDD_xxx
		bool GetMenu(unsigned int id,std::vector<MenuEntry>&) const;   // id = the MENU resource; the entries in template order
		bool GetString(unsigned int id,QString&) const;                // id = IDS_xxx

		// 1.540.16: the version resource (VS_FIXEDFILEINFO) of a pack, for Resource::Version:
		// file version MS / LS, product version MS / LS. False if the file has none.

		static bool ReadVersion(const QString& file,quint32 (&numbers)[4]);

	private:

		QHash<quint32,QByteArray> dialogs;
		QHash<quint32,QByteArray> menus;
		QHash<quint32,QString> strings;
		QByteArray version;                 // 1.540.16: the RT_VERSION resource, if any
		QString file;
		QString error;

	public:

		bool IsLoaded() const
		{
			return !dialogs.isEmpty() || !menus.isEmpty() || !strings.isEmpty();
		}

		const QString& GetFile() const
		{
			return file;
		}

		const QString& Error() const
		{
			return error;
		}

		unsigned int NumDialogs() const { return static_cast<unsigned int>(dialogs.size()); }
		unsigned int NumMenus()   const { return static_cast<unsigned int>(menus.size());   }
		unsigned int NumStrings() const { return static_cast<unsigned int>(strings.size()); }
	};
}
