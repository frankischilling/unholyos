$(WINMGR_KERNEL_OBJ): Adam/WinMgr.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DWINMGR_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(ODE_KERNEL_OBJ): Adam/AMathODE.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DODE_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Adam/AMath.asm.o $(BUILD)/Adam/Snd/SndMath.asm.o: Adam/AMath.inc
