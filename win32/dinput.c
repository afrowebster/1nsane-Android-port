/* DirectInput (DX5 interface): system keyboard and mouse. Game controllers are mapped onto
   keyboard keys by the platform layer, so the game sees no joystick devices. */
#include "win32.h"
#include "keys.h"

typedef struct { int kind; uint32_t buffer; } Dev;   /* kind: 1 keyboard, 2 mouse */

API(di_QueryInterface) { gw32(ARG(2), 0); return 0x80004002u; }
API(di_AddRef) { return 2; }
API(di_Release) { return 0; }
API(dev_GetCapabilities) {
    uint32_t p = ARG(1);
    Dev *d = COM_HOST(Dev);
    gw32(p + 4, 7); gw32(p + 8, d->kind == 1 ? 0x13 : 0x12);
    gw32(p + 12, d->kind == 1 ? 0 : 2); gw32(p + 16, d->kind == 1 ? 128 : 3); gw32(p + 20, 0);
    return 0;
}
API(dev_ok) { return 0; }
API(dev_SetProperty) {
    Dev *d = COM_HOST(Dev);
    if (ARG(1) == 1) d->buffer = gr32(ARG(2) + 16);   /* DIPROP_BUFFERSIZE */
    return 0;
}
API(dev_GetDeviceState) {
    Dev *d = COM_HOST(Dev);
    uint32_t n = ARG(1), p = ARG(2);
    memset(GPTR(p), 0, n);   /* the mouse reaches the game as window messages only */
    if (d->kind == 1) { uint8_t st[256]; keys_dinput_state(st); memcpy(GPTR(p), st, n < 256 ? n : 256); }
    return 0;
}
API(dev_GetDeviceData) {
    Dev *d = COM_HOST(Dev);
    uint32_t sz = ARG(1), out = ARG(2), pn = ARG(3), fl = ARG(4);
    uint32_t want = gr32(pn), got = 0;
    if (d->kind != 1) { gw32(pn, 0); return 0; }
    static uint32_t seq;
    for (KeyEvent e; got < want && keys_dinput_event(got, &e); got++) {
        if (!out) continue;
        uint32_t o = out + got * sz;
        memset(GPTR(o), 0, sz);
        gw32(o, e.dik); gw32(o + 4, e.down ? 0x80 : 0); gw32(o + 8, e.time); gw32(o + 12, ++seq);
    }
    if (!(fl & 1)) keys_dinput_drop(got);   /* DIGDD_PEEK leaves the queue */
    gw32(pn, got);
    return 0;
}

static uint32_t dev_vtbl;
API(di_CreateDevice) {
    uint32_t g = gr32(ARG(1));
    Dev *d = calloc(1, sizeof *d);
    d->kind = g == 0x6F1D2B61u ? 1 : g == 0x6F1D2B60u ? 2 : 0;
    LOG("DirectInput CreateDevice(%08x) kind=%d", g, d->kind);
    if (!d->kind) { free(d); gw32(ARG(2), 0); return 0x80040154u; }
    if (!dev_vtbl) {
        static const ComMethod m[] = {
            {"QueryInterface", api_di_QueryInterface, 3}, {"AddRef", api_di_AddRef, 1}, {"Release", api_di_Release, 1},
            {"GetCapabilities", api_dev_GetCapabilities, 2}, {"EnumObjects", api_dev_ok, 4}, {"GetProperty", api_dev_ok, 3},
            {"SetProperty", api_dev_SetProperty, 3}, {"Acquire", api_dev_ok, 1}, {"Unacquire", api_dev_ok, 1},
            {"GetDeviceState", api_dev_GetDeviceState, 3}, {"GetDeviceData", api_dev_GetDeviceData, 5},
            {"SetDataFormat", api_dev_ok, 2}, {"SetEventNotification", api_dev_ok, 2},
            {"SetCooperativeLevel", api_dev_ok, 3}, {"GetObjectInfo", api_dev_ok, 4}, {"GetDeviceInfo", api_dev_ok, 2},
            {"RunControlPanel", api_dev_ok, 3}, {"Initialize", api_dev_ok, 4},
        };
        dev_vtbl = com_make_vtbl("IDirectInputDevice", m, sizeof m / sizeof *m);
    }
    gw32(ARG(2), com_new(dev_vtbl, 0, d));
    return 0;
}
API(di_EnumDevices) { return 0; }   /* no joysticks */
API(di_GetDeviceStatus) { return 1; /* DI_NOTATTACHED */ }
API(di_ok) { return 0; }

API(DirectInputCreateA) {
    static uint32_t vt, obj;
    if (!vt) {
        static const ComMethod m[] = {
            {"QueryInterface", api_di_QueryInterface, 3}, {"AddRef", api_di_AddRef, 1}, {"Release", api_di_Release, 1},
            {"CreateDevice", api_di_CreateDevice, 4}, {"EnumDevices", api_di_EnumDevices, 5},
            {"GetDeviceStatus", api_di_GetDeviceStatus, 2}, {"RunControlPanel", api_di_ok, 3}, {"Initialize", api_di_ok, 3},
        };
        vt = com_make_vtbl("IDirectInput", m, sizeof m / sizeof *m);
        obj = com_new(vt, 0, NULL);
    }
    LOG("DirectInputCreateA(ver=%x)", ARG(1));
    gw32(ARG(2), obj);
    return 0;
}

const ApiDef dinput_apis[] = { DEF("dinput.dll", DirectInputCreateA, 4), { 0 } };
