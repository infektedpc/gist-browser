// wayland_shm_shim.c
#define _GNU_SOURCE
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include "xdg-shell-client-protocol.h"

// Event codes returned to Tok
enum {
    EV_NONE = 0,
    EV_QUIT = 1,
    EV_RESIZE = 2,
    EV_CLICK = 4,
    EV_SCROLL = 3,
    EV_KEY = 5,
    EV_CHAR = 6,
    /* Connection lost is NOT a normal quit: main.tok exits 1 on
       this so erin.sh's verdict stays honest (a compositor death
       must not read as a clean close, and a clean close must not
       read as a failure). */
    EV_DISCONNECT = 9,
};

typedef struct {
    int64_t type;
    int64_t a; // x, keycode, utf32 char, or new_w
    int64_t b; // y, scroll_delta, or new_h
} HostEvent;

static struct wl_display *display = NULL;
static struct wl_compositor *compositor = NULL;
static struct wl_shm *shm = NULL;
static struct xdg_wm_base *wm_base = NULL;
static struct wl_seat *seat = NULL;
static struct wl_pointer *pointer = NULL;
static struct wl_keyboard *keyboard = NULL;

static struct wl_surface *surface = NULL;
static struct xdg_surface *xdg_surface = NULL;
static struct xdg_toplevel *xdg_toplevel = NULL;

static struct wl_buffer *shm_buffer = NULL;
static uint32_t *shm_pixels = NULL;
static size_t shm_size = 0;
static int win_w = 960;
static int win_h = 640;
static int configured = 0;
static int maximized = 0;

static struct xkb_context *xkb_ctx = NULL;
static struct xkb_keymap *xkb_keymap = NULL;
static struct xkb_state *xkb_state = NULL;

static int ptr_x = 0, ptr_y = 0;
static HostEvent ev_queue[64];
static int ev_head = 0, ev_tail = 0;

static void push_ev(int64_t type, int64_t a, int64_t b) {
    int next = (ev_tail + 1) & 63;
    if (next != ev_head) {
        ev_queue[ev_tail] = (HostEvent){type, a, b};
        ev_tail = next;
    }
}

static void recreate_shm_buffer(int w, int h) {
    if (shm_buffer) { wl_buffer_destroy(shm_buffer); shm_buffer = NULL; }
    if (shm_pixels) { munmap(shm_pixels, shm_size); shm_pixels = NULL; }

    int stride = w * 4;
    shm_size = (size_t)stride * (size_t)h;
    int fd = memfd_create("tok-gist-shm", MFD_CLOEXEC);
    ftruncate(fd, shm_size);
    shm_pixels = mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, (int32_t)shm_size);
    shm_buffer = wl_shm_pool_create_buffer(pool, 0, w, h, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
}

// --- XDG Shell Listeners ---
static void xdg_wm_base_ping(void *d, struct xdg_wm_base *wm, uint32_t serial) {
    xdg_wm_base_pong(wm, serial);
}
static const struct xdg_wm_base_listener wm_listener = { .ping = xdg_wm_base_ping };

static void xdg_surface_configure(void *d, struct xdg_surface *xs, uint32_t serial) {
    xdg_surface_ack_configure(xs, serial);
    if (!shm_buffer) recreate_shm_buffer(win_w, win_h);
    configured = 1;
}
static const struct xdg_surface_listener xdg_surf_listener = { .configure = xdg_surface_configure };

static void toplevel_configure(void *d, struct xdg_toplevel *tl, int32_t w, int32_t h, struct wl_array *states) {
    maximized = 0;
    uint32_t *st;
    wl_array_for_each(st, states) {
        if (*st == XDG_TOPLEVEL_STATE_MAXIMIZED) maximized = 1;
    }
    if (w > 0 && h > 0 && (w != win_w || h != win_h)) {
        win_w = w;
        win_h = h;
        recreate_shm_buffer(win_w, win_h);
        push_ev(EV_RESIZE, win_w, win_h);
    }
}
static void toplevel_close(void *d, struct xdg_toplevel *tl) {
    push_ev(EV_QUIT, 0, 0);
}
static const struct xdg_toplevel_listener toplevel_listener = {
    .configure = toplevel_configure,
    .close = toplevel_close,
};

// --- Pointer & Keyboard Listeners ---
static void ptr_enter(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *sf, wl_fixed_t x, wl_fixed_t y) {
    ptr_x = wl_fixed_to_int(x); ptr_y = wl_fixed_to_int(y);
}
static void ptr_leave(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *sf) {}
static void ptr_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    int nx = wl_fixed_to_int(x), ny = wl_fixed_to_int(y);
    // Hover events for link highlight, throttled to 12px cells
    // so the queue never floods with motion.
    if (abs(nx - ptr_x) + abs(ny - ptr_y) >= 12) push_ev(8, nx, ny);
    ptr_x = nx; ptr_y = ny;
}
static void ptr_button(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t btn, uint32_t state) {
    if (state != WL_POINTER_BUTTON_STATE_PRESSED || btn != 0x110 /* BTN_LEFT */) return;
    if (!xdg_toplevel || !seat) {
        push_ev(EV_CLICK, ptr_x, ptr_y);
        return;
    }
    // Window controls painted by tokui.tok (K_WINDOW): titlebar is
    // 40px tall; glyph centres at win_w-60 (minimize), win_w-40
    // (maximize), win_w-20 (close), y=20. Hit zones are 20px wide
    // each, matching those centres. Keep in sync with tokui.tok.
    if (ptr_y < 40 && ptr_x >= win_w - 70) {
        if (ptr_x >= win_w - 30) {
            push_ev(EV_QUIT, 0, 0);
        } else if (ptr_x >= win_w - 50) {
            if (maximized) xdg_toplevel_unset_maximized(xdg_toplevel);
            else xdg_toplevel_set_maximized(xdg_toplevel);
        } else {
            xdg_toplevel_set_minimized(xdg_toplevel);
        }
        return;
    }
    // Resize edges (6px), not while maximized. Edge bits match
    // xdg_toplevel_resize_edge: top=1 bottom=2 left=4 right=8.
    if (!maximized) {
        int edge = 0;
        if (ptr_y < 6) edge |= 1;
        if (ptr_y >= win_h - 6) edge |= 2;
        if (ptr_x < 6) edge |= 4;
        if (ptr_x >= win_w - 6) edge |= 8;
        if (edge) {
            xdg_toplevel_resize(xdg_toplevel, seat, s, edge);
            return;
        }
    }
    if (ptr_y < 40 && !maximized) {
        xdg_toplevel_move(xdg_toplevel, seat, s);
        return;
    }
    push_ev(EV_CLICK, ptr_x, ptr_y);
}
static void ptr_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis, wl_fixed_t val) {
    if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL) {
        push_ev(EV_SCROLL, wl_fixed_to_int(val), 0);
    }
}
static void ptr_frame(void *d, struct wl_pointer *p) {}
static void ptr_axis_source(void *d, struct wl_pointer *p, uint32_t s) {}
static void ptr_axis_stop(void *d, struct wl_pointer *p, uint32_t t, uint32_t a) {}
static void ptr_axis_discrete(void *d, struct wl_pointer *p, uint32_t a, int32_t d_val) {}
static const struct wl_pointer_listener ptr_listener = {
    .enter = ptr_enter, .leave = ptr_leave, .motion = ptr_motion,
    .button = ptr_button, .axis = ptr_axis, .frame = ptr_frame,
    .axis_source = ptr_axis_source, .axis_stop = ptr_axis_stop, .axis_discrete = ptr_axis_discrete,
};

static void kbd_keymap(void *d, struct wl_keyboard *k, uint32_t fmt, int32_t fd, uint32_t size) {
    char *map_str = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (xkb_keymap) xkb_keymap_unref(xkb_keymap);
    if (xkb_state) xkb_state_unref(xkb_state);
    xkb_keymap = xkb_keymap_new_from_string(xkb_ctx, map_str, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    xkb_state = xkb_state_new(xkb_keymap);
    munmap(map_str, size);
    close(fd);
}
static void kbd_enter(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *sf, struct wl_array *keys) {}
static void kbd_leave(void *d, struct wl_keyboard *k, uint32_t s, struct wl_surface *sf) {}
static void kbd_key(void *d, struct wl_keyboard *k, uint32_t s, uint32_t t, uint32_t key, uint32_t state) {
    if (state != WL_KEYBOARD_KEY_STATE_PRESSED || !xkb_state) return;
    xkb_keycode_t kc = key + 8;
    xkb_keysym_t sym = xkb_state_key_get_one_sym(xkb_state, kc);
    uint32_t utf32 = xkb_state_key_get_utf32(xkb_state, kc);
    if (sym == 0xff0d || sym == 0xff8d) push_ev(6, 0, 0);
  else if (sym == 0xff08) push_ev(7, 0, 0);
  else if (utf32 >= 32 && utf32 < 127) push_ev(5, (int64_t)utf32, 0);
}
static void kbd_modifiers(void *d, struct wl_keyboard *k, uint32_t s, uint32_t dep, uint32_t lat, uint32_t lock, uint32_t grp) {
    if (xkb_state) xkb_state_update_mask(xkb_state, dep, lat, lock, 0, 0, grp);
}
static void kbd_repeat(void *d, struct wl_keyboard *k, int32_t rate, int32_t delay) {}
static const struct wl_keyboard_listener kbd_listener = {
    .keymap = kbd_keymap, .enter = kbd_enter, .leave = kbd_leave,
    .key = kbd_key, .modifiers = kbd_modifiers, .repeat_info = kbd_repeat,
};

static void seat_caps(void *d, struct wl_seat *s, uint32_t caps) {
  seat = s;
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
        pointer = wl_seat_get_pointer(s);
        wl_pointer_add_listener(pointer, &ptr_listener, NULL);
    }
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
        keyboard = wl_seat_get_keyboard(s);
        wl_keyboard_add_listener(keyboard, &kbd_listener, NULL);
    }
}
static void seat_name(void *d, struct wl_seat *s, const char *name) {}
static const struct wl_seat_listener seat_listener = { .capabilities = seat_caps, .name = seat_name };

static void registry_global(void *d, struct wl_registry *reg, uint32_t id, const char *iface, uint32_t ver) {
    if (strcmp(iface, wl_compositor_interface.name) == 0) {
        compositor = wl_registry_bind(reg, id, &wl_compositor_interface, 4);
    } else if (strcmp(iface, wl_shm_interface.name) == 0) {
        shm = wl_registry_bind(reg, id, &wl_shm_interface, 1);
    } else if (strcmp(iface, xdg_wm_base_interface.name) == 0) {
        wm_base = wl_registry_bind(reg, id, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(wm_base, &wm_listener, NULL);
    } else if (strcmp(iface, wl_seat_interface.name) == 0) {
        seat = wl_registry_bind(reg, id, &wl_seat_interface, 5);
        wl_seat_add_listener(seat, &seat_listener, NULL);
    }
}
static void registry_remove(void *d, struct wl_registry *reg, uint32_t id) {}
static const struct wl_registry_listener reg_listener = { .global = registry_global, .global_remove = registry_remove };

// Pump the Wayland socket: dispatch queued events, flush, wait up
// to timeout_ms for socket activity, READ events, dispatch again.
// dispatch_pending alone never reads the display fd, so without
// this the compositor's ping is never ponged and it greys the
// window out as unresponsive (Erin's freeze, 2026-12-21).
// Returns -1 on connection loss / fatal error.
static int pump_display(int timeout_ms) {
    if (!display) return -1;
    while (wl_display_prepare_read(display) != 0) {
        if (wl_display_dispatch_pending(display) < 0) return -1;
    }
    int want_write = 0;
    while (wl_display_flush(display) < 0) {
        if (errno == EAGAIN) { want_write = 1; break; }
        if (errno != EINTR) { wl_display_cancel_read(display); return -1; }
    }
    struct pollfd pfd = {
        .fd = wl_display_get_fd(display),
        .events = (short)(POLLIN | (want_write ? POLLOUT : 0)),
    };
    int r;
    do { r = poll(&pfd, 1, timeout_ms); } while (r < 0 && errno == EINTR);
    if (r > 0 && (pfd.revents & POLLIN)) {
        if (wl_display_read_events(display) < 0) return -1;
    } else {
        wl_display_cancel_read(display);
        if (r < 0) return -1;
        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) return -1;
    }
    if (want_write) wl_display_flush(display); // best effort; next pump retries
    if (wl_display_dispatch_pending(display) < 0) return -1;
    return 0;
}

// --- Public Tok ABI ---
int64_t wl_host_init(int64_t w, int64_t h) {
    /* A write to a dead compositor/curl peer must return EPIPE,
       never kill the process with SIGPIPE (exit 141 reads as a
       crash in erin.sh's verdict after an otherwise normal
       close). libwayland sends with MSG_NOSIGNAL, but present/
       shutdown flushes and libcurl do not all guarantee it. */
    signal(SIGPIPE, SIG_IGN);
    win_w = (int)w; win_h = (int)h;
    xkb_ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!xkb_ctx) return -1;
    display = wl_display_connect(NULL);
    if (!display) return -1;

    struct wl_registry *reg = wl_display_get_registry(display);
    wl_registry_add_listener(reg, &reg_listener, NULL);
    if (wl_display_roundtrip(display) < 0) return -1;
    if (!compositor || !shm || !wm_base) return -1;

    surface = wl_compositor_create_surface(compositor);
    if (!surface) return -1;
    xdg_surface = xdg_wm_base_get_xdg_surface(wm_base, surface);
    if (!xdg_surface) return -1;
    xdg_surface_add_listener(xdg_surface, &xdg_surf_listener, NULL);
    xdg_toplevel = xdg_surface_get_toplevel(xdg_surface);
    if (!xdg_toplevel) return -1;
    xdg_toplevel_add_listener(xdg_toplevel, &toplevel_listener, NULL);
    xdg_toplevel_set_title(xdg_toplevel, "Tok Gist Browser");

    wl_surface_commit(surface);
    // ~5s configure deadline: a compositor that never configures
    // must produce a visible error, not a silent hang.
    for (int i = 0; !configured && i < 500; i++) {
        if (pump_display(10) < 0) return -1;
    }
    if (!configured) return -1;
    return 0;
}

int64_t wl_host_poll_event_raw(int64_t *out_type, int64_t *out_a, int64_t *out_b) {
    // Never park indefinitely (main loop must paint its Loading
    // frame before a fetch), but always read the socket so input
    // arrives and ping gets its pong.
    if (pump_display(ev_head == ev_tail ? 16 : 0) < 0 && ev_head == ev_tail) {
        push_ev(EV_DISCONNECT, 0, 0); // connection lost: exit visibly, never freeze
    }
    if (ev_head == ev_tail) {
        *out_type = EV_NONE;
        return 0;
    }
    HostEvent ev = ev_queue[ev_head];
    ev_head = (ev_head + 1) & 63;
    *out_type = ev.type;
    *out_a = ev.a;
    *out_b = ev.b;
    return 1;
}

// Swizzles tokui RGBA8888 (R,G,B,A bytes) -> Wayland ARGB8888 (0xAARRGGBB) and commits.
// Returns -1 on size mismatch so Tok re-queues a redraw instead of
// leaving a stale frame up after a resize race.
int64_t wl_host_present_rgba(const uint8_t *rgba, int64_t w, int64_t h) {
    if (!shm_pixels || !shm_buffer || w != win_w || h != win_h) return -1;
    int64_t count = w * h;
    for (int64_t i = 0; i < count; i++) {
        uint32_t r = rgba[i * 4 + 0];
        uint32_t g = rgba[i * 4 + 1];
        uint32_t b = rgba[i * 4 + 2];
        uint32_t a = rgba[i * 4 + 3];
        shm_pixels[i] = (a << 24) | (r << 16) | (g << 8) | b;
    }
  wl_surface_attach(surface, shm_buffer, 0, 0);
  wl_surface_damage_buffer(surface, 0, 0, (int32_t)w, (int32_t)h);
  wl_surface_commit(surface);
  wl_display_flush(display);
  return 0;
}
int64_t wl_host_poll_event(int64_t *ev, int64_t len) {
  if (!ev || len < 3) return 0;
  return wl_host_poll_event_raw(&ev[0], &ev[1], &ev[2]);
}
int64_t wl_host_present(const uint8_t *rgba, int64_t len, int64_t w, int64_t h) {
  (void)len;
  return wl_host_present_rgba(rgba, w, h);
}
int64_t wl_host_shutdown(void) {
  if (display) {
    /* Flushing an already-errored display is pointless and, on a
       socket the compositor has closed, is the last chance for a
       normal close to die nonzero. Only flush a healthy display;
       disconnect is safe either way. */
    if (wl_display_get_error(display) == 0) wl_display_flush(display);
    wl_display_disconnect(display);
    display = NULL;
  }
  return 0;
}
