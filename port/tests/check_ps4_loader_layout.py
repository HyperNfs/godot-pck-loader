"""Check that conversion and SELF wrapping preserve linked entry, BSS and TLS."""
from pathlib import Path
import struct
import sys


def layout(path: Path, wrapped: bool) -> tuple:
    with path.open("rb") as file:
        data = file.read(16384)
    start = data.index(b"\x7fELF") if wrapped else 0
    assert data[start:start + 7] == b"\x7fELF\x02\x01\x01", f"Not ELF64: {path}"
    offset = struct.unpack_from("<Q", data, start + 32)[0]
    entry = struct.unpack_from("<Q", data, start + 24)[0]
    stride, count = struct.unpack_from("<HH", data, start + 54)
    assert stride == 56 and start + offset + stride * count <= len(data), "Invalid program table"
    programs = [struct.unpack_from("<IIQQQQQQ", data, start + offset + i * stride) for i in range(count)]
    writable = [p for p in programs if p[0] == 1 and p[1] == 6]
    tls = [p for p in programs if p[0] == 7]
    assert writable and len(tls) == 1, "Missing data or TLS segment"
    # The linked ELF also has a writable RELRO load before the ordinary data load.
    data_segment = max(writable, key=lambda p: p[3])
    return entry, data_segment[3] + data_segment[6], tls[0][2:]


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit("Usage: check_ps4_loader_layout.py linked.elf converted.oelf eboot.bin")
    linked, converted, wrapped = map(Path, sys.argv[1:])
    expected = layout(linked, False)
    assert layout(converted, False) == expected, "Converted memory/TLS layout differs from linked image"
    assert layout(wrapped, True) == expected, "Wrapped SELF memory/TLS layout differs from linked image"
    print(f"Loader layout preserved: entry={expected[0]:#x}, RW end={expected[1]:#x}, TLS alignment={expected[2][-1]}")
