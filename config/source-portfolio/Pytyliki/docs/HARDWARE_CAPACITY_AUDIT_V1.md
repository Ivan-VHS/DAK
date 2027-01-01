# Hardware capacity audit v1

## Target facts

This audit is scoped to the x86_64 SysV64 LP64 freestanding/no-allocation profile. It records 64-bit pointers and checked uint64 layout arithmetic. The x86 I/O-port address field is 16 bits and the current target contract allows port accesses up to 32 bits. The external interrupt-vector interval is 32..255: 224 available vectors after the reserved processor exception range.

These architectural/ABI facts must not be confused with parser table sizes.

## Expanded bounded tables

The KREMNIY frontend now accepts 256 memory-region declarations and all 224 usable x86 interrupt-vector declarations. It rejects the next declaration deterministically. It still enforces unique vectors, reserved-vector rejection, address-range overflow, alignment and region-overlap checks.

The parser's fixed workspace remains bounded to 128 KiB by a compile-time assertion. Source bytes, declared type count, fields per type and barrier declarations remain explicit implementation/workspace bounds; they are not claimed as ISA limits. Increasing those bounds requires a caller-owned workspace design or a measured, tested stack budget.

## Descriptor ABI

The generic caller-owned layout descriptor API supports up to 256 fields per aggregate. The C header and JSON schema are now aligned at 256. This descriptor limit is distinct from the KREMNIY source frontend's 64-field per-type workspace.

## Test scope\n\nThe dedicated audit job builds only the two test executables it needs. Its CTest filter is intentionally restricted to the KREMNIY frontend and generic ABI layout tests; running the full repository CTest registry without building all application targets would produce unrelated `Not Run` failures.\n\n## Validation\n
~~~sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel --target pytyliki-kremniy-frontend-tests pytyliki-abi-layout-tests
ctest --test-dir build --output-on-failure -R '^(kremniy-frontend-v1-tests|abi-layout-v1-tests)$'
python tools/validate_hardware_capacity.py
python -m unittest discover -s tests -p 'test_hardware_capacity_audit.py' -v
~~~
