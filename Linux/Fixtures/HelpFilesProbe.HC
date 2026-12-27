// Follow Terry A. Davis's Adam/AHash.HC::Who public help-file walk.
// Keep both registrations when one document belongs to separate topics.
U8 *help_rows=CAlloc(8192);
I64 help_cnt=0,help_open=0,help_links=0;

// HashSrcFileSet sees the line following the two directives. Check the
// exact file returned to Ed, including registrations which share a DD.
Bool HelpFileLine(CHashSrcSym *h,U8 *path)
{
  U8 *name=NULL,*data,*p,*stop,*doc,*want;
  I64 line=0,size,i;
  Bool okay=FALSE;
  if (EdLinkCvt(h->src_link,&name,,&line,EDF_BAIL)==LK_FILE_LINE &&
      name && !StrCmp(name,path) && line>=3 && StrLen(h->str)>7 &&
      !StrCmp(h->str+StrLen(h->str)-5,".DD.Z") && (data=FileRead(path,&size))) {
    doc=StrNew(h->str+2);
    doc[StrLen(doc)-5]=0;
    want=MStrPrint("#help_index \"%s\"\n#help_file \"::%s\"\n",h->idx,doc);
    p=data;
    stop=p+size;
    i=3;
    while (p<stop && i<line)
      if (*p++=='\n') i++;
    if (i==line && stop-p>=StrLen(want) && !MemCmp(p,want,StrLen(want)))
      okay=TRUE;
    Free(want);
    Free(doc);
    Free(data);
  }
  Free(name);
  return okay;
}

U0 HelpFilesProbe()
{
  CHashTable *table=Fs->hash_table;
  CHashSrcSym *h;
  CDoc *doc;
  U8 *p=help_rows,*path;
  I64 i;
  while (table) {
    for (i=0;i<=table->mask;i++) {
      h=table->body[i];
      while (h) {
        if (h->type&HTT_HELP_FILE) {
          help_cnt++;
          if (h->type==(HTT_HELP_FILE|HTF_PUBLIC) && h->idx && h->src_link &&
              h->str[0]==blkdev.boot_drv_let && h->str[1]==':' &&
              StrLen(h->str)+StrLen(h->idx)+3<8192-(p-help_rows)) {
            StrPrint(p,"%s\t%s\n",h->str+2,h->idx);
            p+=StrLen(p);
            doc=DocNew;
            if (FileFind(h->str,,FUF_JUST_FILES|FUF_Z_OR_NOT_Z) &&
                DocType(doc,h->str) && doc->head.next!=doc)
              help_open++;
            else "Missing document %s\n",h->str;
            DocDel(doc);
            path=DocLinkFile(h->src_link);
            if (path && FileFind(path,,FUF_JUST_FILES|FUF_Z_OR_NOT_Z) &&
                HelpFileLine(h,path))
              help_links++;
            else "Wrong help site %s %s\n",h->str,h->src_link;
            Free(path);
          }
        }
        h=h->next;
      }
    }
    table=table->next;
  }
  "Help files %d %d %d\n",help_cnt,help_open,help_links;
  "HELPROWS %X %X %X\n",help_rows,&help_open,&help_links;
}
HelpFilesProbe;
