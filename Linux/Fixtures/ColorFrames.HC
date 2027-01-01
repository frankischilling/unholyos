// Reuse the heap callbacks in PathFrames.HC and the caller check in
// PrintFrames.HC. The two colors share a retained split buffer.
Bool ColorTokenFrames(I64 i)
{
  I64 j;
  if (pf_n!=5 || !pf_add[i] || pf_size[i]!=8 ||
      pf_add[i+1] || pf_p[i]!=pf_p[i+1]) return FALSE;
  if (!PfSite(i,0,"PfAlloc") || !PfSite(i,1,"MAlloc") ||
      !PfSite(i+1,0,"PfFree") || !PfSite(i+1,1,"Free")) return FALSE;
  for (j=i;j<=i+1;j++)
    if (!PfSite(j,2,"Str2ColorU16") || !PfSite(j,3,"Str2ColorU32") ||
        !PfSite(j,4,"ColorFrames")) return FALSE;
  return TRUE;
}

U0 ColorFrames()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp=GetRSP;
  U8 text[STR_LEN];
  I64 bits=0,value=0,used=Fs->data_heap->used_u8s;
  CHashDefineStr *colors;
  StrCpy(text,"BLUE/RED");
  pf_n=0;
  pf_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&PfAlloc;
    ext[EXT_HEAPLOG_FREE]=&PfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    value=Str2ColorU32(text);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  pf_owner=NULL;
  if (value==0x40040001 && !StrCmp(text,"RED") && GetRSP==sp) bits|=1;
  if (pf_n==5 && pf_add[0] && pf_size[0]==16 &&
      PfSite(0,0,"PfAlloc") && PfSite(0,1,"MAlloc") &&
      PfSite(0,2,"Str2ColorU32") && PfSite(0,3,"ColorFrames") &&
      MHeapCtrl(pf_p[0])==Fs->data_heap && !StrCmp(pf_p[0],"BLUE")) {
    bits|=2;
    Free(pf_p[0]);
  }
  if (ColorTokenFrames(1)) bits|=4;
  if (ColorTokenFrames(3)) bits|=8;
  if (Fs->data_heap->used_u8s==used) bits|=16;

  colors=DefineLstLoad("ST_COLORS","Tone%%\0Bad%d\0");
  if (Color2Str(text,0)==text && !StrCmp(text,"Tone%")) bits|=32;
  MemSet(text,'?',sizeof(text));
  try {
    Color2Str(text,1);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && !MemCmp(text,"Bad??",5) &&
        FramePrintName(0,"StrPrintJoin") && FramePrintName(1,"CatPrint") &&
        FramePrintName(2,"Color2Str") && FramePrintName(3,"ColorFrames")) bits|=64;
  }
  if (HashRemDel(colors,Fs->hash_table) && GetRSP==sp &&
      Color2Str(text,1)==text && !StrCmp(text,"BLUE")) bits|=128;
  "Color frames %X DONE\n",bits;
}

ColorFrames;
