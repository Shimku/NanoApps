"""mkrelocapp.py: the default output is unchanged, --all-alloc and --pad-sectors are opt-in."""
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parent
GXX = shutil.which('arm-none-eabi-g++')

SOURCE = '''
struct Counter {
    int value;
    Counter() : value(7) {}
};
static Counter counter;
extern "C" int payload_entry(void) { return counter.value; }
'''


def read_hbapp(path):
    data = Path(path).read_bytes()
    magic, entry, image_end, span, count, align = struct.unpack_from('<IIIIII', data)
    image = data[24:24 + image_end]
    relocs = struct.unpack_from('<%dI' % count, data, 24 + image_end)
    return {'size': len(data), 'image': image, 'span': span, 'relocs': list(relocs)}


@unittest.skipUnless(GXX, 'arm-none-eabi-g++ is not installed')
class CxxImageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.TemporaryDirectory()
        root = Path(cls.dir.name)
        (root / 'cxx.cpp').write_text(SOURCE)
        subprocess.run([GXX, '-mcpu=cortex-a8', '-mthumb', '-mfloat-abi=soft', '-mword-relocations',
                        '-Os', '-fno-exceptions', '-fno-rtti', '-nostdlib', '-Wl,--build-id=none',
                        '-Wl,-z,max-page-size=4096', '-Wl,-q', '-Wl,-e,payload_entry', '-Wl,-Ttext,0',
                        '-o', str(root / 'cxx.elf'), str(root / 'cxx.cpp')], check=True)
        cls.root = root

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def run_tool(self, name, *flags):
        out = self.root / name
        subprocess.run([sys.executable, str(TOOLS / 'mkrelocapp.py'), *flags,
                        str(self.root / 'cxx.elf'), str(out), 'payload_entry'],
                       check=True, capture_output=True)
        return read_hbapp(out)

    def init_array_words(self):
        """(offset, word) of each .init_array entry, from the linked ELF."""
        header = subprocess.run(['arm-none-eabi-readelf', '-S', '-W', str(self.root / 'cxx.elf')],
                                check=True, capture_output=True, text=True).stdout
        for line in header.splitlines():
            if '.init_array' in line and 'INIT_ARRAY' in line:
                fields = line.split(']')[1].split()
                return int(fields[2], 16), int(fields[4], 16)
        self.fail('no .init_array in the fixture')

    def test_default_leaves_the_constructor_table_out_of_the_image(self):
        offset, _ = self.init_array_words()
        result = self.run_tool('default.hbapp')
        self.assertLessEqual(len(result['image']), offset)
        self.assertNotIn(offset, result['relocs'])

    def test_all_alloc_copies_and_rebases_the_constructor_table(self):
        offset, size = self.init_array_words()
        result = self.run_tool('all.hbapp', '--all-alloc')
        self.assertGreaterEqual(len(result['image']), offset + size)
        self.assertIn(offset, result['relocs'])
        word = struct.unpack_from('<I', result['image'], offset)[0]
        self.assertLess(word & ~1, result['span'])

    def test_pad_sectors_makes_the_file_a_whole_number_of_sectors(self):
        result = self.run_tool('pad.hbapp', '--all-alloc', '--pad-sectors')
        self.assertEqual(result['size'] % 4096, 0)
        plain = self.run_tool('nopad.hbapp', '--all-alloc')
        self.assertEqual(plain['relocs'], result['relocs'])


if __name__ == '__main__':
    unittest.main(verbosity=2)
