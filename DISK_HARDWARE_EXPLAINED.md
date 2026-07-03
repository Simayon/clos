# Understanding Disk Hardware and Sectors: From Physical Platters to BIOS Interrupts

*A deep dive into how data storage actually works at the hardware level*

---

## Introduction

When you call `int 0x13` to read a sector from disk, what's actually happening? How does the BIOS know where to find your data? What's the difference between CHS and LBA addressing? And why do sectors always seem to be 512 bytes?

This guide answers all these questions by exploring the fascinating world of disk hardware, from spinning magnetic platters to solid-state NAND flash, and how software interacts with these physical devices.

---

## Table of Contents

1. [Physical Disk Anatomy](#physical-anatomy)
2. [Sectors: The Atomic Unit of Storage](#sectors)
3. [CHS Addressing: The Original Method](#chs-addressing)
4. [LBA Addressing: The Modern Approach](#lba-addressing)
5. [BIOS Disk Services (INT 0x13h)](#bios-interrupts)
6. [How Data Is Actually Read](#data-reading)
7. [Disk Image Files](#disk-images)
8. [Modern Storage: SSDs and NVMe](#modern-storage)

---

## <a name="physical-anatomy"></a>Physical Disk Anatomy

### Hard Disk Drive (HDD) Structure

A traditional hard disk is a mechanical marvel. Let's dissect one:

```
                     [Spindle Motor]
                          │
                    ┌─────┴─────┐
                    │           │
                   ╱│╲         ╱│╲
                  ╱ │ ╲       ╱ │ ╲
      [Platter]  ◯══╪══◯     ◯══╪══◯  [Platter]
                  ╲ │ ╱       ╲ │ ╱
                   ╲│╱         ╲│╱
                    │           │
                    └───────────┘

    [Actuator Arm]  ════════════════→  [Read/Write Head]

Side View:

    ╔═══════════════════════════════╗
    ║    Platter Surface (Top)      ║ ← Recording Surface 0
    ╠═══════════════════════════════╣
    ║    (Aluminum/Glass substrate) ║
    ╠═══════════════════════════════╣
    ║    Platter Surface (Bottom)   ║ ← Recording Surface 1
    ╚═══════════════════════════════╝
```

**Key Components:**

1. **Platters** - Circular disks coated with magnetic material
   - Material: Aluminum or glass substrate + magnetic coating (cobalt-based alloy)
   - Spin speed: 5,400 - 15,000 RPM (Revolutions Per Minute)
   - Each platter has two surfaces (top and bottom)

2. **Spindle Motor** - Spins all platters together
   - Maintains constant angular velocity
   - Never stops while drive is powered

3. **Read/Write Heads** - Magnetic sensors on actuator arm
   - One head per platter surface
   - Floats 3-6 nanometers above surface (smaller than smoke particle!)
   - Reads by detecting magnetic field changes
   - Writes by changing magnetic polarity

4. **Actuator Arm** - Moves heads across platters
   - Voice coil motor (similar to speaker)
   - Extremely precise positioning
   - Can move from edge to edge in ~10 milliseconds

### How Data Is Magnetically Stored

```
Magnetic Domains (Microscopic View):

North Pole Up = 1:     ↑ ↑ ↑ ↑
North Pole Down = 0:   ↓ ↓ ↓ ↓

Binary Data:  1  1  0  0  1  0  1  1
Magnetic:     ↑  ↑  ↓  ↓  ↑  ↓  ↑  ↑

The read head detects transitions (↑→↓ or ↓→↑) in the magnetic field
```

### Physical Layout: Tracks and Sectors

```
Top View of a Platter:

        [Spindle Hole]
             ╔═╗
             ║ ║
        ═════╩═╩═════════════════════════════════
       ╱                                          ╲
      │    ┌─── Track 0 (Outermost)               │
      │    │┌── Track 1                           │
      │    ││┌─ Track 2                           │
      │    │││                                    │
      │    │││  [Each track divided into sectors] │
      │    │││                                    │
      │    │││     Sector 0                       │
      │    │││  ╱────────────╲                    │
      │   ╱│││╱              ╲                    │
      │  ↓ ││↓     Data       ↓                   │
      │   ╲│││╲              ╱                    │
      │    │││  ╲────────────╱                    │
      │    │││                                    │
      │    └┴┴─ Track N (Innermost)               │
       ╲                                          ╱
        ══════════════════════════════════════════
```

**Track** - A concentric circle on one surface
- Thousands of tracks per platter
- Track 0 is typically the outermost (edge)
- Higher track numbers move toward center
- Modern drives: 200,000+ tracks per surface

**Sector** - A fixed-size segment of a track
- Traditionally 512 bytes
- Modern drives: Often 4096 bytes (4K native)
- A track contains many sectors (typically 300-1000)

**Cylinder** - All tracks at the same position across all platters
- If you have 4 platters (8 surfaces), cylinder 0 = track 0 on all 8 surfaces
- Important for performance (switching heads is faster than moving actuator)

---

## <a name="sectors"></a>Sectors: The Atomic Unit of Storage

### Why 512 Bytes?

The 512-byte sector size comes from the 1950s-1980s:

1. **IBM's choice**: IBM standardized on 512 bytes for mainframes
2. **Memory constraints**: Early computers had very limited RAM
3. **Error correction overhead**: Larger sectors meant more wasted space if error occurred
4. **Round number**: 512 = 2^9, convenient for binary addressing

```
Sector Structure (512 bytes):

┌─────────────────────────────────────────────────────┐
│  User Data (512 bytes)                              │
│                                                     │
│  This is what you read/write                        │
│                                                     │
├─────────────────────────────────────────────────────┤
│  ECC (Error Correction Code)                       │ ← Not directly accessible
│  CRC (Cyclic Redundancy Check)                     │
│  Bad sector flags                                  │
│  Sector number                                     │
└─────────────────────────────────────────────────────┘
    ↑ Physical sector includes extra metadata
```

On-disk, each sector actually contains more than 512 bytes:
- **512 bytes**: User data
- **~40-100 bytes**: Error correction codes, sector ID, sync marks
- Total: ~550-600 bytes per physical sector

The drive controller automatically handles the extra bytes - you never see them.

### Modern 4K Native Sectors

Starting around 2010, drives began using **4096-byte (4K) native sectors**:

**Why?**
- Less overhead (fewer ECC sections per amount of data)
- More storage capacity
- Better for modern filesystems

**Problem: Compatibility**

Many systems assume 512-byte sectors, so drives use **512e (emulation)**:

```
Physical Sector (4096 bytes):
┌────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┐
│ 512B   │ 512B   │ 512B   │ 512B   │ 512B   │ 512B   │ 512B   │ 512B   │
│ Sector │ Sector │ Sector │ Sector │ Sector │ Sector │ Sector │ Sector │
│   0    │   1    │   2    │   3    │   4    │   5    │   6    │   7    │
└────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┘
    ↑ Software sees these as separate 512-byte sectors
    ↑ Hardware treats as one 4096-byte sector

Performance Issue:
Writing one 512B sector requires:
1. Read entire 4K sector
2. Modify 512B portion
3. Write entire 4K sector back
This is called "Read-Modify-Write" penalty
```

### Sector Numbering

On a typical hard drive:

```
Total Sectors = (Cylinders × Heads × Sectors per Track)

Example: Old 40GB drive
- Cylinders: 4,864
- Heads: 255 (per cylinder)
- Sectors per track: 63
Total: 4,864 × 255 × 63 = 78,165,360 sectors
Capacity: 78,165,360 × 512 bytes = 40,020,664,320 bytes ≈ 40GB
```

---

## <a name="chs-addressing"></a>CHS Addressing: The Original Method

### CHS = Cylinder, Head, Sector

This is how BIOS INT 0x13h originally addressed disks:

```
┌──────────────────────────────────────────────────┐
│  Cylinder (Track number across all platters)    │ 10 bits = 0-1023
├──────────────────────────────────────────────────┤
│  Head (Which read/write head / surface)         │  8 bits = 0-255
├──────────────────────────────────────────────────┤
│  Sector (Which sector on the track)             │  6 bits = 1-63*
└──────────────────────────────────────────────────┘
* Note: Sectors are numbered starting from 1, not 0!
```

**Example: Reading sector from disk**

```assembly
; Read sector using CHS addressing
mov ah, 0x02        ; BIOS read function
mov al, 1           ; Number of sectors to read
mov ch, 0           ; Cylinder number (bits 0-7)
mov cl, 2           ; Sector number (bits 0-5, sectors 1-63)
                    ; Bits 6-7 of CL contain bits 8-9 of cylinder
mov dh, 0           ; Head number
mov dl, 0x80        ; Drive number (0x00=floppy A, 0x80=HDD 0)
mov bx, 0x7C00      ; ES:BX = destination address
int 0x13            ; Call BIOS
jc error            ; Jump if carry flag set (error)
```

### CHS Encoding in Registers

The BIOS packs CHS into registers in a weird way:

```
CH = Cylinder bits 0-7 (low byte)
CL = SSSSSSCC
     ││││││││
     ││││││└┴─ Bits 8-9 of cylinder
     └┴┴┴┴┴─── Sector (1-63)

DH = Head number (0-255)
```

**Example:** CHS (1234, 5, 17)
- Cylinder 1234 = 0x04D2 = 0000 0100 1101 0010
- Head 5 = 0x05
- Sector 17 = 0x11 = 0001 0001

```
CH = 0xD2       (cylinder bits 0-7)
CL = 0x11       (sector 17, bits 0-5)
     | 0x04     OR with (cylinder bits 8-9 << 6)
     = 0x15     Final value
DH = 0x05       (head)
```

### CHS Limitations

```
Maximum addressable sectors with CHS:
1024 cylinders × 255 heads × 63 sectors = 16,450,560 sectors
16,450,560 × 512 bytes = 8,422,686,720 bytes ≈ 8.4 GB

This is the infamous "8GB barrier" of early PCs!
```

---

## <a name="lba-addressing"></a>LBA Addressing: The Modern Approach

### LBA = Logical Block Address

Instead of CHS geometry, use simple linear addressing:

```
Sector 0, Sector 1, Sector 2, ..., Sector N

Like an array: sectors[0], sectors[1], sectors[2], ...
```

**Converting CHS to LBA:**

```
LBA = (C × Heads + H) × Sectors_per_Track + (S - 1)

Where:
  C = Cylinder number
  H = Head number
  S = Sector number (1-based!)
  Heads = Total number of heads
  Sectors_per_Track = Sectors per track

Example: CHS (2, 1, 5) with geometry 255 heads, 63 sectors/track
LBA = (2 × 255 + 1) × 63 + (5 - 1)
    = (510 + 1) × 63 + 4
    = 511 × 63 + 4
    = 32,193 + 4
    = 32,197
```

**Converting LBA to CHS:**

```
C = LBA / (Heads × Sectors_per_Track)
temp = LBA % (Heads × Sectors_per_Track)
H = temp / Sectors_per_Track
S = (temp % Sectors_per_Track) + 1

Example: LBA 32,197 with 255 heads, 63 sectors/track
C = 32,197 / (255 × 63) = 32,197 / 16,065 = 2
temp = 32,197 % 16,065 = 67
H = 67 / 63 = 1
S = (67 % 63) + 1 = 4 + 1 = 5

Result: CHS (2, 1, 5) ✓
```

### Extended INT 0x13h (LBA Support)

Modern BIOS provides LBA support via extended functions:

```assembly
; Disk Address Packet (DAP)
disk_address_packet:
    db 0x10             ; Size of packet (16 bytes)
    db 0                ; Reserved (always 0)
    dw 1                ; Number of sectors to transfer
    dw 0x7C00           ; Offset of buffer
    dw 0                ; Segment of buffer
    dq 0                ; LBA starting sector (64-bit)

; Read using LBA
mov ah, 0x42        ; Extended read function
mov dl, 0x80        ; Drive number
mov si, disk_address_packet  ; DS:SI = address of packet
int 0x13
jc error
```

**Advantages:**
- No 8GB limit (supports 48-bit LBA = 128 PB!)
- Simpler to use
- Matches how modern drives actually work internally

---

## <a name="bios-interrupts"></a>BIOS Disk Services (INT 0x13h)

### Common INT 0x13h Functions

```
AH = 0x00: Reset Disk System
AH = 0x02: Read Sectors (CHS)
AH = 0x03: Write Sectors (CHS)
AH = 0x08: Get Drive Parameters
AH = 0x15: Get Drive Type
AH = 0x41: Check Extensions Present
AH = 0x42: Extended Read (LBA)
AH = 0x43: Extended Write (LBA)
AH = 0x48: Extended Get Drive Parameters
```

### Example: Reading a Sector

```assembly
; Function: Read 1 sector from CHS (0, 0, 2) to 0x7E00

read_sector:
    ; Setup parameters
    mov ah, 0x02        ; Function: Read sectors
    mov al, 1           ; Count: 1 sector
    mov ch, 0           ; Cylinder 0
    mov cl, 2           ; Sector 2
    mov dh, 0           ; Head 0
    mov dl, [boot_drive]; Drive number (saved from BIOS)

    ; Setup destination
    mov bx, 0x7E00      ; ES:BX = 0x0000:0x7E00

    ; Call BIOS
    int 0x13

    ; Check for error
    jc .error           ; Carry flag set = error

    ; Check sectors read
    cmp al, 1           ; AL = sectors actually read
    jne .error

    ret

.error:
    ; AH contains error code
    ; Common errors:
    ; 0x01 = Invalid command
    ; 0x02 = Address mark not found
    ; 0x03 = Disk write-protected
    ; 0x04 = Sector not found
    ; 0x06 = Disk change line active
    ; 0x08 = DMA overrun
    ; 0x09 = DMA crossed 64K boundary
    ; 0x10 = CRC error
    ; 0x20 = Controller failure
    ; 0x40 = Seek failure
    ; 0x80 = Timeout

    ; Handle error...
    mov si, error_message
    call print_string
    jmp $
```

### The 64K DMA Boundary Problem

**Critical limitation:** You cannot read across a 64K boundary!

```
Valid:
  ES:BX = 0x1000:0x0000 = 0x10000
  Reading 512 bytes: 0x10000-0x101FF ✓

Invalid:
  ES:BX = 0x1000:0xFE00 = 0x1FE00
  Reading 512 bytes: 0x1FE00-0x1FFFF (same 64K)
                     0x20000-0x200FF (different 64K!) ✗
  This will fail or corrupt memory!

Solution: Check before reading
if ((ES × 16 + BX + bytes_to_read - 1) >> 16) != ((ES × 16 + BX) >> 16) {
    // Crosses boundary, split the read
}
```

---

## <a name="data-reading"></a>How Data Is Actually Read from Disk

### The Complete Journey

```
1. SOFTWARE LAYER (Your Code)
   ↓
   int 0x13, AH=0x02
   │
   │
2. BIOS LAYER
   ↓
   • Translate CHS to drive's native format
   • Program disk controller registers
   │
   │
3. DISK CONTROLLER (on drive PCB)
   ↓
   • Receive command via IDE/SATA interface
   • Calculate physical location
   • Position actuator arm (seek)
   │
   │
4. ACTUATOR MECHANISM
   ↓
   • Voice coil motor moves arm to correct cylinder
   • Takes 3-15 milliseconds (seek time)
   │
   │
5. ROTATIONAL DELAY
   ↓
   • Wait for platter rotation to bring sector under head
   • Average: Half a rotation (3-6 ms at 5400-10000 RPM)
   │
   │
6. READ HEAD
   ↓
   • Detect magnetic transitions
   • Convert to electrical signal
   │
   │
7. READ CHANNEL (Analog to Digital)
   ↓
   • Amplify signal
   • Filter noise
   • Sample analog signal
   • Decode to digital bits
   │
   │
8. CONTROLLER BUFFER
   ↓
   • Store sector data in on-drive cache (8-256 MB)
   • Verify ECC/CRC
   • Correct errors if possible
   │
   │
9. INTERFACE TRANSFER
   ↓
   • Send data via SATA/IDE bus to motherboard
   • Transfer rate: 100-600 MB/s (SATA III)
   │
   │
10. DMA CONTROLLER
    ↓
    • Direct Memory Access transfers data to RAM
    • CPU not involved in transfer
    │
    │
11. MEMORY
    ↓
    • Data now at ES:BX address
    • BIOS returns control to your code
    • CF clear = success, AH = 0, AL = sectors read
```

### Timing Breakdown (7200 RPM HDD)

```
Operation          Time          Why?
─────────────────────────────────────────────────────
Seek Time          3-12 ms       Move actuator arm
Rotational Delay   0-8.33 ms     Wait for rotation (avg: 4.17 ms)
Transfer Time      ~0.07 ms      Read 512 bytes at 150 MB/s
Total:             ~7-20 ms      Per sector read

By comparison:
SSD random read:   ~0.1 ms       No moving parts!
RAM access:        ~0.00001 ms   100,000× faster than HDD
```

---

## <a name="disk-images"></a>Disk Image Files

### What Is a Disk Image?

A disk image is a file that contains a **exact byte-for-byte copy** of a disk:

```
Real Disk:
┌───────────┬───────────┬───────────┬───────────┐
│ Sector 0  │ Sector 1  │ Sector 2  │ Sector 3  │ ...
│ (512 B)   │ (512 B)   │ (512 B)   │ (512 B)   │
└───────────┴───────────┴───────────┴───────────┘

Disk Image File:
┌───────────┬───────────┬───────────┬───────────┐
│ Bytes     │ Bytes     │ Bytes     │ Bytes     │ ...
│ 0-511     │ 512-1023  │1024-1535  │1536-2047  │
└───────────┴───────────┴───────────┴───────────┘
           ↑ Exact same content
```

### Creating a Disk Image

```bash
# Create a 1.44 MB floppy image (2880 sectors × 512 bytes)
dd if=/dev/zero of=floppy.img bs=512 count=2880

# Create a 40 MB hard disk image
dd if=/dev/zero of=hdd.img bs=1M count=40

# Write bootloader to first sector
dd if=boot.bin of=floppy.img conv=notrunc bs=512 seek=0 count=1

# Write second stage to sectors 1-16
dd if=stage2.bin of=floppy.img conv=notrunc bs=512 seek=1 count=16

# Write kernel to sector 17 onward
dd if=kernel.bin of=floppy.img conv=notrunc bs=512 seek=17
```

### QEMU and Disk Images

```bash
# Run QEMU with disk image as a floppy
qemu-system-i386 -fda floppy.img

# Run QEMU with disk image as a hard disk
qemu-system-i386 -hda hdd.img

# Run with raw disk image (no specific format)
qemu-system-i386 -drive file=os.img,format=raw
```

### Examining Disk Images

```bash
# View hexdump of first sector (boot sector)
hexdump -C disk.img -n 512

# Check for boot signature (0xAA55 at offset 510-511)
hexdump -C disk.img -s 510 -n 2
# Should show: 55 aa (little-endian)

# Extract a specific sector (e.g., sector 5)
dd if=disk.img of=sector5.bin bs=512 skip=5 count=1

# Mount disk image as loop device (Linux)
sudo losetup /dev/loop0 disk.img
sudo mount /dev/loop0 /mnt
ls /mnt
sudo umount /mnt
sudo losetup -d /dev/loop0
```

### Partition Tables

Real disks have partition tables:

```
Sector 0: MBR (Master Boot Record)
┌─────────────────────────────────────────────┐
│ Bootstrap code (446 bytes)                  │ ← Stage 1 bootloader
├─────────────────────────────────────────────┤
│ Partition Entry 1 (16 bytes)                │
│ Partition Entry 2 (16 bytes)                │
│ Partition Entry 3 (16 bytes)                │
│ Partition Entry 4 (16 bytes)                │
├─────────────────────────────────────────────┤
│ Boot signature: 0xAA55 (2 bytes)            │
└─────────────────────────────────────────────┘

Partition Entry Structure (16 bytes):
Offset  Size  Description
0       1     Status (0x80 = bootable, 0x00 = non-bootable)
1       3     CHS address of first sector
4       1     Partition type (0x01=FAT12, 0x83=Linux, 0x07=NTFS, etc.)
5       3     CHS address of last sector
8       4     LBA of first sector
12      4     Number of sectors in partition
```

### CLOS Disk Layout

```
clos.img (1.44 MB floppy image):

Sector    Content                    Size
─────────────────────────────────────────────
0         Stage 1 bootloader         512 B
1-16      Stage 2 bootloader         8 KB
17+       Kernel binary              Variable
2880      End of disk                -

Creating this layout:
$ dd if=/dev/zero of=clos.img bs=512 count=2880
$ dd if=stage1.bin of=clos.img conv=notrunc bs=512 seek=0 count=1
$ dd if=stage2.bin of=clos.img conv=notrunc bs=512 seek=1 count=16
$ dd if=kernel.bin of=clos.img conv=notrunc bs=512 seek=17

conv=notrunc: Don't truncate the output file
seek=N: Skip N blocks before writing
count=N: Write N blocks
```

---

## <a name="modern-storage"></a>Modern Storage: SSDs and NVMe

### Solid State Drives (SSDs)

SSDs have no moving parts - data is stored in NAND flash memory:

```
SSD Architecture:

┌────────────────────────────────────────────────────┐
│  Host Interface (SATA/NVMe)                        │
├────────────────────────────────────────────────────┤
│  Controller (Processor + Firmware)                 │
│   • Wear leveling                                  │
│   • Garbage collection                             │
│   • Error correction (ECC)                         │
│   • Bad block management                           │
├────────────────────────────────────────────────────┤
│  DRAM Cache (Optional, 256MB-2GB)                  │
├────────────────────────────────────────────────────┤
│  NAND Flash Memory Chips                           │
│  ┌──────┬──────┬──────┬──────┬──────┬──────┐      │
│  │ Die 0│ Die 1│ Die 2│ Die 3│ Die 4│ Die 5│ ...  │
│  └──────┴──────┴──────┴──────┴──────┴──────┘      │
└────────────────────────────────────────────────────┘
```

**Key Differences from HDDs:**

1. **No seek time** - Data accessed in ~0.1 ms regardless of location
2. **Wear leveling** - Flash cells wear out after ~3,000-100,000 writes
3. **Write amplification** - Writing small amounts requires erasing large blocks
4. **TRIM command** - OS tells SSD which blocks are free

**NAND Flash Organization:**

```
Block (Erase Unit, ~1-4 MB):
┌────────────────────────────────────────┐
│ Page 0 (4KB)   - Can write individually│
│ Page 1 (4KB)                           │
│ Page 2 (4KB)                           │
│ ...                                    │
│ Page 255 (4KB)                         │
└────────────────────────────────────────┘
    ↑ Must erase entire block before rewriting

Write Process:
1. Read old block data
2. Erase entire block (sets all bits to 1)
3. Write new data with modified pages
4. This is slow! (~2-3 ms per block)

This is why SSDs use:
• Large DRAM caches
• Background garbage collection
• Wear leveling algorithms
```

### NVMe (Non-Volatile Memory Express)

NVMe is a protocol designed specifically for SSDs:

```
Old Way (SATA):
CPU → AHCI Controller → SATA Controller → SSD
     (Designed for HDDs)  (6 Gbps max)

New Way (NVMe):
CPU → PCIe → SSD
      (32 Gbps+)

Advantages:
• Up to 64,000 queues (AHCI: 1 queue)
• Up to 65,536 commands per queue (AHCI: 32)
• Low latency (no intermediate controllers)
• High bandwidth (PCIe lanes)
```

**NVMe Performance:**

```
Sequential Read:   3,500-7,000 MB/s (vs SATA SSD: 550 MB/s)
Sequential Write:  3,000-5,000 MB/s
Random Read IOPS:  500,000-1,000,000 (vs HDD: 100-200)
Latency:           10-20 microseconds
```

### Accessing Modern Storage from BIOS

**Problem:** BIOS was designed for HDDs and floppy drives!

**Solution:** UEFI (Unified Extensible Firmware Interface)

```
Legacy BIOS Boot:
1. BIOS loads first 512 bytes (MBR)
2. MBR contains bootloader
3. Bootloader loads OS

UEFI Boot:
1. UEFI reads GPT (GUID Partition Table)
2. Locates EFI System Partition (FAT32)
3. Loads .efi bootloader file
4. Bootloader is a regular PE executable
5. Bootloader loads OS

UEFI provides:
• Filesystem drivers (FAT, ext4)
• Graphics mode setup
• Network boot (PXE)
• Secure Boot
• Much more functionality than BIOS
```

---

## Summary: Key Concepts

### Physical Storage

1. **HDDs** use spinning platters with magnetic coating
2. **Tracks** are concentric circles on a platter surface
3. **Sectors** are fixed-size segments of a track (512 or 4096 bytes)
4. **Cylinders** are tracks at the same position across all platters

### Addressing Methods

1. **CHS (Cylinder-Head-Sector)**
   - Original addressing method
   - Limited to 8.4 GB
   - Used by BIOS INT 0x13h AH=0x02

2. **LBA (Logical Block Address)**
   - Linear addressing (like an array)
   - Supports up to 128 PB (48-bit LBA)
   - Used by BIOS INT 0x13h AH=0x42

### BIOS Services

1. **INT 0x13h** provides disk I/O
2. Must specify drive number (DL register)
3. Can read/write one or more sectors
4. Returns error codes in AH, carry flag

### Modern Storage

1. **SSDs** use flash memory (no moving parts)
2. **NVMe** protocol designed for SSD performance
3. **UEFI** replaces legacy BIOS
4. Boot process evolving beyond 512-byte bootloaders

---

## Practical Example: Your CLOS Bootloader

Let's trace exactly what happens when you boot CLOS:

```
1. POWER ON
   → BIOS initializes hardware

2. BIOS searches for bootable device
   → Finds clos.img (emulated floppy/hard disk)
   → Reads sector 0 (LBA 0)

3. Physical disk (if real hardware):
   → Head 0 moves to Cylinder 0
   → Waits for Sector 1 to rotate under head
   → Reads 512 bytes

   OR disk image (in QEMU):
   → Reads bytes 0-511 from clos.img file

4. BIOS loads 512 bytes to 0x7C00
   → Checks for 0xAA55 signature
   → Jumps to 0x7C00

5. Stage 1 bootloader runs
   → Uses INT 0x13h, AH=0x02 to read sectors 2-17 (LBA 1-16)
   → Physical: Head 0, Cylinder 0, Sectors 2-17
   → Loads to 0x7E00
   → Jumps to 0x7E00

6. Stage 2 bootloader runs
   → Uses INT 0x13h, AH=0x02 to read sector 18+ (LBA 17+)
   → Loads kernel to 0x10000
   → Switches to protected mode
   → Copies kernel to 0x100000
   → Jumps to kernel

7. Your OS is running!
```

---

## Additional Resources

- **ATA/ATAPI Specification**: Official SATA commands and protocols
- **UEFI Specification**: Modern firmware standard
- **SCSI Commands Reference**: Understanding storage protocols
- **Flash Memory Technology**: How NAND flash works
- **Wear Leveling Algorithms**: SSD firmware techniques

---

*Now you understand the entire stack from magnetic domains to bootloader code!*

*Every `int 0x13` is a miracle of physics, engineering, and backward compatibility.*
