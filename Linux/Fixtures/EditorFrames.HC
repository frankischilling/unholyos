// Compare the editor and status callbacks from Terry A. Davis's
// Adam/DolDoc/DocEd.HC and the key loop in DocGet.HC.
CTask *edf_task;
CDoc *edf_border;
I64 edf_pc[7],edf_flags,edf_seen,edf_visits;
Bool edf_raise;

Bool EdfSite(I64 pc,U8 *name)
{
  I64 offset;
  CHash *h;
  if (!pc) return FALSE;
  h=FunSegFind(pc,&offset);
  return h && h->str && offset>0 && !StrCmp(h->str,name);
}

U8 *EdfTag(CDoc *doc,CDocEntry *e,CTask *task)
{
  I64 i;
  if (Fs==edf_task && Fs->display_doc==doc && !(edf_visits++)) {
    edf_seen=1;
    edf_border=Fs->border_doc;
    if (Fs->put_doc==doc && edf_border && edf_border->flags&DOCF_BORDER_DOC &&
        Fs->title_src==TTS_ED_FILENAME && !StrCmp(Fs->task_title,"B:/Editor.TXT") &&
        Fs->text_attr==DOC_ATTR_DFT_TEXT)
      edf_seen|=2;
    for (i=0;i<7;i++) edf_pc[i]=Caller(i);
    if (edf_raise) {
      e->tag=NULL;
      throw('EdTag');
    }
  }
  return StrNew("Now",task);
}

I64 EdfBorder(CDoc *doc,CDoc *border)
{
  I64 n=0,bits=0,bindings=0,old_flags=doc->flags;
  I64 filter=doc->find_replace->filter_lines;
  U8 *s;
  CDocEntry *e,*cur=doc->cur_entry;
  doc->cur_entry=doc;
  doc->flags|=DOCF_MORE|DOCF_AUTO_SAVE|DOCF_OVERSTRIKE|DOCF_IN_DOLLAR;
  doc->find_replace->filter_lines=1;
  for (e=border->head.next;e!=border;e=e->next) {
    if (e->type_u8==DOCT_DATA) {
      if (e->data==Fs->task_title && e->len==STR_LEN-1) bindings|=1;
      if (e->data==&doc->undo_cnt) bindings|=2;
      if (e->data==&doc->line) bindings|=4;
      if (e->data==&doc->col) bindings|=8;
    }
    if (e->de_flags&DOCEF_TAG_CB && e->user_data==doc && e->tag_cb) {
      s=(*e->tag_cb)(border,e,Fs);
      if (s && MSize(s)==8)
        switch (n) {
          case 0: if (!StrNCmp(s,"More",4) && s[4]==0xC4 && !s[5]) bits|=1; break;
          case 1: if (!StrCmp(s,"EOF")) bits|=2; break;
          case 2: if (!StrCmp(s,"F")) bits|=4; break;
          case 3: if (!StrCmp(s,"O")) bits|=8; break;
          case 4: if (!StrCmp(s,"S")) bits|=16; break;
          case 5: if (!StrCmp(s,"$$")) bits|=32; break;
        }
      Free(s);
      n++;
    }
  }
  if (n==6) bits|=64;
  if (bindings==15) bits|=128;
  // The six status callbacks replace unused fields with horizontal bars.
  doc->flags&=~(DOCF_MORE|DOCF_AUTO_SAVE|DOCF_OVERSTRIKE|DOCF_IN_DOLLAR);
  doc->find_replace->filter_lines=0;
  doc->cur_entry=doc->head.next;
  n=0;
  for (e=border->head.next;e!=border;e=e->next)
    if (e->de_flags&DOCEF_TAG_CB && e->user_data==doc && e->tag_cb) {
      s=(*e->tag_cb)(border,e,Fs);
      if (s && MSize(s)==8)
        switch (n) {
          case 0:
            if (StrLen(s)==5 && *s(U32 *)==0xC4C4C4C4 &&
                s[4]==0xC4)
              bits|=256;
            break;
          case 1: if (!StrCmp(s,"TX ")) bits|=512; break;
          default: if (n<6 && s[0]==0xC4 && !s[1]) bits|=1<<(8+n);
        }
      Free(s);
      n++;
    }
  doc->cur_entry=cur;
  doc->flags=old_flags;
  doc->find_replace->filter_lines=filter;
  return bits;
}

I64 EdfRun(I64 mode)
{
  CDoc *p=Fs->put_doc,*d=Fs->display_doc,*b=Fs->border_doc,*doc=DocNew;
  CDocEntry *e;
  CMenu *menu=Fs->cur_menu;
  I64 src=Fs->title_src,attr=Fs->text_attr,ch=CH_ESC,bits=0;
  I64 noreg err=0,res=-1;
  U8 title[STR_LEN],*sp=GetRSP;
  Bool silent=Silent(TRUE);
  CExcept *prev=Fs->last_except;
  MemCpy(title,Fs->task_title,STR_LEN);
  Fs->title_src=TTS_CONST;
  StrCpy(Fs->task_title,"Outer");
  Fs->text_attr=0x32;
  doc->flags|=DOCF_ALLOW_UNDO;
  StrCpy(doc->filename.name,"B:/Editor.TXT");
  e=DocPrint(doc,"$$TX+TC,\"First\"$$");
  e->tag_cb=&EdfTag;
  edf_seen=edf_visits=0;
  edf_task=Fs;
  edf_raise=mode==2;
  edf_border=NULL;
  MemSet(edf_pc,0,sizeof(edf_pc));
  if (mode==1) ch=CH_SHIFT_ESC;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,ch,1,0);
  try {
    res=DocEd(doc,DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  edf_task=NULL;
  if (edf_seen==3 && doc->parent_doc==d && doc->win_task==Fs) bits|=1;
  if (EdfSite(edf_pc[0],"EdfTag") && EdfSite(edf_pc[1],"DocRecalc")) bits|=2;
  if (EdfSite(edf_pc[2],"DocGetKey") && EdfSite(edf_pc[3],"View") &&
      EdfSite(edf_pc[4],"DocEd") && EdfSite(edf_pc[5],"EdfRun")) bits|=4;
  if (sp==GetRSP && Fs->last_except==prev && Fs->cur_menu==menu) bits|=8;
  if (mode==2) {
    if (err=='EdTag' && res==-1) bits|=16;
    if (Fs->border_doc==edf_border && Fs->display_doc==doc && Fs->put_doc==doc)
      bits|=32;
    if (Fs->title_src==TTS_ED_FILENAME && !StrCmp(Fs->task_title,"B:/Editor.TXT") &&
        Fs->text_attr==DOC_ATTR_DFT_TEXT) bits|=64;
    if (doc->owning_task==Fs && Bt(&doc->locked_flags,DOClf_LOCKED)) bits|=128;
    if (edf_border && Fs->border_doc==edf_border)
      edf_flags=EdfBorder(doc,edf_border);
  } else {
    if (!err && res==!mode) bits|=16;
    if (Fs->border_doc==b && Fs->display_doc==d && Fs->put_doc==p) bits|=32;
    if (Fs->title_src==TTS_CONST && !StrCmp(Fs->task_title,"Outer") &&
        Fs->text_attr==0x32) bits|=64;
    if (!Bt(&doc->locked_flags,DOClf_LOCKED)) bits|=128;
  }
  Fs->put_doc=p;
  Fs->display_doc=d;
  if (edf_border && Fs->border_doc==edf_border) {
    Fs->border_doc=b;
    DocDel(edf_border);
  }
  Fs->border_doc=b;
  Fs->title_src=src;
  MemCpy(Fs->task_title,title,STR_LEN);
  Fs->text_attr=attr;
  if (doc->owning_task==Fs) DocUnlock(doc);
  e->tag_cb=NULL;
  DocDel(doc);
  Silent(silent);
  return bits;
}

I64 EdfScroll()
{
  CDoc *p=Fs->put_doc,*d=Fs->display_doc,*doc=DocNew;
  CDocEntry *e=DocPrint(doc,"$$AN,\"Row\"$$");
  I64 ch,sc,bits=0;
  Bool show=LBtr(&Fs->display_flags,DISPLAYf_SHOW);
  Bool key=LBts(&Fs->win_inhibit,WIf_SELF_KEY_DESC);
  DocLock(doc);
  doc->win_task=Fs;
  Fs->put_doc=Fs->display_doc=doc;
  doc->top_line_num=37;
  doc->line_start_col=127;
  e->de_flags|=DOCEF_FILTER_SKIP;
  doc->find_replace->filter_lines=1;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'z',SCF_KEY_DESC|2,0);
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,3,0);
  ch=DocGetKey(&sc);
  if (ch==CH_SHIFT_ESC && sc==3) bits|=1;
  for (e=doc->head.next;e!=doc;e=e->next)
    if (e->type_u8==DOCT_ANCHOR && !doc->find_replace->filter_lines &&
        !(e->de_flags&DOCEF_FILTER_SKIP))
      bits|=2;
  if (Bt(&Fs->win_inhibit,WIf_SELF_KEY_DESC)) bits|=4;
  if (doc->top_line_num==37 && doc->line_start_col==127) bits|=8;
  Fs->put_doc=p;
  Fs->display_doc=d;
  LBEqu(&Fs->win_inhibit,WIf_SELF_KEY_DESC,key);
  LBEqu(&Fs->display_flags,DISPLAYf_SHOW,show);
  DocUnlock(doc);
  DocDel(doc);
  return bits;
}

I64 EdfLongLine()
{
  CDoc *put=Fs->put_doc,*display=Fs->display_doc,*doc=DocNew;
  Bool show=LBtr(&Fs->display_flags,DISPLAYf_SHOW);
  Bool raw=Raw(FALSE),silent=Silent(FALSE);
  I64 ch,x0,bits=0;
  U8 text[128];
  DocLock(doc);
  doc->flags&=~DOCF_WORD_WRAP;
  doc->win_task=Fs;
  Fs->put_doc=Fs->display_doc=doc;
  MemSet(text,'x',127);
  text[127]=0;
  DocPrint(doc,"%s",text);
  DocRecalc(doc,RECALCF_HAS_CURSOR);
  x0=doc->line_start_col;
  if (x0>8 && doc->x==127) bits|=1;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,'\n',SC_ENTER,0);
  ch=DocGetKey;
  if (ch=='\n' && !doc->x && doc->line_start_col==x0) bits|=2;
  DocPrint(doc,"Project drive link 1\nT:/Home>");
  DocRecalc(doc,RECALCF_HAS_CURSOR);
  if (doc->x==8 && doc->line_start_col==8) bits|=4;
  Fs->put_doc=put;
  Fs->display_doc=display;
  LBEqu(&Fs->display_flags,DISPLAYf_SHOW,show);
  Silent(silent);
  Raw(raw);
  DocUnlock(doc);
  DocDel(doc);
  return bits;
}

I64 edf_choose,edf_end;
I64 EdfChoose(CDoc *doc,CDocEntry *)
{
  I64 i;
  for (i=0;i<4;i++) edf_pc[i]=Caller(i);
  if (doc->desc=='Menu' && Fs->border_src==BDS_CONST &&
      Bt(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC) && Fs->task_end_cb)
    edf_choose=1;
  return 27;
}

I64 EdfMenu(I64 mode)
{
  CDoc *p=Fs->put_doc,*d=Fs->display_doc,*b=Fs->border_doc,*doc=DocNew;
  CDocEntry *e;
  U8 title[STR_LEN],*sp=GetRSP,*old_end=Fs->task_end_cb;
  CExcept *prev=Fs->last_except;
  I64 src=Fs->title_src,attr=Fs->text_attr,old_border=Fs->border_src;
  I64 bits=0,ch=CH_ESC;
  I64 noreg res=-9,err=0;
  Bool old_break=LBtr(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC);
  Bool silent=Silent(TRUE);
  MemCpy(title,Fs->task_title,STR_LEN);
  Fs->task_end_cb=NULL;
  Fs->border_src=BDS_CUR_DRV;
  edf_choose=0;
  edf_task=Fs;
  edf_seen=edf_visits=0;
  edf_border=NULL;
  edf_raise=mode==2;
  MemSet(edf_pc,0,sizeof(edf_pc));
  e=DocPrint(doc,"$$TX+TC,\"Pick\"$$");
  e->tag_cb=&EdfTag;
  e->de_flags|=DOCEF_LEFT_CB;
  e->left_cb=&EdfChoose;
  doc->cmd_U8=CH_SPACE;
  if (mode==3) e->de_flags&=~DOCEF_LEFT_CB;
  if (mode==1) {
    ch=CH_SHIFT_ESC;
    DocLock(doc);
  }
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,ch,1,0);
  if (!mode || mode==3) TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
  try {
    res=DocMenu(doc,DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (!mode) FlushMsgs;
  edf_task=NULL;
  if (sp==GetRSP && Fs->last_except==prev) bits|=1;
  if (doc->desc=='Menu' && edf_seen) bits|=2;
  if (mode==2) {
    if (err=='EdTag' && res==-9) bits|=4;
    if (Fs->task_end_cb && Fs->border_src==BDS_CONST &&
        Bt(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC)) bits|=8;
    if (Fs->border_doc==edf_border && Fs->display_doc==doc &&
        Fs->put_doc==doc && doc->owning_task==Fs) bits|=16;
    if (EdfSite(edf_pc[5],"DocMenu") && EdfSite(edf_pc[6],"EdfMenu"))
      bits|=32;
  } else {
    if (!err && (mode && res==DOCM_CANCEL || !mode && res==27)) bits|=4;
    if (!Fs->task_end_cb && Fs->border_src==BDS_CUR_DRV &&
        !Bt(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC)) bits|=8;
    if (Fs->border_doc==b && Fs->display_doc==d && Fs->put_doc==p &&
        Bt(&doc->locked_flags,DOClf_LOCKED)==(mode==1)) bits|=16;
    if (mode) {
      if (!edf_choose && (mode!=3 || edf_visits==2) &&
          EdfSite(edf_pc[5],"DocMenu") &&
          EdfSite(edf_pc[6],"EdfMenu")) bits|=32;
    } else if (edf_choose && EdfSite(edf_pc[0],"EdfChoose") &&
               EdfSite(edf_pc[1],"DocEntryRun") && EdfSite(edf_pc[2],"DocMenu") &&
               EdfSite(edf_pc[3],"EdfMenu")) bits|=32;
  }
  Fs->put_doc=p;
  Fs->display_doc=d;
  if (edf_border && Fs->border_doc==edf_border) {
    Fs->border_doc=b;
    DocDel(edf_border);
  }
  Fs->border_doc=b;
  Fs->border_src=old_border;
  Fs->task_end_cb=old_end;
  LBEqu(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC,old_break);
  Fs->title_src=src;
  MemCpy(Fs->task_title,title,STR_LEN);
  Fs->text_attr=attr;
  if (doc->owning_task==Fs) DocUnlock(doc);
  DocDel(doc);
  Silent(silent);
  return bits;
}

U0 EdfEndChild(U8 *)
{
  CDoc *doc=DocNew;
  I64 old_border=Fs->border_src;
  U8 *old_end=Fs->task_end_cb,*sp=GetRSP;
  CExcept *prev=Fs->last_except;
  Bool old_break=Bt(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC);
  DocPrint(doc,"Close");
  if (DocMenu(doc,DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW|DOF_INTERCEPT_TASK_END)
        ==DOCM_CANCEL)
    edf_end|=2;
  if (sp==GetRSP && Fs->last_except==prev && Fs->task_end_cb==old_end &&
      old_border==Fs->border_src &&
      Bt(&Fs->task_flags,TASKf_BREAK_TO_SHIFT_ESC)==old_break)
    edf_end|=4;
  if (Fs->put_doc==doc && Fs->display_doc==doc && !Fs->except_ch)
    edf_end|=8;
  if (EdfSite(Fs->except_callers[0],"DocMenuEndTaskCB") &&
      EdfSite(Fs->except_callers[1],"GetKey") &&
      EdfSite(Fs->except_callers[2],"DocGetKey") &&
      EdfSite(Fs->except_callers[3],"View") &&
      EdfSite(Fs->except_callers[4],"DocEd") &&
      EdfSite(Fs->except_callers[5],"DocMenu")) edf_end|=16;
}

I64 EdfEndMenu()
{
  I64 deadline=cnts.jiffies+5*JIFFY_FREQ;
  CTask *child;
  edf_end=0;
  child=Spawn(&EdfEndChild,NULL,"End menu",,Fs);
  if (!child) return 0;
  while (TaskValidate(child) && cnts.jiffies<deadline) {
    if (child->task_end_cb && Bt(&child->task_flags,TASKf_AWAITING_MSG)) {
      edf_end=1;
      break;
    }
    Yield;
  }
  if (TaskValidate(child)) Kill(child);
  // Kill returns once TaskEnd clears the flag. The callback may still be running.
  deadline=cnts.jiffies+5*JIFFY_FREQ;
  while (TaskValidate(child) && cnts.jiffies<deadline) {
    if (Fs==adam_task) {
      // At startup Adam must service the callback's exception log.
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    } else
      Yield;
  }
  if (TaskValidate(child)) {
    Kill(child,FALSE);
    return -1;
  }
  return edf_end;
}

class CEdfForm
{
  U8 name[12] format "$$DA-P,A=\"Name:%s\"$$\n";
  U16 count format "$$DA-TRM,A=\"Count:%d\"$$\n";
};

I64 edf_heap_pc[12][5],edf_calls;
U0 EdfAlloc(U8 *p)
{
  I64 i,j;
  if (p && edf_task==Fs && edf_calls<12) {
    j=edf_calls++;
    for (i=0;i<5;i++) edf_heap_pc[j][i]=Caller(i+1);
  }
}

I64 EdfFields()
{
  I64 i,bits=0,noreg res=-1;
  U8 *save=ext[EXT_HEAPLOG_MALLOC],*sp=GetRSP;
  CEdfForm f;
  CDoc *doc=DocNew,*p=Fs->put_doc,*d=Fs->display_doc;
  CDocEntry *e;
  I64 border=Fs->border_src;
  StrCpy(f.name,"Ada");
  f.count=37;
  doc->flags|=DOCF_NO_CURSOR;
  DefineLstLoad("ST_EDF_LIST","Blue\0Gold\0");
  e=DocPrint(doc,"$$LS-P,\"Blue\",D=\"ST_EDF_LIST\"$$");
  edf_task=Fs;
  for (i=0;i<4;i++) {
    if (!i) TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
    if (i==3) {
      e=CAlloc(sizeof(CDocEntry));
      e->tag=StrNew("Oak_");
      e->type_u8=DOCT_DATA;
      e->de_flags=DOCEF_TAG|DOCEF_AUX_STR|DOCEF_REMALLOC_DATA|DOCEF_HAS_TERMINATOR;
      e->data=NULL;
      e->min_col=0;
      e->len=4;
      e->raw_type=RT_I64;
      e->aux_str="%s";
    }
    edf_calls=0;
    try {
      ext[EXT_HEAPLOG_MALLOC]=&EdfAlloc;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      switch (i) {
        case 0: res=DocForm(&f,"CEdfForm",DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW,
                           "Start\n","End\n"); break;
        case 1: DocDataFmt(doc,e,1); break;
        case 2: DocDataScan(doc,e); break;
        case 3: DocDataScan(doc,e); break;
      }
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      Fs->catch_except=TRUE;
    }
    ext[EXT_HEAPLOG_MALLOC]=save;
    if (i==0) {
      if (!res && Fs->put_doc==p && Fs->display_doc==d && border==Fs->border_src &&
          f.count==37 && !StrCmp(f.name,"Ada")) bits|=1;
      if (edf_calls>=4 && EdfSite(edf_heap_pc[0][2],"DocNew") &&
          EdfSite(edf_heap_pc[0][3],"DocForm") &&
          EdfSite(edf_heap_pc[0][4],"EdfFields")) bits|=2;
    }
    if (i==1) {
      if (!StrCmp(e->tag,"[Gold]")) bits|=4;
      if (edf_calls==3 && EdfSite(edf_heap_pc[0][1],"StrPrintJoin") &&
          EdfSite(edf_heap_pc[0][2],"MStrPrint") &&
          EdfSite(edf_heap_pc[1][1],"StrNew") && EdfSite(edf_heap_pc[1][2],"MStrPrint") &&
          EdfSite(edf_heap_pc[2][1],"StrNew") && EdfSite(edf_heap_pc[2][2],"DocDataFmt"))
        bits|=8;
    }
    if (i==2) {
      if (e->data(I64)==1) bits|=16;
      if (edf_calls==1 && EdfSite(edf_heap_pc[0][1],"StrNew") &&
          EdfSite(edf_heap_pc[0][2],"DocDataScan")) bits|=32;
    }
    if (i==3) {
      if (e->data && !StrCmp(e->data,"Oak") && !StrCmp(e->tag,"Oak_")) bits|=64;
      if (edf_calls==1 && EdfSite(edf_heap_pc[0][1],"DocDataScan") &&
          EdfSite(edf_heap_pc[0][2],"EdfFields")) bits|=128;
    }
  }
  edf_task=NULL;
  Free(e->data);
  Free(e->tag);
  Free(e);
  DocDel(doc);
  if (sp!=GetRSP) return 0;
  return bits;
}

// Check Terry A. Davis's Adam/DolDoc/DocForm.HC with unfinished
// edits, overlapping arguments and missing formats.
I64 EdfScanFields()
{
  CDoc *doc=DocNew;
  CDocEntry *e=CAlloc(sizeof(CDocEntry));
  U8 *save=ext[EXT_HEAPLOG_MALLOC],*sp=GetRSP;
  I64 noreg bits=0,v=0x1234567800000042;
  e->type_u8=DOCT_DATA;
  e->de_flags=DOCEF_TAG|DOCEF_AUX_STR|DOCEF_DEREF_DATA|DOCEF_HAS_TERMINATOR;
  e->raw_type=RT_U32;
  e->data=&v;
  e->tag=CAlloc(32);
  e->len=20;
  e->min_col=4;
  e->aux_str="%d";
  StrCpy(e->tag,"37_");
  edf_calls=0;
  edf_task=Fs;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&EdfAlloc;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    DocDataScan(doc,e);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=save;
  edf_task=NULL;
  if (v==0x1234567800000025 && !StrCmp(e->tag,"37_")) bits|=1;
  if (edf_calls==1 && EdfSite(edf_heap_pc[0][1],"StrScan") &&
      EdfSite(edf_heap_pc[0][2],"DocDataScan") &&
      EdfSite(edf_heap_pc[0][3],"EdfScanFields")) bits|=2;
  e->min_col=0;
  e->aux_str=NULL;
  StrCpy(e->tag,"21_");
  try {
    DocDataScan(doc,e);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Scan' && !StrCmp(e->tag,"21")) bits|=4;
    if (EdfSite(Fs->except_callers[0],"StrScan") &&
        EdfSite(Fs->except_callers[1],"DocDataScan") &&
        EdfSite(Fs->except_callers[2],"EdfScanFields")) bits|=8;
  }
  try {
    DocDataFmt(doc,e,77);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' &&
        EdfSite(Fs->except_callers[0],"StrPrintJoin") &&
        EdfSite(Fs->except_callers[1],"StrPrint") &&
        EdfSite(Fs->except_callers[2],"DocDataFmt")) bits|=16;
  }
  e->aux_str="%d:%d:%d";
  e->my_fmt_data=19;
  StrCpy(e->tag,"????????");
  try {
    DocDataFmt(doc,e,77);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && !StrCmp(e->tag,"77:19:??")) bits|=32;
    if (EdfSite(Fs->except_callers[0],"StrPrintJoin") &&
        EdfSite(Fs->except_callers[1],"StrPrint") &&
        EdfSite(Fs->except_callers[2],"DocDataFmt")) bits|=64;
  }
  StrCpy(e->tag,"abc");
  e->aux_str="x%s";
  DocDataFmt(doc,e,e->tag);
  if (!StrCmp(e->tag,"xxxx_") && e->max_col==5) bits|=256;
  StrCpy(e->tag,"abc");
  e->my_fmt_data=e->tag;
  e->aux_str="Q%*s";
  DocDataFmt(doc,e,0);
  if (!StrCmp(e->tag,"QQQQ_") && e->max_col==5) bits|=512;
  e->my_fmt_data=19;
  e->len=48;
  e->aux_str="%d:%d:%d";
  StrCpy(e->tag,"????????");
  try {
    DocDataFmt(doc,e,77);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && !StrCmp(e->tag,"77:19:??")) bits|=1024;
  }
  e->len=20;
  e->raw_type=RT_I64;
  e->de_flags|=DOCEF_REMALLOC_DATA;
  e->data=StrNew("old");
  e->aux_str=NULL;
  e->min_col=2;
  StrCpy(e->tag,"::June_");
  DocDataScan(doc,e);
  if (!StrCmp(e->tag,"::June_") && !StrCmp(e->data,"June") &&
      e->len==MSize(e->data)-1) bits|=128;
  try {
    DocDataFmt(doc,e,77);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && EdfSite(Fs->except_callers[0],"StrPrintJoin") &&
        EdfSite(Fs->except_callers[1],"MStrPrint") &&
        EdfSite(Fs->except_callers[2],"DocDataFmt")) bits|=2048;
  }
  Free(e->data);
  Free(e->tag);
  Free(e);
  DocDel(doc);
  if (sp!=GetRSP) return 0;
  return bits;
}

CTask *edf_popup;
CDoc *edf_parent;
U0 EdfPopupWait(CDoc *doc)
{
  CTask *popup;
  I64 i;
  for (i=0;i<500;i++) {
    popup=Fs->parent_task->popup_task;
    if (TaskValidate(popup) && popup->display_doc==doc &&
        Bt(&popup->task_flags,TASKf_AWAITING_MSG)) {
      edf_popup=popup;
      edf_parent=doc->parent_doc;
      TaskMsg(popup,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
      return;
    }
    Sleep(10);
  }
  if (TaskValidate(popup))
    TaskMsg(popup,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
}

I64 EdfPopup()
{
  CDoc *doc=DocNew,*d=Fs->display_doc;
  I64 bits=0;
  CTask *watch;
  DocPrint(doc,"$$BT,\"Cancel\"$$");
  edf_popup=NULL;
  edf_parent=NULL;
  doc->win_task=Fs;
  doc->parent_doc=d;
  watch=Spawn(&EdfPopupWait,doc,"Watch menu",,Fs);
  if (watch) {
    if (PopUpMenu(doc,DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW)==DOCM_CANCEL)
      bits|=1;
    while (TaskValidate(watch)) Yield;
    if (edf_popup && edf_popup!=Fs && !Fs->popup_task) bits|=2;
    if (doc->flags&DOCF_SIZE_MIN && doc->flags&DOCF_FORM) bits|=4;
    if (doc->win_task==edf_popup && doc->parent_doc==edf_parent)
      bits|=8;
  }
  doc->win_task=Fs;
  doc->parent_doc=d;
  DocDel(doc);
  return bits;
}

I64 EdfNarrow()
{
  CDoc *doc=DocNew;
  CDocEntry *e=CAlloc(sizeof(CDocEntry));
  I64 type,k,n,value,bits=0;
  U8 raw[8],want[32],data[8];
  e->type_u8=DOCT_DATA;
  e->de_flags=DOCEF_TAG|DOCEF_AUX_STR|DOCEF_DEREF_DATA|DOCEF_HAS_TERMINATOR;
  e->len=22;
  e->tag=CAlloc(24);
  e->aux_str="%d";
  e->data=raw+1;
  for (type=RT_I0;type<=RT_U32;type++) {
    k=type-RT_I0;
    n=0;
    if (type>=RT_I8) n=1<<((type-RT_I8)/2);
    e->raw_type=type;
    MemSet(raw,0xA5,sizeof(raw));
    if (n) MemSet(raw+1,0xFF,n);
    MemCpy(data,raw,sizeof(raw));
    value=0;
    if (n) {
      if (type&1) value=(1<<(8*n))-1;
      else value=-1;
    }
    StrPrint(want,"%d_",value);
    DocDataFmt(doc,e);
    if (!StrCmp(e->tag,want) && e->max_col==StrLen(want) &&
        !MemCmp(raw,data,sizeof(raw))) bits|=1<<k;
    StrCpy(e->tag,"-2_");
    if (n) data[1]=0xFE;
    DocDataScan(doc,e);
    if (!MemCmp(raw,data,sizeof(raw)) &&
        (n && !StrCmp(e->tag,"-2_") || !n && !StrCmp(e->tag,"-2")))
      bits|=256<<k;
  }
  e->data=&value;
  e->raw_type=RT_I64;
  value=0x8000000000000000;
  DocDataFmt(doc,e);
  if (!StrCmp(e->tag,"-9223372036854775808_") && e->max_col==21)
    bits|=0x10000;
  value=0;
  DocDataScan(doc,e);
  if (value==0x8000000000000000 && !StrCmp(e->tag,"-9223372036854775808_"))
    bits|=0x20000;
  e->aux_str="%u";
  value=-1;
  DocDataFmt(doc,e);
  if (!StrCmp(e->tag,"18446744073709551615_") && e->max_col==21)
    bits|=0x40000;
  e->aux_str="%d";
  value=0;
  DocDataFmt(doc,e);
  if (!StrCmp(e->tag,"0_") && e->max_col==2) bits|=0x80000;
  Free(e->tag);
  Free(e);
  DocDel(doc);
  return bits;
}

I64 EdfRadix()
{
  U8 *digits="0123456789abcdefghijklmnopqrstuvwxyz",*end,buf[8];
  I64 radix,count=0;
  for (radix=2;radix<=36;radix++) {
    StrCpy(buf," -+10?");
    buf[4]=digits[radix-1];
    if (radix<36) buf[5]=digits[radix];
    if (Str2I64(buf,radix,&end)==1-2*radix && end==buf+5)
      count++;
  }
  if (Str2I64(" --0xFf!",10,&end)==255 && *end=='!') count++;
  if (Str2I64("0b101!",16,&end)==0xB101 && *end=='!') count++;
  if (Str2I64("0b1012",10,&end)==5 && *end=='2') count++;
  if (Str2I64("0d019e",8,&end)==19 && *end=='e') count++;
  if (Str2I64("0o10",10,&end)==0 && *end=='o') count++;
  if (Str2I64("18446744073709551616!",10,&end)==0 && *end=='!') count++;
  if (Str2I64(buf,1,&end)==0 && end==buf) count++;
  if (Str2I64(buf,37,&end)==0 && end==buf) count++;
  if (Str2I64(NULL,10,&end)==0 && !end) count++;
  return count;
}

I64 EdfNavigation()
{
  I64 bits=0;
  CDoc *doc=DocNew;
  Bool unlocked=BreakLock;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"gap$$BT,\"First\"$$gap$$BT,\"Last\"$$gap");
  doc->flags|=DOCF_FORM;
  // A lock taken inside either helper would clear BREAK_UNLOCKED.
  LBts(&doc->flags,DOCf_BREAK_UNLOCKED);
  doc->cur_entry=doc->head.next;
  DocFormFwd(doc);
  if (doc->cur_entry->type_u8==DOCT_BTTN &&
      !StrCmp(doc->cur_entry->tag,"First")) bits|=1;
  if (Bt(&doc->flags,DOCf_BREAK_UNLOCKED)) bits|=2;
  LBts(&doc->flags,DOCf_BREAK_UNLOCKED);
  doc->cur_entry=doc->head.last;
  DocFormBwd(doc);
  if (doc->cur_entry->type_u8==DOCT_BTTN &&
      !StrCmp(doc->cur_entry->tag,"Last")) bits|=4;
  if (Bt(&doc->flags,DOCf_BREAK_UNLOCKED)) bits|=8;
  LBtr(&doc->flags,DOCf_BREAK_UNLOCKED);
  if (unlocked) BreakUnlock;
  DocDel(doc);
  return bits;
}

I64 EdfWidths()
{
  CDoc *doc=DocNew;
  CDocEntry *e=CAlloc(sizeof(CDocEntry));
  I64 type,value,bits=0;
  e->type_u8=DOCT_DATA;
  e->de_flags=DOCEF_TAG|DOCEF_AUX_STR|DOCEF_DEREF_DATA|DOCEF_HAS_TERMINATOR;
  e->data=&value;
  e->len=22;
  e->tag=CAlloc(24);
  e->aux_str="%d";
  // DocForm.HC treats every code from RT_I64 through RT_UF64 as one word.
  for (type=RT_I64;type<=RT_UF64;type++) {
    e->raw_type=type;
    value=0x100000001;
    *e->tag=0;
    DocDataFmt(doc,e);
    if (!StrCmp(e->tag,"4294967297_")) bits|=1<<(type-RT_I64);
    StrCpy(e->tag,"-4294967297_");
    DocDataScan(doc,e);
    if (value==-4294967297 && !StrCmp(e->tag,"-4294967297_"))
      bits|=64<<(type-RT_I64);
  }
  e->raw_type=RT_I64;
  e->de_flags|=DOCEF_REMALLOC_DATA;
  e->data=NULL;
  e->aux_str="Name:%s";
  e->min_col=5;
  DocDataFmt(doc,e,"Elizabeth");
  if (e->data && !*e->data && !StrCmp(e->tag,"Name:Elizabeth_") &&
      e->len==MSize(e->tag)-7) bits|=4096;
  DocDataScan(doc,e);
  if (e->data && !StrCmp(e->data,"Elizabeth") && e->len==MSize(e->data)-1)
    bits|=8192;
  DocDataFmt(doc,e,"Ada");
  if (!StrCmp(e->tag,"Name:Ada_") && !StrCmp(e->data,"Elizabeth")) bits|=16384;
  Free(e->tag);
  Free(e->data);
  Free(e);
  DocDel(doc);
  return bits;
}

// Run the same x87 dependency chain on both guests to track host speed.
asm {
_EDF_UNITS::
  PUSH RCX
  MOV RCX,16384
  FLD1
@@next:
  FLD1
  FMULP ST1,ST0
  FLD1
  FADDP ST1,ST0
  DEC RCX
  JNZ @@next
  FISTP I64 [RSP]
  POP RAX
  RET
}
_extern _EDF_UNITS I64 EdfUnits();

I64 EdfClocks()
{
  CDoc *doc=DocNew,*edit=DocNew;
  CDocEntry *e=CAlloc(sizeof(CDocEntry)),*list;
  I64 i,j,t,ticks[5][9],bits=0,unit;
  U32 value=0;
  doc->flags|=DOCF_NO_CURSOR;
  list=DocPrint(doc,"$$LS-P,\"Blue\",D=\"ST_EDF_LIST\"$$");
  e->type_u8=DOCT_DATA;
  e->de_flags=DOCEF_TAG|DOCEF_AUX_STR|DOCEF_DEREF_DATA;
  e->raw_type=RT_U32;
  e->data=&value;
  e->len=20;
  e->tag=CAlloc(24);
  e->aux_str="%d";
  DocPrint(edit,"Start\nEnd\n");
  edit->flags|=DOCF_ALLOW_UNDO;
  for (i=0;i<9;i++) {
    t=GetTSC;
    unit=EdfUnits;
    ticks[3][i]=GetTSC-t;
    if (unit!=16385) bits|=16;
    t=GetTSC;
    for (j=0;j<512;j++) {
      DocDataFmt(doc,e,j);
      DocDataScan(doc,e);
    }
    ticks[0][i]=GetTSC-t;
    if (value!=511) bits|=32;
    value=0;
    t=GetTSC;
    for (j=0;j<4096;j++) DocDataScan(doc,e);
    ticks[4][i]=GetTSC-t;
    if (value!=511) bits|=64;
    t=GetTSC;
    for (j=0;j<256;j++) {
      DocDataFmt(doc,list,j&1);
      DocDataScan(doc,list);
    }
    ticks[1][i]=GetTSC-t;
    t=GetTSC;
    for (j=0;j<8;j++) {
      TaskMsg(Fs,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,1,0);
      if (DocEd(edit,DOF_DONT_WINMGR_SYNC|DOF_DONT_SHOW)) bits|=8;
    }
    ticks[2][i]=GetTSC-t;
  }
  if (value==511 && !StrCmp(e->tag,"511")) bits|=1;
  if (list->data(I64)==1 && !StrCmp(list->tag,"[Gold]")) bits|=2;
  if (!Bt(&edit->locked_flags,DOClf_LOCKED)) bits|=4;
  Free(e->tag);
  Free(e);
  DocDel(edit);
  DocDel(doc);
  "\n";
  for (i=0;i<5;i++)
    for (j=0;j<9;j++) "Editor clocks %d %d %d\n",i,j,ticks[i][j];
  return bits;
}

U0 EditorFrames()
{
  I64 a,b,c,d,m,n,t,w,f,g,h,r,restart,narrow,radix,nav;
  edf_flags=0;
  a=EdfRun(0);
  b=EdfRun(1);
  c=EdfRun(2);
  d=EdfScroll|EdfLongLine<<4;
  m=EdfMenu(0);
  n=EdfMenu(1);
  t=EdfMenu(2);
  restart=EdfMenu(3);
  w=EdfEndMenu;
  f=EdfFields;
  g=EdfPopup;
  r=EdfWidths;
  narrow=EdfNarrow;
  radix=EdfRadix;
  nav=EdfNavigation;
  "\nForm scan %X DONE\n",EdfScanFields;
  h=EdfClocks;
  "\nEditor frames %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X %d %X DONE\n",
        a,b,c,edf_flags,d,m,n,t,restart,w,f,g,r,h,narrow,radix,nav;
}

EditorFrames;
