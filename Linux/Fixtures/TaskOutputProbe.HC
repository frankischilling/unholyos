I64 task_output_checks;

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
  task_output_checks=0;
  if (Fs!=adam_task)
    task_output_checks|=64;
  AdamLog("Task log %d",42);
  AdamErr("Task error %X",42);
  Adam("AdamLog(\"Adam log %%d\",7);AdamErr(\"Adam error %%X\",11);");
  single=SingleUser(TRUE);
  AdamLog("Task hidden");
  AdamErr("Task hidden error");
  SingleUser(single);
  KeyDevRem(entry);
  "Task output %X DONE\n",task_output_checks;
}

TaskOutputProbe;
