# GENCPM.DAT

## System Configuration
GENCPM3 always reads the fixed file `gencpm.dat`. The build copies the
configuration selected for the variant into that file before each run:

- [gen128.dat](gen128.dat) — standard 128 KB Z80-MBC2, drive M: is a normal
  SD virtual disk. Uses the entire 128 K RAM (4 x 32 K, 1 common and 3 banks),
  [-> log](gen128.log).
- [gen512.dat](gen512.dat) — 512 KB (or 256 KB) hardware modification, drive
  M: is the 288 KB RAM disk in Os banks 6..14. Uses 7 x 32 K RAM (1 common and
  6 banks 0x00..0x05), [-> log](gen512.log); banks 0x06..0x0E stay free.

Both build systems copy the selected banked BIOS to the fixed name
`bnkbios3.spr` before starting GENCPM3, which always reads that name.

### Selecting the variant

Linux (need CP/M3 emulator zxcpm in the path):

    make ZXCPM=zxcpm cpmx128
    make ZXCPM=zxcpm cpmx512

CP/M (using MAKE.COM):

    MAKE CPMX512
    MAKE CPMX128

Both builds write `cpmx512.sys` / `cpmx128.sys` respectively;
install the matching image as `CPMX.SYS` on drive A:.
`gencpm.dat` is a generated scratch file, not a configuration source.

##  Buffer Size Calculation

### Directory Buffers (NDIRRECx)
Directory bufers are created in BANK0 only!

#### Purpose
Cache directory entries (file names, attributes) to speed up
directory operations (DIR, file searches).

#### Memory Usage

    (NDIRRECx * 2 + 1) B0 pages (256 B)

#### When to Increase
Systems with frequent directory traversal or many small files
benefit from larger directory buffers.

#### Tradeoff
Directory buffers consume limited pages in BANK0.


### Data Buffers (NDTARECx)
Data buffers can be created in other banks (N=2..MAXBANK) too,
but depending on their size, they also use different numbers of
B0 pages (not documented, calculation not yet entirely clear).

#### Purpose
Cache file data to reduce physical disk reads/writes during file access.

#### Memory Usage

    NDTARECx * 2             BN pages (256 B)
    NDTARECx <= 0x08: -> + 0 B0 pages
    NDTARECx < ~0x18: -> + 1 B0 pages
    NDTARECx < ~0x30: -> + 2 B0 pages
    NDTARECx < ~0x40: -> + 3 B0 pages
    ...
    NDTARECx > ~0x80: -> + 8 B0 pages

#### When to Increase
Systems handling large files or performing intensive read/write
operations (e.g., databases, compilers) require more data buffers.

#### Tradeoff
Big data buffers consume also pages in BANK0 needed for dir buffer.

