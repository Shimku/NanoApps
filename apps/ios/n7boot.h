/*
 * n7boot.h: how the Linux, Android and Sailfish Home tiles tell Linux what
 * to start, in memory and never in a file on the iPod.
 *
 * A Linux bundle (iOSOniPodNano n31/linux/pack_linux.py) ends its NRFS file
 * table with a boot slot of N7BOOT_SLOT bytes that starts with N7BOOT_TAG.
 * After nanort_stage() has checked the bundle (the table is outside the
 * CRC-32), n7boot_write() puts "<os> [image]" after the tag; Linux's shim
 * copies the slot into the device tree, where PID 1 reads it
 * (n31/linux/android/tile/init). An older linux.bin has no slot: nothing is
 * written and Linux shows its home screen, as before.
 *
 * Header-only and free of the SDK, so tools/test_n7boot.c runs this exact
 * code on the Mac.
 */
#ifndef N7BOOT_H
#define N7BOOT_H

#include <stdint.h>

#define N7BOOT_TAG      "N7BOOT:"
#define N7BOOT_TAG_LEN  7u
#define N7BOOT_SLOT     96u                             /* tag included */
#define N7BOOT_MAX      (N7BOOT_SLOT - N7BOOT_TAG_LEN)  /* target + its NUL */

/* table: the bundle's NRFS table in memory (word 1 = entries, word 7 = its
 * size in bytes). Returns 1 if the target was written, 0 if the bundle has
 * no boot slot, -1 if the target is too long (nothing written then). */
static int n7boot_write(volatile uint32_t *table, const char *target)
{
    uint32_t n = table[1], size = table[7];
    if (n == 0u || n > 64u || size != 32u + 64u * n + N7BOOT_SLOT)
        return 0;
    volatile char *slot = (volatile char *)(table + 8u + 16u * n);
    for (uint32_t i = 0; i < N7BOOT_TAG_LEN; i++)
        if (slot[i] != N7BOOT_TAG[i])
            return 0;
    uint32_t len = 0;
    while (target[len]) {
        if (len + 1u >= N7BOOT_MAX)
            return -1;
        len++;
    }
    for (uint32_t i = 0; i < N7BOOT_MAX; i++)
        slot[N7BOOT_TAG_LEN + i] = i < len ? target[i] : '\0';
    return 1;
}

#endif
