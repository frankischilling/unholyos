// Native resident-cache ownership and failed-write protection.
I64 resident_updates;
Bool resident_stop,resident_error;

Bool ResidentVersion(U8 *name)
{
  I64 size;
  U8 *buf=FileRead(name,&size);
  Bool okay=buf && ((size==8 && !MemCmp(buf,"AAAAAAAA",9)) ||
                    (size==16 && !MemCmp(buf,"BBBBBBBBBBBBBBBB",17)));
  Free(buf);
  return okay;
}

U0 ResidentFileWriter(U8 *arg)
{
  U8 *buf=MAlloc(BLK_SIZE);
  I64 i,n;
  if (!buf) resident_error=TRUE;
  else for (i=0;i<32 && !resident_stop;i++) {
    if (i&1) {
      n=8;
      MemSet(buf,'A',BLK_SIZE);
    } else {
      n=16;
      MemSet(buf,'B',BLK_SIZE);
    }
    if (!FileWrite("B:/ResidentRace.DD",buf,n,0,RS_ATTR_RESIDENT) ||
        !FileWrite("B:/ResidentZip.DD.Z",buf,n,0,RS_ATTR_RESIDENT)) {
      resident_error=TRUE;
      break;
    }
    resident_updates++;
    Yield;
  }
  Free(buf);
}

Bool ResidentFull(U8 *name,U8 *buf,I64 size,I64 attr)
{
  U8 *saved=DirCur;
  I64 error=0;
  try {
    FileWrite(name,buf,size,0,attr);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Cd(saved);
  Free(saved);
  return error=='Drv' && !FileFind(name);
}

U0 ResidentFileNativeProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  CHashGeneric *entry,*after;
  U8 *buf=NULL,*large=NULL,*name="B:/ResidentRace.DD";
  CTask *task;
  I64 i,cpu,checks=0,size;
  Bool plain=TRUE,compressed=TRUE;
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=127;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) dv=Let2Drv('B',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_REDSEA || dv->bd->type!=BDT_RAM) goto done;
  buf=MAlloc(BLK_SIZE);
  if (!buf) goto done;
  MemSet(buf,'A',BLK_SIZE);
  if (!FileWrite(name,buf,8,0,RS_ATTR_RESIDENT) ||
      !FileWrite("B:/ResidentZip.DD.Z",buf,8,0,RS_ATTR_RESIDENT)) goto done;
  entry=HashFind(name,adam_task->hash_table,HTT_FILE);
  if (!entry) goto done;
  size=(dv->size+1)*BLK_SIZE;
  large=CAlloc(size);
  if (!large) goto done;
  if (ResidentFull(name,large,size,RS_ATTR_RESIDENT) &&
      HashFind(name,adam_task->hash_table,HTT_FILE)==entry && ResidentVersion(name))
    checks|=1;
  if (ResidentFull(name,large,size,0) &&
      HashFind(name,adam_task->hash_table,HTT_FILE)==entry && ResidentVersion(name))
    checks|=2;
  // The deleted entry survives only in Adam's table. Recreate the file,
  // drop the cached version and require the disk read to repopulate it.
  if (!HashRemDel(entry,adam_task->hash_table) || FileFind(name) ||
      !FileWrite(name,buf,8,0,RS_ATTR_RESIDENT)) goto done;
  entry=HashFind(name,adam_task->hash_table,HTT_FILE);
  if (!entry || !HashRemDel(entry,adam_task->hash_table) || !ResidentVersion(name))
    goto done;
  entry=HashFind(name,adam_task->hash_table,HTT_FILE);
  if (!entry) goto done;
  resident_updates=0;
  resident_stop=resident_error=FALSE;
  cpu=0;
  if (mp_cnt>1) cpu=(Gs->num+1)%mp_cnt;
  task=Spawn(&ResidentFileWriter,NULL,"Resident writer",cpu,Fs);
  if (!task) goto done;
  for (i=0;i<256 && (plain || compressed);i++) {
    plain=plain && ResidentVersion(name);
    compressed=compressed && ResidentVersion("B:/ResidentZip.DD");
    Yield;
  }
  for (i=0;i<500 && TaskValidate(task);i++) Sleep(1);
  if (TaskValidate(task)) {
    resident_stop=TRUE;
    Kill(task);
    resident_error=TRUE;
  }
  after=HashFind(name,adam_task->hash_table,HTT_FILE);
  if (!resident_error && resident_updates==32 && after==entry) {
    if (plain) checks|=4;
    if (compressed) checks|=8;
  }
done:
  Free(large);
  Free(buf);
  "Resident file native %X\n",checks;
}

ResidentFileNativeProbe;
