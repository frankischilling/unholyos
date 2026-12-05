// Exercises Terry A. Davis's FunRep and Uf from Adam/ADbg.HC.

U8 *fun_rep_source=
    "I64 FunReportLeaf(I64 noreg frame_arg)\n"
    "{\n"
    "  I64 noreg frame_local=frame_arg+1;\n"
    "  I64 reg R15 frame_reg=frame_arg+2;\n"
    "  return frame_local+frame_reg;\n"
    "}\n";

U0 FunRepProbe()
{
  CDoc *doc=DocNew,*old_doc=Fs->put_doc;
  CTask *task=CAlloc(sizeof(CTask));
  CBlkDev *bd;
  CHashFun *fun=NULL;
  CHashClass forward[3];
  CMemberLst *local=NULL,*ml;
  CDbgInfo *map;
  I64 checks=0;
  U8 buf[256],*rbp=buf+128,*save,expected[64];
  Bool raw=Raw(FALSE);

  MemSet(forward,0,sizeof(forward));
  forward[0].fwd_class=&forward[1];
  forward[1].fwd_class=&forward[2];
  if (OptClassFwd(&forward[0])==&forward[2] &&
      OptClassFwd(&forward[2])==&forward[2])
    checks|=32;

  if (!Let2Drv('B',FALSE) && (bd=BlkDevNextFreeSlot('B',BDT_RAM))) {
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite("B:/FunReportLeaf.HC",fun_rep_source,StrLen(fun_rep_source))) {
    ExeFile2("B:/FunReportLeaf.HC");
    fun=HashFind("FunReportLeaf",Fs->hash_table,HTT_FUN);
  }

  if (doc && fun) {
    doc->flags|=DOCF_NO_CURSOR;
    Fs->put_doc=doc;
    FunRep("FunReportLeaf");
    save=DocSave(doc);
    if (save && StrMatch("frame_arg",save) && StrMatch("frame_local",save) &&
        StrMatch("R15 frame_reg",save) && StrMatch("Stk Size",save))
      checks|=1;
    Free(save);

    for (ml=fun->member_lst_and_root;ml;ml=ml->next)
      if (!StrCmp(ml->str,"frame_local"))
        local=ml;
    if (local && local->offset>=-128 && local->offset<0) {
      MemSet(buf,0,sizeof(buf));
      *(rbp+local->offset)(I64 *)=0x3141592653589793;
      DocClear(doc);
      FunRep("FunReportLeaf",rbp);
      save=DocSave(doc);
      if (save && StrMatch("3141592653589793",save))
        checks|=2;
      Free(save);
      if (task) {
        task->r15=0x1029384756ABCDEF;
        DocClear(doc);
        FunRep("FunReportLeaf",rbp,2,task);
        save=DocSave(doc);
        if (save && StrMatch("3141592653589793",save) &&
            StrMatch("1029384756ABCDEF",save))
          checks|=4;
        Free(save);
      }
    }

    if (map=fun->dbg_info) {
      StrPrint(expected,"Code Size:%04X",
          map->body[map->max_line-map->min_line+1]-map->body[0]);
      DocClear(doc);
      Uf("FunReportLeaf");
      save=DocSave(doc);
      if (save && StrMatch(expected,save) && StrMatch("Stk Size",save) &&
          StrMatch("$$HL,1$$",save) && StrMatch("FunReportLeaf.HC,",save))
        checks|=8;
      Free(save);
      fun->dbg_info=NULL;
      DocClear(doc);
      Uf("FunReportLeaf");
      save=DocSave(doc);
      if (save && !StrMatch("Code Size:",save) &&
          StrMatch("Stk Size",save) && StrMatch("$$HL,1$$",save))
        checks|=16;
      Free(save);
      fun->dbg_info=map;
    }
  }
  Fs->put_doc=old_doc;
  if (doc)
    DocDel(doc);
  Free(task);
  Raw(raw);
  "Function report %X\n",checks;
}

FunRepProbe;
