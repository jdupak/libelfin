# DWARF5 Test Fixtures

This directory contains test fixtures for DWARF5 parsing functionality.

## Source Files

| File | Description |
|------|-------------|
| `minimal.c` | Minimal C program (just main) |
| `comprehensive.c` | Comprehensive test with structs, enums, functions |

## Pre-built Fixtures

| File | Compiler | Description |
|------|----------|-------------|
| `minimal-gcc` | GCC | Minimal DWARF5 fixture |
| `minimal-clang` | Clang | Minimal DWARF5 fixture |
| `comprehensive-clang` | Clang | Comprehensive DWARF5 fixture |

**Note:** `comprehensive-gcc` is not included because GCC 14+ generates DWARF5 with
GNU extension attributes (DW_AT 0x90 = DW_AT_loclists_base, DW_AT 0x91 = DW_AT_rnglists_base)
that cause parsing errors in libelfin. Use `comprehensive-clang` instead.

## Generation Commands

### Minimal (GCC 10+)
```bash
gcc -gdwarf-5 -gz=none -O0 -c minimal.c -o minimal-gcc
```

### Minimal (Clang 12+)
```bash
clang -gdwarf-5 -O0 -c minimal.c -o minimal-clang
```

### Comprehensive (Clang 12+ only)
```bash
clang -gdwarf-5 -O0 -c comprehensive.c -o comprehensive-clang
```

## Verification

Check DWARF version:
```bash
readelf --debug-dump=info minimal-gcc | head -20
# Should show: Version: 5
```

Dump DIE tree:
```bash
../../examples/dump-tree minimal-gcc
```

Dump line table:
```bash
../../examples/dump-lines minimal-gcc
```

## DWARF5 Features Tested

- [x] DWARF5 CU header format (version 5, unit_type)
- [x] New forms (strx*, addrx*, data16, line_strp, implicit_const)
- [x] Line table V5 format (DW_LNCT)
- [x] Indexed string forms (.debug_str_offsets)
- [x] Indexed address forms (.debug_addr)

## Known Differences

### GCC vs Clang

| Feature | GCC | Clang |
|---------|-----|-------|
| MD5 checksums | Off by default | On by default |
| String forms | strp/strx | line_strp/strx |
| Implicit const | Rare | Common |
| GNU extensions | DW_AT 0x90/0x91 | None |

## Known Issues

### GCC 14+ DWARF5 Incompatibility

GCC 14 and newer always emit GNU-specific attributes (`DW_AT_loclists_base` = 0x90
and `DW_AT_rnglists_base` = 0x91) in DWARF5 output. These cause libelfin to throw
`std::underflow_error: cannot read past end of DWARF section`.

**Workaround:** Use Clang for comprehensive fixtures, or use older GCC versions
(13 or earlier) which don't always emit these attributes.

## Troubleshooting

### "Version: 4" instead of 5
- Older compiler doesn't support `-gdwarf-5`
- Try: `gcc --version` (need 10+) or `clang --version` (need 12+)

### Missing sections
Some DWARF5 sections may be optional:
- `.debug_str_offsets` - Only if strx forms used
- `.debug_addr` - Only if addrx forms used
- `.debug_line_str` - Only if line_strp used

### GCC comprehensive fixture crashes
Use Clang instead - see "GCC 14+ DWARF5 Incompatibility" above.
