U32i class CWideScalar {U16i lo,hi; I64i tail;}
      width_wide,width_wide_init[2]={0x11223344,0x55667788};
U8i class CTinyScalar {U16i lo,hi;}
      width_tiny,width_tiny_init[2]={0xAB,0xCD};
U32i union CSparseScalar {U8i one;}
      width_sparse[8],width_sparse_init[2]={0x12345678,0x90ABCDEF};

public I64i ClassScalarWidths()
{
  I64i result=0;
  U32i *wide_raw=&width_wide_init[0];
  U16i *tiny_raw=&width_tiny_init[0];
  width_wide.tail=0x123456789A;
  width_wide=0x1234ABCD;
  width_tiny=0xFE;
  width_tiny.hi=0x4321;
  width_sparse[0]=0x12345678;
  if (sizeof(CWideScalar)==12 && width_wide==0x1234ABCD &&
      width_wide.lo==0xABCD && width_wide.hi==0x1234 &&
      width_wide.tail==0x123456789A)
    result|=1;
  if (sizeof(CTinyScalar)==4 && width_tiny==0xFE && width_tiny.hi==0x4321)
    result|=2;
  if (sizeof(CSparseScalar)==1 && width_sparse[0]==0x12345678 &&
      width_sparse[1].one==0x56)
    result|=4;
  if (wide_raw[0]==0x11223344 && wide_raw[1]==0x55667788)
    result|=8;
  if (tiny_raw[0]==0xCDAB)
    result|=16;
  if (width_sparse_init[0].one==0x78 && width_sparse_init[1].one==0x56)
    result|=32;
  return result;
}

#ifjit
"Class scalar widths %X DONE\n",ClassScalarWidths;
#endif
