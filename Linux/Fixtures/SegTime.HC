// Terry A. Davis's Kernel/FunSeg.HC and the short pointer form in StrPrint.HC.
Bool SegTime()
{
  CHashFun *fun;
  U8 *name,*want,*addr,*s;
  I64 mode,i,j,t,bad=0,off;

  for (mode=0;mode<4;mode++) {
    if (mode&1) {
      name="FF";
      want="&FF";
    } else {
      name="Size";
      want="&Size";
    }
    fun=HashFind(name,Fs->hash_table,HTT_FUN);
    if (!fun || !fun->exe_addr) return FALSE;
    addr=fun->exe_addr;
    for (i=-1;i<9;i++) {
      t=GetTSC;
      if (mode<2) {
        for (j=0;j<64;j++)
          if (FunSegFind(addr+(j&1),&off)!=fun || off!=(j&1)) bad++;
      } else {
        for (j=0;j<64;j++) {
          s=MStrPrint("%,p",addr+(j&1));
          if (StrCmp(s,want)) bad++;
          Free(s);
        }
      }
      t=GetTSC-t;
      if (i>=0) "Segment clocks %d %d %d\n",mode,i,t;
    }
  }
  return !bad;
}

"Segment timing %d DONE\n",SegTime;
