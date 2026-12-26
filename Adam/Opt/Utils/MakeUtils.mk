ADAM_UTILS := $(addprefix Adam/Opt/Utils/,Diff FileBMP Find FindWiz HeapLog LineRep LinkChk MemRep \
              Merge Profiler StrUtils DocUtils ToDolDoc ToTXT TOS)
COMPILER_UTILS_ASM := $(addsuffix .asm,$(ADAM_UTILS))
COMPILER_UTILS_SRC := $(addsuffix .UCPP,$(ADAM_UTILS)) Adam/Opt/Utils/MakeUtils.UCPP
