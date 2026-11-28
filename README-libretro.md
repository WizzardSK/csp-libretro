# Common Source Code Project as libretro cores

Takeda Toshiya's Common Source Code Project (CSP) emulates over a hundred Japanese and other computers and consoles, one emulator per machine. This branch builds each machine as a libretro core, `csp_<machine>_libretro`, from the same sources: `src/libretro` takes the place of the Windows frontend (`src/win32`), everything under `src/vm` is the project's.

Downloads: the [libretro-latest](https://github.com/WizzardSK/csp-libretro/releases/tag/libretro-latest) release (Linux x86_64 and aarch64, Windows x86_64).

## Using a core

- **ROMs** go in `system/csp/<folder>/` under the names the machine's Windows build reads them by (the table below lists every name a machine looks for; not all of them are needed, see the machine's text in `source/` of the original release).
- **Content**: floppy (`.d88`, `.d77`, `.1dd`, `.td0`, `.imd`, `.dsk`, `.fdi`, `.2d`, `.img` ...), tape (`.wav`, `.cas`, `.cmt`, `.mzt`, `.tap`, `.t77` ...), cartridge (`.rom`, `.bin` ...), hard disk, CD and bubble images, picked by the extension as the Windows build's drag and drop does. An `.m3u` lists floppies: the first goes in drive 1, the second in drive 2 when the machine has one, and RetroArch's Disc Control swaps them in drive 1. Without content the machine starts empty.
- **Input**: the keyboard as the Windows build maps it; the RetroPad is the machine's joystick (d-pad, A B X Y L R Select Start as buttons 1-8); the mouse where the machine has one.
- **Core options**: the machine's own menu (boot mode, CPU, device, sound and display types, DIP and option switches), taken from its Windows menu when the core is built; they apply at the next restart.
- **Savestates**: the project's own state files.

## Building

    make -f Makefile.libretro MACHINE=<machine> [platform=win]

`<machine>` is the name of the machine's Visual C++ project in `vc++2017/` (`smc777`, `pc8801ma`, `x1turbo` ...): the Makefile takes the sources and the machine's defines from it, and the core options from its `.rc` file. `pc6001mk2`, `pc6001mk2sr`, `pc6601` and `pc6601sr` do not build: files they need are missing from the source release.

## Machines

| core | system/csp/... | ROM files |
|---|---|---|
| csp_babbage2nd | babbage2nd | - |
| csp_bmjr | bmjr | BAS.ROM, BASIC.ROM, FONT.ROM, MON.ROM, MONITOR.ROM, PRINTER.ROM, PRT.ROM |
| csp_bubcom80 | bubcom80 | - |
| csp_bx1 | bx1 | X-7101B.ROM |
| csp_cefucom21 | cefucom21 | FONT.ROM |
| csp_colecovision | colecovision | COLECO.ROM |
| csp_crc80 | crc80 | - |
| csp_ex80bs | ex80bs | FONT.ROM, FONT1.ROM, FONT2.ROM, LV1BASIC.ROM, LV2BASIC.ROM, MON.ROM, PROM1.ROM, PROM2.ROM |
| csp_familybasic | familybasic | - |
| csp_fm16beta_i186 | fm16beta_i186 | ANK16.ROM, ANK8.ROM, CMOS.BIN, KANJI16.ROM, SUB.ROM, SUBSYS.ROM |
| csp_fm16beta_i286 | fm16beta_i286 | ANK16.ROM, ANK8.ROM, CMOS.BIN, KANJI16.ROM, SUB.ROM, SUBSYS.ROM |
| csp_fm16pi | fm16pi | - |
| csp_fm7 | fm7 | - |
| csp_fm77 | fm77 | - |
| csp_fm77av | fm77av | - |
| csp_fm77av40 | fm77av40 | - |
| csp_fm77av40ex | fm77av40ex | - |
| csp_fm77l4 | fm77l4 | - |
| csp_fm8 | fm8 | - |
| csp_fmr30_i286 | fmr30_i286 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM, RTC.BIN |
| csp_fmr30_i86 | fmr30_i86 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM, RTC.BIN |
| csp_fmr50_i286 | fmr50_i286 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM |
| csp_fmr50_i386 | fmr50_i386 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM |
| csp_fmr50_i486 | fmr50_i486 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM |
| csp_fmr60 | fmr60 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM |
| csp_fmr70 | fmr70 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM |
| csp_fmr80 | fmr80 | ANK16.ROM, ANK24.ROM, ANK8.ROM, CMOS.BIN, IPL.ROM, KANJI16.ROM, KANJI24.ROM |
| csp_fp1100 | fp1100 | BASIC.ROM, ROMPACK.ROM, SUB1.ROM, SUB2.ROM, SUB3.ROM |
| csp_fp200 | fp200 | FONT.ROM, RAM.BIN |
| csp_fsa1 | fsa1 | BASIC.ROM, DISK.ROM, EXT.ROM, FMBIOS.ROM, KANJI.ROM, MSX2J.ROM, MSX2JEXT.ROM, MSX2P.ROM, MSXDOS2.ROM, MSXJ.ROM, PX7EXT.ROM |
| csp_fx9000p | fx9000p | - |
| csp_gamegear | gamegear | COLECO.ROM, SMS.ROM |
| csp_hc20 | hc20 | BACKUP.BIN, BASIC.ROM, DRAM.BIN, EXT.ROM |
| csp_hc40 | hc40 | BASIC.ROM, DRAM.BIN, EXT.ROM, EXTRAM.BIN, SYS.ROM, UTIL.ROM |
| csp_hc80 | hc80 | BASIC.ROM, DRAM.BIN, EXT.ROM, EXTRAM.BIN, FONT.ROM, INTRAM.BIN, SYS.ROM, UTIL.ROM, VRAM.BIN |
| csp_hux883 | hux883 | BASIC.ROM, USER.ROM |
| csp_hx20 | hx20 | BASIC.ROM, DISK.ROM, EXT.ROM, FMBIOS.ROM, KANJI.ROM, MSX2J.ROM, MSX2JEXT.ROM, MSX2P.ROM, MSXDOS2.ROM, MSXJ.ROM, PX7EXT.ROM |
| csp_j3100gt | j3100gt | BACKUP.BIN, EMS.BIN, FONT.ROM, IPL.ROM, KANJI.ROM |
| csp_j3100sl | j3100sl | BACKUP.BIN, EMS.BIN, FONT.ROM, IPL.ROM, KANJI.ROM |
| csp_jr100 | jr100 | BASIC.ROM, JR100.ROM |
| csp_jr800 | jr800 | - |
| csp_jx | jx | - |
| csp_m23 | m23 | - |
| csp_m5 | m5 | - |
| csp_m68 | m68 | - |
| csp_map1010 | map1010 | BASIC.ROM, FONT.ROM |
| csp_mastersystem | mastersystem | COLECO.ROM, SMS.ROM |
| csp_micom_mahjong | micom_mahjong | - |
| csp_mp85 | mp85 | - |
| csp_msx1 | msx1 | BASIC.ROM, DISK.ROM, EXT.ROM, FMBIOS.ROM, KANJI.ROM, MSX2J.ROM, MSX2JEXT.ROM, MSX2P.ROM, MSXDOS2.ROM, MSXJ.ROM, PX7EXT.ROM |
| csp_msx2 | msx2 | BASIC.ROM, DISK.ROM, EXT.ROM, FMBIOS.ROM, KANJI.ROM, MSX2J.ROM, MSX2JEXT.ROM, MSX2P.ROM, MSXDOS2.ROM, MSXJ.ROM, PX7EXT.ROM |
| csp_msx2p | msx2p | BASIC.ROM, DISK.ROM, EXT.ROM, FMBIOS.ROM, KANJI.ROM, MSX2J.ROM, MSX2JEXT.ROM, MSX2P.ROM, MSXDOS2.ROM, MSXJ.ROM, PX7EXT.ROM |
| csp_multi8 | multi8 | BASIC.ROM, FDC.ROM, FONT.ROM, KANJI.ROM |
| csp_mycomz80a | mycomz80a | BASIC.ROM, BIOS.ROM, FONT.ROM |
| csp_mz1200 | mz1200 | EXT.ROM, FONT.ROM, IPL.ROM, MZ-80AFI.ROM, MZ-80FIO.ROM |
| csp_mz1500 | mz1500 | CMOS.BIN, EMM.BIN, EMM.ROM, FONT.ROM, FONT80.ROM, MZ-1E05.ROM, MZ-1E14.ROM, MZ-1R12.ROM, MZ-1R23.ROM, MZ-1R24.ROM, SFD-700.ROM |
| csp_mz2200 | mz2200 | CMOS.BIN, DICT.ROM, EMM.BIN, EMM.ROM, FONT.ROM, FONT80.ROM, IPL.ROM, KANJI.ROM, MZ-1E05.ROM, MZ-1E14.ROM, MZ-1E18.ROM, MZ-1E30.ROM, MZ-1E32.ROM, MZ-1M01.ROM, MZ-1R08.ROM, MZ-1R12.BIN, MZ-1R12.ROM, MZ-1R13_DIC.ROM, MZ-1R13_KAN.ROM, MZ-1R23.ROM, MZ-1R24.ROM, PHONE.ROM, SFD-700.ROM |
| csp_mz2500 | mz2500 | DICT.ROM, EMM.BIN, EMM.ROM, FONT.ROM, IPL.ROM, KANJI.ROM, MZ-1E18.ROM, MZ-1E30.ROM, MZ-1E32.ROM, MZ-1M01.ROM, MZ-1R08.ROM, MZ-1R12.BIN, MZ-1R13_DIC.ROM, MZ-1R13_KAN.ROM, PHONE.ROM |
| csp_mz2800 | mz2800 | DICT.ROM, IPL.ROM, KANJI.ROM |
| csp_mz3500 | mz3500 | BASIC.ROM, EXT.ROM, FONT.ROM, IPL.ROM, KANJI.ROM, MB83256-019.ROM, MB83256-020.ROM, MB83256-021.ROM, MB83256-022.ROM |
| csp_mz5500 | mz5500 | DICT.ROM, DICT2.ROM, IPL.ROM, KANJI.ROM |
| csp_mz6500 | mz6500 | DICT.ROM, DICT2.ROM, IPL.ROM, KANJI.ROM |
| csp_mz6550 | mz6550 | DICT.ROM, DICT2.ROM, IPL.ROM, KANJI.ROM |
| csp_mz700 | mz700 | CMOS.BIN, EMM.BIN, EMM.ROM, FONT.ROM, FONT80.ROM, MZ-1E05.ROM, MZ-1E14.ROM, MZ-1R12.ROM, MZ-1R23.ROM, MZ-1R24.ROM, SFD-700.ROM |
| csp_mz700pal | mz700pal | CMOS.BIN, EMM.BIN, EMM.ROM, FONT.ROM, FONT80.ROM, MZ-1E05.ROM, MZ-1E14.ROM, MZ-1R12.ROM, MZ-1R23.ROM, MZ-1R24.ROM, SFD-700.ROM |
| csp_mz800 | mz800 | CMOS.BIN, EMM.BIN, EMM.ROM, FONT.ROM, FONT80.ROM, MZ-1E05.ROM, MZ-1E14.ROM, MZ-1R12.ROM, MZ-1R23.ROM, MZ-1R24.ROM, SFD-700.ROM |
| csp_mz80a | mz80a | EXT.ROM, FONT.ROM, IPL.ROM, MZ-80AFI.ROM, MZ-80FIO.ROM |
| csp_mz80b | mz80b | DICT.ROM, EMM.BIN, EMM.ROM, FONT.ROM, IPL.ROM, KANJI.ROM, MZ-1E18.ROM, MZ-1E30.ROM, MZ-1E32.ROM, MZ-1M01.ROM, MZ-1R08.ROM, MZ-1R12.BIN, MZ-1R13_DIC.ROM, MZ-1R13_KAN.ROM, PHONE.ROM |
| csp_mz80k | mz80k | EXT.ROM, FONT.ROM, IPL.ROM, MZ-80AFI.ROM, MZ-80FIO.ROM |
| csp_n5200 | n5200 | IPL.ROM, TVRAM.BIN |
| csp_pasopia | pasopia | FONT.ROM, KANJI.ROM, OABASIC.ROM, PASCAL.ROM, TBASIC.ROM, TBASIC10.ROM, TBASIC11.ROM |
| csp_pasopia7 | pasopia7 | BASIC.ROM, BIOS.ROM, FONT.ROM, KANJI.ROM |
| csp_pasopia7lcd | pasopia7lcd | BASIC.ROM, BIOS.ROM, FONT.ROM, KANJI.ROM |
| csp_pc100 | pc100 | KANJI.ROM |
| csp_pc2001 | pc2001 | - |
| csp_pc6001 | pc6001 | DISK.ROM |
| csp_pc8001 | pc8001 | 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, E8.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc8001mk2 | pc8001mk2 | 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, E8.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc8001mk2sr | pc8001mk2sr | 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, E8.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc8201 | pc8201 | EXT.ROM, IPL.ROM, RAM.BIN |
| csp_pc8201a | pc8201a | EXT.ROM, IPL.ROM, RAM.BIN |
| csp_pc8801 | pc8801 | 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, E8.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc8801ma | pc8801ma | 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, E8.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc8801mk2 | pc8801mk2 | 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, E8.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc9801 | pc9801 | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc9801e | pc9801e | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc9801ra | pc9801ra | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc9801u | pc9801u | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc9801vf | pc9801vf | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc9801vm | pc9801vm | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc9801vx | pc9801vx | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc98do | pc98do | 2DDIF.ROM, 2HDIF.ROM, 80SRCG.ROM, 80SR_4TH.ROM, CDBIOS.ROM, DISK.ROM, E8.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, HIRAFONT.ROM, JISYO.ROM, KANJI1.ROM, KANJI2.ROM, KANJI80R.ROM, MEMORYSW.BIN, N80.ROM, N80SR.ROM, N80_1.ROM, N80_2.ROM, N80_3.ROM, N88.ROM, N88_0.ROM, N88_1.ROM, N88_2.ROM, N88_3.ROM, PC-8801-16_I86.ROM, PC-8801-16_Z80.ROM, PC88.ROM |
| csp_pc98ha | pc98ha | 2DDIF.ROM, 2HDIF.ROM, BACKUP.BIN, DICT.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, IPL.ROM, KANJI.ROM, MEMCARD.BIN, MEMORYSW.BIN, PC88.ROM, RAMDRV.BIN, ROMDRV.ROM |
| csp_pc98lt | pc98lt | 2DDIF.ROM, 2HDIF.ROM, BACKUP.BIN, DICT.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, IPL.ROM, KANJI.ROM, MEMCARD.BIN, MEMORYSW.BIN, PC88.ROM, RAMDRV.BIN, ROMDRV.ROM |
| csp_pc98rl | pc98rl | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc98xa | pc98xa | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pc98xl | pc98xl | 2DDIF.ROM, 2HDIF.ROM, DISK.ROM, FONT.ROM, FONT16.ROM, FONT24.ROM, MEMORYSW.BIN, PC88.ROM |
| csp_pcengine | pcengine | BACKUP.BIN |
| csp_phc20 | phc20 | BASIC.ROM, FONT.ROM |
| csp_phc25 | phc25 | BASIC.ROM, FONT.ROM |
| csp_pv1000 | pv1000 | - |
| csp_pv2000 | pv2000 | - |
| csp_px7 | px7 | BASIC.ROM, DISK.ROM, EXT.ROM, FMBIOS.ROM, KANJI.ROM, MSX2J.ROM, MSX2JEXT.ROM, MSX2P.ROM, MSXDOS2.ROM, MSXJ.ROM, PX7EXT.ROM |
| csp_pyuta | pyuta | BASIC.ROM, IPL.ROM |
| csp_qc10 | qc10 | CMOS.BIN, FONT.ROM, IPL.ROM, MFONT.ROM |
| csp_qc10cms | qc10cms | CMOS.BIN, FONT.ROM, IPL.ROM, MFONT.ROM |
| csp_rx78 | rx78 | IPL.ROM |
| csp_sc3000 | sc3000 | SF7000.ROM |
| csp_scv | scv | BIOS.ROM |
| csp_smb80te | smb80te | MON.ROM, USER.ROM |
| csp_smc70 | smc70 | BASICROM.DAT, KANJIROM.DAT, SMC70ROM.DAT, SMC70ROMA.DAT, SMC70ROMB.DAT, SMC777ROM.DAT, SMCROM.DAT |
| csp_smc777 | smc777 | BASICROM.DAT, KANJIROM.DAT, SMC70ROM.DAT, SMC70ROMA.DAT, SMC70ROMB.DAT, SMC777ROM.DAT, SMCROM.DAT |
| csp_svi3x8 | svi3x8 | SVI318.ROM, SVI328.ROM, SVI328a.ROM |
| csp_t250 | t250 | BOOT.ROM |
| csp_tk80bs | tk80bs | BSMON.ROM, EXT.ROM, FONT.ROM, LV1BASIC.ROM, LV2BASIC.ROM, TK80.ROM |
| csp_tk85 | tk85 | BSMON.ROM, EXT.ROM, FONT.ROM, LV1BASIC.ROM, LV2BASIC.ROM, TK80.ROM |
| csp_trnjr | trnjr | - |
| csp_tvboy | tvboy | - |
| csp_x07 | x07 | FONT.ROM |
| csp_x1 | x1 | ANK16.ROM, ANK8.ROM, CZ8RB.ROM, EMM.BIN, EMM.ROM, IPL.ROM, KANJI.ROM |
| csp_x1turbo | x1turbo | ANK16.ROM, ANK8.ROM, CZ8RB.ROM, EMM.BIN, EMM.ROM, IPL.ROM, KANJI.ROM |
| csp_x1turboz | x1turboz | ANK16.ROM, ANK8.ROM, CZ8RB.ROM, EMM.BIN, EMM.ROM, IPL.ROM, KANJI.ROM |
| csp_x1twin | x1twin | ANK16.ROM, ANK8.ROM, BACKUP.BIN, CZ8RB.ROM, EMM.BIN, EMM.ROM, IPL.ROM, KANJI.ROM |
| csp_yalky | yalky | FONT.ROM |
| csp_yis | yis | FONT.ROM |
| csp_ys6464a | ys6464a | - |
| csp_z80tvgame_i8255 | z80tvgame_i8255 | - |
| csp_z80tvgame_z80pio | z80tvgame_z80pio | - |
