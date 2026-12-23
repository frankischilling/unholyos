// Inspect a live form built by Terry A. Davis's Adam/DolDoc/DocForm.HC.
class CFormBind
{
  I64 action format "$$BT,\"Run\"$$\n" data "button";
  U8 bytes[4] format "$$HX,4,4$$\n" data "bytes";
  U8 name[12] format "$$DA-P,A=\"Name:%s\"$$\n";
  U16 count format "$$DA-TRM,A=\"Count:%d\"$$\n";
  I64 checks;
};

U0 FormBindWatch(CFormBind *f)
{
  CTask *parent=Fs->parent_task;
  CDoc *doc;
  CDocEntry *e;
  I64 i;
  Bool unlock;
  for (i=0;i<500;i++) {
    if ((doc=DocDisplay(parent)) && doc->desc=='Form' &&
        Bt(&parent->task_flags,TASKf_AWAITING_MSG)) {
      unlock=DocLock(doc);
      for (e=doc->head.next;e!=doc;e=e->next) {
        if (e->type_u8==DOCT_BTTN) {
          if (e->data==&f->action) f->checks|=1;
          if (e->my_fmt_data && !StrCmp(e->my_fmt_data,"button")) f->checks|=2;
        }
        if (e->type_u8==DOCT_HEX_ED) {
          if (e->data==f->bytes && e->len==4 && e->hex_ed_width==4)
            f->checks|=4;
          if (e->my_fmt_data && !StrCmp(e->my_fmt_data,"bytes")) f->checks|=8;
        }
        if (e->type_u8==DOCT_DATA && e->data==f->name && e->len==11 &&
            !StrCmp(e->tag,"Name:Ada_"))
          f->checks|=16;
        if (e->type_u8==DOCT_DATA && e->data==&f->count && e->raw_type==RT_U16 &&
            !StrCmp(e->tag,"Count:37"))
          f->checks|=32;
      }
      if (unlock) DocUnlock(doc);
      break;
    }
    Sleep(10);
  }
  TaskMsg(parent,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

U0 DocFormBindProbe()
{
  CFormBind f;
  CTask *watch;
  I64 old=Fs->border_src;
  MemSet(&f,0,sizeof(CFormBind));
  StrCpy(f.name,"Ada");
  f.count=37;
  watch=Spawn(&FormBindWatch,&f,"Watch form",,Fs);
  if (watch) {
    if (!DocForm(&f,"CFormBind",DOF_DONT_WINMGR_SYNC) && Fs->border_src==old)
      f.checks|=64;
    while (TaskValidate(watch)) Yield;
  }
  "Form binding %X DONE\n",f.checks;
}

DocFormBindProbe;
