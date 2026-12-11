// Kernel/KernelA.HH patch-table tags, including the reserved-width tags.
#assert IET_END==0 && IEF_IMM_NOT_REL==1
#assert IET_REL_I0==2 && IET_IMM_U0==3
#assert IET_REL_I8==4 && IET_IMM_U8==5
#assert IET_REL_I16==6 && IET_IMM_U16==7
#assert IET_REL_I32==8 && IET_IMM_U32==9
#assert IET_REL_I64==10 && IET_IMM_I64==11
#assert IET_REL32_EXPORT==16 && IET_IMM32_EXPORT==17
#assert IET_REL64_EXPORT==18 && IET_IMM64_EXPORT==19
#assert IET_ABS_ADDR==20 && IET_CODE_HEAP==21
#assert IET_ZEROED_CODE_HEAP==22 && IET_DATA_HEAP==23
#assert IET_ZEROED_DATA_HEAP==24 && IET_MAIN==25

U8 *BinRepProbeText="patch";

public I64 BinRepProbeTag()
{
  return IET_MAIN+IET_ABS_ADDR+IEF_IMM_NOT_REL;
}
