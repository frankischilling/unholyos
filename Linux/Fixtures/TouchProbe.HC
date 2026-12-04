Bool TouchState(U8 *name,CDirEntry *entry)
{
  if (!FileFind(name,entry,FUF_JUST_FILES))
    return FALSE;
  Free(entry->full_name);
  return TRUE;
}

U0 TouchProbe()
{
  U8 *root="B:/TouchProbe/A.TXT",*sub="B:/TouchProbe/Sub/B.TXT",
      *skip="B:/TouchProbe/C.BIN",*missing="B:/TouchProbe/None.TXT";
  U8 *data="original bytes",*out;
  CDirEntry a,b,c,entry;
  CDate stamp=Str2Date("2/29/24"),before,after;
  I64 n,res=0,attrs;
  attrs=RS_ATTR_READ_ONLY|RS_ATTR_HIDDEN;
  if (DirMk("B:/TouchProbe") && DirMk("B:/TouchProbe/Sub") &&
      FileWrite(root,data,StrLen(data)) && FileWrite(sub,data,StrLen(data)) &&
      FileWrite(skip,data,StrLen(data)) && TouchState(root,&a) &&
      TouchState(sub,&b) && TouchState(skip,&c)) {
    res|=1;
    Touch("B:/TouchProbe/*.TXT","+R+H","+r",stamp);
    if (TouchState(root,&entry) && entry.attr==(a.attr|attrs) &&
        entry.datetime==stamp && entry.clus==a.clus && entry.size==a.size)
      res|=2;
    if (TouchState(sub,&entry) && entry.attr==(b.attr|attrs) &&
        entry.datetime==stamp && entry.clus==b.clus && entry.size==b.size &&
        TouchState(skip,&entry) && entry.attr==c.attr && entry.datetime==c.datetime)
      res|=4;
    Touch(root);
    if (TouchState(root,&entry) && entry.attr==(a.attr|attrs) &&
        entry.datetime==stamp)
      res|=8;
    try {
      Touch(root,"-R+Unknown");
    } catch {
      if (Fs->except_ch=='ScanFlag')
        res|=16;
      Fs->catch_except=TRUE;
    }
    if (TouchState(root,&entry) && entry.attr==(a.attr|attrs) &&
        entry.datetime==stamp)
      res|=32;
    before=Now;
    Touch(root,"-R-H");
    after=Now;
    if (TouchState(root,&entry) && entry.attr==(a.attr&~attrs) &&
        entry.datetime>=before && entry.datetime<=after)
      res|=64;
    Touch(root,"",,stamp);
    Touch(missing,"+H",,stamp);
    out=FileRead(root,&n);
    if (TouchState(root,&entry) && entry.attr==(a.attr&~attrs) &&
        entry.datetime==stamp && entry.clus==a.clus && entry.size==a.size &&
        out && n==a.size && !MemCmp(out,data,n) && !TouchState(missing,&entry))
      res|=128;
    Free(out);
    Touch(sub,"-R-H",,stamp);
    Del(sub,,,FALSE);
    Del("B:/TouchProbe/Sub",,TRUE,FALSE);
    Del(root,,,FALSE);
    Del(skip,,,FALSE);
    Del("B:/TouchProbe",,TRUE,FALSE);
  }
  "Touch checks %02X DONE\n",res;
}

TouchProbe;
