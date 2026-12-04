Bool AdamGrAsmSources()
{
  U8 *name="GrUpdateLine64\0GrUpdateLine64FlushCache\0DCBlotColor4\0"
           "IsPixCovered0\0GrRopEquU8NoClipping\0";
  CHashFun *fun;
  for (;*name;name+=StrLen(name)+1) {
    fun=HashFind(name,Fs->hash_table,HTT_FUN);
    if (!fun || !fun->src_link || !StrMatch("/Adam/Gr/GrAsm.HC",fun->src_link))
      return FALSE;
  }
  return TRUE;
}

I64 AdamGrAsmLines()
{
  U64 src[2],dst[2],cache[2],*s,*d;
  U8 *c,*cache_base=cache;
  I64 res=0;
  src[0]=0x0123456789ABCDEF;
  src[1]=0x8080808080808080;
  cache[0]=0;
  cache[1]=src[1];
  dst[0]=dst[1]=0xAABB;
  s=src;d=dst;c=cache_base;
  GrUpdateLine64(&d,&s,2,&c);
  if (dst[0]==0x80C4A2E691D5B3F7 && dst[1]==0xAABB && cache[0]==src[0] &&
      cache[1]==src[1] && s==src+2 && d==dst+2 && c==cache_base+16)
    res|=2;
  dst[0]=0;
  s=src;d=dst;c=cache_base;
  GrUpdateLine64FlushCache(&d,&s,2,&c);
  if (dst[0]==0x80C4A2E691D5B3F7 && dst[1]==0x0101010101010101 &&
      cache[0]==src[0] && cache[1]==src[1] &&
      s==src+2 && d==dst+2 && c==cache_base+16)
    res|=4;
  return res;
}

Bool AdamGrAsmPlanes()
{
  I64 src[2],cache[2];
  U8 dst[8];
  src[0]=0x0804020108040201;
  src[1]=0x0F0F0F0F0F0F0F0F;
  cache[0]=0;
  cache[1]=src[1];
  MemSet(dst,0xAA,8);
  DCBlotColor4(dst,src,cache,2);
  return dst[0]==0x11 && dst[2]==0x22 && dst[4]==0x44 && dst[6]==0x88 &&
      dst[1]==0xAA && dst[3]==0xAA && dst[5]==0xAA && dst[7]==0xAA &&
      cache[0]==src[0] && cache[1]==src[1];
}

Bool AdamGrAsmCoverage()
{
  CTask *task=CAlloc(sizeof(CTask));
  U16 *z=gr.win_z_buf+2*TEXT_COLS+1,saved;
  I64 flags=GetRFlags;
  Bool covered,equal,above;
  CLI
  saved=*z;
  *z=0x8000;
  task->win_z_num=0x7FFF;
  covered=IsPixCovered0(task,15,23);
  task->win_z_num=0x8000;
  equal=IsPixCovered0(task,15,23);
  task->win_z_num=0x8001;
  above=IsPixCovered0(task,15,23);
  *z=saved;
  SetRFlags(flags);
  Free(task);
  return covered && !equal && !above;
}

Bool AdamGrAsmGlyph()
{
  U8 dst[96],want;
  U64 glyph=text.font['A'];
  I64 x,y;
  MemSet(dst,0x98,96);
  GrRopEquU8NoClipping(0xCD41|ATTRF_UNDERLINE,dst,12);
  glyph|=0xFF00000000000000;
  for (y=0;y<8;y++)
    for (x=0;x<12;x++) {
      want=0x98;
      if (x<8 && (glyph>>(y*8+x))&1) want=0xCD;
      if (dst[y*12+x]!=want) return FALSE;
    }
  return TRUE;
}

"Adam graphics assembly %X DONE\n",AdamGrAsmSources+AdamGrAsmLines+
    8*AdamGrAsmPlanes+16*AdamGrAsmCoverage+32*AdamGrAsmGlyph;
