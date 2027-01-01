// DskChk.HC, GrBitMap.HC and GrPrimatives.HC by Terry A. Davis.
CTask *dm_owner;
I64 dm_n,dm_pc[128][5],dm_size[128],dm_t[3],dm_pos;
U8 *dm_map;
Bool dm_stop;

U0 DmLog(U8 *p)
{
  I64 i,j;
  if (Fs==dm_owner && dm_n<128) {
    j=dm_n++;
    dm_size[j]=MSize(p);
    for (i=0;i<5;i++) dm_pc[j][i]=Caller(i+1);
    if (dm_stop && j==1) {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      dm_map=p;
      throw('MapStop');
    }
  }
}

Bool DmAt(I64 pc,U8 *name)
{
  I64 off;
  CHash *h;
  if (!pc) return FALSE;
  h=FunSegFind(pc,&off);
  if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
  return !StrCmp(h->str,name);
}

U0 DmTransform(CDC *,I64 *x,I64 *y,I64 *z)
{
  if (dm_pos<3) dm_t[dm_pos++]=Caller(1);
  *x+=6;
  *y+=4;
  *z+=2;
}

I64 DriveMaps()
{
  U8 *ram,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  CDirContext *dirc;
  CBlkDev *bd;
  CDrv *dv;
  CDC *dc;
  I64 noreg i,b=0,sp=GetRSP;
  I64 a,c,d;
  CExcept *top=Fs->last_except;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) || DrvNextFreeLet('A')!='A')
    return 0;
  if (!(dirc=DirContextNew(".",,,TRUE))) return 0;
  ram=CAlloc(512*BLK_SIZE);
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->RAM_dsk=ram;
  bd->drv_offset=88;
  bd->max_blk=511;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) goto done;
  dv=Let2Drv('A');
  dm_owner=Fs;
  ext[EXT_HEAPLOG_MALLOC]=&DmLog;
  ext[EXT_HEAPLOG_FREE]=NULL;
  dm_stop=TRUE;
  for (i=0;i<2;i++) {
    dm_map=NULL;
    dm_n=0;
    if (DrvLock(dv)) b|=1<<i;
    try {
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      if (!i)
        RedSeaUnusedDrvSpace('A');
      else
        FAT32UnusedDrvSpace('A');
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      if (Fs->except_ch=='MapStop') b|=4<<i;
      Fs->catch_except=TRUE;
    }
    if (dm_map && dm_n==2 && (!i && dm_size[1]==512 ||
        i && dm_size[1]>=2048 && dm_size[1]<2560)) b|=16<<i;
    if (!dv->owning_task && !Bt(&dv->locked_flags,DVlf_LOCKED)) b|=64<<i;
    if (GetRSP==sp && top==Fs->last_except) b|=256<<i;
    DrvUnlock(dv);
    Free(dm_map);
  }
  dm_stop=FALSE;
  dm_n=0;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  a=DrvUnused('A');
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (a==RedSeaUnusedDrvSpace('A') && a>0) b|=1024;
  for (i=0;i<dm_n;i++) {
    if (DmAt(dm_pc[i][1],"StrNew") && DmAt(dm_pc[i][2],"DrvUnused")) b|=2048;
    if (DmAt(dm_pc[i][1],"SysTry") && DmAt(dm_pc[i][2],"RedSeaUnusedDrvSpace") &&
        DmAt(dm_pc[i][3],"DrvUnused")) b|=4096;
    if (DmAt(dm_pc[i][1],"RedSeaUnusedDrvSpace") && dm_size[i]==BLK_SIZE &&
        DmAt(dm_pc[i][2],"DrvUnused")) b|=8192;
    if (DmAt(dm_pc[i][2],"BlkRead") && DmAt(dm_pc[i][3],"RedSeaUnusedDrvSpace") &&
        DmAt(dm_pc[i][4],"DrvUnused")) b|=16384;
  }
  dc=DCNew(64,64);
  dc->transform=&DmTransform;
  dc->flags|=DCF_TRANSFORMATION;
  dm_pos=dm_n=0;
  DCFill(dc,BLUE);
  dc->color=RED;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  a=GrPrint3(dc,0,0,0,"%d %s %X",17,"Ok",10);
  c=GrVPrint3(dc,0,0,0,"%d %s %X",17,"Ok",10);
  DCFill(dc,BLUE);
  d=GrFloodFill3(dc,-5,-3,0);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (a==7 && c==7 && d==4096 && GrPeek(dc,1,1)==RED) b|=32768;
  if (dm_pos==3 && DmAt(dm_t[0],"GrPrint3") && DmAt(dm_t[1],"GrVPrint3") &&
      DmAt(dm_t[2],"GrFloodFill3")) b|=65536;
  for (i=0;i<dm_n;i++) {
    if (DmAt(dm_pc[i][1],"StrPrintJoin") && DmAt(dm_pc[i][2],"GrPrint") &&
        DmAt(dm_pc[i][3],"GrPrint3")) b|=131072;
    if (DmAt(dm_pc[i][1],"StrPrintJoin") && DmAt(dm_pc[i][2],"GrVPrint") &&
        DmAt(dm_pc[i][3],"GrVPrint3")) b|=262144;
    if (DmAt(dm_pc[i][1],"GrFloodFillRay") && DmAt(dm_pc[i][2],"GrFloodFill") &&
        DmAt(dm_pc[i][3],"GrFloodFill3") && dm_size[i]>=0x80000*56) b|=524288;
  }
  if (GetRSP==sp && top==Fs->last_except && dc->flags&DCF_TRANSFORMATION) b|=1048576;
  DCDel(dc);
  dm_owner=NULL;
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
done:
  DirContextDel(dirc);
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(ram);
  return b;
}

"Drive maps %X DONE\n",DriveMaps;
