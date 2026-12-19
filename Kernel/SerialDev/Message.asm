%include "Kernel/KernelA.inc"

; HolyC entry points for Terry A. Davis's Kernel/SerialDev/Message.HC.
SECTION .text
BITS 64
HC_KERNEL_FRAMES EXTERN

GLOBAL InputFilterTaskHC
EXTERN InputFilterTaskCpp
HOLYC_CPP InputFilterTaskHC,InputFilterTaskCpp,0
GLOBAL ScanMsgHC
EXTERN ScanMsgCpp
HOLYC_CPP ScanMsgHC,ScanMsgCpp,4
GLOBAL FlushMsgsHC
EXTERN FlushMsgsCpp
HOLYC_CPP FlushMsgsHC,FlushMsgsCpp,1
GLOBAL GetMsgHC
EXTERN GetMsgCpp
HOLYC_CPP GetMsgHC,GetMsgCpp,4
GLOBAL ScanCharHC
EXTERN ScanCharCpp
HOLYC_CPP ScanCharHC,ScanCharCpp,0
GLOBAL ScanKeyHC
EXTERN ScanKeyCpp
HOLYC_CPP ScanKeyHC,ScanKeyCpp,3
GLOBAL GetKeyHC
EXTERN GetKeyCpp
HOLYC_CPP GetKeyHC,GetKeyCpp,3
GLOBAL GetCharHC
EXTERN GetCharCpp
HOLYC_CPP GetCharHC,GetCharCpp,3
GLOBAL GetStrHC
EXTERN GetStrCpp
HOLYC_CPP GetStrHC,GetStrCpp,3
GLOBAL GetSHC
EXTERN GetSCpp
HOLYC_CPP GetSHC,GetSCpp,3

SECTION .note.GNU-stack noalloc noexec nowrite progbits
