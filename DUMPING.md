# How to dump the ROM of your PC-1600

This guide walks you through reading the ROM out of your own Sharp PC-1600 and
saving it as files on your computer. It takes about 30 minutes.

You will end up with eight files of 16 KB each.

The dumps in [`dumps/new/`](dumps/new) come from the **newer** ROM version,
which is the one in nearly every PC-1600. An **older** version exists, but it
is rare. It is in [`dumps/old/`](dumps/old) (dumped twice, files identical). To
find out which version you have, type this on the PC-1600. The machines look
identical on the outside, so only this command tells them apart:

```
PRINT PEEK #(0,&7FFF)
```

- `5`: the newer version. The files in [`dumps/new/`](dumps/new) come from a
  machine like this, so yours should be identical. A second dump only confirms.
- `4`: **also the newer version, and the one still missing.** Nobody has dumped
  it yet. If you get `4`, please share your files, even if they turn out to be
  identical to `dumps/new/`.
- `130`: the older, rare version. It is already in
  [`dumps/old/`](dumps/old), so a further dump can only confirm it.

### Peripheral version

The CE-1600P has its own code, and there are at least two versions of it. It is
independent of the calculator's ROM version above. **If you own a CE-1600P,
please check it too**, and dump it if it differs from both versions we have.
Connect it to the PC-1600 and type:

```
PRINT PEEK #(5,&7FFE), PEEK #(5,&7FFF)
```

- `5` and `18`: the new version, in [`dumps/ce1600p/new/`](dumps/ce1600p/new)
  (`PC1600-P1-B4-CE1600P.BIN`, `PC1600-P1-B5-CE1600P-OR-F.BIN`).
- `4` and `16`: the older version, in [`dumps/ce1600p/old/`](dumps/ce1600p/old)
  (same file names).
- Anything else: a version nobody has dumped yet. Please dump it (option `2`
  sends the peripheral pages too) and share the files.

If your CE-1600P matches one of the two versions above, there is no need to
share its files.

## What you need

- A Sharp PC-1600 with fresh batteries or its power adapter
- A USB-to-serial cable that is already wired up for the PC-1600's 15-pin
  serial connector. For hardware flow control (the default, see step 3) it must
  also carry the two handshake lines: PC-1600 RTS (pin 4) to the adapter's CTS,
  and the adapter's RTS to PC-1600 CTS (pin 5). A cable with only TX, RX and
  ground works too, with the `--no-flowcontrol` option.
- A Mac, Linux or Windows computer
- Optional: a CE-1600P printer/plotter, connected to the PC-1600. Without it,
  two of the eight files (the peripheral ROM) contain only `FF` bytes (see [Notes](#notes)).

## 1. Download the two programs

On your computer:

1. **`sde`**, the transfer tool (**version 0.3.5 or later**: older versions do
   not use RTS/CTS flow control by default): go to the
   [Sharp-Data-Exchange releases page](https://github.com/tinue/Sharp-Data-Exchange/releases),
   download the archive for your system, and unpack it. Put `bin/sde`
   somewhere on your `PATH`, or simply run it from where you unpacked it.
2. **The dumper program**: download
   [`pc1600-rom-dumper-with-header.bin`](https://github.com/tinue/PC-1600-ROM/raw/main/dumper/pc1600-rom-dumper-with-header.bin)
   and remember where you saved it. Its header already tells the PC-1600
   where to load the program and to start it.

Then open a terminal (Command Prompt or PowerShell on Windows) in the folder
where you want the dumped files to end up.

## 2. Connect the PC-1600

1. Switch the PC-1600 off.
2. Plug the serial cable into the PC-1600's serial connector.
3. Plug the USB end into your computer.
4. Switch the PC-1600 on.

## 3. Set up the PC-1600

**On the PC-1600**, switch to **PRO mode**. The `NEW` command below only works
in PRO mode. Then reserve some memory for the dumper, and set up the serial
port by typing these lines:

```
NEW"S0:",&1000
SETCOM"COM1:",9600,8,N,1,N,N
OUTSTAT"COM1:"
SNDSTAT"COM1:",24,0
RCVSTAT"COM1:",28,0
INIT"COM1:",1024
```

What these lines do:

RTS/CTS hardware flow control, which `sde` uses by default, works in both
directions:

- `OUTSTAT"COM1:"` switches the PC-1600's RTS line to automatic mode. RTS then
  tells your computer when the PC-1600 can take more data (loading the dumper).
- `SNDSTAT"COM1:",24,0` makes the PC-1600 check its CTS line, which carries your
  computer's RTS, before it sends each byte (sending the dumped pages).
- `RCVSTAT"COM1:",28,0` makes the PC-1600 accept every byte it receives. This
  command is a filter, not flow control, so `28` is right with RTS/CTS too.
- The `,0` at the end of `SNDSTAT` and `RCVSTAT` means "no timeout". Type it:
  without it, the PC-1600 gives up after about 30 seconds with `ERROR 142` (or
  `ERROR 143` when sending).
- `INIT"COM1:",1024` sets the receive buffer to 1 KB. Flow control or pacing
  keeps it from overflowing, so it does not need to be larger. This has been
  tested on a real PC-1600 with a file of more than 50 KB.

## 4. Load the dumper onto the PC-1600

**On the PC-1600**, get ready to receive the program:

```
BLOAD"COM1:"
```

**On your computer**, send the program (adjust the path to where you saved the
file). There is no hurry: with the timeout set to `0` the PC-1600 waits as long
as needed.

```
sde put --device pc1600 pc1600-rom-dumper-with-header.bin -v
```

When the transfer is done, the dumper starts by itself.

If `sde` warns that the PC-1600 never raises CTS, the RTS line does not reach
your adapter (wrong or missing wire, or wrong polarity). Press `BREAK` on the
PC-1600, switch off its own handshake check, type `BLOAD"COM1:"` again, and send
the program without flow control instead. `sde` then paces the transfer itself:

```
SNDSTAT"COM1:",28,0
BLOAD"COM1:"
```

```
sde put --device pc1600 --no-flowcontrol pc1600-rom-dumper-with-header.bin -v
```

Use `--no-flowcontrol` for the `sde get` commands in step 5 as well. The
`SNDSTAT"COM1:",28,0` matters there: with `24` and a cable without handshake
lines, the PC-1600 would wait forever for CTS when it sends a page.

> If `sde` complains that it cannot find the serial port, add
> `--port <name>` to the command. The name looks like `/dev/cu.usbserial-XXXX`
> on a Mac, `/dev/ttyUSB0` on Linux, or `COM3` on Windows.

## 5. Dump the pages

After loading, the dumper shows this menu on the PC-1600:

| Key | What it does |
|---|---|
| `1` | Sweep: shows a small sample of every bank on the display. Nothing is sent. Just for looking. |
| `2` | Dump and send the 7 pages of the main ROM and the CE-1600P |
| `3` | Dump and send the LH-5803 co-processor ROM (takes about 30 seconds before it asks to send) |
| `4` | Dump and send every other bank that could hold a peripheral ROM (see [Other peripheral ROMs](#other-peripheral-roms)) |

> **➡️ Now press `2` on the PC-1600.**
> The other options do not dump the main ROM. Option `3` comes at the very end.

The PC-1600 now works through the pages one by one. For each page, it shows the **file name** to use (second
line) and a **checksum** `CHK=` (third line), and then asks
`PRESS KEY TO SEND`. ***Remember or write down the checksum***; you will compare it in a moment.

For each page, do these steps in this order:

1. **On your computer**, start the receiver, using the file name shown on the
   PC-1600's display (for example `PC1600-P0-B0.BIN`):

   ```
   sde get --device pc1600 --raw PC1600-P0-B0.BIN
   ```

   The receiver now waits.
2. **On the PC-1600**, press any key. The page is sent (about 20 seconds).
   Pressing `S` instead skips the page, for example one you already have.
3. **On your computer**, `sde` finishes by itself and prints the number of
   bytes and a **16-bit sum**. The byte count must be `16384`, and the sum must
   be **the same as the checksum on the PC-1600's display**.
   If they differ, dump that page again (see below).
4. The PC-1600 now moves on to the next page. Repeat from step 1.

After the seventh page, the PC-1600 shows `DONE - BASIC RESTORED` and returns
to BASIC. To get the last file, start the dumper again by typing `CALL&C0C5`, press
`3`, and repeat the same steps for `PC1600-LH5803-C000-FFFF.BIN`.

To repeat a single page, start the dumper again, press `2`, and press `S` for
every page you do not want to send again.

### Other peripheral ROMs

Option `4` is for peripherals other than the CE-1600P, for example a
third-party module on the 60-pin bus or a ROM cartridge in a memory slot. It
works like option `2`, with these 12 pages:

| Pages | File names | What could be there |
|---|---|---|
| Page 1 (4000H), banks 1, 2, 6, 7 | `PC1600-P1-B1.BIN` … `PC1600-P1-B7.BIN` | ROMs on the 60-pin bus. The PC-1600 looks for them in these banks when it starts. The MEP rev3 module, for example, uses bank 7 |
| Page 2 (8000H), banks 0–3 | `PC1600-P2-B0.BIN` … `PC1600-P2-B3.BIN` | The two memory slots: a ROM cartridge, or the contents of a RAM module |
| Page 2, bank 4 | `PC1600-P2-B4.BIN`, `PC1600-P2-B4-KANJI.BIN` | The Japanese kanji ROM (second file) |
| Page 2, banks 5, 7 | `PC1600-P2-B5.BIN`, `PC1600-P2-B7.BIN` | Nothing known |

Most of these pages are empty. An empty page shows `ALL FF - S TO SKIP`
instead of `PRESS KEY TO SEND`. Any other key still sends it. To find out first which
banks hold anything, use option `1`: it shows two samples of every bank, at
the offsets where a ROM's header would be.

Remove RAM modules from the memory slots before loading the dumper, unless you
want their contents. A RAM module that is part of the main memory can also
move the reserved area away from `C0C5`.

Please share a peripheral ROM you dump this way. Each peripheral gets its own
directory under [`dumps/`](dumps), like [`dumps/ce1600p/`](dumps/ce1600p).

## 6. Done

You now have eight `.BIN` files, each exactly 16384 bytes. You can check them
against the MD5 list in the [README](README.md#verification) (for example
`md5 file.BIN` on a Mac, `md5sum file.BIN` on Linux,
`certutil -hashfile file.BIN MD5` on Windows). With a `5`
machine, all checksums should match. If a file differs, dump it a second
time: if you get the same result twice, the dump is good. Then you have either
the missing `4` version or the older `130` one, whichever your `PEEK` showed.

## Notes

- **Nothing on the PC-1600 is changed.** The dumper only reads the ROM. It
  lives in RAM, so `NEW` or a reset removes it.
- **Without the CE-1600P attached**, the two pages that belong to it
  (`PC1600-P1-B4-CE1600P.BIN` and `PC1600-P1-B5-CE1600P-OR-F.BIN`, kept in
  `dumps/ce1600p/`) come out
  filled with `FF`. That is normal.
- **`ERROR 142` on the PC-1600** while loading the dumper. There are two
  possible causes:
  - **No data arrived for a while, and a timeout was set.** Check that
    `RCVSTAT` ends in `,28,0`. The setup is lost when the PC-1600 is switched
    off, also by its automatic power-off, so type the step 3 commands again if
    in doubt.
  - **Data was lost.** This happens when the flow control does not work.
    Retry with `--no-flowcontrol`. If it still fails, use a bigger buffer,
    `INIT"COM1:",4096`: that holds the whole dumper, so nothing can be lost.
- **Flow control.** `sde` uses RTS/CTS hardware flow control by default, with
  `SNDSTAT"COM1:",24,0` on the PC-1600. `--no-flowcontrol` switches it off and
  sends slowly instead (paced), for cables or adapters without working
  handshake lines; then use `SNDSTAT"COM1:",28,0`. `RCVSTAT"COM1:",28,0` is
  the same in both cases.
- **The PC-1600 hangs when sending a page.** With `SNDSTAT"COM1:",24,0` it
  waits for your computer's RTS. If `sde get` is running and the PC-1600
  still does not send, that line does not reach pin 5. Press `BREAK`, then use
  `SNDSTAT"COM1:",28,0` and `--no-flowcontrol`.
- **Start the receiver first.** The PC-1600 does not buffer: if `sde get` is
  not already waiting when you press the key, data is lost.
- **Stopping the dumper.** It has no quit key. To abort a send, press `BREAK`
  on the PC-1600; it shows `SEND ERROR - ABORTED` and returns to BASIC. The
  same happens if the receiver on your computer is not answering.
- **Something not working?** See the [Troubleshooting](https://github.com/tinue/Sharp-Data-Exchange#troubleshooting)
  section of the `sde` documentation. The cable wiring is described in its
  [`docs/HardwareNotes.md`](https://github.com/tinue/Sharp-Data-Exchange/blob/main/docs/HardwareNotes.md).
