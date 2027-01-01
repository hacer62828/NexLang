#!/usr/bin/env python3
"""Exercise NexLang-exported C ABI symbols and bounded buffer access."""
from __future__ import annotations

import ctypes
import struct
import sys
from pathlib import Path


class NexLangBuffer(ctypes.Structure):
    _fields_ = [
        ("data", ctypes.c_void_p),
        ("byte_length", ctypes.c_uint64),
    ]


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_native_abi.py /path/to/shared-library")

    library = ctypes.CDLL(str(Path(sys.argv[1]).resolve()))
    library.dme_abi_version.argtypes = []
    library.dme_abi_version.restype = ctypes.c_int64
    assert library.dme_abi_version() == 1

    raw = ctypes.create_string_buffer(8)
    struct.pack_into("<I", raw, 0, 0x12345678)
    view = NexLangBuffer(ctypes.cast(raw, ctypes.c_void_p), ctypes.sizeof(raw))

    library.dme_buffer_roundtrip.argtypes = [ctypes.POINTER(NexLangBuffer)]
    library.dme_buffer_roundtrip.restype = ctypes.c_int64
    result = library.dme_buffer_roundtrip(ctypes.byref(view))
    assert result == 0x12345678, hex(result)
    assert struct.unpack_from("<I", raw, 4)[0] == 0x12345679

    short_raw = ctypes.create_string_buffer(4)
    short_view = NexLangBuffer(ctypes.cast(short_raw, ctypes.c_void_p), ctypes.sizeof(short_raw))
    assert library.dme_buffer_roundtrip(ctypes.byref(short_view)) == -1
    assert bytes(short_raw) == bytes(4)

    # Runtime faults must be contained at the C ABI boundary rather than
    # exiting the host process.
    library.dme_buffer_read_oob.argtypes = [ctypes.POINTER(NexLangBuffer)]
    library.dme_buffer_read_oob.restype = ctypes.c_int64
    exact_span = ctypes.create_string_buffer(8)
    exact_view = NexLangBuffer(ctypes.cast(exact_span, ctypes.c_void_p), 8)
    assert library.dme_buffer_read_oob(ctypes.byref(exact_view)) == -127

    print("NexLang native ABI exports: passed")
    print("Bounded u32 read/write through bufferval: passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
