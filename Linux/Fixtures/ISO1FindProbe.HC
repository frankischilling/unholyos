// Exercise the directory entry points in Terry A. Davis's FileSysISO.HC.
U0 ISO1FindProbe(CDrv *dv)
{
  CDirEntry de;
  CDirEntry *tree;
  CISO1Date dt;
  U8 name[CDIR_FILENAME_LEN],*buf=MAlloc(DVD_BLK_SIZE);
  CISO1DirEntry *record=buf;
  I64 flags=0,size,attr,i;

  BlkRead(dv,buf,24*dv->spc,dv->spc);
  if (ISO1FromName(name,&record->name_len) && !StrCmp(name,"First.TXT"))
    flags|=1;
  record->date.sec100=67;
  MemSet(&de,0xA5,sizeof(CDirEntry));
  if (ISO1CDirFill(&de,record) && de.clus==23 && de.size==5 &&
      !StrCmp(de.name,name) && !de.next && !de.parent && !de.full_name)
    flags|=2;
  Date2ISO1(&dt,ISO1DateStruct2CDate(&record->date));
  if (!MemCmp(&dt,&record->date,sizeof(CISO1Date)))
    flags|=4;
  record->name=0;
  buf[34]='/';
  if (!ISO1CDirFill(&de,record) && de.clus==23 && de.size==5 && !*de.name)
    flags|=8;
  Free(buf);

  if (ISO1FileFind(dv,24,"First.TXT",&de) && de.clus==23 &&
      ISO1FileFind(dv,24,"Gap.TXT",&de,FUF_JUST_FILES) && de.size==5 &&
      !ISO1FileFind(dv,24,"Middle.TXT",&de) && !StrCmp(de.name,"Gap.TXT"))
    flags|=16;
  if (ISO1FileFind(dv,25,"Middle.TXT",&de) &&
      ISO1FileFind(dv,25,"Last.TXT",&de) && !ISO1FileFind(dv,25,"Outside.TXT",&de))
    flags|=32;
  if (!ISO1FileFind(dv,24,"First.TXT",&de,FUF_JUST_DIRS) && !StrCmp(de.name,"First.TXT"))
    flags|=64;
  try ISO1FileFind(dv,24,"Gap.TXT",&de,FUF_SINGLE);
  catch {
    if (Fs->except_ch=='FUF') flags|=128;
    Fs->catch_except=TRUE;
  }
  "ISO entry %X DONE\n",flags;
  flags=0;
  if (ISO1Cd("Single",dv->root_clus) && !StrCmp(Fs->cur_dir,"/"))
    flags|=1;
  MemSet(&de,0xA5,sizeof(CDirEntry));
  if (!ISO1FileFind(dv,dv->root_clus,"Bad",&de) && de.clus==23 && !StrCmp(de.name,"Bad") &&
      de.size==5 && !de.parent && !de.full_name)
    flags|=2;
  size=attr=123;
  DrvLock(dv);
  buf=ISO1FileRead(dv,"/","Long",&size,&attr);
  if (!buf && !size && !attr && !dv->owning_task && !dv->bd->owning_task)
    flags|=4;
  DrvUnlock(dv);
  Free(buf);
  buf=ISO1FileRead(dv,"/","Empty.TXT",&size,&attr);
  if (buf && !size && !attr && !*buf)
    flags|=8;
  Free(buf);
  buf=ISO1FileRead(dv,"/","Across.BIN.C",&size,&attr);
  if (buf && size==DVD_BLK_SIZE+1 && attr&RS_ATTR_CONTIGUOUS &&
      MSize(buf)>=5*BLK_SIZE+1 && !buf[size]) {
    for (i=0;i<5*BLK_SIZE;i++)
      if (i!=size && buf[i]!=((i*31+7)&255))
        break;
    if (i==5*BLK_SIZE)
      flags|=16;
  }
  Free(buf);
  DrvLock(dv);
  buf=ISO1FileRead(dv,"/","Exact.HC.Z",&size,&attr);
  if (buf && size==BLK_SIZE && attr&RS_ATTR_COMPRESSED &&
      *buf==0xB7 && buf[size-1]==0xB7 && !buf[size] &&
      !dv->owning_task && !dv->bd->owning_task)
    flags|=32;
  DrvUnlock(dv);
  Free(buf);
  tree=ISO1FilesFind("*.TXT",FUF_JUST_FILES,&de);
  if (tree && tree->parent==&de && !StrCmp(tree->name,"Empty.TXT") &&
      tree->next && tree->next->parent==&de && !StrCmp(tree->next->name,"READ.TXT") &&
      !tree->next->next)
    flags|=64;
  DirTreeDel(tree);
  try ISO1FilesFind("*",1<<60);
  catch {
    if (Fs->except_ch=='FUF') flags|=128;
    Fs->catch_except=TRUE;
  }
  if (ISO1FileFind(dv,dv->root_clus,"Plain.C",&de) && !de.attr &&
      ISO1FileFind(dv,dv->root_clus,"Plain.Z",&de) && !de.attr)
    flags|=256;
  "ISO read %X DONE\n",flags;
#ifdef ISO1_NATIVE
  flags=0;
  if (ISO1Cd("Single",dv->root_clus) && !StrCmp(Fs->cur_dir,"/") &&
      FileFind("T:/Single/Gap.TXT") && !FileFind("T:/Single/Middle.TXT"))
    flags|=1;
  if (Cd("T:/Long")) {
    tree=ISO1FilesFind("*",FUF_JUST_FILES|FUF_RECURSE,&de);
    if (tree && tree->parent==&de && !StrCmp(tree->name,"Last.TXT") &&
        tree->next && tree->next->parent==&de && !StrCmp(tree->next->name,"Middle.TXT") &&
        !tree->next->next)
      flags|=2;
    DirTreeDel(tree);
    Cd("/");
  }
  tree=FilesFind("T:/Single/*",FUF_JUST_FILES);
  if (tree && !StrCmp(tree->name,"First.TXT") &&
      tree->next && !StrCmp(tree->next->name,"Gap.TXT") && !tree->next->next)
    flags|=4;
  DirTreeDel(tree);
  if (FileFind("T:/Across.BIN.C",&de) && de.size==DVD_BLK_SIZE+1 &&
      !StrCmp(de.full_name,"T:/Across.BIN.C"))
    flags|=8;
  Free(de.full_name);
  "ISO tree %X DONE\n",flags;
#endif
}

ISO1FindProbe(Let2Drv('T'));
