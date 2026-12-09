// Exercise Terry A. Davis's DskFile.HC and FileSysRedSea.HC whole-file reads.
I64 whole_read_updates;
Bool whole_read_stop,whole_read_error;
I64 whole_read_dir,whole_read_clus;
U8 *whole_read_dir_buf,*whole_read_data;
I64 *whole_read_size;

U0 WholeFileReadWriter(U8 *arg)
{
  CDrv *dv=arg;
  while (!whole_read_stop) {
    if (!DrvLock(dv)) {
      whole_read_error=TRUE;
      break;
    }
    if (whole_read_updates&1) {
      *whole_read_size=8;
      MemSet(whole_read_data,'A',BLK_SIZE);
    } else {
      *whole_read_size=16;
      MemSet(whole_read_data,'B',BLK_SIZE);
    }
    whole_read_error=!BlkWrite(dv,whole_read_data,whole_read_clus,1) ||
        !BlkWrite(dv,whole_read_dir_buf,whole_read_dir,1);
    DrvUnlock(dv);
    if (whole_read_error) break;
    whole_read_updates++;
  }
}

Bool WholeFileReadConcurrent(CDrv *dv)
{
  U8 *filename="B:/WholeRead/Version.DD",*data;
  U8 *entry,*name;
  I64 i,size,cpu;
  CTask *task;
  CDirEntry de;
  Bool okay=FALSE;
  whole_read_dir_buf=MAlloc(BLK_SIZE);
  whole_read_data=MAlloc(BLK_SIZE);
  if (!whole_read_dir_buf || !whole_read_data) goto done;
  MemSet(whole_read_data,'A',BLK_SIZE);
  if (!DirMk("B:/WholeRead") || !FileWrite(filename,whole_read_data,8) ||
      !FileFind(filename,&de,FUF_JUST_FILES)) goto done;
  whole_read_clus=de.clus;
  Free(de.full_name);
  whole_read_dir=Name2DirClus(dv,"/WholeRead");
  if (!whole_read_dir || !BlkRead(dv,whole_read_dir_buf,whole_read_dir,1))
    goto done;
  for (i=0;i<BLK_SIZE;i+=CDIR_SIZE) {
    entry=whole_read_dir_buf+i;
    name=entry+offset(CDirEntry.name)-offset(CDirEntry.start);
    if (!StrCmp(name,"Version.DD")) break;
  }
  if (i==BLK_SIZE) goto done;
  whole_read_size=(entry+offset(CDirEntry.size)-offset(CDirEntry.start))(I64 *);
  whole_read_updates=0;
  whole_read_stop=whole_read_error=FALSE;
  cpu=0;
  if (mp_cnt>1) cpu=(Gs->num+1)%mp_cnt;
  task=Spawn(&WholeFileReadWriter,dv,"Whole file writer",cpu,Fs);
  if (task) {
    for (i=0;i<500 && !whole_read_updates && !whole_read_error;i++) Sleep(1);
    okay=whole_read_updates!=0;
    for (i=0;i<1024 && okay;i++) {
      data=FileRead(filename,&size);
      okay=data && ((size==8 && !MemCmp(data,"AAAAAAAA",9)) ||
                   (size==16 && !MemCmp(data,"BBBBBBBBBBBBBBBB",17)));
      Free(data);
    }
    whole_read_stop=TRUE;
    for (i=0;i<500 && TaskValidate(task);i++) Sleep(1);
    if (TaskValidate(task)) {
      Kill(task);
      okay=FALSE;
    }
    okay=okay && !whole_read_error && whole_read_updates>1;
  }
done:
  Free(whole_read_dir_buf);
  Free(whole_read_data);
  return okay;
}

U0 WholeFileReadProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  I64 checks=0,size=-1,attr=-1;
  U8 *data,*report;
  Bool old_raw=Raw(FALSE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=127;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) dv=Let2Drv('B',FALSE);
  }
  Fs->put_doc=doc;
  data=FileRead("B:/MissingWholeRead",&size,&attr);
  Fs->put_doc=saved;
  if (!data && !size && !attr) checks|=1;
  Free(data);
  report=DocSave(doc);
  if (StrMatch("File not found: \"B:/MissingWholeRead\".",report)) checks|=2;
  Free(report);
  DocDel(doc);
  Raw(old_raw);
  if (dv && dv->fs_type==FSt_REDSEA && WholeFileReadConcurrent(dv)) checks|=4;
  "Whole file read %X\n",checks;
}

WholeFileReadProbe;
