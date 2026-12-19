// Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC and FileSysRedSea.HC.
// Only use a fresh RAM drive and the cluster test's private FAT32 disk.
I64 DirRawRun(CDrv *dv,Bool fat)
{
  Bool (*mk)(CDrv *,U8 *,U8 *,I64);
  I64 (*del)(CDrv *,U8 *,U8 *,I64,Bool,Bool);
  CDirEntry *(*ff)(U8 *,I64,CDirEntry *,I64 *);
  CDirEntry *(*rf)(U8 *,I64,CDirEntry *);
  CDirEntry parent,*list,*sub,de;
  CFAT32DirEntry *dots;
  I64 *up;
  I64 bits=0,size=-1,flags=dv->bd->flags;
  U8 *old=DirCur,*stk=GetRSP;
  U8 buf[BLK_SIZE];
  MemSet(buf,7,BLK_SIZE);
  MemSet(&parent,0,sizeof(CDirEntry));
  ff=&FAT32FilesFind;
  rf=&RedSeaFilesFind;
  if (fat) {
    mk=&FAT32MkDir;
    del=&FAT32FilesDel;
    if (!Cd("C:/")) goto done;
  } else {
    mk=&RedSeaMkDir;
    del=&RedSeaFilesDel;
    if (!Cd("B:/")) goto done;
  }
  if (FileFind("RAWOPS")) goto done;
  dv->bd->flags&=~BDF_READ_ONLY;
  if (!(*mk)(dv,"/","RAWOPS",40) || !FileFind("RAWOPS",&de,FUF_JUST_DIRS))
    goto done;
  Free(de.full_name);
  if (fat) {
    if (ClusNumNext(dv,de.clus)==INVALID_CLUS) bits|=1;
  } else if (de.size==6*BLK_SIZE) bits|=1;
  if (!Cd("RAWOPS")) goto done;
  if ((*mk)(dv,"/RAWOPS","CHILD",0) && FileWrite("A.TXT",buf,11) &&
        FileWrite("B.TXT",buf,13) && FileWrite("CHILD/K.TXT",buf,17)) bits|=2;
  if (fat)
    list=(*ff)("*.TXT",FUF_JUST_FILES,&parent,&size);
  else
    list=(*rf)("*.TXT",FUF_JUST_FILES,&parent);
  if (list && list->next && !list->next->next &&
        !StrCmp(list->name,"B.TXT") && !StrCmp(list->next->name,"A.TXT") &&
        list->parent==&parent && list->next->parent==&parent &&
        (!fat || size==1024)) bits|=4;
  DirTreeDel(list);
  if (fat)
    list=(*ff)("*.TXT",FUF_RECURSE|FUF_JUST_FILES,&parent,NULL);
  else
    list=(*rf)("*.TXT",FUF_RECURSE|FUF_JUST_FILES,&parent);
  if (list && list->next && (sub=list->next->next) && !sub->next &&
        !StrCmp(sub->name,"CHILD") && sub->parent==&parent && sub->sub &&
        sub->sub->parent==sub && sub->sub->size==17 &&
        !StrCmp(sub->sub->name,"K.TXT") && (!fat || sub->size==1024)) bits|=8;
  DirTreeDel(list);
  size=123;
  try {
    if (fat)
      (*ff)("*",FUF_DEL,NULL,&size);
    else
      (*rf)("*",FUF_DEL,NULL);
  } catch {
    if (Fs->except_ch=='FUF' && size==123 && !dv->owning_task) bits|=16;
    Fs->catch_except=TRUE;
  }
  // FileWrite uses the task's directory. The explicit path supplies "..".
  if ((*mk)(dv,"/","ALT",0) && FileFind("ALT",&de,FUF_JUST_DIRS)) {
    Free(de.full_name);
    if (BlkRead(dv,buf,Clus2Blk(dv,de.clus),1)) {
      dots=buf;
      up=buf+CDIR_SIZE+offset(CDirEntry.clus)-offset(CDirEntry.start);
      if ((fat && dots[1].clus_lo==dv->root_clus && !dots[1].clus_hi) ||
            (!fat && *up==dv->root_clus)) bits|=256;
    }
    (*del)(dv,"/RAWOPS","ALT",0,TRUE,FALSE);
  }
  if ((*del)(dv,"/RAWOPS","*.TXT;!A.TXT",0,FALSE,FALSE)==1 &&
        !FileFind("B.TXT") && FileFind("A.TXT")) bits|=32;
  if ((*del)(dv,"/RAWOPS/CHILD","*.TXT",0,FALSE,FALSE)==1 &&
        !FileFind("CHILD/K.TXT") && !(*del)(dv,"/RAWOPS","CHILD",0,FALSE,FALSE) &&
        IsDir("CHILD")) bits|=64;
  if (!(*del)(dv,"/RAWOPS","CHILD",0,TRUE,FALSE) && !IsDir("CHILD") &&
        (*del)(dv,"/RAWOPS","*.TXT",0,FALSE,FALSE)==1 && Cd("..") &&
        !(*del)(dv,"/","RAWOPS",0,TRUE,FALSE) && !IsDir("RAWOPS") &&
        GetRSP==stk) bits|=128;
done:
  dv->bd->flags=flags;
  Cd(old);
  Free(old);
  return bits;
}

U0 DirRawProbe()
{
  CDrv *c=Let2Drv('C',FALSE),*b=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 fat=0,red=0;
  if (!b) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) b=Let2Drv('B',FALSE);
  }
  if (b && b->fs_type==FSt_REDSEA && b->bd->type==BDT_RAM)
    red=DirRawRun(b,FALSE);
  if (c && c->fs_type==FSt_FAT32 && c->spc==2 &&
        c->drv_offset==2048 && c->size==132130)
    fat=DirRawRun(c,TRUE);
  "Raw directories %X %X DONE\n",red,fat;
}

DirRawProbe;
