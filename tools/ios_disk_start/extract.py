import re,sys
s=open(sys.argv[1]).read()
def fn(name):
    m=re.search(r'^(static[^\n;{]*\b'+re.escape(name)+r'\s*\([^{;]*\)\s*\{)',s,re.M)
    assert m,name
    i=m.end(); d=1
    while d:
        if s[i]=='{': d+=1
        elif s[i]=='}': d-=1
        i+=1
    return s[m.start():i]+'\n'
def blk(start,end):
    a=s.index(start); b=s.index(end,a); return s[a:b]
out=[]
out.append(blk('struct hfs_fext {','#define WPOOL') if False else '')
for st in ['struct hfs_fext {','struct hfs_raw_ext {']:
    a=s.index(st); b=s.index('};',a)+2; out.append(s[a:b]+'\n')
for f in ['rd_be16','rd_be32','rd_be64','rd_le16','rd_le32','zero_mem','copy_mem','cstr_eq_ci','hfs_read_fork_bytes','utf16be_eq_ascii_ci','hfs_catalog_lookup','hfs_find_file','fat32_match_83','fat32_dir_lookup','fat32_find_file','fat32_bpb_ok','disk_start_ok','find_disk_lba0','wake_mismatch','fs_find_file']:
    out.append(fn(f))
open(sys.argv[2],'w').write(''.join(out))
