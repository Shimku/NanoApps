/*
 * Host test of apps/ios/n7boot.h, the Home tiles' boot slot writer, on the
 * same table layout pack_linux.py (iOSOniPodNano n31/linux) makes: a 32-byte
 * NRFS header, 64-byte entries, then the 96-byte slot ("N7BOOT:" + zeros).
 *
 *   cc -Wall -Wextra -Werror -o /tmp/test_n7boot tools/test_n7boot.c && /tmp/test_n7boot
 */
#include <stdio.h>
#include <string.h>
#include "../apps/ios/n7boot.h"

static int failures;

#define CHECK(cond, what) do { if (!(cond)) { printf("FAIL %s\n", what); failures++; } \
                               else printf("ok   %s\n", what); } while (0)

/* a table with n entries, with or without the slot */
static void make_table(uint32_t *t, uint32_t n, int with_slot)
{
    memset(t, 0, 1024);
    t[0] = 0x5346524eu;
    t[1] = n;
    t[7] = 32u + 64u * n + (with_slot ? N7BOOT_SLOT : 0u);
    memcpy((char *)t + 32 + 64 * (n - 1), ".nanort-split", 14);
    if (with_slot)
        memcpy((char *)t + 32 + 64 * n, N7BOOT_TAG, N7BOOT_TAG_LEN);
}

static const char *slot_of(uint32_t *t) { return (const char *)t + 32 + 64 * t[1]; }

int main(void)
{
    uint32_t t[256];

    make_table(t, 1, 1);
    CHECK(n7boot_write(t, "android Android/android-2.3.sqfs") == 1, "writes into the slot");
    CHECK(strcmp(slot_of(t), "N7BOOT:android Android/android-2.3.sqfs") == 0, "slot holds tag + target");
    CHECK(memcmp((char *)t + 32, ".nanort-split", 14) == 0, "split entry untouched");

    /* a shorter target after a longer one leaves no tail behind */
    CHECK(n7boot_write(t, "linux") == 1, "rewrite");
    CHECK(strcmp(slot_of(t), "N7BOOT:linux") == 0, "shorter target, no leftovers");
    int clean = 1;
    for (uint32_t i = N7BOOT_TAG_LEN + 5; i < N7BOOT_SLOT; i++)
        if (slot_of(t)[i]) clean = 0;
    CHECK(clean, "rest of the slot is zero");

    /* longest that fits: N7BOOT_MAX - 1 characters */
    char longest[N7BOOT_MAX];
    memset(longest, 'x', sizeof longest);
    longest[N7BOOT_MAX - 1] = 0;
    CHECK(n7boot_write(t, longest) == 1, "longest target fits");
    CHECK(slot_of(t)[N7BOOT_SLOT - 1] == 0, "slot stays NUL-terminated");

    char too_long[N7BOOT_MAX + 1];
    memset(too_long, 'y', sizeof too_long);
    too_long[N7BOOT_MAX] = 0;
    make_table(t, 1, 1);
    CHECK(n7boot_write(t, too_long) == -1, "too long refused");
    CHECK(strcmp(slot_of(t), "N7BOOT:") == 0, "nothing written when refused");

    make_table(t, 1, 0);
    uint32_t before[256];
    memcpy(before, t, sizeof before);
    CHECK(n7boot_write(t, "android") == 0, "older linux.bin (no slot): nothing written");
    CHECK(memcmp(before, t, sizeof before) == 0, "older table unchanged");

    make_table(t, 1, 1);
    ((char *)t)[32 + 64] = 'X';             /* slot without the tag */
    memcpy(before, t, sizeof before);
    CHECK(n7boot_write(t, "android") == 0, "wrong tag: nothing written");
    CHECK(memcmp(before, t, sizeof before) == 0, "table unchanged");

    make_table(t, 2, 1);                    /* two entries: slot after both */
    CHECK(n7boot_write(t, "sailfish") == 1, "slot after two entries");
    CHECK(strcmp((const char *)t + 32 + 128, "N7BOOT:sailfish") == 0, "found at 32 + 64 * 2");

    t[1] = 0;
    CHECK(n7boot_write(t, "linux") == 0, "no entries: refused");

    printf("%s: %d failure(s)\n", failures ? "FAILED" : "PASSED", failures);
    return failures != 0;
}
