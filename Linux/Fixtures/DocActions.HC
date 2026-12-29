I64 entry_act_value,entry_act_lock,entry_act_cmd,entry_act_seen;
I64 entry_act_pos,entry_act_parent,entry_act_mode,entry_act_called;
I64 DocActionCB(CDoc *d,CDocEntry *e)
{
  I64 *bp=GetRBP,off;
  CHash *f=FunSegFind(bp[1],&off);
  entry_act_called++;
  entry_act_lock=d->owning_task==Fs;
  entry_act_cmd=d->cmd_U8;
  entry_act_seen=entry_act_value;
  if (d->cur_entry==e)
    entry_act_pos=d->cur_col;
  if (f && f->str && !StrCmp(f->str,"DocEntryRun") && off>0)
    entry_act_parent=1;
  CExcept *handler=Fs->last_except;
  if (handler->rbp!=*bp)
    entry_act_parent=0;
  f=FunSegFind(handler->hndlr_catch,&off);
  if (!f || !f->str || StrCmp(f->str,"DocEntryRun") || off<=0)
    entry_act_parent=0;
  f=FunSegFind(handler->hndlr_untry,&off);
  if (!f || !f->str || StrCmp(f->str,"DocEntryRun") || off<=0)
    entry_act_parent=0;
  if (entry_act_mode>=7) throw('DocAct',TRUE);
  return entry_act_mode+20;
}

U0 DocActionCase(I64 m,I64 *masks)
{
  CDoc *d=DocNew;
  CDocEntry *e=DocPrint(d,"$$BT-X,\"Action\"$$");
  I64 noreg result=-8,noreg ex=0,noreg chain=0,off,rf=GetRFlags;
  CHash *h;
  I64 i,f=e->de_flags,bit=1<<m,cmd=CH_SPACE;
  Bool link=m==3 || m==4 || m>=9,locked=m<3 || link;
  Bool silent=Silent(TRUE);
  d->flags&=~DOCF_DO_FULL_REFRESH;
  d->cur_entry=e;
  d->cur_col=2;
  d->cmd_U8=CH_SPACE;
  entry_act_value=37;
  entry_act_mode=m;
  entry_act_lock=entry_act_cmd=entry_act_called=0;
  entry_act_seen=entry_act_pos=entry_act_parent=0;
  switch (m) {
    case 0...2:
      e->de_flags|=DOCEF_CHECK_COLLAPSABLE;
      if (m==1) e->de_flags|=DOCEF_CHECKED_COLLAPSED;
      if (m==2) d->cmd_U8='A';
      break;
    case 3:case 4:case 9:case 10:
      e->de_flags|=DOCEF_LINK;
      d->left_click_link=&DocActionCB;
      d->right_click_link=&DocActionCB;
      break;
    default:
      e->de_flags|=DOCEF_LEFT_CB|DOCEF_RIGHT_CB;
      e->left_cb=&DocActionCB;
      e->right_cb=&DocActionCB;
  }
  if (m>=3 && !(m&1))
    d->cmd_U8=cmd='\n';
  try {
    result=DocEntryRun(d,e,FALSE,&entry_act_value);
  } catch {
    ex=Fs->except_ch;
    Fs->catch_except=TRUE;
    for (i=0;i<3;i++) {
      h=FunSegFind(Fs->except_callers[i],&off);
      if (h && h->str && !StrCmp(h->str,"DocEntryRun")) chain=i+1;
    }
  }
  Silent(silent);
  SetRFlags(rf);
  if (m<3 && result==DOCM_CANCEL && entry_act_value==1 ||
      3<=m<7 && result==m+20 && entry_act_value==1 ||
      m>=7 && result==-8 && entry_act_value==37)
    masks[0]|=bit;
  if (m<3 && !entry_act_called && !entry_act_parent ||
      m>=3 && entry_act_called==1 && entry_act_parent && entry_act_lock==link &&
      entry_act_cmd==cmd && entry_act_seen==37 && entry_act_pos==2)
    masks[1]|=bit;
  if (m<7 && !ex && !chain && d->cmd_U8==CH_SPACE ||
      m>=7 && ex=='DocAct' && chain==2 && d->cmd_U8==cmd)
    masks[2]|=bit;
  if ((d->owning_task==Fs)==locked && !(d->flags&DOCF_DO_FULL_REFRESH) &&
      !!(e->de_flags&DOCEF_CHECKED_COLLAPSED)==(m==0 || m==2) &&
      (m<7 && d->cur_entry==e && d->cur_col==2 ||
       m>=7 && d->cur_entry==d && !d->cur_col))
    masks[3]|=bit;
  DocUnlock(d);
  e->de_flags=f;
  DocDel(d);
}

U0 DocActions()
{
  I64 i,masks[4];
  MemSet(masks,0,sizeof(masks));
  for (i=0;i<11;i++)
    DocActionCase(i,masks);
  "Doc actions %X %X %X %X DONE\n",masks[0],masks[1],masks[2],masks[3];
}

U8 *live_tag_old;
I64 live_tag_mode,live_tag_mask;
U8 *DocLiveTagCB(CDoc *d,CDocEntry *e,CTask *task)
{
  I64 *bp=GetRBP,off;
  CHash *f=FunSegFind(bp[1],&off);
  if (f && f->str && !StrCmp(f->str,"DocRecalc") && off>0)
    live_tag_mask|=1;
  if (d->owning_task==Fs && d->mem_task==task)
    live_tag_mask|=2;
  if (live_tag_old==e->tag)
    live_tag_mask|=4;
  if (live_tag_mode&1) throw('TagAct',TRUE);
  return StrNew("done",task);
}

I64 DocLiveTagCase(I64 m)
{
  CDoc *d=DocNew;
  CDocEntry *e=DocPrint(d,"$$TX+TC,\"seed\"$$");
  I64 noreg result=-1,noreg ex=0,noreg caller=0,off,rf=GetRFlags;
  CHash *h;
  I64 check=0;
  Bool saved=Silent(TRUE);
  live_tag_old=e->tag;
  e->tag_cb=&DocLiveTagCB;
  live_tag_mask=0;
  live_tag_mode=m;
  if (m&2) DocLock(d);
  try {
    result=DocRecalc(d);
  } catch {
    ex=Fs->except_ch;
    Fs->catch_except=TRUE;
    h=FunSegFind(Fs->except_callers[1],&off);
    if (h && h->str && !StrCmp(h->str,"DocRecalc")) caller=1;
  }
  Silent(saved);
  SetRFlags(rf);
  if (live_tag_mask==7 && (d->owning_task==Fs)==(m!=0)) {
    if (m&1) {
      if (result==-1 && ex=='TagAct' && caller && e->tag==live_tag_old)
        check=1<<m;
    } else if (result==1 && !ex && !caller && e->max_col==4 && !StrCmp(e->tag,"done"))
      check=1<<m;
  }
  if (ex) e->tag=NULL;
  DocUnlock(d);
  DocDel(d);
  return check;
}

U0 DocLiveTags()
{
  I64 i,bits=0;
  for (i=0;i<4;i++)
    bits|=DocLiveTagCase(i);
  "Tag callbacks %X DONE\n",bits;
}

DocActions;
DocLiveTags;
