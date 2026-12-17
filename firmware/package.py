"""Create a verified microSD update package and the UART update image for the ESP."""

import hashlib
import re
import struct
import sys
import zlib
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

APP_BASE = 0x08008000
JOURNAL_START = 0x08047000
# Match the padded application length of the v1.2.5 microSD update.
UPDATE_SIZE = 262692
APP_NAME = "ELEGOO_DryerBox.bin"
# update_image.hpp: the boot page is never part of a UART update.
BOOT_SIZE = 2048
STAGING_SIZE = 224 * 1024
OTA_MAGIC = 0x31563148
OTA_HEADER = struct.Struct("<7I12x")


def compress(data):
    """LZ4 block format, as decoded by boot.cpp."""
    out = bytearray()
    chains = {}
    position = literals = 0

    def extend(count):
        while count >= 255:
            out.append(255)
            count -= 255
        out.append(count)

    def sequence(end, distance=0, length=4):
        run = end - literals
        out.append(min(run, 15) << 4 | min(length - 4, 15))
        if run >= 15:
            extend(run - 15)
        out.extend(data[literals:end])
        if distance:
            out.extend(struct.pack("<H", distance))
            if length >= 19:
                extend(length - 19)

    while position < len(data):
        best, distance = 3, 0
        for candidate in reversed(chains.get(data[position:position + 4], ())[-64:]):
            if position - candidate > 0xFFFF:
                break
            length = 4
            while position + length < len(data) and data[candidate + length] == data[position + length]:
                length += 1
            if length > best:
                best, distance = length, position - candidate
        step = best if distance else 1
        if distance:
            sequence(position, distance, best)
        for index in range(position, position + step):
            chains.setdefault(data[index:index + 4], []).append(index)
        position += step
        if distance:
            literals = position
    if literals < len(data):
        sequence(len(data))
    return bytes(out)


def decompress(data):
    out = bytearray()
    source = iter(data)

    def length(count):
        if count == 15:
            while (more := next(source)) == 255:
                count += 255
            count += more
        return count

    for token in source:
        out.extend(next(source) for _ in range(length(token >> 4)))
        low = next(source, None)
        if low is None:
            break
        distance = low | next(source) << 8
        for _ in range(length(token & 15) + 4):
            out.append(out[-distance])
    return bytes(out)


def ota_image(image, build):
    application = image[BOOT_SIZE:]
    stack, reset = struct.unpack_from("<II", application)
    if not 0x20000000 < stack <= 0x20010000 or not reset & 1 or not 0 <= reset - APP_BASE - BOOT_SIZE < len(application):
        raise ValueError("Invalid application vectors after the boot page")
    packed = compress(application)
    if decompress(packed) != application:
        raise ValueError("Compressed update does not match the application")
    header = OTA_HEADER.pack(OTA_MAGIC, len(packed), zlib.crc32(packed), len(application), zlib.crc32(application), build, 0)
    header = header[:24] + struct.pack("<I", zlib.crc32(header[:24])) + b"\xff" * 12
    result = header + packed + b"\xff" * (-len(packed) % 4)
    if len(result) > STAGING_SIZE:
        raise ValueError("Compressed update does not fit in the staging flash")
    return result


def package(binary, output, ota):
    image = binary.read_bytes()
    stack, reset = struct.unpack_from("<II", image)
    if not 0x20000000 < stack <= 0x20010000 or stack % 8:
        raise ValueError("Stack pointer outside SRAM or misaligned")
    if not reset & 1 or not APP_BASE <= (reset & ~1) < APP_BASE + len(image):
        raise ValueError("Reset vector outside the application image")
    if len(image) > JOURNAL_START - APP_BASE:
        raise ValueError("Application overlaps the settings journal")

    padded = image.ljust(UPDATE_SIZE, b"\xff")
    temp = output.with_suffix(".tmp")
    if binary.resolve() in (output.resolve(), temp.resolve()):
        raise ValueError("Use a separate package output path")
    with ZipFile(temp, "w") as archive:
        archive.writestr(ZipInfo(APP_NAME), padded, compress_type=ZIP_DEFLATED)
    with ZipFile(temp) as archive:
        if archive.namelist() != [APP_NAME] or archive.read(APP_NAME) != padded:
            raise ValueError("Invalid microSD ZIP")
    temp.replace(output)

    print(f"{output}: {len(image)} application bytes, {len(padded)} update bytes")
    version = Path(__file__).with_name("version.hpp").read_text()
    build = int(re.search(r"H1_FIRMWARE_BUILD (\d+)", version)[1])
    update = ota_image(image, build)
    ota.write_bytes(update)
    print(f"{ota}: build {build}, {len(update)} of {STAGING_SIZE} staging bytes")
    print(f"SHA-256 OTA {hashlib.sha256(update).hexdigest()}")
    print(f"SHA-256 ZIP {hashlib.sha256(output.read_bytes()).hexdigest()}")
    print(f"SHA-256 BIN {hashlib.sha256(padded).hexdigest()}")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit("Usage: package.py <firmware.bin> <update.zip> <update.ota>")
    package(*map(Path, sys.argv[1:]))
