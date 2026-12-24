/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* indiprops.h: what the INDI panel knows and says, without a GUI.  [patched] 68, requested by Forrest
 * Cowcat: from GUI/xephem/indimenu.cpp, which keeps the widgets, so that the Win32 panel
 * (GUI/win32/indiwin_w.cpp) is the same program.  The devices with their groups and properties, the XML
 * from the server and to it, files sent and images received.  The bytes on the wire are the original's,
 * except that text is escaped now (BUGFIXES 62).
 *
 * The aux pointers of indiapi.h's structures belong to the front end.
 */
#ifndef INDIPROPS_H
#define INDIPROPS_H

#include <string>
#include <vector>

#include "indilink.h"
#include "indiapi.h"
#include "ip.h"

struct IndiVec {		/* one property; the pointer of its kind is set */
    INumberVectorProperty *n;
    ITextVectorProperty *t;
    ISwitchVectorProperty *s;
    ILightVectorProperty *l;
    IBLOBVectorProperty *b;

    IPState state (void) const;
    const char *name (void) const;
    void *aux (void) const;
};

struct IndiGroup {
    std::string name;			/* "": none */
    std::vector<IndiVec> vecs;		/* in the order of their arrival */
    void *aux = NULL;
};

struct IndiDevice {
    std::string name;
    std::vector<IndiGroup *> groups;
    std::vector<IndiVec> vecs;		/* of all groups */
    void *aux0 = NULL, *aux1 = NULL, *aux2 = NULL;

    IPState worst (void) const;		/* of all its properties */
};

/* the panel */
class IndiView
{
    public:
	virtual ~IndiView () {}

	virtual void newDevice (IndiDevice *) = 0;
	virtual void newGroup (IndiDevice *, IndiGroup *) = 0;
	virtual void newVector (IndiDevice *, IndiGroup *, const IndiVec &) = 0;
	virtual void clear (void) = 0;			/* all devices are about to go */
	virtual void lights (IndiDevice *) = 0;		/* show each property's state, and the worst */

	/* show s where the value is shown, or where it is typed if input */
	virtual void showNumber (INumber *, const std::string &s, bool input) = 0;
	virtual void showText (IText *, const std::string &s, bool input) = 0;
	virtual void showSwitch (ISwitch *) = 0;

	/* what is in the text fields and the BLOB toggles */
	virtual std::string typed (INumber *) = 0;
	virtual std::string typed (IText *) = 0;
	virtual std::string file (IBLOB *) = 0;
	virtual void setFile (IBLOB *, const std::string &fn) = 0;
	virtual bool wantShow (IBLOB *) = 0;
	virtual bool wantSave (IBLOB *) = 0;
	virtual void saveOff (IBLOB *) = 0;
	virtual void image (FImage *, const std::string &name) = 0;	/* show it; takes its memory */

	virtual void log (const std::string &line) = 0;		/* ends with \n */
};

class IndiProps
{
    public:
	explicit IndiProps (IndiView &view) : v(view) {}
	~IndiProps () { forget(); }

	IndiLink link;
	std::vector<IndiDevice *> devices;

	/* connect and ask for the properties: 0, or -1 when host_msg told why */
	int connect (const std::string &host, const std::string &port);
	void disconnect (void);
	bool connected (void) const { return (link.connected() != 0); }
	/* link.socket() can be read.  false: the connection is gone, call disconnect() */
	bool input (void);
	void testFile (void);			/* x.xml, if there is one: a panel without a server */

	/* send what is typed */
	void send (INumberVectorProperty *);
	void send (ITextVectorProperty *);
	void send (IBLOBVectorProperty *);	/* the files named */
	void toggled (ISwitch *, bool on);
	void step (INumber *, int dir);		/* the arrows: 1 up, -1 down */
	void enableBLOBs (IBLOBVectorProperty *);	/* a BLOB toggle changed */

	/* for the telescope configuration.  0, or -1 with why */
	int setN (const std::string &dev, const std::string &prop, const std::vector<std::string> &names,
	    const std::vector<double> &values, std::string &why);
	int setT (const std::string &dev, const std::string &prop, const std::vector<std::string> &names,
	    const std::vector<std::string> &values, std::string &why);
	INumberVectorProperty *getN (const std::string &dev, const std::string &prop);

	int launch (XMLEle *root, std::string &err);	/* do what an element says */

    private:
	IndiView &v;

	void forget (void);
	IndiDevice *find (const std::string &dev, std::string *err);
	void changed (const char *dev);
	void sendN (INumberVectorProperty *);
	void sendT (ITextVectorProperty *);
	void log (const char *tstamp, const char *dev, const std::string &msg);
	void showMessage (XMLEle *root);
	int define (XMLEle *root, char kind, std::string &err);
	int change (XMLEle *root, char kind, std::string &err);
	int gotBLOB (XMLEle *root, IBLOB *bp, std::string &err);
	static void got (XMLEle *root, const char *msg, void *arg);
};

extern std::string indi_number (const char *format, double value);	/* numberFormat */
extern INumber *indi_find (INumberVectorProperty *nvp, const std::string &name);

#endif /* INDIPROPS_H */
