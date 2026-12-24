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
/* indiprops_test.cpp: data/indiprops.cpp and data/telescope.cpp with no GUI (68, requested by Forrest
 * Cowcat), against a small INDI server on 127.0.0.1 and a panel that only writes down what it is told:
 * every kind of property, new values, images, what is sent, the names and formats that the original's
 * fixed buffers did not survive (BUGFIXES 62), and the coordinates of the telescope (BUGFIXES 60).
 * POSIX sockets for the server (as net_test).  Prints "INDIPROPS_TEST RESULT: PASS".
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <map>
#include <string>
#include <thread>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "telescope.h"		/* net.h before astro.h */
#include "base64.h"
#include "host.h"

using std::string;

void pm_set (int);
void pm_set (int) {}		/* libip asks for it */

static int bad;
#define CHECK(x) do { if (!(x)) { printf ("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)

class Panel : public IndiView
{
    public:
	std::map<const void *, string> shown, in;
	string logged, shape, images;
	bool show = false, save = false;
	int clears = 0;

	void newDevice (IndiDevice *d) override { shape += "D(" + d->name + ")"; }
	void newGroup (IndiDevice *, IndiGroup *g) override { shape += "G(" + g->name + ")"; }
	void newVector (IndiDevice *, IndiGroup *, const IndiVec &x) override
	{
	    shape += string (x.n ? "n" : x.t ? "t" : x.s ? "s" : x.l ? "l" : "b") + "(" + x.name() + ")";
	}
	void clear (void) override { clears++; }
	void lights (IndiDevice *) override {}
	void showNumber (INumber *p, const string &s, bool input) override { (input ? in : shown)[p] = s; }
	void showText (IText *p, const string &s, bool input) override { (input ? in : shown)[p] = s; }
	void showSwitch (ISwitch *) override {}
	string typed (INumber *p) override { return (in[p]); }
	string typed (IText *p) override { return (in[p]); }
	string file (IBLOB *p) override { return (in[p]); }
	void setFile (IBLOB *p, const string &fn) override { in[p] = fn; }
	bool wantShow (IBLOB *) override { return (show); }
	bool wantSave (IBLOB *) override { return (save); }
	void saveOff (IBLOB *) override { save = false; }
	void image (FImage *fip, const string &name) override
	{
	    images += name + " " + std::to_string (fip->sw) + "x" + std::to_string (fip->sh) + ";";
	    resetFImage (fip);
	}
	void log (const string &l) override { logged += l; }
};

static string
fits ()
{
	string s;
	for (const char *c : {"SIMPLE  =                    T", "BITPIX  =                   16", "NAXIS   =                    2",
		"NAXIS1  =                    8", "NAXIS2  =                    4", "END"}) {
	    string l = c;
	    l.resize (80, ' ');
	    s += l;
	}
	s.resize (2880, ' ');
	s.resize (2*2880, '\1');
	return (s);
}

static string
b64 (const string &s)
{
	std::vector<unsigned char> o (2*s.size() + 8);
	int n = to64frombits (o.data(), reinterpret_cast<const unsigned char *>(s.data()), (int)s.size());
	return (string (reinterpret_cast<char *>(o.data()), (size_t)n));
}

static bool
has (const string &s, const char *what)
{
	return (s.find (what) != string::npos);
}

int
main ()
{
	Panel v;
	IndiProps p (v);
	struct sockaddr_in a;
	socklen_t l = sizeof(a);
	int ls = socket (AF_INET, SOCK_STREAM, 0), c;
	string sent;

	memset (&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl (INADDR_LOOPBACK);
	if (ls < 0 || bind (ls, (struct sockaddr *)&a, sizeof(a)) < 0 || listen (ls, 1) < 0)
	    return (1);
	getsockname (ls, (struct sockaddr *)&a, &l);
	CHECK (p.connect ("127.0.0.1", std::to_string (ntohs (a.sin_port))) == 0);
	c = accept (ls, NULL, NULL);
	std::thread reader ([&] {
	    char b[4096];
	    ssize_t n;
	    while ((n = read (c, b, sizeof(b))) > 0)
		sent.append (b, (size_t)n);
	});
	auto say = [&] (const string &x) {
	    /* a space at the end: every element is parsed once it is read */
	    CHECK (write (c, x.data(), x.size()) == (ssize_t)x.size());
	    for (size_t left = x.size(); left > 0; left -= left < 32 ? left : 32)
		CHECK (p.input());
	};
	string longname (300, 'N');

	say ("<defNumberVector device='D &amp; E' name='POS' group='Main' state='Ok' perm='rw' timestamp='T1'>"
	    "<defNumber name='RA' format='%10.6m' min='0' max='24' step='0.5'>5.5</defNumber>"
	    "<defNumber name='X' format='%s%n' min='0' max='9' step='0'>2.25</defNumber></defNumberVector>");
	say ("<defTextVector device='D &amp; E' name='NOTE' group='Main' state='Idle' perm='rw'>"
	    "<defText name='A'>abc</defText></defTextVector>");
	say ("<defSwitchVector device='D &amp; E' name='SW' state='Idle' perm='rw' rule='OneOfMany'>"
	    "<defSwitch name='ON'>Off</defSwitch><defSwitch name='OFF'>On</defSwitch></defSwitchVector>");
	say ("<defLightVector device='L' name='LL' state='Alert'><defLight name='W'>Busy</defLight></defLightVector>");
	say ("<defBLOBVector device='L' name='IMG' state='Idle' perm='ro'><defBLOB name='I'/></defBLOBVector>");
	say ("<defBLOBVector device='L' name='" + longname + "' state='Idle' perm='wo'><defBLOB name='F'/></defBLOBVector>");
	say ("<defNumberVector device='L' name='bad' state='Idle' perm='rw'><defNumber name='x'/></defNumberVector>");
	CHECK (v.shape == "D(D & E)G(Main)n(POS)t(NOTE)G()s(SW)D(L)G()l(LL)b(IMG)b(" + longname.substr (0, MAXINDINAME-1) + ")");
	CHECK (has (v.logged, "T1: D & E: New number vector POS[RA,X]\n"));
	CHECK (p.devices.size() == 2 && p.devices[1]->worst() == IPS_ALERT);

	/* formats */
	CHECK (indi_number ("%10.6m", 5.5) == "   5:30:00");
	CHECK (indi_number ("%s%n", 2.25) == "2.25" && indi_number ("%08.3f h", 2.25) == "0002.250 h");
	CHECK (indi_number ("%99999.6m", 1).size() < 200 && indi_number ("%f", 1e300).size() > 300);

	/* new values */
	INumberVectorProperty *pos = p.getN ("D & E", "POS");
	say ("<setNumberVector device='D &amp; E' name='POS' state='Busy' message='moving'><oneNumber name='RA'>6.25"
	    "</oneNumber></setNumberVector>");
	CHECK (pos && pos->s == IPS_BUSY && v.shown[&pos->np[0]] == "   6:15:00" && has (v.logged, "D & E: moving\n"));
	say ("<newNumberVector device='D &amp; E' name='POS' state='Ok'><oneNumber name='RA'>7</oneNumber></newNumberVector>");
	CHECK (pos->s == IPS_OK && v.in[&pos->np[0]] == "   7:00:00");
	say ("<message device='L' message='" + string (3000, 'm') + "'/>");
	CHECK (has (v.logged, string (3000, 'm').c_str()));

	/* sending */
	v.in[&pos->np[0]] = "8:30";
	v.in[&pos->np[1]] = "3";
	p.step (&pos->np[0], 1);		/* the arrow takes 8 of 8:30, as the original */
	CHECK (v.in[&pos->np[0]] == "   8:30:00");
	p.send (pos);
	ITextVectorProperty *note = NULL;
	ISwitchVectorProperty *sw = NULL;
	IBLOB *img = NULL, *up = NULL;
	for (IndiDevice *d : p.devices)
	    for (IndiVec &x : d->vecs) {
		note = x.t ? x.t : note;
		sw = x.s ? x.s : sw;
		if (x.b)
		    (x.b->p == IP_RO ? img : up) = &x.b->bp[0];
	    }
	v.in[&note->tp[0]] = "a < b & c";
	p.send (note);
	p.toggled (&sw->sp[1], false);		/* nothing yet */
	p.toggled (&sw->sp[0], true);
	string why;
	CHECK (p.setN ("D & E", "POS", {"RA", "Y"}, {1, 2}, why) < 0 && why == "INDI D & E.POS.Y: not found");
	CHECK (p.setN (longname + longname, "POS", {"RA"}, {1}, why) < 0 && has (why, "not found"));

	/* images */
	v.show = true;
	p.enableBLOBs (img->bvp);
	v.save = true;
	p.enableBLOBs (img->bvp);
	v.save = false;
	p.enableBLOBs (img->bvp);		/* still shown: still sent */
	v.show = false;
	p.enableBLOBs (img->bvp);
	v.show = true;
	string f = fits(), head = "<setBLOBVector device='L' name='IMG' state='Ok' timestamp='2026-12-23T01:02:03'><oneBLOB name='I' size='";
	say (head + "5760' format='.fits'>" + b64 (f) + "</oneBLOB></setBLOBVector>");
	CHECK (v.images == "20261223010203.fits 8x4;" && img->bloblen == 5760 && memcmp (img->blob, f.data(), 5760) == 0);
	for (int i = 0; i < 2; i++)
	    say (head + "9' format='.fits'>?</oneBLOB></setBLOBVector>");
	CHECK (img->blob == NULL);
	say ("<setBLOBVector device='L' name='" + longname.substr (0, MAXINDINAME-1) + "' state='Ok'><oneBLOB name='F' size='0'"
	    " format='.fits'></oneBLOB></setBLOBVector>");
	CHECK (up->bvp->s == IPS_OK);

	/* the telescope */
	Telescope t (p);
	bool eod = false, edb = false, radec = true;
	t.on = [&] (const char *n) { return (strcmp (n, "TelEOD") == 0 ? eod : strcmp (n, "EnableEDB") == 0 ? edb : radec); };
	t.off = [&] (const char *n) { (strcmp (n, "EnableEDB") == 0 ? edb : radec) = false; };
	t.field = [] (const char *n) {
	    string s = n;
	    return (TelField {s == "EDB" ? "D & E.NOTE.A" : s == "GotoRA" || s == "SkyRA" ? "D & E.POS.RA" : s == "JD" ?
		"nonsense" : "D & E.POS.X", s == "SkyRA" ? ".2617993877991494" : "1", "0"});
	};
	Now now;
	Obj *moonp, o;
	memset (&now, 0, sizeof(now));
	now.n_mjd = 46378.5;			/* 2026 Dec 23 */
	now.n_lat = .7;
	now.n_lng = -1.5;
	for (double ep : {(double)EOD, (double)J2000})
	    for (int k = 0; k < 2; k++) {
		now.n_epoch = ep;
		eod = k;
		CHECK (getBuiltInObjs (&moonp) > MOON);
		o = moonp[MOON];
		obj_cir (&now, &o);
		t.point (&now, &o);
		Now n2 = now;
		n2.n_epoch = eod ? EOD : J2000;
		obj_cir (&n2, &o);
		CHECK (radec && fabs (pos->np[0].value - o.s_ra) < 1e-6 && fabs (pos->np[1].value - o.s_dec) < 1e-6);
	    }
	/* a star of the catalogs, precessed as the original did when the epoch is not EOD */
	char line[] = "Star,f|S|G2,6:45:08.9,-16:42:58,-1.46,2000", w[1024];
	CHECK (db_crack_line (line, &o, NULL, 0, w) > 0);
	eod = false;
	t.point (&now, &o);
	CHECK (fabs (pos->np[0].value - o.f_RA) < 1e-6 && fabs (pos->np[1].value - o.f_dec) < 1e-6);
	edb = true;
	radec = false;
	t.point (&now, &o);
	CHECK (string (note->tp[0].text).compare (0, 9, "Star,f|S|") == 0);
	eod = false;
	pos->np[0].value = 6;
	pos->np[1].value = .5;
	CHECK (t.marker (&now, &o) == 1 && fabs (o.f_RA - 6*.2617993877991494) < 1e-6 && fabs (o.f_dec - .5) < 1e-6);
	t.sendJD();				/* complains about its field */
	CHECK (tel_fifo_in (&now, "RA:1.5 Dec:-0.25\n", &o) && fabs (o.f_RA - 1.5) < 1e-6);
	CHECK (tel_fifo_in (&now, "Alt:0.5 Az:2\n", &o) && fabs (o.s_alt - .5) < 1e-2 && fabs (o.s_az - 2) < 1e-2);
	CHECK (!tel_fifo_in (&now, "hello", &o));

	/* the server goes */
	shutdown (c, SHUT_RDWR);
	CHECK (!p.input());
	p.disconnect();
	CHECK (v.clears == 1 && p.devices.empty() && !p.connected());
	reader.join();
	close (c);

	CHECK (has (sent, "<getProperties version='1.5'/>\n"));
	CHECK (has (sent, "<newNumberVector device='D &amp; E' name='POS' timestamp='"));
	CHECK (has (sent, "  <oneNumber name='RA'>8.5</oneNumber>\n  <oneNumber name='X'>3</oneNumber>\n</newNumberVector>\n"));
	CHECK (has (sent, "  <oneText name='A'>a &lt; b &amp; c</oneText>\n</newTextVector>\n"));
	CHECK (has (sent, "  <oneSwitch name='ON'>On</oneSwitch>\n  <oneSwitch name='OFF'>Off</oneSwitch>\n"));
	string e;
	for (size_t i = 0; (i = sent.find ("</enableBLOB>", i)) != string::npos; i++)
	    e += sent[i-1];
	CHECK (e == "ooor");			/* Also Also Also Never */

	printf ("INDIPROPS_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
