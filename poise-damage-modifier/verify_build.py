#!/usr/bin/env python3
"""Compare a built DLL with the executable sections of the release DLL.

Author: Bloodaxis. Python 3 standard library only. The .buildid section is
excluded because it varies with the build path and debug information.
"""

from __future__ import annotations

import hashlib
from pathlib import Path
import struct
import sys

EXPECTED = {
    ".text": "cd3ae28c06cfe8711cb5abf719100ae0c72c93019888f8df348d598959bc219c",
    ".rdata": "989c92f10eb4e4730cae567b87db4ea3e13f7ba03c9aacfb2b3950dc430ecac5",
    ".data": "6ceed32d6850cac37f80c84d7a5343f37579ea679e4d9e1988a57a31f21740bf",
    ".pdata": "ad945a6a89e87fe8aa28bf31f41b29f00dd6e6c3d4b9b6d94dc65624afa6bf25",
    ".tls": "076a27c79e5ace2a3d47f9dd2e83e4ff6ea8872b3c2218f66c92b89b55f36560",
    ".reloc": "07def40e311a3001b5f658f921b862235a247b1420d4cd471c8fedd11acc177a",
}


def section_hashes(path: Path) -> dict[str, str]:
    data = path.read_bytes()
    if data[:2] != b"MZ":
        raise ValueError("not a PE file")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("invalid PE signature")
    machine, count = struct.unpack_from("<HH", data, pe + 4)
    if machine != 0x8664:
        raise ValueError("expected a Windows x64 DLL")
    optional_size = struct.unpack_from("<H", data, pe + 20)[0]
    table = pe + 24 + optional_size
    hashes = {}
    for index in range(count):
        row = table + index * 40
        name = data[row:row + 8].split(b"\0", 1)[0].decode("ascii")
        size, offset = struct.unpack_from("<II", data, row + 16)
        if offset + size > len(data):
            raise ValueError("section extends beyond the file")
        hashes[name] = hashlib.sha256(data[offset:offset + size]).hexdigest()
    return hashes


def main() -> int:
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent / "build" / "poise-damage-modifier.dll"
    try:
        actual = section_hashes(path)
    except (OSError, ValueError, struct.error) as error:
        print(f"Cannot verify {path}: {error}", file=sys.stderr)
        return 2
    failed = False
    for name, expected in EXPECTED.items():
        ok = actual.get(name) == expected
        print(f"{name}: {'MATCH' if ok else 'DIFFERENT'}")
        failed |= not ok
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
