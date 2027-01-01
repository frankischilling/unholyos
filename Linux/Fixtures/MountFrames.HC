// MountFile and Unmount in Terry A. Davis's Adam/ABlkDev/Mount.HC.
// Capture addresses in the hooks. Look up the callers after unmounting.
CTask *mf_owner;
I64 mf_n,mf_mount,mf_pc[512][6],mf_bits;
U8 *mf_addr[512],*mf_free[7];

U0 MfRecord(U8 *p)
{
  I64 i,j;
  if (Fs==mf_owner && mf_n<512) {
    j=mf_n++;
    mf_addr[j]=p;
    for (i=0;i<6;i++) mf_pc[j][i]=Caller(i+1);
  }
}

Bool MfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j<0 || j>=mf_n || !mf_pc[j][i]) return FALSE;
  h=FunSegFind(mf_pc[j][i],&off);
  return h && h->str && off>0 && ChkPtr(h->str) && !StrCmp(h->str,name);
}

Bool MfInitSite(I64 j,I64 i)
{
  return MfSite(j,i,"BlkDevInit") && MfSite(j,i+1,"BlkDevAdd") &&
         (i==4 || MfSite(j,i+2,"MountFile"));
}

U0 MfTask(I64 expected)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],let=0;
  CDrv *dv;
  CBlkDev *bd;
  CFile *file;
  I64 sp=GetRSP;
  mf_n=mf_mount=mf_bits=0;
  mf_owner=Fs;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&MfRecord;
    ext[EXT_HEAPLOG_FREE]=&MfRecord;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    let=MountFile("A:/MfRead");
    mf_mount=mf_n;
    if (let==expected && (dv=Let2Drv(let,FALSE)) && (bd=dv->bd) && (file=bd->file_dsk)) {
      mf_bits|=1;
      mf_free[0]=dv->cur_fat_blk;
      mf_free[1]=dv->fis;
      mf_free[2]=file->clus_buf;
      mf_free[3]=file->de.full_name;
      mf_free[4]=file;
      mf_free[5]=bd->file_dsk_name;
      mf_free[6]=bd->dev_id_record;
      Unmount(let);
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  mf_owner=NULL;
  if (GetRSP==sp && !Let2Drv(expected,FALSE) && DrvNextFreeLet(expected)==expected)
    mf_bits|=2;
}

I64 MountFrames()
{
  CTask *child;
  CBlkDev *bd;
  CRedSeaBoot *boot;
  U8 *ram,*data;
  I64 i,j;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) || DrvNextFreeLet('A')!='A' ||
      DrvNextFreeLet('M')!='M') return 0;
  ram=CAlloc(512*BLK_SIZE);
  data=CAlloc(128*BLK_SIZE);
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->RAM_dsk=ram;
  bd->drv_offset=88;
  bd->max_blk=511;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) goto done;
  // Copy the empty volume before writing the image to the same RAM disk.
  MemCpy(data,ram,91*BLK_SIZE);
  boot=data+88*BLK_SIZE;
  boot->sects=40;
  if (FileWrite("A:/MfRead.ISO.C",data,128*BLK_SIZE)) {
    child=Spawn(&MfTask,'M',"Mount calls",-1,Fs);
    while (TaskValidate(child)) Yield;
    j=mf_mount;
    if (MfSite(0,1,"ExtDft") && MfSite(0,2,"MountFile") &&
        MfSite(0,3,"MfTask")) mf_bits|=4;
    if (j>2 && MfSite(j-2,1,"MountFile") && MfSite(j-1,1,"MountFile") &&
        mf_addr[j-1]==mf_addr[0]) mf_bits|=8;
    for (i=1;i<j-2;i++) {
      if (MfSite(i,1,"FileNameAbs") && MfSite(i,2,"MountFile") &&
          mf_addr[i]==mf_addr[j-2]) mf_bits|=16;
      if (MfSite(i,1,"StrNew") && MfSite(i,2,"AStrNew") &&
          MfSite(i,3,"MountFile")) {
        mf_bits|=32;
        break;
      }
    }
    for (i=1;i<j-2;i++) {
      if (MfSite(i,1,"CAlloc")) {
        if (MfSite(i,2,"DirContextNew") && MfSite(i,3,"FileFind") &&
            MfInitSite(i,4)) mf_bits|=128;
        if (mf_addr[i]==mf_free[4] && MfSite(i,2,"FOpen") &&
            MfInitSite(i,3)) mf_bits|=256;
      }
      if (mf_addr[i]==mf_free[3] && MfSite(i,1,"StrNew") &&
          MfSite(i,2,"MStrPrint") && MfSite(i,3,"FileFind") &&
          MfSite(i,4,"FOpen") && MfSite(i,5,"BlkDevInit")) mf_bits|=512;
      if (MfSite(i,1,"SysTry")) {
        if (MfSite(i,2,"BlkRead") && MfSite(i,3,"RedSeaValidate") &&
            MfInitSite(i,4)) mf_bits|=1024;
        if (MfSite(i,2,"RedSeaInit") && MfInitSite(i,3)) mf_bits|=2048;
        if (MfSite(i,2,"DskCacheInvalidate") && MfInitSite(i,3)) mf_bits|=4096;
      }
      if (mf_addr[i]==mf_free[0] && MfSite(i,1,"AMAlloc") &&
          MfSite(i,2,"DrvFATBlkAlloc") && MfSite(i,3,"RedSeaInit") &&
          MfInitSite(i,4)) mf_bits|=8192;
    }
    if (mf_n==j+7) {
      for (i=0;i<7;i++) {
        if (mf_free[i]!=mf_addr[j+i] || !MfSite(j+i,0,"Free")) break;
        if (i<2 && (!MfSite(j+i,1,"DrvDel") || !MfSite(j+i,2,"DrvBlkDevDel") ||
            !MfSite(j+i,3,"BlkDevDel") || !MfSite(j+i,4,"Unmount"))) break;
        if (2<=i<5 && (!MfSite(j+i,1,"FClose") || !MfSite(j+i,2,"BlkDevDel") ||
            !MfSite(j+i,3,"Unmount"))) break;
        if (i>=5 && (!MfSite(j+i,1,"BlkDevDel") || !MfSite(j+i,2,"Unmount"))) break;
      }
      if (i==7) mf_bits|=64;
    }
  }
done:
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(data);
  Free(ram);
  return mf_bits;
}

"Mount frames %X DONE\n",MountFrames;
