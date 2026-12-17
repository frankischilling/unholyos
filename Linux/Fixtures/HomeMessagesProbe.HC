// Inspect Adam's terminal after the default HomeSys.HC startup.
U0 HomeMessagesProbe()
{
  I64 bits=0;
  U8 *text=DocSave(adam_task->put_doc),*boot=StrMatch("Boot Time:",text),
     *version=MStrPrint("TempleOS V%5.3f\t%D %T",sys_os_version,
                        sys_compile_time,sys_compile_time),
     *banner=StrMatch(version,text),*end;
  if (HashFind("StartUpTasks",adam_task->hash_table,HTT_FUN))
    bits|=1;
  if (boot && Str2F64(boot+10,&end)>0.0 && *end=='s')
    bits|=2;
  if (banner)
    bits|=4;
  if (boot && banner && boot<banner)
    bits|=8;
  Free(version);
  Free(text);
  "Home messages %X DONE\n",bits;
}
HomeMessagesProbe;
