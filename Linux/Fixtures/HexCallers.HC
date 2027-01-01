// DocPutS.HC and ADskA.HC by Terry A. Davis.
// Save the return addresses before the lookup itself can allocate.
CTask *hx_owner;
I64 hx_n,hx_pc[512][6];

U0 HxLog(U8 *)
{
  I64 i,j;
  if (Fs==hx_owner && hx_n<512) {
    j=hx_n++;
    for (i=0;i<6;i++) hx_pc[j][i]=Caller(i+1);
  }
}

Bool HxSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=hx_n || !hx_pc[j][i]) return FALSE;
  h=FunSegFind(hx_pc[j][i],&off);
  // A return expression would evaluate StrCmp even for a missing symbol.
  if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
  return !StrCmp(h->str,name);
}

I64 HexCallers()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  CDoc *saved=Fs->put_doc,*doc;
  CDirContext *dirc;
  CBlkDev *bd;
  CDirEntry de;
  I64 i,k,sp=GetRSP,bits=0;
  U8 *ram,*data,*out,*name="A:/Hx.BIN",*fun,*caller;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) || DrvNextFreeLet('A')!='A')
    return 0;
  if (!(dirc=DirContextNew(".",,,TRUE))) return 0;
  ram=CAlloc(512*BLK_SIZE);
  data=CAlloc(2*BLK_SIZE);
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->RAM_dsk=ram;
  bd->drv_offset=88;
  bd->max_blk=511;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) goto done;
  if (!FileWrite(name,data,2*BLK_SIZE) || !FileFind(name,&de)) goto done;
  Free(de.full_name);
  if (!Drv('A')) goto done;
  doc=DocNew;
  doc->win_task=Fs;
  Fs->put_doc=doc;
  hx_owner=Fs;
  for (k=0;k<5;k++) {
    out=NULL;
    fun="DocD";
    caller="HexCallers";
    hx_n=0;
    try {
      ext[EXT_HEAPLOG_MALLOC]=ext[EXT_HEAPLOG_FREE]=&HxLog;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      switch (k) {
        case 0: DocD(data,34);break;
        case 1: fun="DocDm";DocDm(data,33);break;
        case 2: caller="DBlk";out=DBlk(de.clus);break;
        case 3: caller="DClus";out=DClus(de.clus,,1);break;
        case 4: caller="Dump";out=Dump(name);break;
      }
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      Fs->catch_except=TRUE;
    }
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    if (GetRSP==sp && hx_n<512 && (k<2 || out)) bits|=1<<k;
    for (i=0;i<hx_n;i++) {
      if (HxSite(i,1,"StrPrintJoin") && HxSite(i,2,"DocPrint") &&
          HxSite(i,3,fun) && HxSite(i,4,caller) &&
          (k<2 || HxSite(i,5,"HexCallers"))) bits|=32<<k;
      if (HxSite(i,1,"DocRecalc") && HxSite(i,2,fun) &&
          HxSite(i,3,caller)) bits|=1024<<k;
      if (k==2 && HxSite(i,2,"BlkRead") && HxSite(i,3,caller)) bits|=32768;
      if (k==3) {
        if (HxSite(i,2,"ClusNumNext") && HxSite(i,3,caller)) bits|=65536;
        if (HxSite(i,3,"ClusRead") && HxSite(i,4,caller)) bits|=131072;
        if (HxSite(i,2,"Print") && HxSite(i,3,caller)) bits|=262144;
      }
      if (k==4 && HxSite(i,4,"FileRead") && HxSite(i,5,caller)) bits|=524288;
    }
    DocClear(doc);
    Free(out);
  }
  hx_owner=NULL;
  Fs->put_doc=saved;
  DocDel(doc);
done:
  DirContextDel(dirc);
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(data);
  Free(ram);
  return bits;
}

"Hex callers %X DONE\n",HexCallers;
