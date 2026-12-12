# Dump the ROM of Your PC-1600

You read the ROM out of your Sharp PC-1600 and save it on your computer as eight files of 16 KB each. This takes about
30 minutes. The dumper only reads the ROM, but step 3 deletes the BASIC program in the PC-1600's memory. Save it
first if you need it.

## Is your ROM wanted?

In RUN mode, type this on the PC-1600:

```basic
PEEK #(0,&7FFF)
```

If it shows `4`, **yes**: nobody has dumped that version yet. `5` and `130` are already
[in this repository](README.md#rom-versions), so your dump can only confirm them.

If you own a CE-1600P printer/plotter, connect it and check its ROM too:

```basic
PEEK #(5,&7FFE)
PEEK #(5,&7FFF)
```

`5` and `18`, or `4` and `16`, are already here. Any other pair is a new version.

To share your files, open a pull request in [this repository](https://github.com/tinue/PC-1600-ROM).

## What you need

- The PC-1600, with fresh batteries or its power adapter.
- A USB serial cable made for the PC-1600's 15-pin connector. If it has no RTS and CTS wires, see
  [Cables without RTS and CTS](#cables-without-rts-and-cts) first.
- A computer with macOS, Linux or Windows.
- The CE-1600P, if you have one. Without it, two of the eight files contain only `FF`.

## 1. Download two files

1. Download the latest [Sharp-Data-Exchange](https://github.com/tinue/Sharp-Data-Exchange/releases) for your system.
   Unpack it and put `sde` on your `PATH`.
2. Download the dumper,
   [`pc1600-rom-dumper-with-header.bin`](https://github.com/tinue/PC-1600-ROM/raw/main/dumper/pc1600-rom-dumper-with-header.bin).
3. Open a terminal in the folder with the dumper. The ROM files end up there too.

## 2. Connect the PC-1600

Switch the PC-1600 off, plug in the cable at both ends, and switch it on again.

## 3. Prepare the PC-1600

Press `MODE` to switch to PRO mode, then type:

```basic
NEW"S0:",&1000
SETCOM"COM1:",9600,8,N,1,N,N
OUTSTAT"COM1:"
SNDSTAT"COM1:",24,0
RCVSTAT"COM1:",28,0
INIT"COM1:",1024
```

`NEW` reserves memory for the dumper, and the other lines set up the serial port. The PC-1600 forgets the serial
setup when it switches off, also when it does so by itself. In that case, type the last five lines again.

## 4. Load the dumper

1. On the PC-1600, type:

   ```basic
   BLOAD"COM1:"
   ```

2. On your computer, run:

   ```sh
   sde put -d pc1600 pc1600-rom-dumper-with-header.bin
   ```

   `sde` lists the setup you did in step 3 and waits. Press Enter to send.

The dumper starts by itself and shows its menu:

```text
PC1600 ROM DUMPER
1=SWEEP  2=DUMP+SEND
3=LH5803 ROM
4=OTHER BANKS
```

## 5. Dump the first seven files

Press `2`. The PC-1600 shows the first file name and its checksum:

```text
PAGE 0 BANK 0
PC1600-P0-B0.BIN
CHK=EB22
PRESS KEY TO SEND
```

For each file:

1. Write down the checksum after `CHK=`.
2. On your computer, start the receiver with the file name from the display:

   ```sh
   sde get -d pc1600 --raw PC1600-P0-B0.BIN
   ```

3. On the PC-1600, press any key except `S`. Sending takes about 20 seconds.
4. Compare: `sde` must report 16384 bytes, and its `Checksum (16-bit sum)` must be the one you wrote down. It shows
   `0xEB22` for `CHK=EB22`.

The PC-1600 then shows the next file. After the seventh, it shows `DONE - BASIC RESTORED`.

If a sum is wrong, start the dumper again with `CALL &C0C5` and press `2`. Press `S` to skip the files you already have.

## 6. Dump the last file

1. Type `CALL &C0C5` and press `3`. The checksum takes about 30 seconds.
2. Receive `PC1600-LH5803-C000-FFFF.BIN` the same way as the others.

## 7. Check your files

Compare the MD5 checksums of your files with the [list in the README](README.md#verification):

| System | Command |
|---|---|
| macOS | `md5 *.BIN` |
| Linux | `md5sum *.BIN` |
| Windows | `certutil -hashfile PC1600-P0-B0.BIN MD5`, once for each file |

If a file differs from the list for your version, dump it again. Two dumps with the same result are good.

## Cables without RTS and CTS

With RTS and CTS, the PC-1600 and your computer tell each other when to wait. If your cable has only TX, RX and ground,
make two changes:

- In step 3, type `SNDSTAT"COM1:",28,0` instead of `SNDSTAT"COM1:",24,0`. With `24`, the PC-1600 waits forever before
  it sends.
- Add `--no-flowcontrol` to every `sde` command.

If you wire the cable yourself: RTS of the PC-1600 (pin 4) goes to CTS of the adapter, and RTS of the adapter to CTS of
the PC-1600 (pin 5). Sharp-Data-Exchange's
[hardware notes](https://github.com/tinue/Sharp-Data-Exchange/blob/main/docs/HardwareNotes.md) have the details.

## Dump other peripherals

Option `4` sends the banks where other ROMs can be, such as a module on the 60-pin bus or a ROM cartridge in a memory
slot. It works like option `2`, with 12 files. The [memory map](#appendix-memory-map) shows where they are:

| Files | What can be there |
|---|---|
| `PC1600-P1-B1` | Slot 2 again, if the PC-1600 also maps it here, or a ROM on the 60-pin bus |
| `PC1600-P1-B2`, `-B6`, `-B7` | ROMs on the 60-pin bus. The MEP rev3 module uses bank 7 |
| `PC1600-P2-B0` to `-B3` | The two memory slots: a ROM cartridge, or the contents of a RAM module |
| `PC1600-P2-B4`, `PC1600-P2-B4-KANJI` | The kanji ROM of Japanese machines (second file). No known copy exists |
| `PC1600-P2-B5`, `-B7` | Nothing known |

Most banks are empty. For those, the PC-1600 shows `ALL FF - S TO SKIP`: press `S`.

To see first which banks hold something, use option `1`. It shows a few bytes of every bank and sends nothing. Any key
moves on to the next bank.

Before you load the dumper, take RAM modules out of the memory slots, unless you want their contents. A RAM module that
is part of the main memory can move the reserved memory away from `C0C5H`.

## Troubleshooting

| Problem | What to do |
|---|---|
| `ERROR 26` after `NEW"S0:",&1000` | The PC-1600 is in RUN mode. Press `MODE` and type the line again. |
| `sde` doesn't find the serial port, or finds several | Add `--port <name>`. The name looks like `/dev/cu.usbserial-XXXX` on macOS, `/dev/ttyUSB0` on Linux and `COM3` on Windows. |
| `sde` says that the PC-1600 never raised CTS | Check that the PC-1600 waits in `BLOAD"COM1:"`. If it does, press `BREAK` and continue as in [Cables without RTS and CTS](#cables-without-rts-and-cts). |
| The PC-1600 doesn't send, although `sde get` waits | The same: press `BREAK` and continue without RTS and CTS. |
| `ERROR 142` while the dumper loads | Type `RCVSTAT"COM1:",28,0` and try again. If that doesn't help, add `--no-flowcontrol`, and then try `INIT"COM1:",4096`. |
| A file is shorter than 16384 bytes | `sde get` wasn't waiting yet when you pressed the key. Start it first, then send the file again. |
| You want to stop while a file is being sent | Press `BREAK`. The PC-1600 shows `SEND ERROR - ABORTED` and returns to BASIC. |

For other messages of `sde`, see the
[Sharp-Data-Exchange manual](https://github.com/tinue/Sharp-Data-Exchange/blob/main/docs/manual.md#a-troubleshooting).

## Appendix: memory map

The main processor of the PC-1600, the SC-7852, sees its memory in four ranges of 16 KB. In each range, it can switch
between several banks. The dumper makes one file from each bank, and the map shows its name:

![Memory map of the PC-1600: banks 0 to 7 across, addresses 0000H to FFFFH down, with a file name in each bank](img/memory-map.svg)

Bank 3 at 4000H has two halves, 3 and 3b, and so has two files. The second processor, the LH-5803, has a ROM that the
SC-7852 can't see. Option `3` reads it.

The map follows "Memory Map viewed from SC-7852" in Sharp's Technical Reference Manual. The kanji ROM, the
LH-5803's ROM and the file names are added.
