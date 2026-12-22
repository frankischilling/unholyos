// Allocation order in Terry A. Davis's Kernel/BlkDev/DskStrA.HC.
U0 FileMaskHeapProbe()
{
  CBlkPool *bp=MAlloc(sizeof(CBlkPool));
  CHeapCtrl *save=Fs->data_heap,*hc;
  U8 *arena=MAllocAligned(16*MEM_PAG_SIZE,MEM_PAG_SIZE),*slots[8],
     *path="T:/Home/Images/Frame.GR",*name,*mask;
  I64 i,j,n,size,used,flags,bits=0,caught;
  Bool matched,single=SingleUser(TRUE),raw=Raw(TRUE);
  for (i=0;i<16;i++) {
    name=path;
    mask="*.GR";
    flags=FUF_JUST_GR;
    n=i;
    if (i>8) n=4;
    switch (i) {
      case 9: name="Frame.GR"; n=2; flags=0; break;
      case 10: flags=0; break;
      case 11: mask="*;!*.GR"; break;
      case 12: mask="!*.GR;*"; break;
      case 13: mask=";*.GR"; break;
      case 14: mask="*.DD"; break;
      case 15: mask="*/Frame.GR"; flags=0; break;
    }
    MemSet(bp,0,sizeof(CBlkPool));
    hc=HeapCtrlInit(,Fs,bp);
    if (n) BlkPoolAdd(bp,arena,16);
    // Leave only the exact free-list slots for this call and its GR filter.
    for (j=0;j<n;j++) {
      if (j<2) size=StrLen(mask)+1;
      else if (j==4 || j==5) size=StrLen(FILEMASK_GR)+1;
      else size=StrLen(name)+1;
      slots[j]=MAlloc(size,hc);
    }
    used=hc->used_u8s;
    for (j=0;j<n;j++) Free(slots[j]);
    hc->malloc_free_lst=NULL;
    caught=0;
    matched=FALSE;
    try {
      Fs->data_heap=hc;
      matched=FilesFindMatch(name,mask,flags);
      Fs->data_heap=save;
    } catch {
      Fs->data_heap=save;
      caught=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (!Bt(&hc->locked_flags,HClf_LOCKED)) {
      if (i<8 || i==11) {
        if (caught=='OutMem' && hc->used_u8s==used) bits|=1<<i;
      } else if (!caught && !hc->used_u8s && matched==(i<=10 || i==15))
        bits|=1<<i;
    }
    HeapCtrlDel(hc);
  }
  Free(arena);
  Free(bp);
  Raw(raw);
  SingleUser(single);
  "File mask heap %X DONE\n",bits;
}

FileMaskHeapProbe;
