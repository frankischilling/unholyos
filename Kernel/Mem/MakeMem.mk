# Changing the heap header requires a matching kernel, compiler and Adam.
HEAP_DEBUG ?= 0
ifeq ($(HEAP_DEBUG),1)
override BUILD := $(BUILD)/heap-debug
HEAP_DEBUG_FLAGS := -DUNHOLYOS_HEAP_DEBUG
HOSTCXXFLAGS += $(HEAP_DEBUG_FLAGS)
NASMFLAGS += $(HEAP_DEBUG_FLAGS)
else ifneq ($(HEAP_DEBUG),0)
$(error HEAP_DEBUG must be 0 or 1)
endif

KERNEL_MEM_ASM := $(addprefix Kernel/Mem/, \
	MemPag.asm MAllocFree.asm BlkPool.asm MemPhysical.asm PageTables.asm)
KERNEL_MEM_SRC := $(addprefix Kernel/Mem/, \
	MemPag.UCPP MAllocFree.UCPP BlkPool.UCPP HeapCtrl.UCPP MemPhysical.UCPP PageTables.UCPP)
