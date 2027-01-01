@ECHO OFF
@REM Baut GEN.EXE V1.05 DE (Heldenerschaffung der CD-Fassung), Reihenfolge wie in Bright-Eyes src/gen_dos/build.bat.
@REM AIL.ASM ist dieselbe Datei wie fuer BLADEM.EXE und liegt in Quelle\AIL.
..\BIN\TASM.EXE /os /z POWERP20.ASM POWERP20.OBJ
..\BIN\TASM.EXE /os /z VGALIB.ASM VGALIB.OBJ
..\BIN\TASM.EXE /m /w+ /ml /iAIL AIL\AIL.ASM AIL.OBJ
..\BIN\BCC.EXE -mlarge -O -c -2 -Z CDA_CODE.C
..\BIN\TASM.EXE /os /z CDA_DATA.ASM CDA_DATA.OBJ
..\BIN\BCC.EXE -mlarge -O -c -2 -Z RANDOM.C
..\BIN\BCC.EXE -mlarge -O -c -2 -Z -IAIL -DNEWHERO GEN105DE.C
