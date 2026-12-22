// Buffer sizes and retained bytes from Terry A. Davis's Kernel/BlkDev/DskStrA.HC.
Bool ExtensionBuffer(U8 *name,U8 *ext,U8 *result,Bool change)
{
  I64 len=StrLen(name),n=StrLen(result);
  U8 *p,*sample=MAlloc(len+StrLen(ext)+2);
  Bool ok;
  if (change) p=ExtChg(name,ext); else p=ExtDft(name,ext);
  ok=p && !StrCmp(result,p) && MSize(p)==MSize(sample) &&
     MHeapCtrl(p)==Fs->data_heap;
  if (ok && n<len)
    ok=!MemCmp(p+n+1,name+n+1,len-n);
  Free(sample);
  Free(p);
  return ok;
}

U0 FileExtensionProbe()
{
  I64 i,bits=0,old_val=progress1,old_max=progress1_max;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *save=Fs->data_heap,*empty=HeapCtrlInit(,Fs,bp);
  CDC *dc=DCNew(8,8);
  CSndData head;
  Bool single=SingleUser(TRUE),raw=Raw(TRUE);
  QueInit(&head);
  head.tS=0;
  head.ona=60;
  for (i=0;i<10;i++) {
    progress1=3;
    progress1_max=17;
    try {
      Fs->data_heap=empty;
      switch (i) {
        case 0: Free(ExtDft("Frame","GR.Z")); break;
        case 1: Free(ExtDft("Frame.GR","GR.Z")); break;
        case 2: Free(ExtChg("Frame.GR.Z","MV")); break;
        case 3: Free(ToggleZorNotZ("Demo.HC")); break;
        case 4: Free(ToggleZorNotZ("Demo.HC.Z")); break;
        case 5: Free(FileNameTmpTxt); break;
        case 6: DCDel(GRRead("T:/NoFrame.GR")); break;
        case 7: GRWrite("T:/NoFrame.GR",dc); break;
        case 8: AUWrite("T:/NoFrame.AU",&head,NULL,0); break;
        case 9: GR2MV("T:/NoFrame%03d.MV","T:/NoFrame.GR"); break;
      }
      Fs->data_heap=save;
    } catch {
      Fs->data_heap=save;
      if (Fs->except_ch=='OutMem' && !empty->used_u8s &&
          progress1==3 && progress1_max==17)
        bits|=1<<i;
      Fs->catch_except=TRUE;
    }
  }
  progress1=old_val;
  progress1_max=old_max;
  if (ExtensionBuffer("Demo.HC.Z","long.extension","Demo.HC.Z",FALSE)) bits|=1<<10;
  if (ExtensionBuffer("Demo.long.extension","Z","Demo.Z",TRUE)) bits|=1<<11;
  if (ExtensionBuffer("../Demo","HC.Z","../Demo.HC.Z",FALSE)) bits|=1<<12;
  if (ExtensionBuffer("a.b/c/d/e/f/g","GR.Z","a.GR.Z",TRUE)) bits|=1<<13;
  if (ExtensionBuffer("a.","","a.",TRUE)) bits|=1<<14;
  if (ExtensionBuffer("...","123456789","...",FALSE)) bits|=1<<15;
  DCDel(dc);
  HeapCtrlDel(empty);
  Free(bp);
  Raw(raw);
  SingleUser(single);
  "File extension %X DONE\n",bits;
}

FileExtensionProbe;
