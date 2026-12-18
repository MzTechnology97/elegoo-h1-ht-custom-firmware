"""Host tests for the shipped OTA artifact and rejected malformed images."""
import importlib.util
import pathlib
import re
import struct
import unittest
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
COMPONENT = ROOT / "esphome" / "components" / "h1ht_updater"
SPEC = importlib.util.spec_from_file_location("ota_image", COMPONENT / "ota_image.py")
ota = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ota)


def image_file(image, packed=None, build=14):
    if packed is None:
        # Valid LZ4 literal-only block, for these small synthetic fixtures.
        assert len(image) < 15
        packed = bytes([len(image) << 4]) + image
    header = struct.pack("<6I", ota.MAGIC, len(packed), zlib.crc32(packed),
                         len(image), zlib.crc32(image), build)
    return (header + struct.pack("<4I", zlib.crc32(header), ota.BLANK, ota.BLANK, ota.BLANK)
            + packed + b"\xff" * (-len(packed) % 4))


class OTATest(unittest.TestCase):
    def setUp(self):
        self.image = struct.pack("<2I", 0x2000FFF8, ota.APPLICATION + 9) + b"\x00" * 4

    def test_real_bundled_artifact(self):
        actual = (COMPONENT / "firmware.ota").read_bytes()
        version = (ROOT / "firmware" / "version.hpp").read_text()
        expected = int(re.search(r"H1_FIRMWARE_BUILD (\d+)", version)[1])
        self.assertEqual(ota.validate_ota(actual), expected)

    def test_valid_literal(self):
        self.assertEqual(ota.validate_ota(image_file(self.image)), 14)

    def test_corruption(self):
        good = image_file(self.image)
        for offset in (0, 4, 8, 24, 28, 32, 36, 40, len(good) - 1):
            with self.subTest(offset=offset):
                bad = bytearray(good)
                bad[offset] ^= 1
                with self.assertRaises(ValueError):
                    ota.validate_ota(bad)
        for bad in (b"", good[:-1], good + b"\xff" * 4, good[:40]):
            with self.assertRaises(ValueError):
                ota.validate_ota(bad)

    def test_valid_container_invalid_contents(self):
        for packed in (b"\xf0", b"\x10", b"\x00\x00\x00", b"\x00\x01\x00", b"\x00\x01"):
            with self.subTest(packed=packed), self.assertRaises(ValueError):
                ota.validate_ota(image_file(self.image, packed=packed))
        wrong = struct.pack("<2I", 0x20000001, ota.APPLICATION + 9) + b"\x00" * 4
        with self.assertRaisesRegex(ValueError, "stack"):
            ota.validate_ota(image_file(wrong))
        wrong = struct.pack("<2I", 0x2000FFF8, ota.APPLICATION + 8) + b"\x00" * 4
        with self.assertRaisesRegex(ValueError, "reset vector"):
            ota.validate_ota(image_file(wrong))

    def test_decoded_crc_even_when_packed_crc_valid(self):
        bad = image_file(self.image, packed=b"\xc0" + self.image[:-1] + b"\x01")
        with self.assertRaisesRegex(ValueError, "application CRC"):
            ota.validate_ota(bad)


if __name__ == "__main__":
    unittest.main()
