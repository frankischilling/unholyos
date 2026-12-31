// Terry A. Davis's Kernel/BlkDev/DskFmt.HC and FileSysRedSea.HC.
// Check the caller chain and requested size before MAlloc rounds it.
CTask *ff_owner;
I64 ff_n,ff_req[64],ff_pc[64][11];
U8 *ff_p[64];

U0 FfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==ff_owner && ff_n<64) {
    j=ff_n++;
    bp=*bp;
    ff_req[j]=bp[2];
    ff_p[j]=p;
    for (i=0;i<11;i++) ff_pc[j][i]=Caller(i);
  }
}

U0 FfFree(U8 *p)
{
  I64 i,j;
  if (Fs==ff_owner && ff_n<64) {
    j=ff_n++;
    ff_req[j]=-1;
    ff_p[j]=p;
    for (i=0;i<11;i++) ff_pc[j][i]=Caller(i);
  }
}

Bool FfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(ff_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool FfEvent(I64 j,I64 size,...)
{
  I64 i,k=2;
  if (j>=ff_n || ff_req[j]!=size || !ff_p[j]) return FALSE;
  if (size<0) {
    if (!FfSite(j,1,"Free")) return FALSE;
  } else if (!FfSite(j,1,"MAlloc")) return FALSE;
  for (i=0;i<argc;i++)
    if (!FfSite(j,k++,argv[i])) return FALSE;
  if (2<=j<=49 && !FfSite(j,k++,"RedSeaFmt")) return FALSE;
  return FfSite(j,k,"Fmt") && FfSite(j,k+1,"FfCall");
}

Bool FfInit(I64 n,Bool has_lst)
{
  if (!FfEvent(n++,sizeof(CExcept),"SysTry","RedSeaInit") ||
      !FfEvent(n++,sizeof(CExcept),"SysTry","BlkRead","RedSeaInit") ||
      !FfEvent(n++,-1,"SysUntry","BlkRead","RedSeaInit") ||
      !FfEvent(n++,sizeof(CExcept),"SysTry","RedSeaFreeFreeLst","RedSeaInit"))
    return FALSE;
  if (has_lst && !FfEvent(n++,-1,"RedSeaFreeFreeLst","RedSeaInit")) return FALSE;
  return FfEvent(n++,-1,"SysUntry","RedSeaFreeFreeLst","RedSeaInit") &&
         FfEvent(n++,-1,"DrvFATBlkAlloc","RedSeaInit") &&
         FfEvent(n++,BLK_SIZE,"AMAlloc","DrvFATBlkAlloc","RedSeaInit") &&
         FfEvent(n++,sizeof(CExcept),"SysTry","BlkRead","DrvFATBlkAlloc","RedSeaInit") &&
         FfEvent(n++,-1,"SysUntry","BlkRead","DrvFATBlkAlloc","RedSeaInit") &&
         FfEvent(n,-1,"SysUntry","RedSeaInit");
}

Bool FfClus(I64 n,Bool build)
{
  if (!FfEvent(n++,sizeof(CExcept),"SysTry","RedSeaAllocClus","ClusAlloc"))
    return FALSE;
  if (build &&
      (!FfEvent(n++,sizeof(CExcept),"SysTry","RedSeaFreeLstBuild","RedSeaAllocClus","ClusAlloc") ||
       !FfEvent(n++,sizeof(CFreeLst),"AMAlloc","RedSeaFreeLstBuild","RedSeaAllocClus","ClusAlloc") ||
       !FfEvent(n++,-1,"SysUntry","RedSeaFreeLstBuild","RedSeaAllocClus","ClusAlloc")))
    return FALSE;
  return FfEvent(n++,sizeof(CExcept),"SysTry","BlkWrite","DrvFATBlkClean","RedSeaAllocClus","ClusAlloc") &&
         FfEvent(n++,-1,"SysUntry","BlkWrite","DrvFATBlkClean","RedSeaAllocClus","ClusAlloc") &&
         FfEvent(n,-1,"SysUntry","RedSeaAllocClus","ClusAlloc");
}

Bool FfWrite(I64 n)
{
  return FfEvent(n,sizeof(CExcept),"SysTry","BlkWrite") &&
         FfEvent(n+1,-1,"SysUntry","BlkWrite");
}

U0 FfCall(I64 letter,Bool quick)
{
  Fmt(letter,quick,FALSE,FSt_REDSEA);
}

I64 FormatFrames(I64 offset_blks,I64 root,Bool quick)
{
  U8 *saved=DirCur,*ram=CAlloc(256*BLK_SIZE);
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp=GetRSP;
  I64 letter=DrvNextFreeLet('A'),bits=0;
  CExcept *prev=Fs->last_except;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  Bool old=Silent(TRUE);

  bd->max_blk=255;
  bd->drv_offset=offset_blks;
  bd->init_root_dir_blks=root;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drive');
  dv=Fs->cur_dv;
  ff_n=0;
  ff_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&FfAlloc;
    ext[EXT_HEAPLOG_FREE]=&FfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    FfCall(letter,quick);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  Silent(old);
  if (ff_n==54 && sp==GetRSP && prev==Fs->last_except &&
      !dv->owning_task && !bd->owning_task && !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
    bits|=1;
  if (FfEvent(0,-1,"Drv") && FfEvent(1,2,"StrNew","Drv") &&
      FfEvent(2,BLK_SIZE,"CAlloc") && FfEvent(3,sizeof(CExcept),"SysTry"))
    bits|=2;
  if (FfEvent(4,2048*BLK_SIZE,"CAlloc","BlkWriteZero") &&
      FfEvent(5,sizeof(CExcept),"SysTry","BlkWrite","BlkWriteZero") &&
      FfEvent(6,-1,"SysUntry","BlkWrite","BlkWriteZero") && FfEvent(7,-1,"BlkWriteZero") &&
      ff_p[4]==ff_p[7] && FfWrite(8))
    bits|=4;
  if (FfInit(10,FALSE) && FfClus(20,TRUE) && FfClus(27,FALSE)) bits|=8;
  if (FfWrite(31) && FfEvent(33,root*BLK_SIZE,"CAlloc") && FfWrite(34) &&
      FfInit(36,TRUE) && ff_p[16]==ff_p[42] && ff_p[22]==ff_p[40]) bits|=16;
  if (FfEvent(47,-1,"SysUntry") && FfEvent(48,-1) && FfEvent(49,-1) &&
      ff_p[2]==ff_p[48] && ff_p[3]==ff_p[47] && ff_p[33]==ff_p[49]) bits|=32;
  if (FfEvent(50,sizeof(CExcept),"SysTry","DskCacheInvalidate") &&
      FfEvent(51,-1,"SysUntry","DskCacheInvalidate") && FfEvent(52,-1,"Drv") &&
      FfEvent(53,2,"StrNew","Drv") && ff_p[1]==ff_p[52] && ff_p[53]==Fs->cur_dir)
    bits|=64;
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(ram);
  return bits;
}

"Format frames %X %X DONE\n",FormatFrames(0,1,TRUE),FormatFrames(8,3,FALSE);
