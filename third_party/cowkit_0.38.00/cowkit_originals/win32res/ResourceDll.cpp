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

// See ResourceDll.h.

#include <QFile>
#include "ResourceDll.h"

namespace cowkit::originals
{
	namespace
	{
		enum : quint32
		{
			RT_MENU   = 4,
			RT_DIALOG = 5,
			RT_STRING = 6,
			RT_VERSION = 16,
			DS_SETFONT = 0x40,      // DS_SHELLFONT includes it
			MF_POPUP   = 0x10,
			MF_END     = 0x80,
			SUBDIR     = 0x80000000 // high bit of a resource directory entry: points to a directory
		};

		// 1.540.47, requested by Forrest Cowcat: the port's own changes to the original's text, for the
		// same ids as in the built-in English (tools/rc2menu.py, PORT_TEXT). The movie export writes
		// H.265 MP4 since 1.540.44, so its menu item and messages say MP4 where the packs say AVI
		// little-endian reader over a byte range; any read past the end sets 'bad' and returns 0
		class Reader
		{
		public:

			Reader(const QByteArray& d)
			: data(d), pos(0), bad(false) {}

			quint8 U8()
			{
				if (!Check(1)) return 0;
				return quint8(data[pos++]);
			}

			quint16 U16()
			{
				if (!Check(2)) return 0;
				const quint16 v = quint16(quint8(data[pos]) | quint8(data[pos+1]) << 8);
				pos += 2;
				return v;
			}

			quint32 U32()
			{
				const quint32 lo = U16();
				return lo | quint32(U16()) << 16;
			}

			qint16 S16()
			{
				return qint16(U16());
			}

			void Skip(qsizetype n)
			{
				if (Check(n)) pos += n;
			}

			void Seek(qsizetype p)
			{
				if (p < 0 || p > data.size()) bad = true; else pos = p;
			}

			void AlignDword()
			{
				Seek( (pos + 3) & ~qsizetype(3) );
			}

			// a zero-terminated UTF-16 string
			QString Sz()
			{
				QString s;

				for (;;)
				{
					const quint16 c = U16();

					if (!c || bad)
						break;

					s.append( QChar(c) );
				}

				return s;
			}

			// sz_Or_Ord: 0xFFFF followed by a 16-bit number, or a string
			QString SzOrOrd(quint16* ordinal = nullptr)
			{
				if (Check(2) && quint8(data[pos]) == 0xFF && quint8(data[pos+1]) == 0xFF)
				{
					pos += 2;
					const quint16 n = U16();

					if (ordinal)
						*ordinal = n;

					return QString();
				}

				if (ordinal)
					*ordinal = 0;

				return Sz();
			}

			bool AtEnd() const
			{
				return pos >= data.size();
			}

			qsizetype Pos() const
			{
				return pos;
			}

			bool Bad() const
			{
				return bad;
			}

		private:

			bool Check(qsizetype n)
			{
				if (n < 0 || pos + n > data.size())
					bad = true;

				return !bad;
			}

			const QByteArray& data;
			qsizetype pos;
			bool bad;
		};

		struct Section
		{
			quint32 virtualAddress;
			quint32 virtualSize;
			quint32 rawPointer;
			quint32 rawSize;
		};

		// relative virtual address -> offset in the file; -1 if no section holds it
		qsizetype RvaToOffset(const std::vector<Section>& sections,quint32 rva)
		{
			for (const Section& s : sections)
			{
				const quint32 size = s.virtualSize ? s.virtualSize : s.rawSize;

				if (rva >= s.virtualAddress && rva - s.virtualAddress < size && rva - s.virtualAddress < s.rawSize)
					return qsizetype(s.rawPointer) + qsizetype(rva - s.virtualAddress);
			}

			return -1;
		}
	}

	void ResourceDll::Clear()
	{
		dialogs.clear();
		menus.clear();
		strings.clear();
		version.clear();
		file.clear();
		error.clear();
	}

	bool ResourceDll::Load(const QString& path)
	{
		Clear();

		QFile f( path );

		if (!f.open( QIODevice::ReadOnly ))
		{
			error = f.errorString();
			return false;
		}

		const QByteArray image( f.readAll() );
		Reader r( image );

		// DOS header -> PE header
		if (r.U16() != 0x5A4D) // "MZ"
		{
			error = QStringLiteral("not a Windows DLL (no MZ header)");
			return false;
		}

		r.Seek( 0x3C );
		const quint32 peOffset = r.U32();
		r.Seek( qsizetype(peOffset) );

		if (r.U32() != 0x00004550) // "PE\0\0"
		{
			error = QStringLiteral("not a Windows DLL (no PE header)");
			return false;
		}

		r.Skip( 2 );                                  // machine (the packs are i386; the format is the same for x64)
		const quint16 numSections = r.U16();
		r.Skip( 12 );                                 // time stamp, symbol table, number of symbols
		const quint16 optionalSize = r.U16();
		r.Skip( 2 );                                  // characteristics

		const qsizetype optional = r.Pos();
		const quint16 magic = r.U16();

		if (magic != 0x10B && magic != 0x20B)         // PE32 (the packs) / PE32+
		{
			error = QStringLiteral("unknown PE optional header");
			return false;
		}

		// data directory 2 = resources; the directories start at 96 (PE32) or 112 (PE32+)
		r.Seek( optional + (magic == 0x10B ? 96 : 112) + 2 * 8 );
		const quint32 resourceRva = r.U32();

		std::vector<Section> sections;
		r.Seek( optional + optionalSize );

		for (unsigned int i=0; i < numSections; ++i)
		{
			Section s;
			r.Skip( 8 );                              // name
			s.virtualSize = r.U32();
			s.virtualAddress = r.U32();
			s.rawSize = r.U32();
			s.rawPointer = r.U32();
			r.Skip( 16 );
			sections.push_back( s );
		}

		const qsizetype root = resourceRva ? RvaToOffset( sections, resourceRva ) : -1;

		if (r.Bad() || root < 0)
		{
			error = QStringLiteral("no resources in the file");
			return false;
		}

		// Three levels: type -> id -> language. Every pack holds one language per resource,
		// so the first one is taken.
		struct Entry { quint32 name; quint32 offset; };

		auto readDirectory = [&r,root](quint32 offset,std::vector<Entry>& out)
		{
			out.clear();
			r.Seek( root + qsizetype(offset) + 12 );
			const unsigned int count = static_cast<unsigned int>(r.U16()) + r.U16(); // named + id entries

			for (unsigned int i=0; i < count && !r.Bad(); ++i)
			{
				Entry e;
				e.name = r.U32();
				e.offset = r.U32();
				out.push_back( e );
			}
		};

		std::vector<Entry> types, ids, langs;
		readDirectory( 0, types );

		for (const Entry& type : types)
		{
			if (!(type.offset & SUBDIR) || (type.name != RT_DIALOG && type.name != RT_MENU && type.name != RT_STRING && type.name != RT_VERSION))
				continue;

			readDirectory( type.offset & ~SUBDIR, ids );

			for (const Entry& id : std::vector<Entry>(ids))
			{
				if (!(id.offset & SUBDIR) || (id.name & SUBDIR)) // named resources: none in the packs
					continue;

				readDirectory( id.offset & ~SUBDIR, langs );

				if (langs.empty() || (langs.front().offset & SUBDIR))
					continue;

				r.Seek( root + qsizetype(langs.front().offset) );
				const quint32 dataRva = r.U32();
				const quint32 dataSize = r.U32();
				const qsizetype at = RvaToOffset( sections, dataRva );

				if (r.Bad() || at < 0 || at + qsizetype(dataSize) > image.size())
				{
					Clear();
					error = QStringLiteral("damaged resource %1/%2").arg( type.name ).arg( id.name );
					return false;
				}

				const QByteArray data( image.mid( at, qsizetype(dataSize) ) );

				if (type.name == RT_DIALOG)
				{
					dialogs.insert( id.name, data );
				}
				else if (type.name == RT_MENU)
				{
					menus.insert( id.name, data );
				}
				else if (type.name == RT_VERSION)
				{
					if (version.isEmpty())
						version = data;
				}
				else
				{
					// block n holds strings (n-1)*16 .. (n-1)*16+15, each a 16-bit length and UTF-16 text
					Reader s( data );

					for (quint32 i=0; i < 16 && !s.Bad(); ++i)
					{
						const quint16 length = s.U16();

						if (!length)
							continue;

						QString text;
						text.reserve( length );

						for (unsigned int j=0; j < length; ++j)
							text.append( QChar(s.U16()) );

						if (!s.Bad())
							strings.insert( (id.name - 1) * 16 + i, text );
					}
				}
			}
		}

		if (r.Bad() || !IsLoaded())
		{
			Clear();
			error = QStringLiteral("no dialogs, menus or strings in the file");
			return false;
		}

		file = path;
		return true;
	}

	bool ResourceDll::GetDialog(const unsigned int id,Dialog& dialog) const
	{
		const auto it = dialogs.constFind( id );

		if (it == dialogs.constEnd())
			return false;

		Reader r( *it );

		r.Skip( 2 );                     // dlgVer

		if (r.U16() != 0xFFFF)           // signature: only DIALOGEX (all 40 in every pack are)
			return false;

		r.Skip( 8 );                     // helpID, exStyle
		dialog.style = r.U32();
		const unsigned int count = r.U16();
		const int x = r.S16(), y = r.S16(), cx = r.S16(), cy = r.S16();
		dialog.dlu = QRect( x, y, cx, cy );

		r.SzOrOrd();                     // menu
		r.SzOrOrd();                     // window class
		dialog.caption = r.Sz();
		dialog.pointSize = 0;
		dialog.fontName.clear();

		if (dialog.style & DS_SETFONT)
		{
			dialog.pointSize = r.U16();
			r.Skip( 4 );                 // weight, italic, charset
			dialog.fontName = r.Sz();
		}

		dialog.controls.clear();

		for (unsigned int i=0; i < count && !r.Bad(); ++i)
		{
			DialogControl c;

			r.AlignDword();
			r.Skip( 4 );                 // helpID
			c.exStyle = r.U32();
			c.style = r.U32();
			const int ix = r.S16(), iy = r.S16(), icx = r.S16(), icy = r.S16();
			c.dlu = QRect( ix, iy, icx, icy );
			c.id = r.U32();
			c.className = r.SzOrOrd( &c.classAtom );
			c.text = r.SzOrOrd();
			r.Skip( r.U16() );           // creation data

			dialog.controls.push_back( c );
		}

		return !r.Bad();
	}

	bool ResourceDll::GetMenu(const unsigned int id,std::vector<MenuEntry>& entries) const
	{
		const auto it = menus.constFind( id );

		if (it == menus.constEnd())
			return false;

		Reader r( *it );

		if (r.U16() != 0)                // version 0 = MENU (MENUEX is 1; none in the packs)
			return false;

		r.Skip( r.U16() );               // header size

		entries.clear();

		// A popup's items follow it. The last item of each level carries MF_END; when that
		// closes a popup which was itself the last of its level, the level above closes too.
		std::vector<bool> lastPopup; // one per open popup: did it carry MF_END

		while (!r.AtEnd() && !r.Bad())
		{
			const quint16 flags = r.U16();
			MenuEntry e;

			e.depth = static_cast<unsigned char>(lastPopup.size());
			e.id = (flags & MF_POPUP) ? 0 : r.U16();
			e.text = r.Sz();
			e.kind = (flags & MF_POPUP) ? MENU_POPUP : (e.id == 0 && e.text.isEmpty()) ? MENU_SEPARATOR : MENU_COMMAND;

			entries.push_back( e );

			if (flags & MF_POPUP)
			{
				lastPopup.push_back( (flags & MF_END) != 0 );
				continue;
			}

			if (flags & MF_END)
			{
				if (lastPopup.empty())
					break;                                  // a top-level item ended the menu

				bool closeParent;

				do
				{
					closeParent = lastPopup.back();
					lastPopup.pop_back();
				}
				while (closeParent && !lastPopup.empty());

				if (closeParent && lastPopup.empty())
					break;                                  // the last top-level popup is closed: the menu is complete
			}
		}

		return !r.Bad() && lastPopup.empty();
	}

	bool ResourceDll::ReadVersion(const QString& path,quint32 (&numbers)[4])
	{
		ResourceDll pack;

		if (!pack.Load( path ) || pack.version.size() < 52)
			return false;

		// VS_FIXEDFILEINFO starts with the signature 0xFEEF04BD, somewhere after the
		// VS_VERSIONINFO header and its "VS_VERSION_INFO" key (at a 4-byte boundary)
		const QByteArray& v = pack.version;

		for (qsizetype at = 0; at + 24 <= v.size(); at += 4)
		{
			Reader r( v );
			r.Seek( at );

			if (r.U32() != 0xFEEF04BD)
				continue;

			r.Skip( 4 );                 // dwStrucVersion
			numbers[0] = r.U32();        // dwFileVersionMS
			numbers[1] = r.U32();        // dwFileVersionLS
			numbers[2] = r.U32();        // dwProductVersionMS
			numbers[3] = r.U32();        // dwProductVersionLS

			return !r.Bad();
		}

		return false;
	}

	bool ResourceDll::GetString(const unsigned int id,QString& string) const
	{
		const auto it = strings.constFind( id );

		if (it == strings.constEnd())
			return false;

		string = *it;
		return true;
	}
}
