; CKCfgBoot in KCfgBoot.UHPP. The first device stays at byte 200.
%define KCFG_MOUNT_COUNT 26
%define KCFG_MOUNT_BYTES 2048
%define KCFG_BOOT_BYTES (200+32*KCFG_MOUNT_COUNT+KCFG_MOUNT_BYTES)

; Host bootstrap configuration for the kernel.  The defaults follow
; STD_DISTRO_DVD_CFG and retain the current primary IDE disk discovery.
; -1 disables the corresponding initialization; 0..255 selects a byte.
%ifndef KCFG_MEM_INIT
%define KCFG_MEM_INIT -1
%endif
%ifndef KCFG_HEAP_INIT
%define KCFG_HEAP_INIT -1
%endif
%ifndef KCFG_VAR_INIT
%define KCFG_VAR_INIT -1
%endif
%ifndef KCFG_STAFF_MODE
%define KCFG_STAFF_MODE 0
%endif
%ifndef KCFG_NO_MP
%define KCFG_NO_MP 0
%endif
%ifndef KCFG_DONT_PROBE
%define KCFG_DONT_PROBE 0
%endif
%ifndef KCFG_TEXT_MODE
%define KCFG_TEXT_MODE 0
%endif
%ifndef KCFG_BOOT_DRV_LET
%define KCFG_BOOT_DRV_LET 'T'
%endif
%ifndef KCFG_BOOT_DVD_BASE0
%define KCFG_BOOT_DVD_BASE0 0
%endif
%ifndef KCFG_BOOT_DVD_BASE1
%define KCFG_BOOT_DVD_BASE1 0
%endif
%ifndef KCFG_BOOT_DVD_UNIT
%define KCFG_BOOT_DVD_UNIT 0
%endif
%ifndef KCFG_BOOT_HD_BASE0
%define KCFG_BOOT_HD_BASE0 0x1F0
%endif
%ifndef KCFG_BOOT_HD_BASE1
%define KCFG_BOOT_HD_BASE1 0x3F4
%endif
%ifndef KCFG_BOOT_HD_UNIT
%define KCFG_BOOT_HD_UNIT 0
%endif
%ifndef KCFG_BOOT_HD_PRT_NUM
%define KCFG_BOOT_HD_PRT_NUM -1
%endif
%ifndef KCFG_AHCI_BOOT_LBA
%define KCFG_AHCI_BOOT_LBA 0
%endif
%ifndef KCFG_HOME_DIR
%define KCFG_HOME_DIR "::/Home"
%endif
%ifndef KCFG_FIRST_HD_DRV_LET
%define KCFG_FIRST_HD_DRV_LET 'C'
%endif
%ifndef KCFG_FIRST_DVD_DRV_LET
%define KCFG_FIRST_DVD_DRV_LET 'T'
%endif
%ifndef KCFG_MOUNT_IDE_AUTO
%define KCFG_MOUNT_IDE_AUTO 0
%endif
%ifndef KCFG_MOUNT_PRIMARY_HD
%define KCFG_MOUNT_PRIMARY_HD 1
%endif
%ifndef KCFG_CACHE_MIN
%define KCFG_CACHE_MIN 0x80000
%endif
%ifndef KCFG_CACHE_MAX
%define KCFG_CACHE_MAX 0x8000000
%endif
%ifndef KCFG_CACHE_LIMIT
%define KCFG_CACHE_LIMIT 0x80000000
%endif

%if KCFG_MEM_INIT < -1 || KCFG_MEM_INIT > 255 || KCFG_HEAP_INIT < -1 || KCFG_HEAP_INIT > 255 || KCFG_VAR_INIT < -1 || KCFG_VAR_INIT > 255
%error Kernel initialization values must be -1 or 0..255
%endif
%if KCFG_STAFF_MODE < 0 || KCFG_STAFF_MODE > 1 || KCFG_NO_MP < 0 || KCFG_NO_MP > 1 || KCFG_TEXT_MODE < 0 || KCFG_TEXT_MODE > 1 || KCFG_MOUNT_PRIMARY_HD < 0 || KCFG_MOUNT_PRIMARY_HD > 1 || KCFG_MOUNT_IDE_AUTO < 0 || KCFG_MOUNT_IDE_AUTO > 1
%error Kernel configuration switches must be 0 or 1
%endif
%if KCFG_DONT_PROBE < 0 || KCFG_DONT_PROBE > 1
%error KCFG_DONT_PROBE must be 0 or 1
%endif
%if (KCFG_BOOT_DRV_LET < 'C' || KCFG_BOOT_DRV_LET > 'L') && (KCFG_BOOT_DRV_LET < 'T' || KCFG_BOOT_DRV_LET > 'Z')
%error Invalid boot drive letter
%endif
%if KCFG_FIRST_DVD_DRV_LET < 'T' || KCFG_FIRST_DVD_DRV_LET > 'Z' || KCFG_FIRST_HD_DRV_LET < 'C' || KCFG_FIRST_HD_DRV_LET > 'L'
%error Invalid DVD or ATA drive letter
%endif
%if KCFG_BOOT_DVD_BASE0 < 0 || KCFG_BOOT_DVD_BASE0 > 0xFFF8 || KCFG_BOOT_DVD_BASE1 < 0 || KCFG_BOOT_DVD_BASE1 > 0xFFFF || KCFG_BOOT_DVD_UNIT < 0 || KCFG_BOOT_DVD_UNIT > 1
%error Invalid configured DVD ports or unit
%endif
%if !KCFG_BOOT_DVD_BASE0 && (KCFG_BOOT_DVD_BASE1 || KCFG_BOOT_DVD_UNIT)
%error A configured DVD control port or unit requires a command port
%endif
%if KCFG_BOOT_HD_BASE0 < 1 || KCFG_BOOT_HD_BASE0 > 0xFFF8 || KCFG_BOOT_HD_BASE1 < 1 || KCFG_BOOT_HD_BASE1 > 0xFFFD || KCFG_BOOT_HD_UNIT < 0 || KCFG_BOOT_HD_UNIT > 1 || KCFG_BOOT_HD_PRT_NUM < -1
%error Invalid configured ATA ports, unit or partition
%endif
%if KCFG_AHCI_BOOT_LBA && (KCFG_AHCI_BOOT_LBA < 2048 || KCFG_AHCI_BOOT_LBA > 0xFFFFFFFF || KCFG_MOUNT_IDE_AUTO || KCFG_BOOT_DRV_LET != KCFG_FIRST_HD_DRV_LET)
%error AHCI boot needs an MBR start sector, the first disk letter and IDE auto-mount disabled
%endif
%if KCFG_CACHE_MIN < 0 || KCFG_CACHE_MAX < KCFG_CACHE_MIN || KCFG_CACHE_MAX > 0x7FFFFFFF || KCFG_CACHE_LIMIT < 1 || KCFG_CACHE_LIMIT > 0x7FFFFFFFFFFFFFFF
%error Invalid disk cache scaling range
%endif

%macro KCFG_INIT_BYTE 3
%if %3 < 0
%1: DB 0
%2: DB 0
%else
%1: DB 1
%2: DB %3
%endif
%endmacro
