"""Package two addressed SWD segments and one board-bound RAM-staged update."""
import struct
import zlib

import vector_table


def record(address, kind, data):
    body = struct.pack(">BHB", len(data), address, kind) + data
    return ":" + body.hex().upper() + f"{-sum(body) & 255:02X}\n"


def write_hex(output, parts):
    # Intel HEX type 04 sets the upper 16 address bits. Leave all reserved sectors absent.
    with output.open("w", encoding="ascii", newline="\n") as out:
        for origin, data in parts:
            for offset in range(0, len(data), 32):
                address = origin + offset
                if (address & 0xffff) == 0:
                    out.write(record(0, 4, struct.pack(">H", address >> 16)))
                out.write(record(address & 0xffff, 0, data[offset:offset + 32]))
        out.write(record(0, 1, b""))


def segments(elf, ranges):
    if elf[:7] != b"\x7fELF\x01\x01\x01" or struct.unpack_from("<H", elf, 18)[0] != 40:
        raise ValueError("Expected ARM ELF32 little-endian")
    start, = struct.unpack_from("<I", elf, 28)
    stride, count = struct.unpack_from("<HH", elf, 42)
    parts = [bytearray(), bytearray()]
    for i in range(count):
        kind, offset, _, address, length = struct.unpack_from("<5I", elf, start + i * stride)
        if kind != 1 or not length:
            continue
        for part, (base, capacity) in zip(parts, ranges):
            pos = address - base
            if 0 <= pos and pos + length <= capacity:
                if pos < len(part) or offset + length > len(elf):
                    raise ValueError("Unordered, overlapping or truncated ELF segment")
                part.extend(b"\xff" * (pos - len(part)))
                part.extend(elf[offset:offset + length])
                break
        else:
            raise ValueError(f"Initialized bytes outside loader layout at {address:#x}")
    for part in parts:
        if not part:
            raise ValueError("Missing loader segment")
        part.extend(b"\xff" * (-len(part) % 16))
    return parts


def loader_ranges(gd32):
    return [(0x08000000, 0x20000 if gd32 else 0x1c000),
            (0x083a0000 if gd32 else 0x08020000, 0x20000)]


def header(magic, board, reset, body, reset_crc, body_crc):
    prefix = struct.pack("<8s5I", magic, board.image_board_id, len(reset), len(body), reset_crc, body_crc)
    return prefix + struct.pack("<I", zlib.crc32(prefix))


def integrity_record(reset, body, board, gd32):
    # The embedded record has its own CRC. Omit it from the CRC of its enclosing segment.
    offset = vector_table.ENTRIES * 4
    boot = reset if gd32 else body
    boot_crc = zlib.crc32(boot[offset + 32:], zlib.crc32(boot[:offset]))
    return header(b"OSCBCRC1", board, reset, body,
                  boot_crc if gd32 else zlib.crc32(reset), zlib.crc32(body) if gd32 else boot_crc)


def stamp_elf(elf_path, board, gd32):
    elf = elf_path.read_bytes()
    ranges = loader_ranges(gd32)
    reset, body = segments(elf, ranges)
    address, offset, size = vector_table.section_location(elf, ".loader_integrity")
    expected = ranges[0 if gd32 else 1][0] + vector_table.ENTRIES * 4
    if address != expected or size != 32 or offset + size > len(elf):
        raise ValueError("Invalid loader integrity section")
    with elf_path.open("r+b") as out:
        out.seek(offset)
        out.write(integrity_record(reset, body, board, gd32))


def build(elf_path, intermediate, board, gd32):
    # Never leave the flattened image available for direct programming.
    intermediate.unlink(missing_ok=True)
    ranges = loader_ranges(gd32)
    reset, body = segments(elf_path.read_bytes(), ranges)
    table = reset if gd32 else body
    origin = ranges[0 if gd32 else 1][0]
    if vector_table.problems(table, origin) or reset[:684] != table[:684]:
        raise ValueError("Invalid loader vector tables")
    offset = vector_table.ENTRIES * 4
    if table[offset:offset + 32] != integrity_record(reset, body, board, gd32):
        raise ValueError("Invalid installed loader checksum")
    name = f"OSCBoot-ZT{board.model}S-" + ("GD32H737" if gd32 else "STM32H7B0")
    write_hex(intermediate.with_name(name + ".hex"), [(ranges[0][0], reset), (ranges[1][0], body)])
    for part, (address, _) in zip((reset, body), ranges):
        intermediate.with_name(f"{name}-{address:08X}.bin").write_bytes(part)
    # Keep the original OBL format signature; image_board_id selects the model AND MCU.
    package_header = header(b"ZT706BL1", board, reset, body, zlib.crc32(reset), zlib.crc32(body))
    intermediate.with_name(name + ".obl").write_bytes(
        package_header + reset + body)
    # The generic build-system target is the reset segment only; never a gap-filled image.
    intermediate.write_bytes(reset)
