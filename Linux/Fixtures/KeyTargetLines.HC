// Every distinct KeyDescSet address from KeyMapTargets needs its own editor row.
U8 *KeyTargetLink(I64 i)
{
  CHashFun *fun=HashFind("KeyMapKeyMStrPrint",adam_task->hash_table,HTT_FUN);
  U8 *(*format)(I64 sc,U8 *handler,U8 *desc,CTask *task);
  U8 *s,*link=NULL;
  CDoc *doc;
  CDocEntry *e;
  I64 flags=DOCEF_LINK|DOCEF_POPUP;
  if (!fun || !fun->exe_addr) return NULL;
  format=fun->exe_addr;
  s=(*format)(key_target_sc[i],key_target[i],key_target_desc[i],Fs);
  if (s) {
    doc=DocNew;
    DocPrint(doc,"%s",s);
    for (e=doc->head.next;e!=doc;e=e->next)
      if ((e->de_flags&flags)==flags) {
        link=DocEntryLink(doc,e);
        break;
      }
    DocDel(doc);
    Free(s);
  }
  return link;
}

U0 KeyTargetLines()
{
  I64 i,j,line,rows[84],count=0;
  U8 *link,*file,*text;
  for (i=0;i<key_target_count && i<84;i++) {
    file=NULL;
    link=KeyTargetLink(i);
    if (link && EdLinkCvt(link,&file,,&line)==LK_FILE_LINE && file && line>0 &&
        StrMatch("/Adam/DolDoc/DocPutKeyDesc.UCPP",file)) {
      text=DocLineRead(file,line);
      if (text && StrMatch("DocKeyDesc(",text)) {
        for (j=0;j<count;j++)
          if (rows[j]==line) break;
        if (j==count) rows[count++]=line;
      }
      Free(text);
    }
    Free(file);
    Free(link);
  }
  "Key rows %d DONE\n",count;
}
KeyTargetLines;
