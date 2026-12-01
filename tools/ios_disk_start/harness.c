#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct l2v_ctx { int dummy; };
static uint8_t g_sec[4096], g_node[16384];
#define TAKEOVER_SEC_BUF  ((uintptr_t)g_sec)
#define TAKEOVER_NODE_BUF ((uintptr_t)g_node)
#define FTL_DISK_LBA0 0x0000c040u
#define DISK_SCAN_LO  0x00001040u
static uint32_t s_disk_lba0 = FTL_DISK_LBA0, s_disk_scan_n, s_wake_len, s_diag_hfs_rc;
static uint8_t s_wake_buf[4096];
/* FTL space: firmware bytes from 0x40 up to g_disk0, then the disk image */
static FILE *g_fw, *g_disk; static uint32_t g_disk0, g_disk_blocks, g_reads;
static int ftl_read_4k(const struct l2v_ctx *c, uint32_t lba, uint8_t *dst)
{
    (void)c; g_reads++;
    memset(dst, 0, 4096);
    if (lba >= g_disk0 && lba < g_disk0 + g_disk_blocks) {
        fseeko(g_disk, (off_t)(lba - g_disk0) * 4096, SEEK_SET); fread(dst, 1, 4096, g_disk);
    } else if (g_fw && lba >= 0x40 && lba < g_disk0) {
        fseeko(g_fw, (off_t)(lba - 0x40) * 4096, SEEK_SET); fread(dst, 1, 4096, g_fw);
    }
    return 0;
}
#include "extracted.inc"
int main(int argc, char **argv)
{
    /* args: disk.img disk0_hex fw.bin|- file subdir expect_disk0_hex [wake_file] */
    g_disk = fopen(argv[1], "rb"); fseeko(g_disk, 0, SEEK_END);
    g_disk_blocks = (uint32_t)(ftello(g_disk) / 4096);
    g_disk0 = strtoul(argv[2], 0, 16);
    g_fw = strcmp(argv[3], "-") ? fopen(argv[3], "rb") : NULL;
    struct l2v_ctx c = {0};   /* the FTL reads are simulated: no field is used */
    find_disk_lba0(&c);
    uint32_t base = 0, nf = 0; uint64_t sz = 0;
    static struct hfs_fext fx[1360];
    int rc = fs_find_file(&c, argv[5][0] ? argv[5] : NULL, argv[4], &base, &sz, fx, 1360, &nf);
    uint32_t mm = 0;
    if (argc > 7 && rc == 0) {
        FILE *w = fopen(argv[7], "rb"); s_wake_len = fread(s_wake_buf, 1, 4096, w); fclose(w);
        uint8_t got[4096];
        ftl_read_4k(&c, base + fx[0].part_lba4k, got);
        mm = wake_mismatch(got);
    }
    uint32_t want = strtoul(argv[6], 0, 16);
    printf("disk0=0x%05x scan=%u reads=%u lookup rc=%d diag=0x%08x size=%llu extents=%u wake_mismatch=%u -> %s\n",
           s_disk_lba0, s_disk_scan_n, g_reads, rc, s_diag_hfs_rc, (unsigned long long)sz, nf, mm,
           (s_disk_lba0 == want && (want == 0 || 1)) ? "disk0 as expected" : "DISK0 WRONG");
    return 0;
}
