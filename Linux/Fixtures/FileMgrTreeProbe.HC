// Exercise the HolyC interface from Terry A. Davis's Adam/ABlkDev/FileMgr.HC.
CDC *fm_seen;
I64 fm_calls;

U0 FileMgrDrawHook(CDC *dc)
{
  fm_calls++;
  fm_seen=dc;
}

Bool FileMgrDrawProbe()
{
  CDC *dc=DCNew(736,512),*expected=DCNew(736,512);
  U8 *save=fm_ms_str;
  U0 (*previous)(CDC *dc);
  Bool ok;
  previous=fp_old_final_scrn_update;
  DCFill(dc,WHITE);
  DCFill(expected,WHITE);
  fm_calls=0;
  fp_old_final_scrn_update=&FileMgrDrawHook;
  fm_ms_str=NULL;
  FMFinalScrnUpdate(dc);
  ok=fm_calls==1 && fm_seen==dc && !MemCmp(dc->body,expected->body,736*512);
  fm_ms_str="A\tB\nC";
  expected->color=LTRED;
  GrPrint(expected,ms.pos.x,ms.pos.y,"%s",fm_ms_str);
  FMFinalScrnUpdate(dc);
  fm_ms_str=save;
  fp_old_final_scrn_update=previous;
  if (fm_calls!=2 || dc->color!=LTRED || MemCmp(dc->body,expected->body,736*512))
    ok=FALSE;
  DCDel(dc);
  DCDel(expected);
  return ok;
}

U0 FileMgrTreeProbe()
{
  CDoc *doc=DocNew;
  CDirEntry *head=NULL,*root,*file;
  CDocEntry *e,*item;
  CFMUncollapsedLst *lst;
  I64 bits=0;

  if (sizeof(CFMUncollapsedLst)==16 && FM_NORMAL==0 && FM_PICK_FILE==1 &&
        FM_PICK_DIR==2 && DEF2_PROCESSED==1 && DEF2_NOT_INITIALIZED==2 &&
        FMR_MKDIR==4 && FMR_HELP==13)
    bits|=1;
  root=FMRebuildDocDrv('B',doc,&head,FALSE);
  e=root->user_data;
  if (head==root && !root->next && !root->sub && root->attr==RS_ATTR_DIR &&
        !StrCmp(root->full_name,"B:/") && e->type_u8==DOCT_TREE && e->user_data==root)
    bits|=2;
  file=root->sub=CAlloc(sizeof(CDirEntry));
  file->parent=root;
  StrCpy(file->name,"Test.HC");
  file->full_name=StrNew("B:/Test.HC");
  DirFileDoc(doc,file);
  item=file->user_data;
  if (item->type_u8==DOCT_MENU_VAL && item->user_data==file &&
        !StrCmp(item->tag,"Test.HC"))
    bits|=4;
  e->de_flags|=DOCEF_CHECKED_COLLAPSED;
  if (!FMCollectUncollapsedLst(doc))
    bits|=8;
  e->de_flags&=~DOCEF_CHECKED_COLLAPSED;
  lst=FMCollectUncollapsedLst(doc);
  if (lst && !lst->next && lst->name!=root->full_name && !StrCmp(lst->name,"B:/"))
    bits|=16;
  e->de_flags|=DOCEF_CHECKED_COLLAPSED;
  doc->cur_col=7;
  FMMarkUncollapsed(doc,lst,"B:/Test.HC",NULL);
  if (!(e->de_flags&DOCEF_CHECKED_COLLAPSED) && doc->cur_entry==item && doc->cur_col==7)
    bits|=32;
  FMMarkUncollapsed(doc,lst,"Gone","B:/");
  if (doc->cur_entry==e && doc->cur_col==7)
    bits|=64;
  DocDel(doc);
  DirTreeDel(head);
  if (lst && !StrCmp(lst->name,"B:/"))
    bits|=128;
  FMDelUncollapsedLst(lst);
  if (FileMgrDrawProbe)
    bits|=256;
  "File tree %X DONE\n",bits;
}
FileMgrTreeProbe;
