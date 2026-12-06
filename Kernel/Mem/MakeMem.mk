KERNEL_MEM_ASM := Kernel/Mem/MAllocFree.asm Kernel/Mem/PageTables.asm
KERNEL_MEM_SRC := $(addprefix Kernel/Mem/, \
	MemPag.cpp MAllocFree.cpp BlkPool.cpp HeapCtrl.cpp MemPhysical.cpp PageTables.cpp)
