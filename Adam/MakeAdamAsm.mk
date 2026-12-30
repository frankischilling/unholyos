$(BUILD)/Adam/AutoComplete/%Kernel.asm.o: Adam/AutoComplete/%.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DAC_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Adam/WinMgrKernel.asm.o: Adam/WinMgr.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DWINMGR_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Adam/AMathODEKernel.asm.o: Adam/AMathODE.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DODE_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Adam/DolDoc/DocNewKernel.asm.o: Adam/DolDoc/DocNew.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DDOCNEW_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Adam/DolDoc/DocFileKernel.asm.o: Adam/DolDoc/DocFile.asm Kernel/KernelA.inc Makefile Adam/MakeAdamAsm.mk
	mkdir -p $(@D)
	$(NASM) $(NASMFLAGS) -DDOCFILE_KERNEL -g -F dwarf -f elf64 -o $@ $<

$(BUILD)/Adam/MakeAdam.asm.o: Adam/AMath.HC Adam/Training.HC Adam/AMem.HC Adam/TaskRep.HC Adam/AMathODE.HC
$(BUILD)/Adam/MakeAdam.asm.o: $(addprefix Adam/Gr/,GrTextBase.HC GrDC.HC GrMath.HC GrBitMap.HC GrPrimatives.HC GrComposites.HC)
$(BUILD)/Adam/MakeAdam.asm.o: $(addprefix Adam/Gr/,SpriteNew.HC GrSpritePlot.HC SpriteMesh.HC SpriteCode.HC SpriteSideBar.HC SpriteMain.HC)
$(BUILD)/Adam/MakeAdam.asm.o: Adam/DolDoc/DocGr.HC
$(BUILD)/Adam/Gr/GrInitA.asm.o: Adam/Gr/GrInitA.HC
$(BUILD)/Adam/Gr/GrInitB.asm.o: Adam/Gr/GrInitB.HC
$(BUILD)/Adam/Gr/GrPalette.asm.o: Adam/Gr/GrPalette.HC
$(BUILD)/Adam/Gr/SpriteBitMap.asm.o: Adam/Gr/SpriteBitMap.HC
$(BUILD)/Adam/Gr/SpriteEd.asm.o: Adam/Gr/SpriteEd.HC
$(BUILD)/Adam/AMath.asm.o $(BUILD)/Adam/Snd/SndMath.asm.o: Adam/AMath.inc
