// File mask callers of Terry A. Davis's Kernel/BlkDev/DskFind.HC.
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c
I64 MaskError(I64 which)
{
  U8 *bad="?:/Bad/*";
  I64 err=0;
  Bool old=Silent;
  try {
    switch (which) {
      case 0: FF(bad); break;
      case 1: Find("RED",bad); break;
      case 2: FileOcc("RED",bad); break;
      case 3: ToDolDoc(bad); break;
      case 4: Words(bad); break;
      case 5: LongLines(bad); break;
      case 6: SU(bad,0); break;
      case 7: S2T(bad); break;
      case 8: CursorRem(bad); break;
      case 9: Collapse(bad); break;
      case 10: DocOpt(bad); break;
      case 11: LinkChk(bad); break;
      case 12: ZipRep(bad); break;
      case 13: NewFiles(bad); break;
      case 14: Merge("T:/Misc/Tour/Tour7.IN",bad); break;
      case 15: Merge(bad,"T:/Misc/Tour/Tour7.IN"); break;
      case 16: GR2MV(,bad); break;
      case 17: Find("RED",bad,"+p"); break;
      case 18: LongLines(bad,80,"+i"); break;
      case 19: Words(bad,,"+i"); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Silent(old);
  return err;
}

U0 FindMaskProbe()
{
  I64 i,bits=0,expected='Drv';
  CDrv *dv=Fs->cur_dv;
  U8 *dir=StrNew(Fs->cur_dir);
  for (i=0;i<20;i++) {
    if (i==17) expected='FUF';
    if (MaskError(i)==expected &&
        dv==Fs->cur_dv && !StrCmp(dir,Fs->cur_dir))
      bits|=1<<i;
  }
  Free(dir);
  "Mask errors %X DONE\n",bits;
}
FindMaskProbe;
