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
/* indiprops.cpp: see indiprops.h.  [patched] 68, requested by Forrest Cowcat.  The functions of
 * GUI/xephem/indimenu.cpp without their widgets; their names are given.  Names and messages from the
 * server are std::strings here: the original sprintf'ed them into fixed buffers (BUGFIXES 62).
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "indiprops.h"		/* net.h before astro.h */

#include "base64.h"
#include "host.h"
#include "xedata.h"
#include "zlib.h"

using std::string;

/* ---- small ones ---------------------------------------------------------------------- */

IPState
IndiVec::state () const
{
	return (n ? n->s : t ? t->s : s ? s->s : l ? l->s : b->s);
}

const char *
IndiVec::name () const
{
	return (n ? n->name : t ? t->name : s ? s->name : l ? l->name : b->name);
}

void *
IndiVec::aux () const
{
	return (n ? n->aux : t ? t->aux : s ? s->aux : l ? l->aux : b->aux);
}

IPState
IndiDevice::worst () const
{
	IPState w = IPS_IDLE;
	for (const IndiVec &x : vecs)
	    if (x.state() > w)
		w = x.state();
	return (w);
}

/* entityXML, of a string that stays as it is */
static string
esc (const char *s)
{
	string c (s ? s : "");
	return (string (entityXML (&c[0])));
}

/* setTStampNow */
static string
tnow ()
{
	char b[MAXINDITSTAMP];
	time_t t = time (NULL);
	strftime (b, sizeof(b), "%Y-%m-%dT%H:%M:%S", gmtime (&t));
	return (b);
}

static void
put (char *to, size_t n, const string &s)
{
	size_t l = s.size() < n-1 ? s.size() : n-1;
	memcpy (to, s.data(), l);
	to[l] = '\0';
}

/* the format comes from the server: only one %...[eEfFgGaA] in it, else %g */
static bool
goodFormat (const char *f)
{
	int n = 0;
	for (; *f; f++) {
	    if (*f != '%')
		continue;
	    if (*++f == '%')
		continue;
	    f += strspn (f, "-+ #0");
	    f += strspn (f, "0123456789");
	    if (*f == '.')
		f += 1 + strspn (f+1, "0123456789");
	    if (*f == 'l')
		f++;
	    if (!*f || !strchr ("eEfFgGaA", *f))
		return (false);
	    n++;
	}
	return (n == 1);
}

string
indi_number (const char *format, double value)
{
	char buf[1024];
	int w, f, s;
	char m;

	if (sscanf (format, "%%%d.%d%c", &w, &f, &m) == 3 && m == 'm') {
	    /* INDI sexi format */
	    switch (f) {
	    case 9:  s = 360000; break;
	    case 8:  s = 36000;  break;
	    case 6:  s = 3600;   break;
	    case 5:  s = 600;    break;
	    default: s = 60;     break;
	    }
	    w -= f;
	    if (w > 100)
		w = 100;
	    (void) fs_sexa (buf, value, w, s);
	} else {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
	    (void) snprintf (buf, sizeof(buf), goodFormat (format) ? format : "%g", value);
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
	}
	return (buf);
}

/* ---- crack*: attributes ---------------------------------------------------------------- */

static bool
att (XMLEle *root, char *vp, size_t n, const char *name, string &err)
{
	const char *p = findXMLAttValu (root, name);
	if (!p[0]) {
	    err = string (tagXMLEle (root)) + " has no " + name + " attribute";
	    return (false);
	}
	put (vp, n, p);
	return (true);
}

static bool
att (XMLEle *root, double *dp, const char *name, string &err)
{
	const char *p = findXMLAttValu (root, name);
	if (!p[0]) {
	    err = string (tagXMLEle (root)) + " has no " + name + " attribute";
	    return (false);
	}
	*dp = strtod (p, NULL);
	return (true);
}

static bool
crackPString (const char *str, IPState *sp, string &err)
{
	if (strstr (str, "Idle"))
	    *sp = IPS_IDLE;
	else if (strstr (str, "Ok"))
	    *sp = IPS_OK;
	else if (strstr (str, "Busy"))
	    *sp = IPS_BUSY;
	else if (strstr (str, "Alert"))
	    *sp = IPS_ALERT;
	else {
	    err = string ("IPState ") + str + " not found";
	    return (false);
	}
	return (true);
}

static bool
crackPState (XMLEle *root, IPState *sp, string &err)
{
	const char *s = findXMLAttValu (root, "state");
	if (!s[0]) {
	    err = string (tagXMLEle (root)) + " has no state attribute";
	    return (false);
	}
	return (crackPString (s, sp, err));
}

static bool
crackSState (XMLEle *ep, ISState *s, string &err)
{
	const char *str = pcdataXMLEle (ep);
	if (strcmp (str, "On") == 0)
	    *s = ISS_ON;
	else if (strcmp (str, "Off") == 0)
	    *s = ISS_OFF;
	else {
	    err = string (tagXMLEle (parentXMLEle (ep))) + "." + tagXMLEle (ep) + ": bogus switch state " + str;
	    return (false);
	}
	return (true);
}

static bool
crackPerm (XMLEle *root, IPerm *p, string &err)
{
	const char *s = findXMLAttValu (root, "perm");
	if (!s[0]) {
	    err = string (tagXMLEle (root)) + " has no perm attribute";
	    return (false);
	}
	if (strcmp (s, "ro") == 0)
	    *p = IP_RO;
	else if (strcmp (s, "wo") == 0)
	    *p = IP_WO;
	else if (strcmp (s, "rw") == 0)
	    *p = IP_RW;
	else {
	    err = string (tagXMLEle (root)) + " has bogus perm " + s;
	    return (false);
	}
	return (true);
}

static bool
crackRule (XMLEle *root, ISRule *r, string &err)
{
	const char *s = findXMLAttValu (root, "rule");
	if (!s[0]) {
	    err = string (tagXMLEle (root)) + " has no rule attribute";
	    return (false);
	}
	if (strcmp (s, "OneOfMany") == 0)
	    *r = ISR_1OFMANY;
	else if (strcmp (s, "AtMostOne") == 0)
	    *r = ISR_ATMOST1;
	else if (strcmp (s, "AnyOfMany") == 0)
	    *r = ISR_NOFMANY;
	else {
	    err = string (tagXMLEle (root)) + " has bogus rule " + s;
	    return (false);
	}
	return (true);
}

/* what every def*Vector has */
template<class V> static bool
crackHead (XMLEle *root, V *p, string &err)
{
	if (!att (root, p->device, MAXINDIDEVICE, "device", err) || !att (root, p->name, MAXINDINAME, "name", err))
	    return (false);
	if (!att (root, p->label, MAXINDILABEL, "label", err))
	    strcpy (p->label, p->name);		/* default label = name */
	if (!att (root, p->group, MAXINDIGROUP, "group", err))
	    p->group[0] = '\0';			/* default group is "" */
	if (!crackPState (root, &p->s, err))
	    return (false);
	if (!att (root, p->timestamp, MAXINDITSTAMP, "timestamp", err))
	    put (p->timestamp, MAXINDITSTAMP, tnow());
	return (true);
}

template<class V> static bool
crackPermTimeout (XMLEle *root, V *p, string &err)
{
	if (!crackPerm (root, &p->p, err))
	    return (false);
	if (!att (root, &p->timeout, "timeout", err))
	    p->timeout = 0;
	return (true);
}

/* name and label of one element */
template<class E> static bool
crackOne (XMLEle *e, E *p, string &err)
{
	if (!att (e, p->name, MAXINDINAME, "name", err))
	    return (false);
	if (!att (e, p->label, MAXINDILABEL, "label", err))
	    strcpy (p->label, p->name);
	return (true);
}

/* a fresh, zeroed element at the end of the list */
template<class E> static E *
grow (E *&list, int &n)
{
	list = static_cast<E *>(host_realloc (list, (size_t)(n+1)*sizeof(E)));
	memset (static_cast<void *>(&list[n]), 0, sizeof(E));
	return (&list[n++]);
}

template<class V> static V *
fresh ()
{
	return (static_cast<V *>(memset (host_alloc (sizeof(V)), 0, sizeof(V))));
}

static void
freeVec (const IndiVec &x)
{
	if (x.t) {
	    for (int i = 0; i < x.t->ntp; i++)
		free (x.t->tp[i].text);
	    free (x.t->tp);
	    free (x.t);
	}
	if (x.n) {
	    free (x.n->np);
	    free (x.n);
	}
	if (x.s) {
	    free (x.s->sp);
	    free (x.s);
	}
	if (x.l) {
	    free (x.l->lp);
	    free (x.l);
	}
	if (x.b) {		/* the original did not free these when disconnecting */
	    for (int i = 0; i < x.b->nbp; i++)
		free (x.b->bp[i].blob);
	    free (x.b->bp);
	    free (x.b);
	}
}

/* crackdefNumberVector and its sisters: false with why in err */
static bool
crack (XMLEle *root, char kind, IndiVec &x, string &err)
{
	XMLEle *e;

	switch (kind) {
	case 'n':
	    x.n = fresh<INumberVectorProperty>();
	    if (!crackHead (root, x.n, err) || !crackPermTimeout (root, x.n, err))
		return (false);
	    for (e = nextXMLEle (root,1); e; e = nextXMLEle (root,0))
		if (strcmp (tagXMLEle (e), "defNumber") == 0) {
		    INumber *p = grow (x.n->np, x.n->nnp);
		    if (!crackOne (e, p, err) || !att (e, p->format, MAXINDIFORMAT, "format", err)
				|| !att (e, &p->min, "min", err) || !att (e, &p->max, "max", err)
				|| !att (e, &p->step, "step", err))
			return (false);
		    p->value = strtod (pcdataXMLEle (e), NULL);
		}
	    for (int i = 0; i < x.n->nnp; i++)
		x.n->np[i].nvp = x.n;
	    break;
	case 't':
	    x.t = fresh<ITextVectorProperty>();
	    if (!crackHead (root, x.t, err) || !crackPermTimeout (root, x.t, err))
		return (false);
	    for (e = nextXMLEle (root,1); e; e = nextXMLEle (root,0))
		if (strcmp (tagXMLEle (e), "defText") == 0) {
		    IText *p = grow (x.t->tp, x.t->ntp);
		    if (!crackOne (e, p, err))
			return (false);
		    p->text = host_strdup (pcdataXMLEle (e));
		}
	    for (int i = 0; i < x.t->ntp; i++)
		x.t->tp[i].tvp = x.t;
	    break;
	case 's':
	    x.s = fresh<ISwitchVectorProperty>();
	    if (!crackHead (root, x.s, err) || !crackPermTimeout (root, x.s, err) || !crackRule (root, &x.s->r, err))
		return (false);
	    for (e = nextXMLEle (root,1); e; e = nextXMLEle (root,0))
		if (strcmp (tagXMLEle (e), "defSwitch") == 0) {
		    ISwitch *p = grow (x.s->sp, x.s->nsp);
		    if (!crackOne (e, p, err) || !crackSState (e, &p->s, err))
			return (false);
		}
	    for (int i = 0; i < x.s->nsp; i++)
		x.s->sp[i].svp = x.s;
	    break;
	case 'l':
	    x.l = fresh<ILightVectorProperty>();
	    if (!crackHead (root, x.l, err))
		return (false);
	    for (e = nextXMLEle (root,1); e; e = nextXMLEle (root,0))
		if (strcmp (tagXMLEle (e), "defLight") == 0) {
		    ILight *p = grow (x.l->lp, x.l->nlp);
		    if (!crackOne (e, p, err) || !crackPString (pcdataXMLEle (e), &p->s, err))
			return (false);
		}
	    for (int i = 0; i < x.l->nlp; i++)
		x.l->lp[i].lvp = x.l;
	    break;
	default:
	    x.b = fresh<IBLOBVectorProperty>();
	    if (!crackHead (root, x.b, err) || !crackPermTimeout (root, x.b, err))
		return (false);
	    for (e = nextXMLEle (root,1); e; e = nextXMLEle (root,0))
		if (strcmp (tagXMLEle (e), "defBLOB") == 0)
		    if (!crackOne (e, grow (x.b->bp, x.b->nbp), err))
			return (false);
	    for (int i = 0; i < x.b->nbp; i++)
		x.b->bp[i].bvp = x.b;
	    break;
	}
	return (true);
}

/* ---- finding ---------------------------------------------------------------------------- */

template<class E> static E *
findOne (E *list, int n, const string &name)
{
	for (int i = 0; i < n; i++)
	    if (name == list[i].name)
		return (&list[i]);
	return (NULL);
}

INumber *
indi_find (INumberVectorProperty *nvp, const string &name)
{
	return (findOne (nvp->np, nvp->nnp, name));
}

/* findDev */
IndiDevice *
IndiProps::find (const string &dev, string *err)
{
	for (IndiDevice *d : devices)
	    if (d->name == dev)
		return (d);
	if (err)
	    *err = "Device " + dev + " not found";
	return (NULL);
}

static bool
isKind (const IndiVec &x, char kind)
{
	return (kind == 'n' ? x.n != NULL : kind == 't' ? x.t != NULL : kind == 's' ? x.s != NULL :
						kind == 'l' ? x.l != NULL : x.b != NULL);
}

/* findNumberProperty and its sisters */
static IndiVec *
findVec (IndiDevice *d, char kind, const string &name, string *err)
{
	for (IndiVec &x : d->vecs)
	    if (isKind (x, kind) && name == x.name())
		return (&x);
	if (err)
	    *err = "INDI " + d->name + "." + name + ": " + (kind == 'n' ? "number" : kind == 't' ? "text" :
		    kind == 's' ? "switch" : kind == 'l' ? "light" : "BLOB") + " not found";
	return (NULL);
}

/* ---- the connection ---------------------------------------------------------------------- */

static void
xmlv1 (IndiLink &l)
{
	l.printf ("<?xml version='1.0'?>\n");
}

int
IndiProps::connect (const string &host, const string &port)
{
	char msg[1024];

	disconnect();
	if (link.open (host.c_str(), atoi (port.c_str()), msg) < 0) {	/* traces to stdout after this */
	    host_msg (1, "INDI: Connection error to %s %s:\n%s", host.c_str(), port.c_str(), msg);
	    return (-1);
	}

	/* get info */
	xmlv1 (link);
	link.printf ("<getProperties version='%g'/>\n", INDIV);
	return (0);
}

void
IndiProps::disconnect ()
{
	if (link.connected())
	    link.close();
	if (!devices.empty())
	    v.clear();
	forget();
}

void
IndiProps::forget ()
{
	for (IndiDevice *d : devices) {
	    for (const IndiVec &x : d->vecs)
		freeVec (x);
	    for (IndiGroup *g : d->groups)
		delete g;
	    delete d;
	}
	devices.clear();
}

/* inputGot */
void
IndiProps::got (XMLEle *root, const char *msg, void *arg)
{
	static int trace = -1;
	IndiProps *me = static_cast<IndiProps *>(arg);

	/* set trace from env once */
	if (trace < 0) {
	    const char *ie = getenv ("INDITRACE");
	    trace = (ie && atoi (ie) > 0);
	}
	if (root) {
	    string err;
	    if (me->launch (root, err) < 0) {
		prXMLEle (stdout, root, 0);
		host_msg (0, "%s", err.c_str());
	    } else if (trace > 0)
		prXMLEle (stdout, root, 0);
	} else
	    host_msg (0, "%s", msg);
}

/* inputCB */
bool
IndiProps::input ()
{
	int nr = link.receive (got, this);
	if (nr < 0)
	    host_msg (0, "INDI: input error: %s", syserrstr());
	else if (nr == 0)
	    host_msg (0, "INDI: agent closed connection");
	return (nr > 0);
}

/* just for testing, build GUI from test file if found (indi_manage) */
void
IndiProps::testFile ()
{
	FILE *fp = fopen ("x.xml", "r");
	if (!fp)
	    return;
	LilXML *lp = newLilXML();
	int c;
	link.trace_stdout = 1;	/* was: if not connected, write to stdout */
	while ((c = fgetc (fp)) != EOF) {
	    char msg[1024];
	    XMLEle *root = readXMLEle (lp, c, msg);
	    if (root) {
		got (root, msg, this);
		delXMLEle (root);
	    } else if (msg[0])
		host_msg (0, "%s", msg);
	}
	delLilXML (lp);
	fclose (fp);
}

/* ---- sending ------------------------------------------------------------------------------ */

void
IndiProps::changed (const char *dev)
{
	IndiDevice *d = find (dev, NULL);
	if (d)
	    v.lights (d);
}

template<class V> static void
head (IndiLink &l, const char *kind, V *p)
{
	xmlv1 (l);
	string d = esc (p->device), n = esc (p->name);
	l.printf ("<new%sVector device='%s' name='%s' timestamp='%s'>\n", kind, d.c_str(), n.c_str(), tnow().c_str());
}

/* sendNumberVectorProperty */
void
IndiProps::sendN (INumberVectorProperty *p)
{
	head (link, "Number", p);
	for (int i = 0; i < p->nnp; i++)
	    link.printf ("  <oneNumber name='%s'>%.20g</oneNumber>\n", esc (p->np[i].name).c_str(), p->np[i].value);
	link.printf ("</newNumberVector>\n");
	p->s = IPS_BUSY;
	changed (p->device);
}

/* sendTextVectorProperty */
void
IndiProps::sendT (ITextVectorProperty *p)
{
	head (link, "Text", p);
	for (int i = 0; i < p->ntp; i++) {
	    string n = esc (p->tp[i].name), t = esc (p->tp[i].text);
	    link.printf ("  <oneText name='%s'>%s</oneText>\n", n.c_str(), t.c_str());
	}
	link.printf ("</newTextVector>\n");
	p->s = IPS_BUSY;
	changed (p->device);
}

/* newnum_cb */
void
IndiProps::send (INumberVectorProperty *p)
{
	for (int i = 0; i < p->nnp; i++)
	    (void) f_scansexa (v.typed (&p->np[i]).c_str(), &p->np[i].value);
	sendN (p);
}

static void
setText (IText *p, const string &s)
{
	free (p->text);
	p->text = host_strdup (s.c_str());
}

/* newtext_cb */
void
IndiProps::send (ITextVectorProperty *p)
{
	for (int i = 0; i < p->ntp; i++)
	    setText (&p->tp[i], v.typed (&p->tp[i]));
	sendT (p);
}

/* newnumup_cb, newnumdw_cb */
void
IndiProps::step (INumber *p, int dir)
{
	double x = strtod (v.typed (p).c_str(), NULL) + dir*p->step;

	if (x < p->min || x > p->max)
	    host_msg (1, "%s: value must be %g .. %g", p->name, p->min, p->max);
	else {
	    p->value = x;
	    v.showNumber (p, indi_number (p->format, x), true);
	}
}

/* newswitch_cb, sendSwitchVectorProperty */
void
IndiProps::toggled (ISwitch *sp, bool on)
{
	ISwitchVectorProperty *p = sp->svp;

	sp->s = on ? ISS_ON : ISS_OFF;

	/* don't send 1OFMANY going Off because some other will soon be On */
	if (!on && p->r == ISR_1OFMANY)
	    return;

	head (link, "Switch", p);
	for (int i = 0; i < p->nsp; i++)
	    link.printf ("  <oneSwitch name='%s'>%s</oneSwitch>\n", esc (p->sp[i].name).c_str(),
								p->sp[i].s == ISS_ON ? "On" : "Off");
	link.printf ("</newSwitchVector>\n");
	p->s = IPS_BUSY;
	changed (p->device);
}

/* saveBLOBCB, displayBLOBCB, sendEnableBLOBs.  The original sent the state of the toggle that changed:
 * with both on, turning one off stopped the images for the other too (BUGFIXES 63).
 */
void
IndiProps::enableBLOBs (IBLOBVectorProperty *p)
{
	bool on = false;
	for (int i = 0; i < p->nbp; i++)
	    on = on || v.wantShow (&p->bp[i]) || v.wantSave (&p->bp[i]);
	xmlv1 (link);
	string d = esc (p->device), n = esc (p->name);
	link.printf ("<enableBLOB device='%s' name='%s'>%s</enableBLOB>\n", d.c_str(), n.c_str(), on ? "Also" : "Never");
}

/* newBLOB_cb */
void
IndiProps::send (IBLOBVectorProperty *p)
{
	bool started = false;
	int i;

	xehost().busy (1);
	for (i = 0; i < p->nbp; i++) {
	    IBLOB *bp = &p->bp[i];
	    string fn = v.file (bp);
	    FILE *fp = fopend (&fn[0], NULL, "r");
	    std::vector<unsigned char> raw, b64;
	    long n;

	    if (!fp)
		break;		/* already told user */

	    /* read file into memory */
	    if (fseek (fp, 0L, SEEK_END) < 0 || (n = ftell (fp)) < 0) {
		fclose (fp);
		host_msg (1, "%s: can not seek", fn.c_str());
		break;
	    }
	    rewind (fp);
	    raw.resize ((size_t)n + 1);
	    if (fread (raw.data(), 1, (size_t)n, fp) != (size_t)n) {
		fclose (fp);
		host_msg (1, "%s: can not read", fn.c_str());
		break;
	    }
	    fclose (fp);

	    /* convert to base64 */
	    b64.resize (4*((size_t)n/3) + 8);
	    int n64 = to64frombits (b64.data(), raw.data(), (int)n);

	    /* format is last suffix */
	    size_t dot = fn.rfind ('.');
	    string format = dot == string::npos ? "" : fn.substr (dot);

	    log (NULL, p->device, "Sending " + fn);
	    if (!started) {
		head (link, "BLOB", p);
		started = true;
	    }
	    string name = esc (bp->name), fmt = esc (format.c_str());
	    link.printf ("  <oneBLOB name='%s' size='%d' format='%s'>\n", name.c_str(), (int)n, fmt.c_str());
	    for (int k = 0; k < n64; k += 72)
		link.printf ("    %.72s\n", reinterpret_cast<const char *>(&b64[(size_t)k]));
	    link.printf ("  </oneBLOB>\n");
	}
	if (started) {
	    link.printf ("</newBLOBVector>\n");
	    p->s = i < p->nbp ? IPS_ALERT : IPS_BUSY;
	    changed (p->device);
	}
	xehost().busy (0);
}

int
IndiProps::setN (const string &dev, const string &prop, const std::vector<string> &names,
const std::vector<double> &values, string &why)
{
	IndiDevice *d = find (dev, &why);
	IndiVec *x = d ? findVec (d, 'n', prop, &why) : NULL;
	if (!x)
	    return (-1);
	if (x->n->p != IP_WO && x->n->p != IP_RW) {
	    why = "Attempt to write to RO property " + dev + "." + prop;
	    return (-1);
	}
	for (size_t i = 0; i < names.size(); i++) {
	    INumber *p = indi_find (x->n, names[i]);
	    if (!p) {
		why = "INDI " + dev + "." + prop + "." + names[i] + ": not found";
		return (-1);
	    }
	    p->value = values[i];
	    v.showNumber (p, indi_number (p->format, p->value), true);	/* echo */
	}
	sendN (x->n);
	return (0);
}

int
IndiProps::setT (const string &dev, const string &prop, const std::vector<string> &names,
const std::vector<string> &values, string &why)
{
	IndiDevice *d = find (dev, &why);
	IndiVec *x = d ? findVec (d, 't', prop, &why) : NULL;
	if (!x)
	    return (-1);
	if (x->t->p != IP_WO && x->t->p != IP_RW) {
	    why = "Attempt to write to RO property " + dev + "." + prop;
	    return (-1);
	}
	for (size_t i = 0; i < names.size(); i++) {
	    IText *p = findOne (x->t->tp, x->t->ntp, names[i]);
	    if (!p) {
		why = "INDI " + dev + "." + prop + "." + names[i] + ": not found";
		return (-1);
	    }
	    setText (p, values[i]);
	    v.showText (p, values[i], true);	/* echo */
	}
	sendT (x->t);
	return (0);
}

INumberVectorProperty *
IndiProps::getN (const string &dev, const string &prop)
{
	IndiDevice *d = find (dev, NULL);
	IndiVec *x = d ? findVec (d, 'n', prop, NULL) : NULL;
	return (x ? x->n : NULL);
}

/* ---- receiving ------------------------------------------------------------------------------ */

/* logMessage: a message prefixed with time and device */
void
IndiProps::log (const char *tstamp, const char *dev, const string &msg)
{
	string s = (tstamp && tstamp[0] ? string (tstamp) : tnow()) + ": ";
	if (dev && dev[0])
	    s += string (dev) + ": ";
	s += msg;
	if (s.back() != '\n')
	    s += '\n';
	v.log (s);
}

void
IndiProps::showMessage (XMLEle *root)
{
	string m = findXMLAttValu (root, "message");
	if (m.empty())
	    return;
	string t = findXMLAttValu (root, "timestamp"), d = findXMLAttValu (root, "device");
	log (t.c_str(), d.c_str(), m);
}

/* launchCmd */
int
IndiProps::launch (XMLEle *root, string &err)
{
	static const struct {
	    const char *tag;
	    char kind;
	} kinds[] = {{"NumberVector", 'n'}, {"TextVector", 't'}, {"SwitchVector", 's'}, {"LightVector", 'l'},
	    {"BLOBVector", 'b'}};
	const char *tag = tagXMLEle (root);

	if (strcmp (tag, "message") == 0) {
	    showMessage (root);
	    return (0);
	}
	for (const auto &k : kinds)
	    if (strlen (tag) > 3 && strcmp (tag+3, k.tag) == 0) {
		if (strncmp (tag, "def", 3) == 0)
		    return (define (root, k.kind, err));
		if (strncmp (tag, "set", 3) == 0 || (strncmp (tag, "new", 3) == 0 && strchr ("nst", k.kind)))
		    return (change (root, k.kind, err));
	    }
	err = string ("INDI: unrecognized tag ") + tag;
	return (-1);
}

/* defNumberCmd and its sisters: a new property; ignored if already known */
int
IndiProps::define (XMLEle *root, char kind, string &err)
{
	static const char *const kinds[] = {"nnumber", "ttext", "sswitch", "llight", "bBLOB"};
	IndiVec x = {NULL, NULL, NULL, NULL, NULL};

	if (!crack (root, kind, x, err)) {
	    freeVec (x);
	    return (-1);
	}

	string dev = x.n ? x.n->device : x.t ? x.t->device : x.s ? x.s->device : x.l ? x.l->device : x.b->device;
	string group = x.n ? x.n->group : x.t ? x.t->group : x.s ? x.s->group : x.l ? x.l->group : x.b->group;
	const char *stamp = x.n ? x.n->timestamp : x.t ? x.t->timestamp : x.s ? x.s->timestamp :
						    x.l ? x.l->timestamp : x.b->timestamp;
	IndiDevice *d = find (dev, NULL);
	if (d && findVec (d, kind, x.name(), NULL)) {
	    freeVec (x);
	    return (0);
	}

	/* record */
	string m = "New ";
	for (const char *k : kinds)
	    if (k[0] == kind)
		m += k + 1;
	m += string (" vector ") + x.name() + "[";
	int n = x.n ? x.n->nnp : x.t ? x.t->ntp : x.s ? x.s->nsp : x.l ? x.l->nlp : x.b->nbp;
	for (int i = 0; i < n; i++) {
	    m += x.n ? x.n->np[i].name : x.t ? x.t->tp[i].name : x.s ? x.s->sp[i].name : x.l ? x.l->lp[i].name :
											x.b->bp[i].name;
	    if (i < n-1)
		m += ",";
	    if (m.size() > 256 - MAXINDINAME) {
		m += "...";
		break;
	    }
	}
	log (stamp, dev.c_str(), m + "]");

	/* add to existing or create new device, group and property */
	if (!d) {
	    d = new IndiDevice;
	    d->name = dev;
	    devices.push_back (d);
	    v.newDevice (d);
	}
	IndiGroup *g = NULL;
	for (IndiGroup *e : d->groups)
	    if (e->name == group)
		g = e;
	if (!g) {
	    g = new IndiGroup;
	    g->name = group;
	    d->groups.push_back (g);
	    v.newGroup (d, g);
	}
	g->vecs.push_back (x);
	d->vecs.push_back (x);
	v.newVector (d, g, x);
	v.lights (d);
	return (0);
}

/* setNumberCmd and its sisters: new values, state and message */
int
IndiProps::change (XMLEle *root, char kind, string &err)
{
	IndiDevice *d = find (findXMLAttValu (root, "device"), &err);
	IndiVec *x = d ? findVec (d, kind, findXMLAttValu (root, "name"), &err) : NULL;
	bool isnew = strncmp (tagXMLEle (root), "new", 3) == 0;
	XMLEle *ep;
	string no;

	if (!x)
	    return (-1);
	char *stamp = x->n ? x->n->timestamp : x->t ? x->t->timestamp : x->s ? x->s->timestamp :
						    x->l ? x->l->timestamp : x->b->timestamp;
	if (!att (root, stamp, MAXINDITSTAMP, "timestamp", no))
	    put (stamp, MAXINDITSTAMP, tnow());

	for (ep = nextXMLEle (root,1); ep; ep = nextXMLEle (root,0)) {
	    const char *tag = tagXMLEle (ep);
	    string name = findXMLAttValu (ep, "name");
	    bool found = true;

	    if (kind == 'n' && strcmp (tag, "oneNumber") == 0) {
		INumber *p = indi_find (x->n, name);
		if ((found = p != NULL)) {
		    p->value = strtod (pcdataXMLEle (ep), NULL);
		    v.showNumber (p, indi_number (p->format, p->value), x->n->p == IP_WO || (x->n->p == IP_RW && isnew));
		}
	    } else if (kind == 't' && strcmp (tag, "oneText") == 0) {
		IText *p = findOne (x->t->tp, x->t->ntp, name);
		if ((found = p != NULL)) {
		    setText (p, pcdataXMLEle (ep));
		    v.showText (p, p->text, x->t->p == IP_WO || (x->t->p == IP_RW && isnew));
		}
	    } else if (kind == 's' && strcmp (tag, "oneSwitch") == 0) {
		ISwitch *p = findOne (x->s->sp, x->s->nsp, name);
		if ((found = p != NULL)) {
		    if (!crackSState (ep, &p->s, err))
			return (-1);
		    v.showSwitch (p);
		}
	    } else if (kind == 'l' && strcmp (tag, "oneLight") == 0) {
		ILight *p = findOne (x->l->lp, x->l->nlp, name);
		if ((found = p != NULL) && !crackPString (pcdataXMLEle (ep), &p->s, err))
		    return (-1);		/* v.lights shows it */
	    } else if (kind == 'b' && strcmp (tag, "oneBLOB") == 0) {
		IBLOB *p = findOne (x->b->bp, x->b->nbp, name);
		if ((found = p != NULL) && gotBLOB (ep, p, err) < 0)
		    return (-1);
	    }
	    if (!found) {
		err = "INDI: set " + d->name + "." + x->name() + "." + name + " not found";
		return (-1);
	    }
	}

	showMessage (root);
	IPState *s = x->n ? &x->n->s : x->t ? &x->t->s : x->s ? &x->s->s : x->l ? &x->l->s : &x->b->s;
	(void) crackPState (root, s, no);
	v.lights (d);
	return (0);
}

/* handleOneBLOB: process the given XML just arrived for the given oneBLOB */
int
IndiProps::gotBLOB (XMLEle *root, IBLOB *bp, string &err)
{
	IBLOBVectorProperty *bvp = bp->bvp;
	string me = string ("INDI: ") + bvp->device + "." + bvp->name + "." + bp->name + " ";

	/* get uncompressed size */
	bp->size = atoi (findXMLAttValu (root, "size"));
	if (bp->size < 0) {
	    err = me + "no size";
	    return (-1);
	}
	if (bp->size == 0)
	    return (0);		/* well, ok, that was easy */

	/* get format */
	if (!att (root, bp->format, MAXINDIBLOBFMT, "format", err))
	    return (-1);
	string f = bp->format;
	bool isz = f == ".fts.z" || f == ".fits.z";
	if (!isz && f != ".fts" && f != ".fits") {
	    err = me + "not FITS";
	    return (-1);
	}

	/* decode blob ([patched] BUGFIXES 63: freed twice after bad base64) */
	free (bp->blob);
	bp->blob = host_alloc (3*(size_t)pcdatalenXMLEle (root)/4 + 4);
	bp->bloblen = from64tobits (static_cast<char *>(bp->blob), pcdataXMLEle (root));
	if (bp->bloblen < 0) {
	    free (bp->blob);
	    bp->blob = NULL;
	    bp->bloblen = 0;
	    err = me + "bad base64";
	    return (-1);
	}

	/* uncompress effectively in place if z */
	if (isz) {
	    uLong n = (uLong)bp->size;
	    unsigned char *u = static_cast<unsigned char *>(malloc (n));
	    int ok = u ? uncompress (u, &n, static_cast<const Bytef *>(bp->blob), (uLong)bp->bloblen) : Z_MEM_ERROR;
	    if (ok != Z_OK) {
		err = me + "uncompress error " + std::to_string (ok);
		free (u);
		return (-1);
	    }
	    free (bp->blob);
	    bp->blob = u;
	    bp->bloblen = (int)n;
	    f.resize (f.size() - 2);		/* chop off .z */
	}

	/* rig up a file name from the timestamp and format */
	string fn;
	for (const char *t = bvp->timestamp; *t; t++)
	    if (isdigit ((unsigned char)*t))
		fn += *t;
	fn += f;
	v.setFile (bp, fn);

	/* display, if enabled */
	if (v.wantShow (bp)) {
	    char msg[1024];
	    FImage fim;
	    if (readFITSmem (static_cast<char *>(bp->blob), bp->bloblen, &fim, msg) < 0) {
		err = msg;
		return (-1);
	    }
	    v.image (&fim, fn);
	}

	/* save, if enabled */
	if (v.wantSave (bp)) {
	    string n = fn;
	    FILE *fp = fopend (&n[0], NULL, "w");
	    if (fp) {
		size_t w = fwrite (bp->blob, 1, (size_t)bp->bloblen, fp);
		if (fclose (fp) == 0 && w == (size_t)bp->bloblen)
		    log (bvp->timestamp, bvp->device, fn + ": saved");
		else
		    host_msg (1, "%s:\n%s", fn.c_str(), syserrstr());
	    } else
		/* fopend() already notified user ([patched] BUGFIXES 63: turned Display off instead) */
		v.saveOff (bp);
	}
	return (0);
}
