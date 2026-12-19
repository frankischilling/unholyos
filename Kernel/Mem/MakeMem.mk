KERNEL_MEM_ASM := Kernel/Mem/MemPag.asm Kernel/Mem/MAllocFree.asm Kernel/Mem/PageTables.asm
KERNEL_MEM_SRC := $(addprefix Kernel/Mem/, \
	MemPag.UCPP MAllocFree.UCPP BlkPool.UCPP HeapCtrl.UCPP MemPhysical.UCPP PageTables.UCPP)
