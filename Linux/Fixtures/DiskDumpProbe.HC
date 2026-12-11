Bool DiskDumpEntry(CDoc *doc,U8 *buf,I64 size)
{
  CDocEntry *entry;
  for (entry=doc->head.next;entry!=&doc->head;entry=entry->next)
    if (entry->type_u8==DOCT_HEX_ED && entry->data==buf &&
        entry->len==size && entry->de_flags&DOCEF_ZERO_BASED)
      return TRUE;
  return FALSE;
}

class CDiskDumpEdit
{
  CTask *parent;
  U8 value;
  Bool confirm,edited;
};

U0 DiskDumpEditTask(CDiskDumpEdit *edit)
{
  CDoc *doc=edit->parent->put_doc;
  CDocEntry *entry;
  I64 i;
  Bool unlock;
  for (i=0;i<1000 && !edit->edited;i++) {
    unlock=DocLock(doc);
    for (entry=doc->head.next;entry!=&doc->head;entry=entry->next)
      if (entry->type_u8==DOCT_HEX_ED) {
        *entry->data=edit->value;
        edit->edited=TRUE;
        break;
      }
    if (unlock) DocUnlock(doc);
    if (!edit->edited) Sleep(1);
  }
  if (edit->confirm && edit->edited)
    PostMsg(edit->parent,MSG_KEY_DOWN,CH_ESC,0);
  else
    PostMsg(edit->parent,MSG_KEY_DOWN,CH_SHIFT_ESC,0);
}

U0 DiskDumpProbe()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  CDirEntry de;
  CDiskDumpEdit edit;
  CTask *child;
  I64 i,c,size,res=0;
  U8 *file="B:/Dump.BIN",*buf=MAlloc(2*BLK_SIZE),*out,*read;
  for (i=0;i<2*BLK_SIZE;i++) buf[i]=i*17+(i>>8);
  FileWrite(file,buf,2*BLK_SIZE);
  if (FileFind(file,&de)) {
    c=de.clus;
    Free(de.full_name);
    doc->win_task=Fs;
    Fs->put_doc=doc;
    out=DBlk(c);
    if (out && !MemCmp(out,buf,BLK_SIZE) && DiskDumpEntry(doc,out,BLK_SIZE)) res|=1;
    DocClear(doc);Free(out);
    out=DClus(c,,1);
    if (out && !MemCmp(out,buf+BLK_SIZE,BLK_SIZE) && DiskDumpEntry(doc,out,BLK_SIZE)) res|=2;
    DocClear(doc);Free(out);
    out=Dump(file);
    if (out && !MemCmp(out,buf,2*BLK_SIZE) && DiskDumpEntry(doc,out,2*BLK_SIZE)) res|=4;
    DocClear(doc);Free(out);

    edit.parent=Fs;edit.value=0xA1;edit.confirm=TRUE;edit.edited=FALSE;
    child=Spawn(&DiskDumpEditTask,&edit,"Dump edit",,Fs);
    out=DBlk(c,TRUE);
    DeathWait(child);
    buf[0]=0xA1;
    read=FileRead(file,&size);
    if (edit.edited && out && *out==0xA1 && read && size==2*BLK_SIZE &&
        !MemCmp(read,buf,size)) res|=8;
    DocClear(doc);Free(out);Free(read);

    edit.value=0xB2;edit.edited=FALSE;
    child=Spawn(&DiskDumpEditTask,&edit,"Dump edit",,Fs);
    out=DClus(c,TRUE,1);
    DeathWait(child);
    buf[BLK_SIZE]=0xB2;
    read=FileRead(file,&size);
    if (edit.edited && out && *out==0xB2 && read && size==2*BLK_SIZE &&
        !MemCmp(read,buf,size)) res|=16;
    DocClear(doc);Free(out);Free(read);

    edit.value=0xC3;edit.edited=FALSE;
    child=Spawn(&DiskDumpEditTask,&edit,"Dump edit",,Fs);
    out=Dump(file,TRUE);
    DeathWait(child);
    buf[0]=0xC3;
    read=FileRead(file,&size);
    if (edit.edited && out && *out==0xC3 && read && size==2*BLK_SIZE &&
        !MemCmp(read,buf,size)) res|=32;
    DocClear(doc);Free(out);Free(read);

    edit.value=0xD4;edit.confirm=FALSE;edit.edited=FALSE;
    child=Spawn(&DiskDumpEditTask,&edit,"Dump cancel",,Fs);
    out=Dump(file,TRUE);
    DeathWait(child);
    read=FileRead(file,&size);
    if (edit.edited && out && *out==0xD4 && read && size==2*BLK_SIZE &&
        !MemCmp(read,buf,size)) res|=64;
    DocClear(doc);Free(out);Free(read);
    Fs->put_doc=saved;
  }
  DocDel(doc);Free(buf);Del(file);
  "Disk dump %X DONE\n",res;
}

DiskDumpProbe;
