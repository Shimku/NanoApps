/*
 * cxx_hello - the smallest C++ app: a global constructor that runs.
 *
 * There is no C runtime in an app, so nothing calls the constructors in
 * .init_array. The app does it itself in hb_raw_init, from the linker's
 * __init_array_start / __init_array_end. That only works when the image
 * contains .init_array with its entries relocated, which is what
 * mkrelocapp.py --all-alloc does (the Makefile passes it). Stock mkrelocapp
 * copies PROGBITS sections only, so without the flag the table is missing:
 * the app still builds and launches, the constructor never runs, and this
 * app shows a red screen instead of a green one.
 *
 * Build:  make -C apps/cxx_hello
 * Failure demo:  make -C apps/cxx_hello clean all MKRELOC_FLAGS=
 */
extern "C" {
#include "hb_raw_surface.h"
#include "hb_sdk.h"

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);
}

namespace {

const uint32_t kReady = 0xc0ffee42u;

struct Boot {
    uint32_t magic;
    Boot() : magic(kReady) {}
};

/* Zero until its constructor runs. */
Boot g_boot;

uint32_t *s_fb;
int s_w, s_h;

void text(int x, int y, const char *str, int scale, uint32_t fg)
{
    fg |= 0xff000000u;
    for (; *str; str++, x += 8 * scale) {
        const uint8_t *g = hb_font8x8_glyph(*str);
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++) {
                if (!(g[r] & (0x80 >> c))) continue;
                for (int sy = 0; sy < scale; sy++)
                    for (int sx = 0; sx < scale; sx++) {
                        int px = x + c * scale + sx;
                        int py = y + r * scale + sy;
                        if (px >= 0 && px < s_w && py >= 0 && py < s_h)
                            s_fb[py * s_w + px] = fg;
                    }
            }
    }
}

/* The table is in .bss (all zero) when the image lacks it, so skip nulls. */
void run_init_array()
{
    for (void (**f)(void) = __init_array_start; f < __init_array_end; f++)
        if (*f) (*f)();
}

}  // namespace

extern "C" void hb_raw_init(int w, int h)
{
    s_fb = hb_raw_fb();
    s_w = w;
    s_h = h;
    run_init_array();
    if (g_boot.magic == kReady) {
        hb_raw_fill(0x14532d);
        text(12, 16, "C++ HELLO", 3, 0xffffff);
        text(12, 60, "GLOBAL CONSTRUCTOR RAN", 1, 0xbbf7d0);
    } else {
        hb_raw_fill(0x7f1d1d);
        text(12, 16, "C++ HELLO", 3, 0xffffff);
        text(12, 60, "CONSTRUCTOR DID NOT RUN", 1, 0xfecaca);
        text(12, 80, ".INIT_ARRAY IS NOT IN THE IMAGE.", 1, 0xfecaca);
        text(12, 100, "LINK WITH MKRELOC_FLAGS=--ALL-ALLOC", 1, 0xfecaca);
    }
}

extern "C" void hb_raw_frame(const hb_spoint_t *touch)
{
    (void)touch;
}
