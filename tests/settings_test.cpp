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
/* settings_test.cpp: the main window's input fields and the resource file, without a GUI
 * (data/mainview.h mv_chg_fld, mv_set_step_code, mv_setll; data/resfile.h).
 * [patched] 29, requested by Forrest Cowcat.
 * Every input field with typical, odd and wrong text from three dates and two sites, for each
 * date format and both unit systems; then the resource file: cracking and formatting names and
 * values, saving into no file, into a file with comments, continuations, escapes, duplicates and
 * other classes, saving twice, both ways a save can fail, and what BUGFIXES 27 fixed.  Compared with
 * tests/settings_test.expected.
 * usage: settings_test <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define	mkdir(d,m)	_mkdir(d)
#endif

#include "xedata.h"
#include "host.h"
#include "preferences.h"
#include "mainview.h"
#include "resfile.h"

static std::string out;		/* everything we report */
static std::string msgs;	/* host messages since the last look */

/* the headless host, but messages are kept to compare */
class TestHost : public Host
{
    public:
	Host &h;
	TestHost (Host &hh) : h(hh) {}
	void message (int alert, const char *text) override {
	    msgs += alert ? "[alert] " : "[note] ";
	    msgs += text;
	}
	void splash (const char *t) override { h.splash (t); }
	void busy (int on) override { h.busy (on); }
	void progressBegin (void) override { h.progressBegin(); }
	void progress (int p) override { h.progress (p); }
	void progressEnd (void) override { h.progressEnd(); }
	void cancelBegin (void) override { h.cancelBegin(); }
	void cancelEnd (void) override { h.cancelEnd(); }
	const char *getRes (const char *n, const char *d) override { return (h.getRes (n, d)); }
	void setRes (const char *n, const char *v) override { h.setRes (n, v); }
	void registerRes (const char *n, char *c) override { h.registerRes (n, c); }
	char *privateDir (void) override { return (h.privateDir()); }
	long watchFd (int fd, HostFdFn fn, void *c) override { return (h.watchFd (fd, fn, c)); }
	void unwatchFd (long id) override { h.unwatchFd (id); }
	int cancelled (void) override { return (h.cancelled()); }
	Now *now (void) override { return (h.now()); }
	int wantAltNames (void) override { return (h.wantAltNames()); }
	int wantFavSingle (void) override { return (h.wantFavSingle()); }
	void objectsChanged (int a) override { h.objectsChanged (a); }
	void catalogsChanged (void) override { h.catalogsChanged(); }
	void favAdd (Obj *op) override { h.favAdd (op); }
	int favLoaded (void) override { return (h.favLoaded()); }
	Obj *favScan (int *np, int tm) override { return (h.favScan (np, tm)); }
};

/* what the driver calls: change field fid as the main window does.  out: Now and in */
static int
do_chg (MVFid fid, const char *bp, Now *np, MVInput &in)
{
	int r = mv_chg_fld (fid, bp, np, in);
	if (in.setll)
	    mv_setll (np, np->n_lat, np->n_lng, &in.autotz);	/* mm_setll(lat, lng, 0) */
	return (r);
}

/* what the driver calls: save ents into resfn as sr_save() does; the message it shows */
static int
do_save (const char *resfn, RFEntry *ents, int n, std::string &msg)
{
	int nrepl, nnew;
	char m[2048];

	if (rf_save (resfn, "XEphem", ents, n, &nrepl, &nnew, m, (int)sizeof(m)) < 0) {
	    msg = m;
	    return (-1);
	}
	snprintf (m, sizeof(m), "%s:\n%3d replaced\n%3d added", resfn, nrepl, nnew);
	msg = m;
	return (0);
}

static int crackNam (const char *res, char *nam) { return (rf_crackNam (res, "XEphem", nam)); }
static int crackVal (char *res, char *val) { return (rf_crackVal (res, "XEphem", val)); }
static void fmtRes (char *res, const char *nam, const char *val) { rf_fmtRes (res, nam, val); }
static void cpyNoWS (char *to, char *from) { rf_cpyNoWS (to, from); }

/* ---- shared driver (tests/settings_test.cpp and the one-off oracle) ---- */

static void
say (const char *fmt, ...)
#if defined(__GNUC__)
	__attribute__ ((format (printf, 1, 2)))
#endif
	;

#include <stdarg.h>
static void
say (const char *fmt, ...)
{
	char b[8192];
	va_list ap;
	va_start (ap, fmt);
	vsnprintf (b, sizeof(b), fmt, ap);
	va_end (ap);
	out += b;
}

/* text with control characters shown */
static std::string
vis (const std::string &s)
{
	std::string r;
	for (unsigned char c : s) {
	    char b[8];
	    if (c == '\n')
		r += "\\n";
	    else if (c == '\\')
		r += "\\\\";
	    else if (c < ' ' || c > '~') {
		snprintf (b, sizeof(b), "\\x%02x", c);
		r += b;
	    } else
		r += (char)c;
	}
	return (r);
}

static const char *stepTitle (const MVStepOption *sop)
{
	return (sop ? sop->title : "(none)");
}

static void
show (int r, const Now *np, const MVInput &in)
{
	say ("  -> %d mjd %.9f lat %.9f lng %.9f tz %.6f tznm [%s] temp %.6f pres %.6f elev %.9e"
		" dip %.9f epoch %.6f\n", r, np->n_mjd, np->n_lat, np->n_lng, np->n_tz,
		vis(np->n_tznm).c_str(), np->n_temp, np->n_pressure, np->n_elev, np->n_dip,
		np->n_epoch);
	say ("     DeltaT %.6f autodt %d autotz %d nstep %d mspause %d tminc %.9f step %s"
		" setll %d twi %d pn %d pm %d pt %d\n", in.DeltaT, in.autodt, in.autotz, in.nstep,
		in.mspause, in.tminc, stepTitle (in.stepopt), in.setll, in.twilight, in.pnstep,
		in.pmspause, in.ptminc);
	if (!msgs.empty())
	    say ("     msg %s\n", vis(msgs).c_str());
	msgs.clear();
}

struct FieldCase {
    MVFid fid;
    const char *name;
    const char *inputs[16];
};

static const FieldCase cases[] = {
    {JD_FID, "JD", {"2461393.5", "2451545", "2461393.917", "0", "x", NULL}},
    {UD_FID, "UD", {"12/25/2026", "25/12/2026", "2026/12/25", "12/25.5/2026", "3", "/7",
							"2026.5", "13", "", "1 2 2027", NULL}},
    {UT_FID, "UT", {"1:30:00", "23.5", "-1:0:0", "12:", "0:0:30.5", NULL}},
    {LD_FID, "LD", {"12/25/2026", "25/12/2026", "2026/12/25", "12/25.5/2026", "3", "2026.5",
								"", NULL}},
    {LT_FID, "LT", {"1:30:00", "23.5", "-1:0:0", "0:0:30.5", NULL}},
    {DT_FID, "DT", {"auto", "A", "69.2", "-3", "x", NULL}},
    {LST_FID, "LST", {"0:0:0", "6:30", "23:59:59", "12", NULL}},
    {TZN_FID, "TZN", {"JST", "VeryVeryLongTimezoneNameThatIsLongerThanTheField", "", NULL}},
    {TZONE_FID, "TZONE", {"-9", "5:30", "-5:45", "0", NULL}},
    {LONG_FID, "LONG", {"73.98", "-151.2", "180", "-7.5", "7:30", "0", NULL}},
    {LAT_FID, "LAT", {"40.7", "-77.8", "90", "-0:30", NULL}},
    {ELEV_FID, "ELEV", {"100", "abc", "-5", "8848.86", NULL}},
    {DIP_FID, "DIP", {"18", "-1", "6", "0", "12:30", NULL}},
    {NSTEP_FID, "NSTEP", {"10", "x", "-3", "1000000", NULL}},
    {PAUSE_FID, "PAUSE", {"0.5", "2", "x", "0.0004", NULL}},
    {TEMP_FID, "TEMP", {"20", "-150", "x", "212", "-40", NULL}},
    {PRES_FID, "PRES", {"1013", "5000", "29.92", "-1", "x", NULL}},
    {EPOCH_FID, "EPOCH", {"EOD", "of date", "2000", "1950.5", "e", "J2000", NULL}},
    {STPSZ_FID, "STPSZ", {"Clock", "24:00:00", " 1:00:00", "Dawn", "New moon", "Sidereal Month",
			"RTC", "rtc", "2d", "1s", "0.5y", "1:30", NULL}},
    {STPSZ_FID, "STPSZ", {"10", "Sidereal Day", "1:00:00", "dawn", "-1D", NULL}},
};

static void
run_fields ()
{
	static const double mjds[] = {46385.5 + 15000.4583333, 51544.5, 37000.123};
	static const double sites[][4] = {	/* lat, lng (deg), tz, elev (m) */
	    {40.7128, -74.0060, 5, 10},
	    {-33.8688, 151.2093, -10, 58},
	};

	for (int english = 0; english < 2; english++)
	for (int datefmt = PREF_MDY; datefmt <= PREF_DMY; datefmt++)
	for (int di = 0; di < 3; di++)
	for (int si = 0; si < 2; si++) {
	    say ("fields english %d datefmt %d mjd %.6f site %d\n", english, datefmt, mjds[di], si);
	    for (const FieldCase &fc : cases) {
		for (int k = 0; fc.inputs[k]; k++) {
		    Now n;
		    memset (&n, 0, sizeof(n));
		    n.n_mjd = mjds[di];
		    n.n_lat = degrad (sites[si][0]);
		    n.n_lng = degrad (sites[si][1]);
		    n.n_tz = sites[si][2];
		    strcpy (n.n_tznm, si ? "AEST" : "EST");
		    n.n_temp = 10;
		    n.n_pressure = 1010;
		    n.n_elev = sites[si][3]/ERAD;
		    n.n_dip = degrad(18);
		    n.n_epoch = EOD;

		    MVInput in;
		    memset (&in, 0, sizeof(in));
		    in.datefmt = datefmt;
		    in.english = english;
		    in.DeltaT = 66.5;
		    in.autodt = 1;
		    in.autotz = 1;
		    in.nstep = 1;
		    in.mspause = 0;
		    in.tminc = 0.25;
		    in.stepopt = &mv_step_options[3];

		    say (" %s \"%s\"\n", fc.name, fc.inputs[k]);
		    int r = do_chg (fc.fid, fc.inputs[k], &n, in);
		    show (r, &n, in);
		}
	    }
	}
}

static void
run_crack ()
{
	static const char *specs[] = {
	    "XEphem.MainWindow.Lat:   40.7  ",
	    "XEphem*Sky*Background:\tblack",
	    "  XEphem.Lead: x",
	    "Other.Class: y",
	    "XEphem.NoColon",
	    "XEphem.Empty:",
	    "XEphem.Two: a: b",
	    "XEphemX.Prefix: 3",
	    "XEphem.Multi: one\ntwo  ",
	    "XEphem.VeryLongResourceNameThatIsLongerThanTheColumn.labelString: v",
	};
	char nam[RF_MRNAM], val[RF_MRNAM], buf[3000];

	say ("crack\n");
	for (const char *s : specs) {
	    char sb[RF_MRNAM];
	    strcpy (sb, s);
	    int rn = crackNam (sb, nam);
	    int rv = crackVal (sb, val);
	    say (" [%s] nam %d [%s] val %d [%s]\n", vis(s).c_str(), rn, rn ? "" : vis(nam).c_str(),
						    rv, rv ? "" : vis(val).c_str());
	}
	static const char *ws[] = {"", "   ", " a ", "\tb c\t\n", "x", "  multi word  value "};
	for (const char *s : ws) {
	    char sb[64];
	    strcpy (sb, s);
	    cpyNoWS (val, sb);
	    say (" nows [%s] -> [%s]\n", vis(s).c_str(), vis(val).c_str());
	}
	static const char *names[] = {"XEphem.a", "XEphem.MainWindow.Lat", "XEphem.abcdefghijklmnopqrstuvwxyzabcdefghijklm",
		"XEphem.abcdefghijklmnopqrstuvwxyzabcdefghijkl", "XEphem.VeryLongResourceNameThatIsLongerThanTheColumn"};
	for (const char *s : names) {
	    fmtRes (buf, s, "val ue");
	    say (" fmt [%s]\n", vis(buf).c_str());
	}
}

/* the whole file, shown */
static void
dumpfile (const char *tag, const std::string &fn)
{
	FILE *fp = fopen (fn.c_str(), "rb");
	if (!fp) {
#ifdef _WIN32
	    /* 71: Linux opens a directory and finds nothing in it, Windows does not open it */
	    struct stat st;
	    if (stat (fn.c_str(), &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR) {
		say ("  %s: 0 bytes\n", tag);
		return;
	    }
#endif
	    say ("  %s: none\n", tag);
	    return;
	}
	std::string s;
	int c;
	while ((c = fgetc (fp)) != EOF)
	    s += (char)c;
	fclose (fp);
	say ("  %s: %d bytes\n", tag, (int)s.size());
	size_t i = 0;
	while (i < s.size()) {
	    size_t e = s.find ('\n', i);
	    std::string l = s.substr (i, e == std::string::npos ? std::string::npos : e - i);
	    say ("   |%s|%s\n", vis(l).c_str(), e == std::string::npos ? " (no newline)" : "");
	    i = e == std::string::npos ? s.size() : e + 1;
	}
}

static void
putfile (const std::string &fn, const char *text)
{
	FILE *fp = fopen (fn.c_str(), "wb");
	fputs (text, fp);
	fclose (fp);
}

/* save ents into dir/res and show what happened (dir is not shown, it differs) */
static void
save1 (const char *title, const std::string &dir, RFEntry *ents, int n)
{
	std::string fn = dir + "/res", msg;
	int r = do_save (fn.c_str(), ents, n, msg);
	size_t p;
	while ((p = msg.find (dir)) != std::string::npos)
	    msg.replace (p, dir.size(), "DIR");
	if (r < 0)	/* not the system's reason, which differs */
	    msg = msg.substr (0, msg.find ('\n'));
	say ("save %s: %d [%s]\n", title, r, vis(msg).c_str());
	say ("  save flags:");
	for (int i = 0; i < n; i++)
	    say (" %d", ents[i].save);
	say ("\n");
	dumpfile ("res", fn);
	dumpfile ("bak", fn + ".bak");
}

static const char oldres[] =
	"! XEphem resources\n"
	"\n"
	"XEphem.Lat:                                  0\n"
	"XEphem.Long:  0\n"
	"XEphem*Sky*Background: black\n"
	"Other.Lat: 5\n"
	"  XEphem.Lat: 99\n"
	"XEphem.Cont: first \\\n"
	"   second\n"
	"XEphem.Esc: one\\ntwo\\tthree\\\\\n"
	"XEphem.Lat: 1\n"
	"XEphem.Unknown: keep me\n"
	"not a resource line\n"
	"XEphem.Long: dup\n";

static void
run_files (const std::string &base)
{
	RFEntry e[] = {
	    {"XEphem.Lat: 0", "40.7", 1},
	    {"XEphem.Long: 0", "-74", 1},
	    {"XEphem*Sky*Background: black", "navy", 0},
	    {"XEphem.Cont: x", "replaced continuation", 1},
	    {"XEphem.Esc: x", "line1\nline2", 1},
	    {"XEphem.New: x", "brand new", 1},
	    {"XEphem.VeryLongResourceNameThatIsLongerThanTheColumn.value: x", "v", 1},
	    {"XEphem.NotSaved: x", "no", 0},
	};
	const int ne = (int)(sizeof(e)/sizeof(e[0]));

	std::string d1 = base + "/a";
	mkdir (d1.c_str(), 0755);
	save1 ("into no file", d1, e, ne);
	for (int i = 0; i < ne; i++)
	    e[i].save = i % 2;
	e[1].val = "second time";
	save1 ("again", d1, e, ne);

	std::string d2 = base + "/b";
	mkdir (d2.c_str(), 0755);
	putfile (d2 + "/res", oldres);
	for (int i = 0; i < ne; i++)
	    e[i].save = i != 7;
	save1 ("over old", d2, e, ne);

	std::string d3 = base + "/c";
	mkdir (d3.c_str(), 0755);
	putfile (d3 + "/res", "\n\n!only comments\n");
	save1 ("nothing marked", d3, e, ne);

	std::string d4 = base + "/nosuchdir";
	e[0].save = 1;
	save1 ("into missing dir", d4, e, ne);

	std::string d5 = base + "/e";
	mkdir (d5.c_str(), 0755);
	putfile (d5 + "/res", "XEphem.Lat: 3\n");
	mkdir ((d5 + "/res.bak").c_str(), 0755);
	putfile (d5 + "/res.bak/x", "keeps the directory from being replaced\n");
	save1 ("bak is a directory", d5, e, ne);
}

/* ---- end of shared driver ---- */

/* [patched] 29 (BUGFIXES 27): the old fgetres lost a last line without a newline */
static void
run_fixed (const std::string &base)
{
	RFEntry e[] = {
	    {"XEphem.Lat: 0", "40.7", 1},
	    {"XEphem.Last: 0", "x", 0},
	};
	std::string d = base + "/f";
	mkdir (d.c_str(), 0755);
	putfile (d + "/res", "XEphem.Long: 1\nXEphem.Last: no newline");
	save1 ("last line without newline", d, e, 2);
	putfile (d + "/res", "XEphem.Long: 1\nXEphem.Lat: 5 \\");
	save1 ("backslash at the end", d, e, 2);

	/* a line longer than the old 1024-byte buffer, and the lines after it */
	std::string big = "XEphem.Big: ";
	big.append (1100, 'b');
	big += "\nXEphem.After: 1\n";
	putfile (d + "/res", big.c_str());
	save1 ("line too long", d, e, 2);

	/* a name too long to crack is copied as it is; a value of any length is saved */
	std::string longnam = "XEphem.";
	longnam.append (1100, 'n');
	longnam += ": 1\nXEphem.Lat: 2\n";
	putfile (d + "/res", longnam.c_str());
	std::string longval (3000, 'v');
	e[0].val = longval.c_str();
	e[0].save = 1;
	save1 ("long name, long value", d, e, 2);
}

int
main (int ac, char *av[])
{
	if (ac < 2) {
	    printf ("usage: %s <expected> [--write]\n", av[0]);
	    return (2);
	}
	static TestHost th (xehost());
	host_install (&th);

	char tmpl[] = "/tmp/settings_testXXXXXX";
	std::string base;
#ifdef _WIN32
	char tb[512];
	snprintf (tb, sizeof(tb), "%s\\settings_test_%d", getenv("TEMP") ? getenv("TEMP") : ".",
								(int)time(NULL));
	mkdir (tb, 0755);
	base = tb;
	(void) tmpl;
#else
	if (!mkdtemp (tmpl)) {
	    perror ("mkdtemp");
	    return (2);
	}
	base = tmpl;
#endif

	run_fields ();
	run_crack ();
	run_files (base);
	run_fixed (base);

	if (ac > 2 && !strcmp (av[2], "--write")) {
	    fputs (out.c_str(), stdout);
	    return (0);
	}
	FILE *fp = fopen (av[1], "r");
	if (!fp) {
	    perror (av[1]);
	    return (2);
	}
	std::string exp;
	char buf[512];
	while (fgets (buf, sizeof(buf), fp))
	    exp += buf;
	fclose (fp);
	if (exp != out) {
	    size_t i = 0;
	    while (i < exp.size() && i < out.size() && exp[i] == out[i])
		i++;
	    size_t ls = out.rfind ('\n', i);
	    ls = ls == std::string::npos ? 0 : ls + 1;
	    printf ("first difference: %s\n", out.substr (ls, out.find ('\n', ls) - ls).c_str());
	    printf ("SETTINGS_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nSETTINGS_TEST: PASS\n", n);
	return (0);
}
