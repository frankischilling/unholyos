I64 MemoryLabelProbe()
{
  U16 *m01=MEM_E801;
  CMemE820 *m20=MEM_E820;
  U64 pml2=*MEM_PML2(U64 *),pml3=*MEM_PML3(U64 *),pml4=*MEM_PML4(U64 *);
  U64 n2=*MEM_2MEG_NUM(U64 *),n3=*MEM_1GIG_NUM(U64 *),n4=*MEM_512GIG_NUM(U64 *);
  I64 i,res=0;

  if (MEM_E820-MEM_E801==4 && m01[0]==15*1024 && m01[1]) res|=1;
  if (sizeof(CMemE820)==20 && (&m20->len)(U8 *)-m20(U8 *)==8 &&
      &m20->type-m20(U8 *)==16 && &m20->pad[0]-m20(U8 *)==17) res|=2;
  for (i=0;i<48 && m20[i].type;i++) {
    if (m20[i].len<=0) break;
  }
  if (i>1 && i<48 && !m20[i].type && !m20[0].base && m20[0].type==1) res|=4;
  if (MEM_PML3-MEM_PML2==8 && MEM_PML4-MEM_PML3==8 &&
      MEM_1GIG_NUM-MEM_2MEG_NUM==8 && MEM_512GIG_NUM-MEM_1GIG_NUM==8) res|=8;
  if (pml2 && !(pml2&0xFFF) && n2 && n3==(n2+511)/512 && n4==(n3+511)/512 &&
      pml3-pml2==n3*4096 && pml4-pml3==((n3+511)&~511)*8) res|=0x10;
  return res;
}

"Memory label ABI %X DONE\n",MemoryLabelProbe;
