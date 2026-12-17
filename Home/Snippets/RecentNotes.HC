// RecentNotes.HC
// Lists recently modified DolDoc files with clickable links.

Bool RecentNotesBefore(CDirEntry *a,CDirEntry *b)
{
  if (a->datetime!=b->datetime)
    return a->datetime>b->datetime;
  return StrCmp(a->full_name,b->full_name)<0;
}

I64 RecentNotes(U8 *folder="~")
{
  CDirEntry *list,*entry,*top[10];
  U8 *mask;
  I64 count=0,i,j;

  if (!IsDir(folder)) {
    "Choose an existing notes directory.\n";
    return 0;
  }
  mask=MStrPrint("%s/*.DD;*.DD.Z",folder);
  if (!mask)
    return 0;
  list=FilesFind(mask,FUF_RECURSE|FUF_JUST_FILES);
  Free(mask);

  for (entry=list;entry;entry=entry->next) {
    i=0;
    while (i<count && !RecentNotesBefore(entry,top[i]))
      i++;
    if (i<10) {
      if (count<10)
        count++;
      for (j=count-1;j>i;j--)
        top[j]=top[j-1];
      top[i]=entry;
    }
  }

  if (!count)
    "No DolDoc notes found.\n";
  for (i=0;i<count;i++)
    DocPrint(DocPut(),"%D %T  $$LK,\"%$$Q\",A=\"FI:%$$Q\"$$\n",
      top[i]->datetime,top[i]->datetime,top[i]->full_name,top[i]->full_name);
  DirTreeDel(list);
  return count;
}
