/* xt_input_test -- Xt on cowkit_x11 (XEPHEM_COWKIT): an XtAppAddInput source is read while
 * XtAppMainLoop waits.  cowkit_x11's display has no connection (fd -1); before the NextEvent.c
 * fix Xt put -1 into an fd_set and glibc stopped the program ("bit out of range 0 - FD_SETSIZE
 * on fd_set"), which is how XEphem's splash window died on Forrest's WSL.  requested by Forrest Cowcat.
 */
#include <X11/Intrinsic.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int got = 0;

static void in_cb(XtPointer c, int *fd, XtInputId *id)
{
    char b[8];
    ssize_t n = read(*fd, b, sizeof b);
    (void) c;
    if (n > 0)
        got += (int) n;
    else
        XtRemoveInput(*id);
}

static void done(XtPointer c, XtIntervalId *id)
{
    (void) c;
    (void) id;
    printf("read %d of 3 bytes\nXT_INPUT_TEST RESULT: %s\n", got, got == 3 ? "PASS" : "FAIL");
    fflush(stdout);
    exit(got == 3 ? 0 : 1);
}

int main(int argc, char **argv)
{
    XtAppContext app;
    int p[2];
    XtAppInitialize(&app, "XtInputTest", NULL, 0, &argc, argv, NULL, NULL, 0);
    if (pipe(p) != 0 || write(p[1], "abc", 3) != 3)
        return 1;
    XtAppAddInput(app, p[0], XtInputReadMask, in_cb, NULL);
    XtAppAddTimeOut(app, 500, done, NULL);
    XtAppMainLoop(app);
    return 1;
}
