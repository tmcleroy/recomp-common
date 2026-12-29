// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// An libXrandr.so.2 for arcade_x11_test: the system's (REAL_XRANDR), but a mode the program made is refused, as a driver
// refuses one it can't show
#include <X11/extensions/Xrandr.h>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>

static void *Real(const char *name) {
    static void *library = dlopen(getenv("REAL_XRANDR"), RTLD_NOW | RTLD_LOCAL);
    return dlsym(library, name);
}
#define FORWARD(type, name, parameters, arguments)                                                                                       \
    extern "C" type name parameters { return reinterpret_cast<decltype(&name)>(Real(#name)) arguments; }
FORWARD(Bool, XRRQueryExtension, (Display * d, int *e, int *b), (d, e, b))
FORWARD(int, XRRQueryVersion, (Display * d, int *a, int *b), (d, a, b))
FORWARD(XRRScreenResources *, XRRGetScreenResourcesCurrent, (Display * d, Window w), (d, w))
FORWARD(XRRScreenResources *, XRRGetScreenResources, (Display * d, Window w), (d, w))
FORWARD(void, XRRFreeScreenResources, (XRRScreenResources * r), (r))
FORWARD(int, XRRGetScreenSizeRange, (Display * d, Window w, int *a, int *b, int *c, int *e), (d, w, a, b, c, e))
FORWARD(void, XRRSetScreenSize, (Display * d, Window w, int a, int b, int c, int e), (d, w, a, b, c, e))
FORWARD(XRROutputInfo *, XRRGetOutputInfo, (Display * d, XRRScreenResources *r, RROutput o), (d, r, o))
FORWARD(void, XRRFreeOutputInfo, (XRROutputInfo * o), (o))
FORWARD(XRRCrtcInfo *, XRRGetCrtcInfo, (Display * d, XRRScreenResources *r, RRCrtc c), (d, r, c))
FORWARD(void, XRRFreeCrtcInfo, (XRRCrtcInfo * c), (c))
FORWARD(RRMode, XRRCreateMode, (Display * d, Window w, XRRModeInfo *m), (d, w, m))
FORWARD(void, XRRDestroyMode, (Display * d, RRMode m), (d, m))
FORWARD(void, XRRAddOutputMode, (Display * d, RROutput o, RRMode m), (d, o, m))
FORWARD(void, XRRDeleteOutputMode, (Display * d, RROutput o, RRMode m), (d, o, m))

extern "C" Status XRRSetCrtcConfig(Display *d, XRRScreenResources *r, RRCrtc c, Time t, int x, int y, RRMode mode, Rotation rotation,
                                   RROutput *outputs, int count) {
    for (int i = 0; i < r->nmode; i++) {
        if (r->modes[i].id == mode && strncmp(r->modes[i].name, "recomp-", 7) == 0) {
            return RRSetConfigFailed;
        }
    }
    return reinterpret_cast<decltype(&XRRSetCrtcConfig)>(Real("XRRSetCrtcConfig"))(d, r, c, t, x, y, mode, rotation, outputs, count);
}
