// Use the same preview entry point as Terry A. Davis's Apps/Psalmody/JukeBox.HC.
U8 hymn_records[128][32];
I64 hymn_count,hymn_errors;

U0 HymnPreview(CDirEntry *de)
{
  CSndData *head=&scrncast.snd_head,*event=head->last;
  U8 *msg=MStrPrint("ExeFile(\"%s\");",de->full_name);
  U8 *record=hymn_records[hymn_count];
  CTask *task;
  F64 limit;
  if (StrLen(de->name)>=30) {
    Free(msg);
    hymn_errors++;
    return;
  }
  StrCpy(record,de->name);
  MusicSettingsRst;
  task=SingleSong(msg,"Hymn");
  Free(msg);
  // Some songs open a document and read a passage before calling Play.
  limit=tS+20.0;
  while (TaskValidate(task) && tS<limit && !record[31]) {
    while (event->next!=head && !record[31]) {
      event=event->next;
      if (event->ona)
        record[31]=event->ona;
    }
    if (!record[31]) Sleep(5);
  }
  if (TaskValidate(task)) {
    if (HashFind("Song",task->hash_table,HTT_FUN))
      record[30]=1;
    Kill(task);
  }
  if (!record[30] || !record[31] || scrncast.ona) {
    "Hymn error %s %d %d %d\n",de->name,record[30],record[31],scrncast.ona;
    hymn_errors++;
  }
  hymn_count++;
}

U0 HymnDisc(U8 *mask,I64 disc)
{
  CDirEntry *first=FilesFind(mask,FUF_JUST_FILES),*de;
  hymn_count=hymn_errors=0;
  MemSet(hymn_records,0,sizeof(hymn_records));
  ScrnCast(1,1);
  for (de=first;de && hymn_count<128;de=de->next) {
    "Preview %d %s\n",hymn_count,de->name;
    HymnPreview(de);
  }
  DirTreeDel(first);
  ScrnCast(0);
  "HYMN%d %X %X %X\n",disc,hymn_records,&hymn_count,&hymn_errors;
}
