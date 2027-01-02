// Check EdSpriteIns and EdSpriteEd in Terry A. Davis's Adam/Gr/SpriteMain.HC.
I64 esr_mode,esr_stage;

U0 EsrSelect(CTask *owner)
{
  I64 i,prev=-1;
  U8 *key;
  CTask *p;
  CDoc *d;
  for (i=0;i<900;i++) {
    p=owner->popup_task;
    if (TaskValidate(p) && p->task_num!=prev && Bt(&p->task_flags,TASKf_AWAITING_MSG) &&
        (d=DocDisplay(p)) && d->desc=='Menu') {
      if (!esr_stage)
        key="Make Sprite";
      else if (esr_stage==1 && esr_mode&8)
        key="Transform On  (for use with 3D icons)";
      else if (esr_mode&2)
        key="Abort Sprite";
      else
        key="Exit  Sprite";
      if (DocFind(d,I64_MIN,key)) {
        prev=p->task_num;
        esr_stage++;
        TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SPACE,0,0);
        if (esr_stage==3 || esr_stage==2 && !(esr_mode&8)) return;
      }
    }
    Sleep(10);
  }
  esr_stage=-1;
  if (TaskValidate(p))
    TaskMsg(p,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  else
    TaskMsg(owner,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

Bool EsrTry(I64 m)
{
  CDoc *doc=DocNew;
  CDocEntry *e=NULL;
  CDocBin *b;
  CTask *w;
  U8 data[4],*orig=NULL;
  I64 sp,n=0,num=1;
  Bool noreg ok=TRUE;
  Bool edit=Bt(&m,0),abort=Bt(&m,1),locked=Bt(&m,2),grow=Bt(&m,3);
  doc->cur_bin_num=37;
  esr_stage=0;
  if (edit) {
    data[n++]=SPT_COLOR|SPF_SEL;
    data[n++]=RED;
    data[n]=SPT_END;
    e=DocSprite(doc,data,"$$SP,\"Act 50%%\",BI=%d$$");
    orig=e->bin_data->data;
    doc->cur_entry=e;
    doc->cur_col=0;
    DocRecalc(doc);
    esr_stage=1;
    num=37;
    if (!abort) data[0]=SPT_COLOR;
  }
  esr_mode=m;
  w=Spawn(&EsrSelect,Fs,"Edit sprite",,Fs);
  if (locked) DocLock(doc);
  sp=GetRSP;
  try {
    if (edit) EdSpriteEd(doc);
    else EdSpriteIns(doc);
  } catch {
    Fs->catch_except=TRUE;
    ok=FALSE;
  }
  if (sp!=GetRSP || DocUnlock(doc)!=(locked && abort)) ok=FALSE;
  while (TaskValidate(w)) Yield;
  b=doc->bin_head.next;
  if (esr_stage!=2+grow || doc->cur_col) ok=FALSE;
  if (!edit && abort) {
    if (b!=&doc->bin_head || doc->cur_bin_num!=1 || doc->cur_entry!=doc) ok=FALSE;
  } else {
    if (grow && !abort) data[n++]=SPT_TRANSFORM_ON;
    data[n++]=SPT_END;
    if (b==&doc->bin_head || b->next!=&doc->bin_head || b->num!=num || b->use_cnt!=1 ||
        doc->cur_bin_num!=num+1 || doc->cur_entry->type.u8[0]!=DOCT_SPRITE ||
        doc->cur_entry->bin_data!=b || edit && e!=doc->cur_entry ||
        abort && b->data!=orig || b->size!=n || MemCmp(b->data,data,n))
      ok=FALSE;
  }
  DocDel(doc);
  return ok;
}

U0 EsrRun(I64 *result)
{
  I64 m,bits=0;
  for (m=0;m<16;m++)
    if (EsrTry(m)) Bts(&bits,m);
  *result=bits;
}

U0 SpriteResourceFrames()
{
  I64 bits=0;
  CTask *worker;
  if (Fs==adam_task) {
    worker=Spawn(&EsrRun,&bits,"Edit sprites",-1,Fs);
    while (TaskValidate(worker)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    }
  } else
    EsrRun(&bits);
  "\nEdit sprites %X DONE\n",bits;
}

SpriteResourceFrames;
