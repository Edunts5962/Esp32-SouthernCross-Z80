import unittest
from eprom_sc5 import make_image, to_hex, DEMO

class TestEprom(unittest.TestCase):
    def test_sizes_and_roundtrip(self):
        for n in (8192,16384,32768):
            image=make_image(DEMO,'bin',n,0xFF)
            self.assertEqual(image[:6],DEMO)
            self.assertEqual(image[6:],b'\xff'*(n-6))
            self.assertEqual(make_image(to_hex(image).encode(),'hex',n),image)
    def test_reject(self):
        for bad in (b':00000001FF',b':010000000100\n:00000001FF',b':0100000001FE\n:0100000001FE\n:00000001FF',b':0120000001DE\n:00000001FF',b':0100000001FE',b':0100000001FE\n:00000001FF\n:0100000001FE'):
            with self.assertRaises(ValueError):make_image(bad,'hex',8192)
        with self.assertRaises(ValueError):make_image(b'X'*8193,'bin',8192)
    def test_rebase(self):
        im=make_image(b':01200000A53A\n:00000001FF','hex',8192,0,0x2000)
        self.assertEqual(im[:2],b'\xa5\x00')
if __name__=='__main__':unittest.main()
