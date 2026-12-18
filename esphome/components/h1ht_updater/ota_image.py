"""Pure, bounded validation of the bundled GD32 OTA image before it reaches UART."""

import struct
import zlib

MAGIC = 0x31563148  # firmware/update_image.hpp, SPA001-MB V1.2
HEADER = struct.Struct("<10I")
BLANK = 0xFFFFFFFF
STAGING_BYTES = 224 * 1024
APPLICATION = 0x08008800
APPLICATION_BYTES = 0x08047000 - APPLICATION
RAM_START, RAM_END = 0x20000000, 0x20010000


def _unpack_lz4(packed, expected):
    """Decode the project's LZ4 block with explicit input, distance and output bounds."""
    output = bytearray()
    position = 0

    def length(count):
        nonlocal position
        if count == 15:
            while True:
                if position >= len(packed):
                    raise ValueError("truncated LZ4 length")
                more = packed[position]
                position += 1
                count += more
                if count > expected:
                    raise ValueError("LZ4 length exceeds application size")
                if more != 255:
                    break
        return count

    while position < len(packed):
        token = packed[position]
        position += 1
        literals = length(token >> 4)
        if literals > len(packed) - position or literals > expected - len(output):
            raise ValueError("LZ4 literals out of bounds")
        output.extend(packed[position:position + literals])
        position += literals
        if position == len(packed):
            break
        if len(packed) - position < 2:
            raise ValueError("truncated LZ4 distance")
        distance = packed[position] | (packed[position + 1] << 8)
        position += 2
        match = length(token & 15) + 4
        if not distance or distance > len(output) or match > expected - len(output):
            raise ValueError("LZ4 match out of bounds")
        for _ in range(match):
            output.append(output[-distance])
    if len(output) != expected:
        raise ValueError("LZ4 decoded size does not match header")
    return output


def validate_ota(data):
    """Return the build after verifying the header, payload, decoded image and vectors."""
    if len(data) < HEADER.size or len(data) > STAGING_BYTES or len(data) % 4:
        raise ValueError("invalid OTA size or word alignment")
    magic, packed_size, packed_crc, image_size, image_crc, build, header_crc, commit, started, done = HEADER.unpack_from(data)
    if magic != MAGIC or not build or not 8 <= image_size <= APPLICATION_BYTES:
        raise ValueError("invalid OTA board, build or application size")
    if zlib.crc32(data[:24]) != header_crc:
        raise ValueError("header CRC mismatch")
    if (commit, started, done) != (BLANK, BLANK, BLANK):
        raise ValueError("OTA install markers must be erased")
    end = HEADER.size + packed_size
    if not packed_size or end + (-packed_size % 4) != len(data):
        raise ValueError("invalid packed payload length")
    if any(byte != 0xFF for byte in data[end:]):
        raise ValueError("invalid OTA padding")
    packed = data[HEADER.size:end]
    if zlib.crc32(packed) != packed_crc:
        raise ValueError("packed CRC mismatch")
    image = _unpack_lz4(packed, image_size)
    if zlib.crc32(image) != image_crc:
        raise ValueError("application CRC mismatch")
    stack, reset = struct.unpack_from("<2I", image)
    if not RAM_START < stack <= RAM_END or stack % 8:
        raise ValueError("invalid initial stack pointer")
    if not reset & 1 or not APPLICATION <= (reset & ~1) < APPLICATION + image_size:
        raise ValueError("invalid application reset vector")
    return build
