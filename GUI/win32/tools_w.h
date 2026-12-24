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
/* tools_w.h: what the Data Table, Plot, List and Solve tools of the Windows interface do, without
 * their windows (63, requested by Forrest Cowcat): GUI/xephem/datamenu.cpp, plotmenu.cpp,
 * listmenu.cpp and srchmenu.cpp between the widgets and data/ (datatable, solver, the compiler), and
 * broadcast.cpp's field_log, register_selection, all_selection_mode, any_ison.  No Windows headers.
 */
#ifndef TOOLS_W_H
#define TOOLS_W_H

#include <stdio.h>

#include <functional>
#include <string>
#include <vector>

#include "datatable.h"
#include "solver.h"

/* broadcast.cpp: every value the windows show has a name ("JD", "Mars.Alt"); the tools collect them */
class FieldHub
{
    public:
	/* the windows show their values as buttons to choose from, or not any more; these stack.
	 * solve: Solve asks: its own value can not be a term of its function */
	void selectionMode (bool on, bool solve = false);	/* all_selection_mode */
	bool selecting (void) const { return (nsel > 0); }
	bool selectingSolve (void) const { return (nsolve > 0); }	/* Solve's own value */
	void selected (const std::string &name);		/* register_selection */
	void solveSelected (void);				/* srch_use_cb */
	void log (const std::string &name, const DtCell &c);	/* field_log */
	void log (const std::string &name, const char *fmt, double v);
	void log (const std::string &name, double v, const char *s);	/* v as shown in s */
	bool ison (void) const;					/* any_ison */
	std::vector<std::function<void ()>> modeChanged;	/* who shows such values */
    private:
	int nsel = 0, nsolve = 0;
};
extern FieldHub &fieldhub (void);

#define	TOOL_MAXPLT	40		/* pairs: MAXPLTLINES */

/* plotmenu.cpp */
class PlotTool
{
    public:
	struct Line { std::string tag, xn, yn; double xv = 0, yv = 0; };
	std::vector<Line> lines;	/* complete pairs */
	Line next;			/* the one being chosen, while selecting */
	bool up = false;		/* its window is */
	bool select = false, onY = false;	/* choosing; for Y next */
	std::string title;
	std::function<void ()> changed;		/* the window shows what is above */

	void setSelect (bool on);		/* plt_select_cb */
	void undo (void);
	void selection (const std::string &name);
	void log (const std::string &name, double v);
	void record (void);			/* plot() */
	bool ison (void) const { return (fp != NULL); }
	/* the file to be: with its suffix; exists: to be asked whether to append */
	static std::string fileName (std::string fn, const char *suffix);
	bool turnOn (const std::string &fn, const char *how);
	void turnOff (void);
	bool load (const std::string &fn);	/* .ptc */
	bool save (const std::string &fn);
    private:
	FILE *fp = NULL;
	void initRow (void);
	void add (const std::string &name);
	void stop (void);
};
extern PlotTool &plottool (void);

/* listmenu.cpp */
class ListTool
{
    public:
	struct Field { std::string name, str; int cw = 0; };
	std::vector<Field> fields;
	bool up = false, select = false, headings, latex;
	std::string title;
	std::function<void ()> changed;

	ListTool (void);
	void setSelect (bool on);
	void undo (void);
	void selection (const std::string &name);
	void log (const std::string &name, const char *s);
	void record (void);			/* listing() */
	bool ison (void) const { return (fp != NULL); }
	bool turnOn (const std::string &fn, const char *how);
	void turnOff (void);
	bool load (const std::string &fn);	/* .lsc */
	bool save (const std::string &fn);
    private:
	FILE *fp = NULL;
	bool fresh = false;
	void header (void);
	void add (const std::string &name);
	void stop (void);
};
extern ListTool &listtool (void);

/* srchmenu.cpp */
class SolveTool
{
    public:
	enum { MAXIMUM, MINIMUM, ZERO, BINARY, NGOALS };
	static const struct Goal { const char *title, *name, *tip; } goals[NGOALS];
	bool up = false, fields = false;	/* the window is; Enable field buttons */
	int goal = -1;
	std::string func, acc, errs, value = "0.0";
	bool active = false;			/* Solver is Active */
	std::function<void (const std::string &)> insert;	/* into the function, at the caret */
	std::function<void ()> changed;

	SolveTool (void);
	void setFields (bool on);
	void setGoal (int g);
	void setActive (bool on);
	void compile (void);			/* compile_func, without its redraw: then again() */
	std::function<void ()> again;		/* redraw_screen (1), srch_eval */
	int eval (double Mjd, double *tminc);	/* srch_eval */
	bool ison (void) const;
	void log (const std::string &name, double v);
	bool load (const std::string &fn);	/* .svc */
	bool save (const std::string &fn);
    private:
	SolverState S;
	void getLimit (void);
};
extern SolveTool &solvetool (void);

/* datamenu.cpp */
class DataTable
{
    public:
	enum Kind { MISC, RISET, SEP };
	static const struct Col { Kind kind; const char *name, *tip; } cols[NDMCol];
	bool on[NDMCol];
	std::string partner;			/* sepl_w: the separation's */
	std::string limb, centric;		/* what the labels say; empty: not shown */
	std::vector<Obj *> favs;
	std::vector<std::vector<std::string>> cell;	/* [row][DMCol] */
	std::string stamp;

	DataTable (void);
	void newfavs (void);			/* dm_newfavs, without the update */
	void update (Now *np);
	/* ds_apply_selections: sep: a favorite's index, or -1; horizon as typed; false: a partner is needed */
	bool apply (const bool want[NDMCol], int sep, const std::string &horizon, bool wantlimb);
	std::string list (Now *np) const;	/* dm_list_get */
	/* dm_colFormat, dm_colHeader: 0 when that column is on */
	int format (Now *np, Obj *op, RiseSet *rp, int c, std::string &s);
	double sep (Obj *op) const { double d; dm_separation (op, sepop, &d); return (d); }	/* 67: dm_sep */
    private:
	Obj *sepop;
	void tags (void);
};
extern DataTable &datatable (void);

/* coordsmenu.cpp: the same place in several systems */
class CoordConv
{
    public:
	enum { LRA, LDEC, RA, DEC, ALT, AZ, GLAT, GLNG, ECLAT, ECLNG, LEQ, N };	/* LEQ: the first two's equinox */
	static const struct Field { const char *label, *tip; } fields[LEQ];
	std::string text[N];			/* as shown */
	std::string stamp, radec;		/* radec: "RA @ 2000.0:" */
	int last = RA;				/* which one was edited last: it stays */

	CoordConv (void);
	void changed (Now *np, int which);	/* cc_newval */
	void canon (void);			/* canonAll */
	void set (int which, double v);		/* a value, degrees or hours, as text */
	double value (int which) const;		/* rads */
	bool skyObj (Now *np, Obj *op) const;	/* cc_point_cb: these coordinates as an object */
};

#endif /* TOOLS_W_H */
