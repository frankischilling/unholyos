// Terry A. Davis's DocTree.HC and ARegistry.HC leave an edited document
// locked when DocWrite throws. Use a private document for each operation.
#ifaot
import Bool DocTreeWriteJoin(CDoc *doc,U8 *path,Bool write,U8 *fmt,I64 argc,I64 *argv);
import Bool DocTreeAppendJoin(CDoc *doc,U8 *path,Bool write,U8 *fmt,I64 argc,I64 *argv);
import Bool RegCache();
import Bool RegAppend(U8 *path,U8 *fmt,...);
import U0 AOnceFlush();
import U0 OnceFlush();
import U0 TipOfDay(U8 *tip_file="::/Doc/Tips.DD");
import U0 BookLines(CDoc *doc_out=NULL,I64 start,I64 lines,
                    U8 *book_filename="::/Misc/Bible.TXT.Z");
import U0 MapFileLoad(U8 *filename);
import I64 RedSeaFileWrite(CDrv *dv,U8 *cur_dir,U8 *name,U8 *buf,I64 size,
                          CDate cdt,I64 attr);
#endif

Bool TreeFileCase(I64 n)
{
  CDoc *doc=DocNew,*saved=sys_registry_doc;
  CDrv *drive=Fs->cur_dv;
  U8 *bad="?:/Bad.DD",*path="Reward1/Reward2",*dir=DirCur,*home=blkdev.home_dir;
  I64 noreg err=0;
  I64 res=-1,expected='Drv',value=-1;
  Bool silent=Silent(OFF),muted,held,valid,cached;
  Bool writing=8<=n<=15 || n==29 || n==30,loading=17<=n<=21;
  if (n==5) expected=0;
  if (n==7 || n==16 || n==31) {
    expected=0;
    value=n==31;
  }
  if (writing) expected='StrPrint';
  if (22<=n<=28) expected='Compress';
  StrCpy(doc->filename.name,"B:/Bad%s/Reg.DD");
  if (n==15) DocLock(doc);
  sys_registry_doc=doc;
  if (n==29) path="Once/Adam";
  if (n==30) path="Once/User";
  if (n==31) DocTreeWrite(doc,path,FALSE,"19;\n");
  if (loading) {
    sys_registry_doc=NULL;
    blkdev.home_dir="?:/Failure";
  }
  try {
    switch(n) {
      case 0: res=DocTreeFFind(bad,path); break;
      case 1: res=DocTreeFWrite(bad,path,"3;\n"); break;
      case 2: res=DocTreeFAppend(bad,path,"4;\n"); break;
      case 3: res=DocTreeFExe(bad,path); break;
      case 4: TipOfDay(bad); break;
      case 5: BookLines(doc,1,0,bad); break;
      case 6: MapFileLoad(bad); break;
      case 7: res=DocTreeWrite(doc,path,FALSE,"5;\n"); break;
      case 8: res=DocTreeWrite(doc,path,TRUE,"6;\n"); break;
      case 9: res=DocTreeAppend(doc,path,TRUE,"7;\n"); break;
      case 10: res=RegWrite(path,"8;\n"); break;
      case 11: res=RegAppend(path,"9;\n"); break;
      case 12: res=RegDft(path,"10;\n"); break;
      case 13: res=DocTreeWriteJoin(doc,path,TRUE,"11;\n",0,NULL); break;
      case 14: res=DocTreeAppendJoin(doc,path,TRUE,"12;\n",0,NULL); break;
      case 15: res=RegDft(path,"13;\n"); break;
      case 16: res=DocTreeAppend(doc,path,FALSE,"14;\n"); break;
      case 17: res=RegCache; break;
      case 18: res=RegDft(path,"15;\n"); break;
      case 19: res=RegWrite(path,"16;\n"); break;
      case 20: res=RegAppend(path,"17;\n"); break;
      case 21: res=RegExe(path); break;
      case 22: res=DocTreeFFind("B:/TreeIO.DD.Z",path); break;
      case 23: res=DocTreeFWrite("B:/TreeIO.DD.Z",path,"17;\n"); break;
      case 24: res=DocTreeFAppend("B:/TreeIO.DD.Z",path,"18;\n"); break;
      case 25: res=DocTreeFExe("B:/TreeIO.DD.Z",path); break;
      case 26: TipOfDay("B:/TreeIO.DD.Z"); break;
      case 27: BookLines(doc,1,2,"B:/TreeIO.DD.Z"); break;
      case 28: MapFileLoad("B:/TreeIO.DD.Z"); break;
      case 29: AOnceFlush; break;
      case 30: OnceFlush; break;
      case 31: res=RegDft(path,"20;\n"); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  muted=Silent(OFF);
  held=doc->owning_task==Fs;
  blkdev.home_dir=home;
  cached=!!sys_registry_doc;
  if (loading && sys_registry_doc) DocDel(sys_registry_doc);
  sys_registry_doc=saved;
  valid=err==expected && res==value && muted==loading &&
        held==writing && cached!=loading && Fs->cur_dv==drive &&
        DocTreeFind(doc,path)==(writing || n==7 || n==16 || n==31);
  Cd(dir);
  Free(dir);
  DocUnlock(doc);
  DocDel(doc);
  Silent(silent);
  return valid;
}

I64 TreeFileErrors()
{
  I64 n,bits=0;
  U8 storage[BLK_SIZE];
  CArcCompress *arc=storage;
  if (Let2Drv('B')->bd->type!=BDT_RAM || FileFind("B:/TreeIO.DD.Z"))
    return 0;
  MemSet(storage,0,sizeof(storage));
  arc->compressed_size=sizeof(CArcCompress);
  arc->compression_type=255;
  // PrsExp.HC rejects taking the address of an extern in AOT code.
  #ifaot
  RedSeaFileWrite(Let2Drv('B'),"/","TreeIO.DD.Z",storage,sizeof(CArcCompress),
                  Now,RS_ATTR_COMPRESSED);
  #else
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  (*write)(Let2Drv('B'),"/","TreeIO.DD.Z",storage,sizeof(CArcCompress),
           Now,RS_ATTR_COMPRESSED);
  #endif
  for (n=0;n<32;n++)
    if (TreeFileCase(n)) bits|=1<<n;
  Del("B:/TreeIO.DD.Z",,,FALSE);
  return bits;
}

"Tree file errors %X DONE\n",TreeFileErrors;
