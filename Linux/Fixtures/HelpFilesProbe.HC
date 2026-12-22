// Follow Terry A. Davis's Adam/AHash.HC::Who public help-file walk.
// Keep both registrations when one document belongs to separate topics.
U8 *help_rows=CAlloc(8192);
I64 help_cnt=0,help_open=0,help_links=0;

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
            if (path && FileFind(path,,FUF_JUST_FILES|FUF_Z_OR_NOT_Z))
              help_links++;
            else "Missing source %s\n",h->src_link;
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
