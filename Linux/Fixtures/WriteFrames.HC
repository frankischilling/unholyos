CTask *wf_owner;
I64 wf_state[24],wf_sector[24];
I64 wf_n,wf_size[24],wf_pc[24][9];
U8 *wf_p[24];
Bool wf_add[24];

U0 WfAlloc(U8 *p)
{
  I64 i,j;
  if (Fs==wf_owner && wf_n<24) {
    j=wf_n++;
    wf_p[j]=p;
    wf_sector[j]=Fs->cur_dv->cur_fat_blk_num;
    wf_state[j]=Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)+
        2*(Fs->cur_dv->owning_task==Fs)+4*(Fs->cur_dv->bd->owning_task==Fs);
    wf_add[j]=TRUE;
    wf_size[j]=MSize(p);
    for (i=0;i<9;i++) wf_pc[j][i]=Caller(i);
  }
}

U0 WfFree(U8 *p)
{
  I64 i,j;
  if (Fs==wf_owner && wf_n<24) {
    j=wf_n++;
    wf_p[j]=p;
    wf_sector[j]=Fs->cur_dv->cur_fat_blk_num;
    wf_state[j]=Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)+
        2*(Fs->cur_dv->owning_task==Fs)+4*(Fs->cur_dv->bd->owning_task==Fs);
    wf_add[j]=FALSE;
    for (i=0;i<9;i++) wf_pc[j][i]=Caller(i);
  }
}

I64 WfCall(CDrv *dv,I64 i,Bool fat)
{
  I64 n=0;
  switch (i) {
    case 0:return ClusAlloc(dv,7,0);
    case 1:return ClusAlloc(dv,0,1);
    case 2:return ClusAlloc(dv,0,3,TRUE);
    case 3:
      if (fat) {
        dv->fis->most_recently_alloced=125;
        n=3;
      } else n=4097;
      return ClusAlloc(dv,0,n);
    case 4:return ClusAlloc(dv,0,2);
  }
  return 0;
}

I64 wf_event;
Bool wf_ok;
U8 *wf_alloc;

Bool WfSite(I64 j,I64 k,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(wf_pc[j][k],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

// The bitmap flush can run inside DrvFATBlkSet or at the end of
// the allocation. The two paths have different caller chains.
U0 WfEvent(I64 pair,I64 flags,I64 sector,U8 *io=NULL,
           Bool clean=FALSE,Bool set=FALSE)
{
  I64 j=wf_event++,k=3;
  if (j>=wf_n) {
    wf_ok=FALSE;
    return;
  }
  if (wf_state[j]!=flags || wf_sector[j]!=sector) wf_ok=FALSE;
  if (pair<0) {
    if (!wf_add[j] || wf_size[j]!=sizeof(CExcept) ||
        !WfSite(j,0,"WfAlloc") || !WfSite(j,1,"MAlloc") ||
        !WfSite(j,2,"SysTry")) wf_ok=FALSE;
  } else if (wf_add[j] || wf_p[j]!=wf_p[pair] ||
             !WfSite(j,0,"WfFree") || !WfSite(j,1,"Free") ||
             !WfSite(j,2,"SysUntry")) wf_ok=FALSE;
  if (io && !WfSite(j,k++,io)) wf_ok=FALSE;
  if (clean && !WfSite(j,k++,"DrvFATBlkClean")) wf_ok=FALSE;
  if (set && !WfSite(j,k++,"DrvFATBlkSet")) wf_ok=FALSE;
  if (!WfSite(j,k++,wf_alloc) || !WfSite(j,k++,"ClusAlloc") ||
      !WfSite(j,k,"WfCall")) wf_ok=FALSE;
}

U0 WfBlock(I64 sector,U8 *io,Bool clean=FALSE,Bool set=FALSE)
{
  I64 pair=wf_event;
  WfEvent(-1,7,sector,io,clean,set);
  WfEvent(pair,7,sector,io,clean,set);
}

Bool WfCheck(I64 i,Bool fat)
{
  I64 sector=i>=3;
  if (!i) return !wf_n;
  wf_event=0;
  wf_ok=TRUE;
  wf_alloc="RedSeaAllocClus";
  if (fat) {
    if (i==2) wf_alloc="FAT32AllocContiguousClus";
    else wf_alloc="FAT32AllocClus";
  }
  WfEvent(-1,0,i==4);
  if (i==3) {
    WfBlock(0,"BlkWrite",TRUE,TRUE);
    if (fat) WfBlock(0,"BlkWrite",TRUE,TRUE);
    WfBlock(1,"BlkRead",FALSE,TRUE);
    if (fat) {
      // Linking cluster 127 to 128 reselects the previous sector.
      WfBlock(0,"BlkRead",FALSE,TRUE);
      WfBlock(0,"BlkWrite",TRUE,TRUE);
      WfBlock(0,"BlkWrite",TRUE,TRUE);
      WfBlock(1,"BlkRead",FALSE,TRUE);
    }
  }
  WfBlock(sector,"BlkWrite",TRUE);
  if (fat) {
    WfBlock(sector,"BlkWrite",TRUE);
    if (i!=2) WfBlock(sector,"BlkWrite");
    WfEvent(0,7,sector);
  } else WfEvent(0,0,sector);
  return wf_ok && wf_event==wf_n;
}

Bool WfData(CDrv *dv,I64 i,Bool fat,I64 first)
{
  U8 *data=dv->bd->RAM_dsk;
  U32 *a=data+dv->fat1*BLK_SIZE,*b=data+dv->fat2*BLK_SIZE;
  I64 j,n=1,start,end,next;
  if (!i) return first==7;
  if (fat) {
    switch (i) {
      case 1:start=4;break;
      case 2:start=5;n=3;break;
      case 3:start=126;n=3;break;
      case 4:start=129;n=2;break;
    }
  } else {
    switch (i) {
      case 1:start=5;break;
      case 2:start=6;n=3;break;
      case 3:start=9;n=4097;break;
      case 4:start=4106;n=2;break;
    }
  }
  if (first!=start) return FALSE;
  end=start+n;
  for (j=start;j<end;j++)
    if (fat) {
      next=j+1;
      if (next==end) next=0x0FFFFFFF;
      if (a[j]!=next || b[j]!=next) return FALSE;
    } else if (!Bt(a,j-dv->data_area)) return FALSE;
  if (fat)
    return !a[end] && !b[end] &&
        !MemCmp(dv->fis,data+dv->file_system_info_sect*BLK_SIZE,BLK_SIZE);
  return !Bt(a,end-dv->data_area);
}

U0 WriteFrames()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(8192*BLK_SIZE);
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U0 (*fmt)(U8,Bool);
  I64 i,l,bits[2],first;
  CExcept *prev=Fs->last_except;
  U8 *sp=GetRSP;
  Bool old=Silent(TRUE);
  bits[0]=bits[1]=0;
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=8191;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (l=0;l<2;l++) {
    if (l) (*fmt)('A',TRUE);
    DirMk("Alpha");
    Cd("Alpha");Cd("/");
    for (i=0;i<5;i++) {
      Cd("/");
      wf_n=0;
      wf_owner=Fs;
      first=0;
      PUSHFD
      CLI
      if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
        ext[EXT_HEAPLOG_MALLOC]=&WfAlloc;
        ext[EXT_HEAPLOG_FREE]=&WfFree;
        LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
        first=WfCall(dv,i,l);
        LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
        ext[EXT_HEAPLOG_MALLOC]=m;
        ext[EXT_HEAPLOG_FREE]=f;
      }
      POPFD
      wf_owner=NULL;
      if (sp==GetRSP && prev==Fs->last_except && !dv->owning_task &&
          !bd->owning_task && !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED) &&
          !Bt(&dv->fat_blk_dirty,0) && WfData(dv,i,l,first) && WfCheck(i,l))
        Bts(&bits[l],i);
    }
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  Silent(old);
  "Write frames %X %X DONE\n",bits[0],bits[1];
}
WriteFrames;
