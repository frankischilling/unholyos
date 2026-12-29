// Drive and block device cleanup in Terry A. Davis's DskDrv.HC,
// DskBlkDev.HC, FileSysRedSea.HC and DskCFile.HC.
class CDeleteExtent {
  CDeleteExtent *next,*last;
  I64 start,size;
};

I64 delete_state,delete_heap,delete_locks,delete_sites;

Bool DeleteSite(I64 n,U8 *name)
{
  I64 i,off,*bp=Fs->except_rbp;
  CHash *h;
  for (i=0;i<=n;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (i<n) bp=*bp;
  }
  h=FunSegFind(bp[1],&off);
  return h && ChkPtr(h) && h->str && ChkPtr(h->str) &&
         off>0 && !StrCmp(h->str,name);
}

Bool DeleteStack(I64 m)
{
  I64 i=0;
  if (m<10) {
    if (m==5) {
      if (!DeleteSite(i++,"BlkDevChk") || !DeleteSite(i++,"BlkDevLock"))
        return FALSE;
    } else if (!DeleteSite(i++,"DrvChk")) return FALSE;
    if (!DeleteSite(i++,"DrvLock") || !DeleteSite(i++,"RedSeaFreeFreeLst"))
      return FALSE;
    if (m==7 && !DeleteSite(i++,"DrvDel")) return FALSE;
  } else {
    if (m==15 && !DeleteSite(i++,"BlkWrite")) return FALSE;
    if (m==16 && !DeleteSite(i++,"DrvChk")) return FALSE;
    if (!DeleteSite(i++,"ClusBlkWrite") || !DeleteSite(i++,"ClusWrite") ||
        !DeleteSite(i++,"FClose") || !DeleteSite(i++,"BlkDevDel")) return FALSE;
  }
  return DeleteSite(i++,"DeleteOne") && DeleteSite(i,"DriveDelete");
}

Bool DeleteSector(U8 *ram)
{
  I64 i;
  for (i=0;i<8*BLK_SIZE;i++)
    if (3*BLK_SIZE<=i<4*BLK_SIZE) {
      if (ram[i]!=0x35) return FALSE;
    } else if (ram[i]) return FALSE;
  return TRUE;
}

U0 DeleteOne(I64 m,CHeapCtrl *hc)
{
  CDrv dv,z;
  CBlkDev bd,blank;
  U0 (*drop)(CDrv *),(*drv_del)(CDrv *),(*group_del)(CBlkDev *),(*bd_del)(CBlkDev *);
  CDeleteExtent *head=&dv.next_free,*p=NULL,*tail;
  CFile *file;
  I64 i,n,used,before,yields=0,code=0,swaps;
  Bool restore=FALSE,pass;
  CDoc *doc;
  I64 noreg error=0;
  U8 *ram=CAlloc(8*BLK_SIZE,hc);
  U8 *stk=GetRSP;
  drop=&RedSeaFreeFreeLst;
  drv_del=&DrvDel;
  group_del=&DrvBlkDevDel;
  bd_del=&BlkDevDel;
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  MemSet(&z,0,sizeof(CDrv));
  MemSet(&blank,0,sizeof(CBlkDev));
  dv.dv_signature=DRV_SIGNATURE_VAL;
  dv.bd=&bd;
  dv.fs_type=FSt_REDSEA;
  dv.size=8;
  dv.spc=1;
  dv.drv_let='A';
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.type=BDT_RAM;
  bd.flags=BDF_INITIALIZED;
  bd.blk_size=BLK_SIZE;
  bd.max_blk=7;
  bd.RAM_dsk=ram;
  used=hc->used_u8s;
  if (m<=7) {
    if (!m) dv.last_free=head;
    if (m) {
      QueInit(head);
      if (m>=2)
        for (i=0;i<3;i++) {
          p=CAlloc(sizeof(CDeleteExtent),hc);
          p->size=1;
          p->start=i+1;
          QueIns(p,head->last);
        }
    }
    if (m==3) DrvLock(&dv);
    if (m==4 || m==7) dv.dv_signature=0;
    if (m==5) bd.bd_signature=0;
  }
  tail=dv.last_free;
  if (6<=m<=9) {
    dv.fis=CAlloc(BLK_SIZE,hc);
    dv.cur_fat_blk=CAlloc(BLK_SIZE,hc);
    dv.fat_blk_dirty=3;
    if (m==8) dv.fs_type=FSt_FAT32;
    if (m==9) dv.dv_signature=0;
  }
  if (m>=12) {
    bd.file_dsk_name=StrNew("T:/Tmp/Discard.ISO",hc);
    bd.dev_id_record=CAlloc(BLK_SIZE,hc);
    if (m>=13) {
      bd.file_dsk=file=CAlloc(sizeof(CFile),hc);
      file->dv=&dv;
      file->de.full_name=StrNew("T:/Tmp/Private.ISO",hc);
      file->clus_buf=MAlloc(BLK_SIZE,hc);
      MemSet(file->clus_buf,0x35,BLK_SIZE);
      file->clus=3;
      if (m>=14) file->flags=FF_BUF_DIRTY|FF_WRITE;
      if (m==15) file->clus=8;
      if (m==16) dv.dv_signature=0;
      if (m==17) dv.fs_type=FSt_NULL;
    }
  }
  if (m==4 || m==7 || m>=15) code='Drv';
  if (m==5) code='BlkDev';
  if (m<=2 || m==6 || m==14 || m==15 || m==17) yields=2;
  if (code && Fs!=adam_task && !IsSingleUser) yields++;
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  before=hc->used_u8s;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  try {
    if (m<=5) (*drop)(&dv);
    else if (m<10) (*drv_del)(&dv);
    else if (m==10) (*group_del)(&bd);
    else (*bd_del)(&bd);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (error==code && DeleteStack(m)) Bts(&delete_sites,m);
  }
  swaps=Fs->swap_cnter-n;
  n=hc->used_u8s;
  POPFD
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  if (!code && !error) Bts(&delete_sites,m);
  if (error==code && GetRSP==stk && swaps==yields &&
      (m==3 && dv.owning_task==Fs && bd.owning_task==Fs ||
       m!=3 && !dv.owning_task && !bd.owning_task))
    Bts(&delete_locks,m);
  if (error==code && (code && before==n || !code && used==n))
    Bts(&delete_heap,m);
  if (m<=5 || m==7)
    pass=dv.last_free==tail && (!code && !dv.next_free ||
         code && dv.next_free && head->next->start==1 && tail->start==3);
  else if (m<=9) pass=!MemCmp(&dv,&z,sizeof(CDrv));
  else if (m==10) pass=bd.RAM_dsk==ram && dv.bd==&bd;
  else if (code)
    pass=bd.file_dsk==file && bd.file_dsk_name && bd.dev_id_record &&
         file->clus_buf[0]==0x35 && !ram[3*BLK_SIZE];
  else pass=!MemCmp(&bd,&blank,sizeof(CBlkDev)) && MSize(ram)>=8*BLK_SIZE &&
            (m==14 && DeleteSector(ram) ||
             m!=14 && !ram[3*BLK_SIZE]);
  if (m>=15 && pass) {
    dv.dv_signature=DRV_SIGNATURE_VAL;
    dv.fs_type=FSt_REDSEA;
    file->clus=3;
    (*bd_del)(&bd);
    pass=!MemCmp(&bd,&blank,sizeof(CBlkDev)) && DeleteSector(ram) &&
         hc->used_u8s==used;
  }
  if (error==code && pass) Bts(&delete_state,m);
  if (m==3) DrvUnlock(&dv);
  if (dv.next_free) {
    dv.dv_signature=DRV_SIGNATURE_VAL;
    bd.bd_signature=BD_SIGNATURE_VAL;
    (*drop)(&dv);
  }
  Free(dv.fis);
  Free(dv.cur_fat_blk);
  if (bd.file_dsk) {
    bd.file_dsk->flags=0;
    FClose(bd.file_dsk);
  }
  Free(bd.file_dsk_name);
  Free(bd.dev_id_record);
  Free(ram);
}
U0 DriveDelete()
{
  I64 i;
  // Measure just the objects under test. Symbol lookup can grow Adam's heap.
  CHeapCtrl *hc=HeapCtrlInit(,Fs,Fs->data_heap->bp);
  delete_state=delete_heap=delete_locks=delete_sites=0;
  for (i=0;i<18;i++) DeleteOne(i,hc);
  HeapCtrlDel(hc);
  "Drive delete %X %X %X %X DONE\n",delete_state,delete_heap,delete_locks,delete_sites;
}
DriveDelete;
