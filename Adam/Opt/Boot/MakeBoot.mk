KERNEL_BOOT_SRC := $(addprefix Adam/Opt/Boot/,DskISORedSeaImage.UCPP)
COMPILER_BOOT_ASM := $(addprefix Adam/Opt/Boot/,BootRAM.asm DskISORedSea.asm DskISO9660.asm BootDVDIns.asm BootHDIns.asm BootHDInsCmd.asm BootMHDIns.asm MakeBoot.asm)
COMPILER_BOOT_SRC := $(addprefix Adam/Opt/Boot/,BootRAM.UCPP DskISORedSea.UCPP DskISO9660.UCPP BootDVDIns.UCPP BootHDIns.UCPP BootHDInsCmd.UCPP BootMHDIns.UCPP MakeBoot.UCPP)
HDD_BOOT_SOURCES := $(addprefix Adam/Opt/Boot/,BootMHD.asm BootMHD2.asm BootHD.asm)
