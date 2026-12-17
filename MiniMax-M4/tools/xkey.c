/* tools/xkey.c -- verification helper: send a synthetic key press to the
 * demo window (default Escape) over X11.
 *
 *   xkey [keysym] [window-name-substring]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct _XDisplay Display;
typedef unsigned long Window;
typedef unsigned long KeySym;
typedef unsigned long Time;
typedef int Bool;
typedef unsigned char KeyCode;

Display *XOpenDisplay(const char *name);
Window XDefaultRootWindow(Display *d);
int XQueryTree(Display *d, Window w, Window *root, Window *parent, Window **children, unsigned int *n);
int XFetchName(Display *d, Window w, char **name);
int XSendEvent(Display *d, Window w, Bool propagate, long mask, void *event);
KeySym XStringToKeysym(const char *s);
KeyCode XKeysymToKeycode(Display *d, KeySym k);
int XFlush(Display *d);
int XSync(Display *d, Bool discard);

typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    unsigned int keycode;
    Bool same_screen;
} XKeyEvent;

static char big[512];   /* XEvent is 192 bytes; this is comfortably larger */

int main(int argc, char **argv)
{
    const char *keysym = argc > 1 ? argv[1] : "Escape";
    const char *want = argc > 2 ? argv[2] : "MORPH";
    Display *d = XOpenDisplay(0);
    Window root, parent, *kids = 0;
    unsigned int n = 0, i;
    KeySym ks;
    KeyCode kc;
    int sent = 0;

    if (!d) { fprintf(stderr, "xkey: cannot open display\n"); return 1; }
    ks = XStringToKeysym(keysym);
    kc = XKeysymToKeycode(d, ks);
    if (!kc) { fprintf(stderr, "xkey: no keycode for %s\n", keysym); return 1; }
    root = XDefaultRootWindow(d);
    if (!XQueryTree(d, root, &root, &parent, &kids, &n)) { fprintf(stderr, "xkey: XQueryTree failed\n"); return 1; }
    for (i = 0; i < n; i++) {
        char *name = 0;
        XFetchName(d, kids[i], &name);
        if (!name || !strstr(name, want)) continue;
        for (int pass = 0; pass < 2; pass++) {
            XKeyEvent *e = (XKeyEvent *)big;
            memset(big, 0, sizeof big);
            e->type = pass ? 3 : 2;         /* KeyPress / KeyRelease */
            e->display = d;
            e->window = kids[i];
            e->root = root;
            e->keycode = kc;
            e->same_screen = 1;
            XSendEvent(d, kids[i], 0, 1L << 0 /* KeyPressMask */, big);
        }
        printf("xkey: sent %s to window 0x%lx (%s)\n", keysym, kids[i], name);
        sent++;
    }
    XSync(d, 0);
    if (!sent) fprintf(stderr, "xkey: no window named '%s' found among %u children\n", want, n);
    return sent ? 0 : 1;
}
