Bool FatTouchState(U8 *name,CDirEntry *entry)
{
  if (!FileFind(name,entry,FUF_JUST_FILES))
    return FALSE;
  Free(entry->full_name);
  return TRUE;
}

U0 Fat32TouchProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CDirEntry before,after;
  U8 *name="C:/SUB/Touch Mixed Name.TXT",*data="FAT32 data",*out;
  CDate stamp=Str2Date("2/29/24"),next=Str2Date("3/1/24");
  I64 flags,n,res=0,attrs;
  attrs=RS_ATTR_READ_ONLY|RS_ATTR_HIDDEN;
  if (dv && dv->fs_type==FSt_FAT32) {
    flags=dv->bd->flags;
    dv->bd->flags&=~BDF_READ_ONLY;
    if (FileWrite(name,data,StrLen(data)) && FatTouchState(name,&before)) {
      res|=1;
      Touch(name,"+R+H",,stamp);
      if (FatTouchState(name,&after) && after.attr==(before.attr|attrs) &&
          after.datetime==stamp && after.clus==before.clus &&
          after.size==before.size && !StrCmp(after.name,before.name))
        res|=2;
      Touch(name);
      if (FatTouchState(name,&after) && after.attr==(before.attr|attrs) &&
          after.datetime==stamp)
        res|=4;
      Touch(name,"-R-H",,next);
      out=FileRead(name,&n);
      if (FatTouchState(name,&after) && after.attr==(before.attr&~attrs) &&
          after.datetime==next && after.clus==before.clus &&
          after.size==before.size && !StrCmp(after.name,before.name) &&
          out && n==before.size && !MemCmp(out,data,n))
        res|=8;
      Free(out);
      Del(name,,,FALSE);
    }
    dv->bd->flags=flags;
  }
  "FAT32 Touch checks %X DONE\n",res;
}

Fat32TouchProbe;
