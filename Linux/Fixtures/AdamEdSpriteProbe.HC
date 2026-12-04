U0 AdamSpriteChoose(U8 *label)
{
  CTask *parent=Fs->parent_task,*popup=NULL;
  CDoc *doc;
  I64 i;
  for (i=0;i<250;i++) {
    popup=parent->popup_task;
    if (TaskValidate(popup) && Bt(&popup->task_flags,TASKf_AWAITING_MSG) &&
        (doc=DocDisplay(popup)) && DocFind(doc,I64_MIN,label)) {
      TaskMsg(popup,NULL,MSG_KEY_DOWN,CH_SPACE,0,0);
      return;
    }
    Sleep(20);
  }
  if (TaskValidate(popup))
    TaskMsg(popup,NULL,MSG_KEY_DOWN,CH_SHIFT_ESC,0,0);
}

U0 AdamEdSpriteProbe()
{
  CTask *chooser;
  U8 *text;
  I64 res=0;
  chooser=Spawn(&AdamSpriteChoose,"Make Sprite","Sprite test",-1,Fs);
  text=EdSprite(37);
  while (TaskValidate(chooser)) Yield;
  if (text && *text==36 && !StrCmp(text+1,"SP,\"<37>\",BI=37\x24")) res|=1;
  Free(text);

  chooser=Spawn(&AdamSpriteChoose,"Abort","Sprite test",-1,Fs);
  text=EdSprite(38);
  while (TaskValidate(chooser)) Yield;
  if (!text) res|=2;
  Free(text);
  "Adam sprite %X DONE\n",res;
}

AdamEdSpriteProbe;
