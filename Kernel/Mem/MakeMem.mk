KERNEL_MEM_ASM := $(addprefix Kernel/Mem/, \
	MemPag.asm MAllocFree.asm BlkPool.asm MemPhysical.asm PageTables.asm)
KERNEL_MEM_SRC := $(addprefix Kernel/Mem/, \
	MemPag.UCPP MAllocFree.UCPP BlkPool.UCPP HeapCtrl.UCPP MemPhysical.UCPP PageTables.UCPP)
