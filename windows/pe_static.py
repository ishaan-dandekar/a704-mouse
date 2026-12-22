#!/usr/bin/env python3
"""Read-only PE import, string, and x86 import-callsite inventory."""

import hashlib
import re
import struct
import sys
from pathlib import Path


ASCII = re.compile(rb"[\x20-\x7e]{4,}")
UTF16_ASCII = re.compile(rb"(?:[\x20-\x7e]\x00){4,}")
RELEVANT = re.compile(
    r"(?:hid|usb|vid|pid|dpi|macro|profile|reset|apply|save|button|wheel|"
    r"sensitivity|scroll|lighting|led|report|feature|output|input|device|"
    r"keyboard|mouse|keybd|sendinput|hook|systemparameter|spi_|sleep|"
    r"hid[d,p]_|setupdi|guid|30fa|1701|instant|gamingmouse)",
    re.IGNORECASE,
)
RELEVANT_API = re.compile(
    r"(?:HidD_|HidP_|SetupDi|SystemParametersInfoW|SetWindowsHookExW|"
    r"UnhookWindowsHookEx|GetAsyncKeyState|keybd_event|SendInput|CreateFileW|"
    r"ReadFile|WriteFile|Sleep|GetPrivateProfile|WritePrivateProfile|GetProcAddress)",
    re.IGNORECASE,
)


def u16(data, offset):
    return struct.unpack_from("<H", data, offset)[0]


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def cstr(data, offset):
    end = data.find(b"\0", offset)
    if end < 0:
        end = len(data)
    return data[offset:end].decode("ascii", "replace")


def main(path):
    data = path.read_bytes()
    if data[:2] != b"MZ":
        raise SystemExit(f"not a PE file: {path}")
    pe = u32(data, 0x3C)
    if data[pe : pe + 4] != b"PE\0\0":
        raise SystemExit(f"invalid PE signature: {path}")

    machine = u16(data, pe + 4)
    section_count = u16(data, pe + 6)
    optional_size = u16(data, pe + 20)
    optional = pe + 24
    magic = u16(data, optional)
    if magic == 0x10B:
        image_base = u32(data, optional + 28)
        directories = optional + 96
        thunk_size = 4
        ordinal_mask = 0x80000000
    elif magic == 0x20B:
        image_base = struct.unpack_from("<Q", data, optional + 24)[0]
        directories = optional + 112
        thunk_size = 8
        ordinal_mask = 0x8000000000000000
    else:
        raise SystemExit(f"unsupported PE optional header: {magic:#x}")

    sections = []
    section_table = optional + optional_size
    for i in range(section_count):
        offset = section_table + i * 40
        name = data[offset : offset + 8].split(b"\0", 1)[0].decode("ascii", "replace")
        virtual_size, virtual_address, raw_size, raw_offset = struct.unpack_from(
            "<IIII", data, offset + 8
        )
        sections.append((name, virtual_address, virtual_size, raw_offset, raw_size))

    def rva_offset(rva):
        if rva < section_table:
            return rva
        for _, va, virtual_size, raw_offset, raw_size in sections:
            span = max(virtual_size, raw_size)
            if va <= rva < va + span:
                delta = rva - va
                if delta >= raw_size:
                    raise ValueError(f"RVA {rva:#x} has no raw backing")
                return raw_offset + delta
        raise ValueError(f"unmapped RVA {rva:#x}")

    print(f"FILE {path}")
    print(f"SHA256 {hashlib.sha256(data).hexdigest()}")
    print(
        f"PE machine={machine:#06x} sections={section_count} "
        f"image_base={image_base:#x} optional_magic={magic:#06x}"
    )
    print("SECTIONS name RVA virtual_size file_offset raw_size")
    for name, va, vs, raw, rs in sections:
        print(f"  {name} {va:#010x} {vs:#x} {raw:#010x} {rs:#x}")

    imports = []
    import_rva = u32(data, directories + 8)
    import_size = u32(data, directories + 12)
    if import_rva and import_size:
        descriptor = rva_offset(import_rva)
        while descriptor + 20 <= len(data):
            original_thunk, timestamp, chain, name_rva, first_thunk = struct.unpack_from(
                "<IIIII", data, descriptor
            )
            if not any((original_thunk, timestamp, chain, name_rva, first_thunk)):
                break
            dll = cstr(data, rva_offset(name_rva))
            thunk_rva = original_thunk or first_thunk
            thunk_offset = rva_offset(thunk_rva)
            index = 0
            while thunk_offset + thunk_size <= len(data):
                value = int.from_bytes(data[thunk_offset : thunk_offset + thunk_size], "little")
                if value == 0:
                    break
                if value & ordinal_mask:
                    symbol = f"ordinal_{value & 0xffff}"
                else:
                    symbol_offset = rva_offset(value & (ordinal_mask - 1))
                    symbol = cstr(data, symbol_offset + 2)
                iat_rva = first_thunk + index * thunk_size
                imports.append((dll, symbol, iat_rva))
                index += 1
                thunk_offset += thunk_size
            descriptor += 20

    print(f"IMPORTS directory_rva={import_rva:#x} size={import_size:#x}")
    for dll, symbol, iat_rva in imports:
        print(f"  {dll}!{symbol} IAT_RVA={iat_rva:#x}")

    if thunk_size == 4:
        print("X86_IMPORT_CALLSITES direct FF15 and E8 calls to FF25 import thunks")
        code_ranges = [
            (raw, raw + size, va - raw)
            for name, va, _, raw, size in sections
            if name in (".text", ".itext")
        ]
        import_by_va = {
            image_base + iat_rva: (dll, symbol)
            for dll, symbol, iat_rva in imports
        }
        thunk_by_rva = {}
        records = []
        counts = {}

        def record(kind, dll, symbol, file_offset, rva):
            key = f"{dll}!{symbol}"
            counts[key] = counts.get(key, 0) + 1
            if RELEVANT_API.search(symbol) and sum(1 for item in records if item[1] == key) < 48:
                left = max(0, file_offset - 20)
                right = min(len(data), file_offset + 10)
                excerpt = data[left:right].hex(" ")
                records.append((kind, key, file_offset, rva, left, right, excerpt))

        for start, end, delta in code_ranges:
            pos = start
            while pos + 6 <= end:
                opcode = data[pos : pos + 2]
                if opcode in (b"\xff\x15", b"\xff\x25"):
                    address = u32(data, pos + 2)
                    imported = import_by_va.get(address)
                    if imported:
                        dll, symbol = imported
                        rva = pos + delta
                        if opcode == b"\xff\x25":
                            thunk_by_rva[rva] = imported
                        elif opcode == b"\xff\x15":
                            record("CALL[IAT]", dll, symbol, pos, rva)
                pos += 1

        for start, end, delta in code_ranges:
            pos = start
            while pos + 5 <= end:
                if data[pos] == 0xE8:
                    call_rva = pos + delta
                    target_rva = call_rva + 5 + struct.unpack_from("<i", data, pos + 1)[0]
                    imported = thunk_by_rva.get(target_rva)
                    if imported:
                        dll, symbol = imported
                        record("CALL[thunk]", dll, symbol, pos, call_rva)
                pos += 1

        for kind, key, file_offset, rva, left, right, excerpt in records:
            print(
                f"  {kind} {key} file_offset={file_offset:#x} RVA={rva:#x} "
                f"bytes[{left:#x}:{right:#x}]={excerpt}"
            )
        print("CALL_COUNTS")
        for key, count in sorted(counts.items()):
            if RELEVANT_API.search(key.split("!", 1)[1]):
                print(f"  {key} {count}")

    print("RELEVANT_STRINGS file_offset encoding text")
    found_strings = []
    for encoding, pattern in (("ascii", ASCII), ("utf16le", UTF16_ASCII)):
        for match in pattern.finditer(data):
            raw = match.group(0)
            value = raw.decode("ascii" if encoding == "ascii" else "utf-16le", "replace")
            if RELEVANT.search(value):
                found_strings.append((match.start(), encoding, value))
    for offset, encoding, value in sorted(found_strings):
        print(f"  {offset:#010x} {encoding} {value}")
    print(f"STRING_MATCH_COUNT {len(found_strings)}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {Path(sys.argv[0]).name} PE_FILE")
    main(Path(sys.argv[1]))
