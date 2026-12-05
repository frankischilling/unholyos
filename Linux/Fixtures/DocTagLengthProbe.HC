U0 DocTagLengthProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*tail;
  U8 *buf=MAlloc(64),*saved;
  I64 offset,len,checks=0;

  DocPrint(doc,"x$$HC,\"|\"$$");
  entry=doc->head.next;
  tail=entry->next;
  if (entry->type_u8==DOCT_TEXT && tail->type_u8==DOCT_HTML_CODE) {
    entry->de_flags|=DOCEF_HOLD;
    saved=entry->tag;
    for (offset=0;offset<8;offset++) {
      entry->tag=buf+offset;
      for (len=0;len<=32;len++) {
        MemSet(buf,0xFE,64);
        entry->tag[len]=0;
        entry->tag[len+1]=1;
        DocRecalc(doc);
        if (entry->max_col==len && tail->x-entry->x==len &&
            tail->y==entry->y)
          checks++;
      }
    }
    entry->tag=saved;
  }
  Free(buf);
  DocDel(doc);
  "Doc tag length %d DONE\n",checks;
}

DocTagLengthProbe;
