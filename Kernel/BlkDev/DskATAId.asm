%include "Kernel/KernelA.inc"
HC_KERNEL_FRAMES EXTERN

GLOBAL BootDVDProbeHC,BootDVDProbeAllHC,ATARepEntryHC,ATARepExitAllApplicationsHC
GLOBAL ATARepHC,ATARepFindHC,ATAIDDrvsHC
GLOBAL ATAMountHC,MountIDEAutoHC
EXTERN BootDVDProbe,BootDVDProbeAll,ATARepEntry,ATARepExitAllApplications
EXTERN ATARepCpp,ATARepFindCpp,ATAIDDrvsCpp
EXTERN ATAMountCpp,MountIDEAutoCpp

SECTION .text
BITS 64
HOLYC_CPP BootDVDProbeHC,BootDVDProbe,1,1
HOLYC_CPP BootDVDProbeAllHC,BootDVDProbeAll,1,1
HOLYC_CPP ATARepEntryHC,ATARepEntry,6
HOLYC_CPP ATARepExitAllApplicationsHC,ATARepExitAllApplications,0,1
HOLYC_CPP ATARepHC,ATARepCpp,3
HOLYC_CPP ATARepFindHC,ATARepFindCpp,2
HOLYC_CPP ATAIDDrvsHC,ATAIDDrvsCpp,3
HOLYC_COMMAND ATAMountHC,ATAMountCpp,5
HOLYC_CPP MountIDEAutoHC,MountIDEAutoCpp,0

SECTION .note.GNU-stack noalloc noexec nowrite progbits
