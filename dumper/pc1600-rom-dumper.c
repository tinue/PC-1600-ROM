// ROM dumper for the SHARP PC-1600
//
// Reads the ROMs of the PC-1600 and its peripherals and sends them over the
// serial port COM1:, 16 KB at a time. The menu:
//
//   1 = SWEEP        a look at every bank: a few bytes on the display, nothing is sent
//   2 = DUMP+SEND    the banks known to hold ROM
//   3 = LH5803 ROM   the ROM of the second processor
//   4 = OTHER BANKS  all other banks, for the ROM of an unknown peripheral
//
// Options 2 to 4 show for each 16 KB the file name to receive it under and a
// checksum, the 16 bit sum of all bytes. Then S skips it, any other key sends it.
// BREAK stops while sending. COM1: must be set up in BASIC first.
//
// How the memory looks to the program
//
//   The Z80 sees 64 KB as four pages of 16 KB, and each page can show one of
//   several banks:
//
//     page 0  0000H   bank 0, the system ROM: display, keyboard, serial port
//     page 1  4000H   banks 0-7, system ROM and the 60-pin bus
//     page 2  8000H   banks 0-7, memory slots and system ROM
//     page 3  C000H   RAM: this program, its data and the stack
//
//   The program switches pages 1 and 2 to the bank it reads. That works because
//   it lies in page 3 and the ROM routines it calls are reached through page 0.
//
// Build
//
//   With SDCC and the PC-1600 SDK (pc1600-sdk), by this Makefile:
//
//     TARGET    = DUMPER
//     OBJECTS   = build/pc1600-rom-dumper.rel
//     CODE_LOC  = 0xC0C5
//     DATA_LOC  = 0xC800
//     AUTOSTART = 1
//     include <pc1600-sdk>/sdk/mk/pc1600.mk
//
//   NEW"S0:",&1000 in BASIC reserves the memory up to CFFFH. Code and data must end
//   there: the BASIC program starts at D000H. DATA_LOC must be behind the code.

#include <PC1600.h>

#define PAGE_SIZE       0x4000
#define PAGE_START(page) ((USHORT16)(page) * PAGE_SIZE)

// A few banks have more than one ROM. Port 3DH selects which one shows.
#define ROM_NORMAL      CD_3A
#define ROM_3B          0x00        // bank 3 of page 1: its second half, called bank 3B
#define ROM_KANJI       0x02        // bank 4 of page 2: the kanji ROM of Japanese machines


// --- The banks ---

typedef struct {
    BYTE        page;
    BYTE        bank;
    BYTE        rom;                // ROM_...
    BOOL        isKnown;            // TRUE = known to hold ROM: option 2, FALSE = option 4
    const CHAR *name;               // part of title and file name, or 0
} Bank;

// Banks 4 and 5 are one 32 KB ROM inside the CE-1600P, also the driver of the floppy
// drive CE-1600F. OR-F in the name is from a time when that was not yet clear.

static const Bank banks[] = {
    {0, 0, ROM_NORMAL, TRUE,  0},
    {1, 0, ROM_NORMAL, TRUE,  0},
    {1, 1, ROM_NORMAL, FALSE, 0},
    {1, 2, ROM_NORMAL, FALSE, 0},
    {1, 3, ROM_NORMAL, TRUE,  0},
    {1, 3, ROM_3B,     TRUE,  0},
    {1, 4, ROM_NORMAL, TRUE,  "CE1600P"},           // printer and plotter
    {1, 5, ROM_NORMAL, TRUE,  "CE1600P-OR-F"},      // floppy drive CE-1600F and cassette
    {1, 6, ROM_NORMAL, FALSE, 0},
    {1, 7, ROM_NORMAL, FALSE, 0},
    {2, 0, ROM_NORMAL, FALSE, 0},                   // banks 0-3: memory slots
    {2, 1, ROM_NORMAL, FALSE, 0},
    {2, 2, ROM_NORMAL, FALSE, 0},
    {2, 3, ROM_NORMAL, FALSE, 0},
    {2, 4, ROM_NORMAL, FALSE, 0},
    {2, 4, ROM_KANJI,  FALSE, "KANJI"},
    {2, 5, ROM_NORMAL, FALSE, 0},
    {2, 6, ROM_NORMAL, TRUE,  0},
    {2, 7, ROM_NORMAL, FALSE, 0},
};

#define BANK_COUNT      (sizeof(banks) / sizeof(banks[0]))


// Shows aRom in the banks that have several.
// The port cannot be read, so the system keeps a copy of its value in RAM. Each
// interrupt changes the port and then restores it from the copy: without the copy
// our value would be gone at the next interrupt. The copy goes first, so that an
// interrupt between the two lines does no harm.
static void selectRom(BYTE aRom) {
    POKE8(CD_MIRROR, aRom);
    PORT_CD = aRom;
}


static void selectBank(const Bank *aBank) {
    if (aBank->page) BANKSET(aBank->page, aBank->bank);     // page 0 stays as it is
    selectRom(aBank->rom);
}


// Back to the banks BASIC needs.
static void restoreBanks(void) {
    BANKSET(1, 0);
    BANKSET(2, 6);
    selectRom(ROM_NORMAL);
}


// --- Text ---

static CHAR title[27];              // "PAGE 1 BANK 5 CE1600P-OR-F", a full display line
static CHAR fileName[30];           // "PC1600-P1-B5-CE1600P-OR-F.BIN"
static CHAR line[27];


// Copies aText to aEnd, the end of a text. Returns the new end.
static CHAR *append(CHAR *aEnd, const CHAR *aText) {
    while ((*aEnd = *aText++)) aEnd++;
    return aEnd;
}


// Writes page, bank and name of aBank, each after its prefix. Returns the end.
static CHAR *describe(CHAR *aText, const Bank *aBank, const CHAR *aPagePrefix,
                      const CHAR *aBankPrefix, const CHAR *aNamePrefix) {
    CHAR *end = append(aText, aPagePrefix);

    *end++ = '0' + aBank->page;
    end = append(end, aBankPrefix);
    *end++ = '0' + aBank->bank;
    if (aBank->rom == ROM_3B) *end++ = 'B';
    *end = 0;
    if (aBank->name) end = append(append(end, aNamePrefix), aBank->name);
    return end;
}


static void describeBank(const Bank *aBank) {
    describe(title, aBank, "PAGE ", " BANK ", " ");
    append(describe(fileName, aBank, "PC1600-P", "-B", "-"), ".BIN");
}


static void showTitle(const CHAR *aTitle) {
    CLS();
    sdkPrintLine(0, aTitle);
}


// --- Option 1: sweep ---

// Shows the address and the first 8 bytes there: "4000:7BF6805A572CED4B"
static void showSample(USHORT8 aY, USHORT16 aAddr) {
    CHAR *end = append(sdkWordToHex(line, aAddr) + 4, ":");
    UCHAR i;

    for (i = 8; i; i--) {
        sdkByteToHex(end, PEEK8(aAddr++));
        end += 2;
    }
    sdkPrintLine(aY, line);
}


// Shows what the ROM says about the bank: "BR=04 CHK=N(00)". BR is the bank now
// selected, CHK the kind of memory: N none, R RAM, M ROM. CHK is often wrong, only
// the samples show what is really there.
static void showStatus(const Bank *aBank) {
    UCHAR kind = MEMORYCHK(aBank->bank, aBank->page << 6);      // upper byte of the address
    CHAR *end  = append(line, "BR=");

    sdkByteToHex(end, BANKREAD(aBank->page));
    end = append(end + 2, " CHK=");
    *end++ = "NR?M"[kind & 3];
    *end++ = '(';
    sdkByteToHex(end, kind);
    append(end + 2, ")");
    sdkPrintLine(1, line);
}


// The samples lie where the headers of ROM modules are: at the start of each 8 KB.
static void sweep(void) {
    const Bank *bank = banks;
    USHORT16    start;
    UCHAR       i;

    for (i = BANK_COUNT; i; i--) {
        describeBank(bank);
        showTitle(title);
        selectBank(bank);
        showStatus(bank);
        start = PAGE_START(bank->page);
        showSample(2, start);
        showSample(3, start + 0x2000);
        KEYGET();
        bank++;
    }
}


// --- The LH-5803, the second processor ---
//
// It has 16 KB of ROM at its addresses C000H-FFFFH that the Z80 cannot reach. So
// the LH-5803 has to read it for us: the ROM routine CALLH lets it run a routine
// of ours and waits for the end. One call fetches one byte.

#define LH_ROM_START    0xC000
#define LH_RAM_OFFSET   0x8000      // our RAM at C000H is at 4000H for the LH-5803

// Parameters of CALLH
#define LH_MODE         0xF002      // 30H = load the registers before the call
#define LH_A            0xF005      // register A, also the result
#define LH_X            0xF006      // register X, 16 bit
#define LH_ENTRY        0xF00C      // address of the routine, 16 bit
#define LH_BANK         0xF00E

#define POKE16(addr, value) (*(volatile USHORT16 *)(addr) = (value))

// LH-5803 machine code: load A from the address in X, return
static const BYTE lhFetch[] = {0x05, 0x9A};


// CALLH, &01C6. It changes all registers, the compiler needs IX unchanged.
static void callLh(void) __naked {
    __asm
    push    ix
    di
    call    0x01C6
    ei
    pop     ix
    ret
    __endasm;
}


static BYTE readLh(USHORT16 aAddr) {
    POKE8(LH_MODE, 0x30);
    POKE16(LH_X, aAddr);
    POKE16(LH_ENTRY, (USHORT16)lhFetch - LH_RAM_OFFSET);
    POKE8(LH_BANK, 0);
    callLh();
    return PEEK8(LH_A);
}


// --- Options 2 to 4: dump ---

static BOOL useLh;                  // TRUE = dump16K reads through the LH-5803


static BYTE readByte(USHORT16 aAddr) {
    return useLh ? readLh(aAddr) : PEEK8(aAddr);
}


// Shows file name and checksum of the 16 KB at aStart and sends them if the user
// wants to. Result 0 (sent or skipped) or the error of CSNDA.
static UCHAR dump16K(const CHAR *aTitle, const CHAR *aFileName, USHORT16 aStart) {
    USHORT16 offset;
    USHORT16 sum     = 0;
    BOOL     isEmpty = TRUE;        // only FFH: no ROM there
    BYTE     value;
    UCHAR    key;
    UCHAR    error;

    showTitle(aTitle);
    sdkPrintLine(1, aFileName);
    sdkPrintLine(2, "COMPUTING...");        // the LH-5803 takes about 30 seconds
    for (offset = 0; offset < PAGE_SIZE; offset++) {
        value = readByte(aStart + offset);
        sum += value;
        if (value != 0xFF) isEmpty = FALSE;
    }
    sdkWordToHex(append(line, "CHK="), sum);
    sdkPrintLine(2, line);

    sdkPrintLine(3, isEmpty ? "ALL FF - S TO SKIP" : "PRESS KEY TO SEND");
    key = KEYGET();
    if (key == 'S' || key == 's') return 0;

    for (offset = 0; offset < PAGE_SIZE; offset++) {
        error = CSNDA(readByte(aStart + offset));
        if (error) return error;
    }
    return 0;
}


// Dumps the banks that are known to hold ROM or all others. Result as dump16K.
static UCHAR dumpBanks(BOOL aIsKnown) {
    const Bank *bank = banks;
    UCHAR       error;
    UCHAR       i;

    for (i = BANK_COUNT; i; i--) {
        if (bank->isKnown == aIsKnown) {
            describeBank(bank);
            selectBank(bank);
            error = dump16K(title, fileName, PAGE_START(bank->page));
            if (error) return error;
        }
        bank++;
    }
    return 0;
}


// Result as dump16K. The ROM is read twice, for the checksum and to send: if a fetch went
// wrong, the sum of the bytes received differs from the checksum.
static UCHAR dumpLh(void) {
    useLh = TRUE;
    return dump16K("LH5803 ROM C000-FFFF", "PC1600-LH5803-C000-FFFF.BIN", LH_ROM_START);
}


// --- Menu ---

void main(void) {
    UCHAR key;
    UCHAR error = 0;

    showTitle("PC1600 ROM DUMPER");
    sdkPrintLine(1, "1=SWEEP  2=DUMP+SEND");
    sdkPrintLine(2, "3=LH5803 ROM");
    sdkPrintLine(3, "4=OTHER BANKS");
    do {
        key = KEYGET();
    } while (key < '1' || key > '4');

    if (key == '1')      sweep();
    else if (key == '2') error = dumpBanks(TRUE);
    else if (key == '3') error = dumpLh();
    else                 error = dumpBanks(FALSE);

    restoreBanks();
    if (error) {
        showTitle("SEND ERROR - ABORTED");
        sdkByteToHex(append(line, "ER="), error);       // bits COMERR_... of the SDK
        sdkPrintLine(1, line);
    } else {
        showTitle("DONE - BASIC RESTORED");
    }
}
