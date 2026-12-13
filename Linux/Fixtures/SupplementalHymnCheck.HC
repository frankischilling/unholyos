class CHymnCheck
{
  U8 name[32];
  I64 scan,changes,written,len;
  U64 hash;
  I64 renamed;
};

CHymnCheck hymn_checks[128];
I64 hymn_count,hymn_size=sizeof(CHymnCheck);

U0 CheckHymn(CHymnCheck *r,U8 *src,U8 *path,I64 disc)
{
  I64 i,new_len=0;
  CDoc *doc;
  U8 *buf,*moved,upper[32],*dst;

  r->scan=DblSpaceScan(src);
  doc=DocRead(src);
  r->changes=CvtSong500Doc(doc);
  DocDel(doc);
  r->written=CvtSong500(path);
  if (buf=FileRead(path,&r->len)) {
    for (i=0;i<r->len;i++)
      r->hash=r->hash*31+buf[i];
    StrCpy(upper,r->name);
    for (i=0;upper[i];i++)
      if ('a'<=upper[i]<='z')
        upper[i]-='a'-'A';
    dst=MStrPrint("B:/Sup%dHymns/%s",disc,upper);
    if (!FileFind(dst)) {
      UnzipCmp270(path);
      moved=FileRead(dst,&new_len);
      if (moved && new_len==r->len && !MemCmp(moved,buf,new_len) && !FileFind(path))
        r->renamed=1;
      Free(moved);
    }
    Free(dst);
    Free(buf);
  }
}

U0 CheckHymnDisc(I64 disc,U8 *root)
{
  U8 *mask=MStrPrint("B:/Sup%dHymns/*.HC.Z",disc),*src;
  CDirEntry *first=FilesFind(mask,FUF_JUST_FILES),*de;
  CHymnCheck *r;

  hymn_count=0;
  MemSet(hymn_checks,0,sizeof(hymn_checks));
  for (de=first;de;de=de->next) {
    if (hymn_count>=128 || StrLen(de->name)>=32) {
      hymn_count=-1;
      break;
    }
    DocClear(,1);
    r=&hymn_checks[hymn_count++];
    StrCpy(r->name,de->name);
    src=MStrPrint("%sSup%dHymns/%s",root,disc,de->name);
    CheckHymn(r,src,de->full_name,disc);
    Free(src);
  }
  DirTreeDel(first);
  Free(mask);
  DocClear(,1);
  "        HYMN%d %X %X %X\n",disc,hymn_checks,&hymn_count,&hymn_size;
}
"        Hymn check ready\n";
