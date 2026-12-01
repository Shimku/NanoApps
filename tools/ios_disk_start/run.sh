#!/bin/sh
# Host test of the iOS app's disk-start search (apps/ios/ios.c find_disk_lba0)
# with the real functions, a FAT32 disk built with mtools and an FTL space where
# the disk starts at 0xc040 (Apple restore) or 0xb86b (wInd3x restore --full,
# firmware partition = the 193,114,112-byte firmware). Optional $1: a
# Firmware.MSE to put below the disk (else random bytes).
set -e
here=$(cd "$(dirname "$0")" && pwd); repo=$(cd "$here/../.." && pwd)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT; cd "$t"
python3 "$here/extract.py" "$repo/apps/ios/ios.c" extracted.inc
cp "$here/harness.c" . && cc -O1 -Wall -Wno-unused-function -o harness harness.c
fw=${1:-fw.bin}; [ -n "$1" ] || head -c 193114112 /dev/urandom > fw.bin
truncate -s 400M part.img && mformat -i part.img -F -M 4096 -c 1 -v IPOD ::
head -c 6000000 /dev/urandom > linux.bin; head -c 3000000 /dev/urandom > nanort.bin
mmd -i part.img ::/iOS && mcopy -i part.img linux.bin nanort.bin ::/iOS/
python3 - <<'P'
import struct
part=bytearray(open('part.img','rb').read()); part[32:36]=struct.pack('<I',len(part)//4096)
mbr=bytearray(4096); mbr[446:462]=bytes([0,0,0,0,0x0c,0,0,0])+struct.pack('<II',64,len(part)//4096); mbr[510:512]=b'\x55\xaa'
open('disk.img','wb').write(bytes(mbr)+bytes(4096*63)+bytes(part)); open('part.img','wb').write(bytes(part))
P
truncate -s 64M blank.img
fail=0
check() { out=$(./harness "$@"); echo "$out"; case "$out" in *"$want"*) ;; *) fail=1; echo "  ^ FAIL (wanted: $want)";; esac; }
want="disk0=0x0c040 scan=0 "; check disk.img c040 "$fw" linux.bin iOS c040 linux.bin
want="disk0=0x0b86b scan=2005 "; check disk.img b86b "$fw" linux.bin iOS b86b linux.bin
want="disk0=0x0b86b scan=2005 "; check disk.img b86b "$fw" nanort.bin iOS b86b nanort.bin
want="wake_mismatch=1 "; check disk.img b86b "$fw" linux.bin iOS b86b nanort.bin
want="lookup rc=-2 diag=0x00020002"; check blank.img b86b "$fw" linux.bin iOS c040
want="disk0=0x0c040 scan=0 "; check part.img c040 "$fw" linux.bin iOS c040 linux.bin
want="disk0=0x0c040 scan=45056 "; check part.img b86b "$fw" linux.bin iOS c040
[ $fail = 0 ] && echo DISK_START_TEST_OK || { echo DISK_START_TEST_FAILED; exit 1; }
