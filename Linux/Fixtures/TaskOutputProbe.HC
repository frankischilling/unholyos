I64 task_output_checks;
U8 task_except[2048];
CTask *task_output_caller;

Bool TaskOutputKey(I64,I64)
{
  return FALSE;
}

Bool TaskOutputString(U8 *st)
{
  I64 bit=0;
  if (!StrCmp(st,"Task log 42"))
    bit=1;
  if (StrMatch("ERROR:",st) && StrMatch("Task error 2A",st))
    bit=2;
  if (!StrCmp(st,"Adam log 7"))
    bit=4;
  if (StrMatch("ERROR:",st) && StrMatch("Adam error B",st))
    bit=8;
  if (!StrCmp(st,"Task hidden") || StrMatch("Task hidden error",st))
    bit=16;
  if (StrMatch("Except:LogTag:",st) && StrLen(st)<sizeof(task_except)) {
    StrCpy(task_except,st);
    bit=128;
    if (IsSuspended(task_output_caller)) bit|=1024;
  }
  if (StrMatch("Except:Silent:",st) || StrMatch("Except:Hidden:",st)) bit=256;
  if (!bit)
    return FALSE;
  if (Fs==adam_task)
    task_output_checks|=bit;
  else
    task_output_checks|=32;
  return TRUE;
}

U0 TaskOutputProbe()
{
  CKeyDevEntry *entry=KeyDevAdd(&TaskOutputKey,&TaskOutputString,0x20000000);
  Bool single;
  U8 *expected,**p;
  task_output_checks=0;
  task_output_caller=Fs;
  if (Fs!=adam_task)
    task_output_checks|=64;
  AdamLog("Task log %d",42);
  AdamErr("Task error %X",42);
  Adam("AdamLog(\"Adam log %%d\",7);AdamErr(\"Adam error %%X\",11);");
  try {
    throw('LogTag');
  } catch {
    p=Fs->except_callers;
    expected=MStrPrint("Except:%c:%p:%p:%p:%p:%p:%p\n",Fs->except_ch,
          p[0],p[1],p[2],p[3],p[4],p[5]);
    if (!StrCmp(expected,task_except)) task_output_checks|=512;
    Free(expected);
    Fs->catch_except=TRUE;
  }
  try { throw('Silent',TRUE); } catch { Fs->catch_except=TRUE; }
  single=SingleUser(TRUE);
  try { throw('Hidden'); } catch { Fs->catch_except=TRUE; }
  AdamLog("Task hidden");
  AdamErr("Task hidden error");
  SingleUser(single);
  KeyDevRem(entry);
  "Task output %X DONE\n",task_output_checks;
}

TaskOutputProbe;
