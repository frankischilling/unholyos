// Terry A. Davis, TempleOS Adam/DolDoc/DocTerm.HC and DocEd.HC.
// The menu diagnostic supplies a temporary A drive.
I64 dt_action,dt_layouts;

U0 DTChild(U8 *)
{
  U8 boot=blkdev.boot_drv_let;
  CMenuEntry *entry;
  blkdev.boot_drv_let='A';
  try {
    DocTermNew;
  } catch {
    Fs->catch_except=TRUE;
  }
  blkdev.boot_drv_let=boot;
  if (Fs->cur_menu && Fs->cur_menu->task==Fs &&
      (entry=MenuEntryFind(Fs->cur_menu,"Local/Action")))
    dt_action=entry->arg1;
}

Bool DTMenu(I64 action)
{
  U8 *src=MStrPrint("Local { Action(,%d); }",action);
  CMenu *old=Fs->cur_menu;
  U8 boot=blkdev.boot_drv_let;
  dt_action=0;
  FileWrite("A:/Doc/EdPullDown.DD",src,StrLen(src));
  Free(src);
  DeathWait(Spawn(&DTChild));
  return dt_action==action && Fs->cur_menu==old && blkdev.boot_drv_let==boot;
}

U8 *DTTag(CDoc *doc,CDocEntry *,CTask *task)
{
  // The window manager can also recalculate the document after publication.
  if (Fs==doc->win_task && Fs->put_doc!=doc && Fs->display_doc!=doc)
    dt_layouts++;
  return StrNew("Visible",task);
}

Bool DTEditor(I64 flags,I64 layouts,I64 key)
{
  CDoc *doc=DocNew,*put=DocPut,*display=DocDisplay,*border=DocBorder;
  CDocEntry *entry=DocPrint(doc,"$$TX+TC,\"Initial\"$$");
  Bool accepted,okay;
  entry->tag_cb=&DTTag;
  dt_layouts=0;
  TaskMsg(Fs,NULL,MSG_KEY_DOWN,key,1,0);
  accepted=DocEd(doc,flags|DOF_DONT_WINMGR_SYNC);
  okay=dt_layouts==layouts && accepted==(key==CH_ESC) &&
       DocPut==put && DocDisplay==display && DocBorder==border;
  DocDel(doc);
  return okay;
}

U0 DTProbe()
{
  I64 bits=0;
  DirMk("A:/Doc");
  if (DTMenu(73)) bits|=1;
  if (DTMenu(94)) bits|=2;
  if (DTEditor(0,2,CH_ESC)) bits|=4;
  if (DTEditor(DOF_DONT_HOME,1,CH_SHIFT_ESC)) bits|=8;
  DocClear(,1);
  "Terminal setup %X\n",bits;
}

DTProbe;
