# Sharp PC-1600 ROM Dumps

The ROMs of the Sharp PC-1600 pocket computer and of its printer/plotter, the CE-1600P, as binary files. The
PC-1600 has two processors, a Z-80-compatible SC7852 and an LH-5803, and the ROMs of both are here. With them come
annotated disassemblies and the program that reads the ROMs out.

**One version is still missing.** Type `PEEK #(0,&7FFF)` on your PC-1600. If it shows `4`, your ROM
is the one we need: [dump it](DUMPING.md) and share the files.

## ROM versions

The machines look the same on the outside. Only these values tell the versions apart:

| ROM | Type on the PC-1600 | Shows | Files | Dumped from a machine made in |
|---|---|---|---|---|
| PC-1600, new | `PEEK #(0,&7FFF)` | `5` | [`dumps/new/`](dumps/new) | July 1989, August 1990 |
| PC-1600, new | `PEEK #(0,&7FFF)` | `4` | missing | |
| PC-1600, old | `PEEK #(0,&7FFF)` | `130` | [`dumps/old/`](dumps/old) | May 1986 |
| CE-1600P, new | `PEEK #(5,&7FFE)`, `PEEK #(5,&7FFF)` | `5`, `18` | [`dumps/ce1600p/new/`](dumps/ce1600p/new) | March 1988 |
| CE-1600P, old | `PEEK #(5,&7FFE)`, `PEEK #(5,&7FFF)` | `4`, `16` | [`dumps/ce1600p/old/`](dumps/ce1600p/old) | October 1986 |

The ROM of the CE-1600P is in the CE-1600P itself, so its version doesn't depend on the calculator's. Sharp describes
the two calculator versions in its bulletin No. 1600-010E.

All machines are European. They have no kanji ROM.

## Files

Each `.BIN` file holds one bank of 16 KB (16384 bytes). The old and the new version use the same file names.

| File | Addresses | Content |
|---|---|---|
| `PC1600-P0-B0.BIN` | 0000H–3FFFH, bank 0 | System ROM, always visible |
| `PC1600-P1-B0.BIN` | 4000H–7FFFH, bank 0 | System ROM, continued |
| `PC1600-P1-B3.BIN` | 4000H–7FFFH, bank 3 | System ROM, first half of the chip CS24 |
| `PC1600-P1-B3B.BIN` | 4000H–7FFFH, bank 3b | "Hidden BASIC ROM", second half of CS24. Bit 2 of port 3DH selects it |
| `PC1600-P2-B6.BIN` | 8000H–BFFFH, bank 6 | System ROM, the half of the chip CS123 that the Z-80 sees |
| `PC1600-LH5803-C000-FFFF.BIN` | C000H–FFFFH of the LH-5803 | The other half of CS123, which only the LH-5803 sees |
| `PC1600-P1-B4-CE1600P.BIN` | 4000H–7FFFH, bank 4 | CE-1600P: printer and plotter |
| `PC1600-P1-B5-CE1600P-OR-F.BIN` | 4000H–7FFFH, bank 5 | CE-1600P: CE-1600F floppy drive (4000H) and cassette (6000H) |

Banks 4 and 5 are the two halves of one 32 KB ROM in the CE-1600P. The `OR-F` in the last name dates from a time when
it wasn't clear whether bank 5 belongs to the CE-1600P or the CE-1600F. The name stays so that existing links work.

The other folders:

- [`disasm/`](disasm/README.md): an annotated disassembly of every dump. Each one assembles back to the same bytes.
- `dumper/`: the program that reads the ROMs ([Build the dumper](#build-the-dumper)).

## Verification

MD5 checksums of the dumps:

```text
404bf6f2df489e09649167078acd9a25  dumps/new/PC1600-P0-B0.BIN
bddbb8bbf0b2bd2d95038f67b8d002ac  dumps/new/PC1600-P1-B0.BIN
6f6e1a9d46db7dc91d4322c93583ac81  dumps/new/PC1600-P1-B3.BIN
2483319acf35da4e848e59ab954abf46  dumps/new/PC1600-P1-B3B.BIN
86cb9036da284de2b04c7946d140a9fd  dumps/new/PC1600-P2-B6.BIN
56168830b46d637b08529a74609bee3f  dumps/new/PC1600-LH5803-C000-FFFF.BIN
5afcc22134e106bfd63b899febe9df7c  dumps/old/PC1600-P0-B0.BIN
3bcb6b178f5967c7c8e32afe560a3e75  dumps/old/PC1600-P1-B0.BIN
ded92d8280f8f83ce3498fb9cbfb9b3d  dumps/old/PC1600-P1-B3.BIN
2e8e075cac8f9696c5e833ceef130a4f  dumps/old/PC1600-P1-B3B.BIN
2c977fdd8c924c1492a2c23f67a20f23  dumps/old/PC1600-P2-B6.BIN
6005b6420bd5e191e81a1562f3242ec9  dumps/old/PC1600-LH5803-C000-FFFF.BIN
05548a8dda3e572d50d4bd281a650ea8  dumps/ce1600p/new/PC1600-P1-B4-CE1600P.BIN
a675c6dbdf7dc4c10e8d96891e196f8f  dumps/ce1600p/new/PC1600-P1-B5-CE1600P-OR-F.BIN
df41b050acbc29c83214cbaaf29bee91  dumps/ce1600p/old/PC1600-P1-B4-CE1600P.BIN
33f3ef7207eac06587cc4c6d70c6cbd0  dumps/ce1600p/old/PC1600-P1-B5-CE1600P-OR-F.BIN
```

For every file, the 16-bit sum that the PC-1600 showed before sending matched the sum of the bytes received. The old
ROM was dumped twice. Five of its six files came out the same both times. The sixth, `PC1600-P1-B3B.BIN`, was cut short
the first time, so the file here is from the second dump. The old dumps also end in the bytes that Sharp's
bulletin gives for that version: `82H` in `P1-B0`, `C1H` in `P1-B3`, `A1H` in `P2-B6`.

## Build the dumper

You don't need this to dump a ROM: the finished program is in `dumper/`.

| File in `dumper/` | What it is |
|---|---|
| `pc1600-rom-dumper-with-header.bin` | The program for the [dumping guide](DUMPING.md). Its header holds the load and start address, `C0C5H` |
| `pc1600-rom-dumper.bin` | The same program without the 16-byte header |
| `pc1600-rom-dumper.c` | Its C source |
| `pc1600-rom-dumper.asm` | The original version in assembly. The dumps here were made with it |

To build from the C source, you need [SDCC](https://sdcc.sourceforge.net/) (the files here come from 4.6.0) and the
[PC-1600 SDK](https://github.com/tinue/pc1600-sdk):

1. Copy the Makefile from the comment at the top of the source, and set the path of the SDK in it.
2. Run `make`. The result, `DUMPER.BIN`, is the file with the header.
3. If you need the file without the header, cut it off:

   ```sh
   tail -c +17 DUMPER.BIN > pc1600-rom-dumper.bin
   ```

To assemble the original version, use [Calc-U-Asm](https://github.com/tinue/Calc-U-Asm). Name the output, otherwise
`cuasm` overwrites `pc1600-rom-dumper.bin`:

```sh
cuasm pc1600-rom-dumper.asm -o dumper-asm.bin
```

The two `.bin` files contain code from the PC-1600 SDK, (c) 2026 spellbound, MIT License.
