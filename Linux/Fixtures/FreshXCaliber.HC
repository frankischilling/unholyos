// Observe Terry A. Davis's DoXCaliber in Misc/OSTestSuite.HC.
// Leave the registry entry absent until X-Caliber creates it.
U0 FreshNote(U8 *line)
{
  U8 *s=line;
  OutU8(0x3FB,3);
  while (*s) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*s++);
  }
  Free(line);
}

while (!Bt(&sys_run_level,RLf_ADAM_SERVER)) Yield;
Sleep(100);
WinMax;
AutoComplete(0);
Seed(12345);
DocClear(,1);
U8 *fresh_src=FileRead("::/Misc/OSTestSuite.HC");
U8 *fresh_end=StrMatch("U0 OSTestSuite()",fresh_src);
if (!fresh_end || !FileWrite("B:/Defs.HC",fresh_src,fresh_end-fresh_src))
  Exit;
Free(fresh_src);
HomeSet("B:/");
Drv('B');
I64 fresh_len;
U8 *fresh_buf=DocSave(sys_registry_doc,&fresh_len);
if (!FileWrite("B:/Registry.HC.Z",fresh_buf,fresh_len))
  Exit;
Free(fresh_buf);
sys_registry_doc=DocRead("B:/Registry.HC.Z");
if (!sys_registry_doc || RegCnt("TempleOS/XCaliber"))
  Exit;
ExeFile("B:/Defs.HC");

CTask *fresh_owner=Fs;
Bool fresh_done=FALSE;
I64 fresh_popup=-1,fresh_help=-1;
F64 fresh_start;

U0 FreshWatch(U8 *)
{
  CTask *task,*tip;
  I64 elapsed;
  while (!fresh_done && tS<fresh_start+30) {
    task=Fs->next_task;
    while (task!=Fs) {
      if (task!=fresh_owner && task->parent_task==adam_task &&
          task->hash_table && HashFind("XCaliber",task->hash_table,HTT_FUN,1)) {
        tip=task->popup_task;
        if (TaskValidate(tip)) {
          elapsed=(tS-fresh_start)*1000000;
          if (fresh_popup<0)
            fresh_popup=elapsed;
          // If the suite missed the tip, repeat its keys after three seconds.
          if (elapsed>=3000000 && Bt(&tip->task_flags,TASKf_AWAITING_MSG)) {
            fresh_help=elapsed;
            PostMsgWait(tip,MSG_KEY_DOWN_UP,0,SCF_CTRL|SC_CURSOR_DOWN);
            if (TaskValidate(tip) && TaskValidate(task) && task->popup_task==tip)
              PostMsgWait(tip,MSG_KEY_DOWN_UP,CH_SPACE,0);
            return;
          }
        }
        break;
      }
      task=task->next_task;
    }
    Sleep(2);
  }
}

FreshNote(StrNew("Fresh XCaliber start 0\n"));
fresh_start=tS;
CTask *fresh_watch=Spawn(&FreshWatch);
DoXCaliber;
fresh_done=TRUE;
DeathWait(&fresh_watch);
I64 fresh_registry=RegCnt("TempleOS/XCaliber");
