#!/usr/bin/env python3
"""Bounded, read-only PE import/export table inspection.

This parser reads static PE metadata only. It never maps, loads or executes an image.
"""
from __future__ import annotations

import os
import stat
import struct
from pathlib import Path
from typing import BinaryIO

MAX_FILE_BYTES = 512 * 1024 * 1024
MAX_HEADER_OFFSET = 1024 * 1024
MAX_SECTIONS = 96
MAX_OPTIONAL_HEADER = 4096
MAX_IMPORT_LIBRARIES = 4096
MAX_SYMBOLS = 65_536
MAX_NAME_BYTES = 256
MAX_RVA_READ_BYTES = 1024 * 1024


class PESymbolError(ValueError):
    """Malformed or excessive PE import/export metadata."""


def _read_at(stream: BinaryIO, offset: int, size: int, file_size: int) -> bytes:
    if offset < 0 or size < 0 or size > MAX_RVA_READ_BYTES or offset > file_size or size > file_size - offset:
        raise PESymbolError("PE metadata range exceeds the file")
    stream.seek(offset)
    data = stream.read(size)
    if len(data) != size:
        raise PESymbolError("truncated PE metadata")
    return data


def _inspect(stream: BinaryIO, file_size: int) -> dict[str, object]:
    dos = _read_at(stream, 0, 0x40, file_size)
    if dos[:2] != b"MZ":
        raise PESymbolError("missing DOS MZ header")
    pe_offset = struct.unpack_from("<I", dos, 0x3C)[0]
    if pe_offset < 0x40 or pe_offset > MAX_HEADER_OFFSET:
        raise PESymbolError("PE header offset is outside the supported range")
    pe_and_coff = _read_at(stream, pe_offset, 24, file_size)
    if pe_and_coff[:4] != b"PE\0\0":
        raise PESymbolError("missing PE signature")
    machine, section_count, _timestamp, _symbols, _symbol_count, optional_size, _flags = struct.unpack_from(
        "<HHIIIHH", pe_and_coff, 4
    )
    if not 1 <= section_count <= MAX_SECTIONS:
        raise PESymbolError("PE section count is outside the supported range")
    if not 70 <= optional_size <= MAX_OPTIONAL_HEADER:
        raise PESymbolError("PE optional header size is outside the supported range")

    optional_offset = pe_offset + 24
    optional = _read_at(stream, optional_offset, optional_size, file_size)
    magic = struct.unpack_from("<H", optional)[0]
    if magic == 0x10B:
        pointer_size, directory_count_offset, directory_offset = 4, 92, 96
    elif magic == 0x20B:
        pointer_size, directory_count_offset, directory_offset = 8, 108, 112
    else:
        raise PESymbolError("unsupported PE optional-header format")
    if len(optional) < directory_count_offset + 4:
        raise PESymbolError("PE optional header does not contain the directory count")
    if len(optional) < directory_offset:
        raise PESymbolError("PE optional header does not contain standard directories")

    size_of_headers = struct.unpack_from("<I", optional, 60)[0] if len(optional) >= 64 else 0
    directory_count = min(struct.unpack_from("<I", optional, directory_count_offset)[0], 16)
    if directory_offset + directory_count * 8 > len(optional):
        raise PESymbolError("PE data-directory table is truncated")
    directories = [
        struct.unpack_from("<II", optional, directory_offset + index * 8)
        for index in range(directory_count)
    ]

    section_table = optional_offset + optional_size
    raw_sections = _read_at(stream, section_table, section_count * 40, file_size)
    sections = []
    for index in range(section_count):
        offset = index * 40
        virtual_size, virtual_address, raw_size, raw_pointer = struct.unpack_from("<IIII", raw_sections, offset + 8)
        if raw_size and (raw_pointer > file_size or raw_size > file_size - raw_pointer):
            raise PESymbolError(f"PE section {index + 1} raw range exceeds the file")
        sections.append((virtual_address, virtual_size, raw_size, raw_pointer))

    def locate_rva(rva: int) -> tuple[int, int]:
        if rva < 0:
            raise PESymbolError("PE RVA is negative")
        if rva < size_of_headers:
            return rva, min(size_of_headers - rva, file_size - rva)
        for virtual_address, virtual_size, raw_size, raw_pointer in sections:
            delta = rva - virtual_address
            if 0 <= delta < max(virtual_size, raw_size) and delta < raw_size:
                available = min(raw_size - delta, file_size - (raw_pointer + delta))
                return raw_pointer + delta, available
        raise PESymbolError("PE RVA does not map to file-backed section data")

    def read_rva(rva: int, size: int) -> bytes:
        if size > MAX_RVA_READ_BYTES:
            raise PESymbolError("PE RVA read exceeds the metadata limit")
        offset, available = locate_rva(rva)
        if size > available:
            raise PESymbolError("PE RVA range exceeds its file-backed section")
        return _read_at(stream, offset, size, file_size)

    def read_string(rva: int) -> str:
        offset, available = locate_rva(rva)
        amount = min(available, MAX_NAME_BYTES + 1)
        if amount <= 0:
            raise PESymbolError("PE string has no file-backed bytes")
        raw = _read_at(stream, offset, amount, file_size)
        terminator = raw.find(b"\0")
        if terminator < 0:
            raise PESymbolError("PE metadata string is not terminated within 256 bytes")
        try:
            return raw[:terminator].decode("ascii")
        except UnicodeDecodeError as error:
            raise PESymbolError("PE metadata string is not valid ASCII") from error

    def inspect_imports() -> tuple[list[str], list[str]]:
        if len(directories) <= 1:
            return [], []
        address, size = directories[1]
        if not address and not size:
            return [], []
        if not address or size < 20:
            raise PESymbolError("invalid PE import directory")
        descriptor_limit = min(size // 20, MAX_IMPORT_LIBRARIES + 1)
        libraries: set[str] = set()
        imports: set[str] = set()
        terminated = False
        symbol_count = 0
        for descriptor_index in range(descriptor_limit):
            descriptor = read_rva(address + descriptor_index * 20, 20)
            original_thunk, _stamp, _forwarder, name_rva, first_thunk = struct.unpack("<IIIII", descriptor)
            if not any((original_thunk, _stamp, _forwarder, name_rva, first_thunk)):
                terminated = True
                break
            if len(libraries) >= MAX_IMPORT_LIBRARIES:
                raise PESymbolError("PE import library count exceeds the limit")
            if not name_rva:
                raise PESymbolError("PE import descriptor has no library name")
            library = read_string(name_rva)
            if not library:
                raise PESymbolError("PE import descriptor has an empty library name")
            libraries.add(library)
            thunk_rva = original_thunk or first_thunk
            if not thunk_rva:
                raise PESymbolError("PE import descriptor has no lookup thunk")
            ordinal_mask = 1 << (pointer_size * 8 - 1)
            thunk_terminated = False
            for thunk_index in range(MAX_SYMBOLS):
                entry = read_rva(thunk_rva + thunk_index * pointer_size, pointer_size)
                thunk = int.from_bytes(entry, "little")
                if thunk == 0:
                    thunk_terminated = True
                    break
                symbol_count += 1
                if symbol_count > MAX_SYMBOLS:
                    raise PESymbolError("PE total import symbol count exceeds the limit")
                if thunk & ordinal_mask:
                    symbol = f"#{thunk & 0xFFFF}"
                else:
                    import_name_rva = thunk & (ordinal_mask - 1)
                    hint = read_rva(import_name_rva, 2)
                    del hint
                    symbol = read_string(import_name_rva + 2)
                if not symbol:
                    raise PESymbolError("PE import contains an empty symbol name")
                imports.add(f"{library}!{symbol}")
            if not thunk_terminated:
                raise PESymbolError("PE import thunk table is not terminated within the symbol limit")
        if not terminated:
            raise PESymbolError("PE import descriptor table is not terminated")
        return sorted(libraries, key=str.casefold), sorted(imports, key=str.casefold)

    def inspect_exports() -> list[str]:
        if not directories:
            return []
        address, size = directories[0]
        if not address and not size:
            return []
        if not address or size < 40:
            raise PESymbolError("invalid PE export directory")
        data = read_rva(address, 40)
        fields = struct.unpack("<IIHHIIIIIII", data)
        _characteristics, _timestamp, _major, _minor, _name, ordinal_base, function_count, name_count, functions_rva, names_rva, ordinals_rva = fields
        if function_count > MAX_SYMBOLS or name_count > function_count:
            raise PESymbolError("PE export count exceeds the supported limit")
        if function_count and not functions_rva:
            raise PESymbolError("PE export directory has no function table")
        if name_count and (not names_rva or not ordinals_rva):
            raise PESymbolError("PE export directory has incomplete name tables")

        named: dict[int, str] = {}
        if name_count:
            names = read_rva(names_rva, name_count * 4)
            ordinals = read_rva(ordinals_rva, name_count * 2)
            for index in range(name_count):
                name_rva = struct.unpack_from("<I", names, index * 4)[0]
                ordinal_index = struct.unpack_from("<H", ordinals, index * 2)[0]
                if ordinal_index >= function_count:
                    raise PESymbolError("PE export ordinal index exceeds the function table")
                name = read_string(name_rva)
                if not name:
                    raise PESymbolError("PE export has an empty name")
                named[ordinal_index] = name

        function_table = read_rva(functions_rva, function_count * 4) if function_count else b""
        exports: set[str] = set()
        for index in range(function_count):
            function_rva = struct.unpack_from("<I", function_table, index * 4)[0]
            if not function_rva:
                continue
            exports.add(named.get(index, f"#{ordinal_base + index}"))
            if len(exports) > MAX_SYMBOLS:
                raise PESymbolError("PE export symbol count exceeds the limit")
        return sorted(exports, key=str.casefold)

    libraries, imports = inspect_imports()
    exports = inspect_exports()
    return {
        "schema": "oplague.pe-symbols.v1",
        "machine_code": machine,
        "pointer_size": pointer_size,
        "import_libraries": libraries,
        "imports": imports,
        "exports": exports,
        "execution_performed": False,
        "binary_loaded": False,
    }


def inspect_pe_symbols(path: str | os.PathLike[str]) -> dict[str, object]:
    """Read bounded import/export metadata from a regular PE file."""
    source = Path(path)
    try:
        if source.is_symlink():
            raise PESymbolError("input must be a regular, non-symlink file")
        flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
        descriptor = os.open(source, flags)
        with os.fdopen(descriptor, "rb") as stream:
            metadata = os.fstat(stream.fileno())
            if not stat.S_ISREG(metadata.st_mode):
                raise PESymbolError("input must be a regular, non-symlink file")
            file_size = metadata.st_size
            if file_size < 0x40 or file_size > MAX_FILE_BYTES:
                raise PESymbolError("PE file size is outside the supported range")
            return _inspect(stream, file_size)
    except PESymbolError:
        raise
    except OSError as error:
        raise PESymbolError(f"cannot read PE metadata: {type(error).__name__}") from error


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    import sys

    parser = argparse.ArgumentParser(description="Inspect PE import/export tables without loading the image.")
    parser.add_argument("file", type=Path)
    args = parser.parse_args(argv)
    try:
        print(json.dumps(inspect_pe_symbols(args.file), ensure_ascii=False, indent=2))
        return 0
    except (OSError, PESymbolError) as error:
        print(f"PE symbol inspection failed: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
