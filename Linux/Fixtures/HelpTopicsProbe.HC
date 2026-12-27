// Terry A. Davis's Adam/AHash.HC::Who selects public non-imports by
// prefix. The same entry can occur in several different help groups.
I64 media_topics=0,media_public=0,media_sites=0,media_aliases=0;

Bool TopicSource(U8 *link)
{
  U8 *file=NULL;
  I64 line;
  Bool found=FALSE;
  if (link && EdLinkCvt(link,&file,,&line,EDF_BAIL)==LK_FILE_LINE &&
      line>0 && file && file[0]==blkdev.boot_drv_let &&
      FileFind(file,,FUF_JUST_FILES|FUF_Z_OR_NOT_Z))
    found=TRUE;
  if (!found) "Missing help source %s\n",link;
  Free(file);
  return found;
}

// Use a separate table for the row so Who renders the actual target
// without changing the public hash entry that RegExe installed.
Bool TopicDefine(CHashDefineStr *sym)
{
  CHashDefineStr row;
  CHashTable *table=HashTableNew(1);
  CDoc *doc=DocNew;
  CDocEntry *e;
  Bool okay=FALSE;
  U8 *mn=MStrPrint("MN:%s",sym->str),*name=NULL,*target=NULL;
  I64 line,wanted;
  MemCpy(&row,sym,sizeof(row));
  row.next=NULL;
  table->body[0]=&row;
  Who("+p-r",table,sym->idx,doc);
  table->body[0]=NULL;
  HashTableDel(table);
  if (EdLinkCvt(mn,&name,,&wanted,EDF_BAIL)==LK_FILE_LINE &&
      name && !StrCmp(name+2,"/Adam/InsReg.UCPP"))
    for (e=doc->head.next;e!=doc;e=e->next)
      if (e->type_u8==DOCT_LINK && e->de_flags&DOCEF_AUX_STR) {
        if (TopicSource(e->aux_str) &&
            EdLinkCvt(e->aux_str,&target,,&line,EDF_BAIL)==LK_FILE_LINE &&
            target && !StrCmp(name,target) && line==wanted)
          okay=TRUE;
        Free(target);
        break;
      }
  Free(name);
  Free(mn);
  DocDel(doc);
  return okay && !StrCmp(sym->src_link,"FL:~/Tmp.DD.Z,2");
}

Bool TopicArchive(U8 *idx,U8 *group)
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  I64 sites=0;
  Bool okay=TRUE;
  DocHelpIdx(doc,idx);
  for (e=doc->head.next;e!=doc;e=e->next)
    if (e->type_u8==DOCT_LINK) {
      if (!(e->de_flags&DOCEF_TAG) || StrNCmp(e->tag,group,StrLen(group)) ||
          !(e->de_flags&DOCEF_AUX_STR) || !TopicSource(e->aux_str))
        okay=FALSE;
      sites++;
    }
  DocDel(doc);
  if (okay && sites) {
    media_sites+=sites;
    media_aliases++;
    return TRUE;
  }
  return FALSE;
}

U0 TopicLink(U8 *link,U8 *group=NULL)
{
  CHashTable *table;
  CHashSrcSym *sym;
  I64 i,j,n=0;
  I64 (*matches)(U8 *,U8 *);
  U8 *idx=NULL;
  Bool okay=TRUE;
  matches=&HelpIndexCnt;
  if (EdLinkCvt(link,&idx,,,EDF_BAIL)==LK_HELP_INDEX && idx &&
      !StrCmp(link+3,idx)) {
    for (table=Fs->hash_table;table;table=table->next)
      for (i=0;i<=table->mask;i++)
        for (sym=table->body[i];sym;sym=sym->next)
          if (!(sym->type&(HTF_PRIVATE|HTF_IMPORT)) && sym->type&HTF_PUBLIC &&
              sym->type&HTG_SRC_SYM && sym->idx && (j=(*matches)(sym->idx,idx))) {
            if (sym->type&HTT_DEFINE_STR && sym->src_link &&
                !StrCmp(sym->src_link,"FL:~/Tmp.DD.Z,2")) {
              if (!TopicDefine(sym)) okay=FALSE;
            } else if (!TopicSource(sym->src_link)) okay=FALSE;
            n+=j;
          }
    if (okay && (n || group && TopicArchive(idx,group))) {
      media_public+=n;
      media_topics++;
    } else "Unresolved help topic %s\n",link;
  }
  Free(idx);
}
