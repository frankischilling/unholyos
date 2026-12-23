// Check Terry A. Davis's Adam/ARegistry.HC with a temporary registry.
U0 RegistryDefaultsProbe()
{
  CDoc *saved=sys_registry_doc,*doc=DocNew("T:/Defaults.HC.Z");
  CDocEntry *start,*end,*entry;
  I64 bits=0,flags=sys_msg_flags[0],count;
  U8 *text;

  sys_registry_doc=doc;
  sys_msg_flags[0]=0;
  text=MStrPrint("sys_msg_flags[0]=Fs==adam_task && "
                 "sys_registry_doc->owning_task==0x%X && "
                 "sys_registry_doc->locked_flags&1;\n",Fs);
  if (!RegDft("Remote",text,TRUE) && sys_msg_flags[0]==1)
    bits|=1;
  Free(text);
  if (!doc->owning_task && !(doc->locked_flags&1))
    bits|=2;
  sys_msg_flags[0]=42;
  if (RegDft("Remote","sys_msg_flags[0]=0;\n",TRUE) && sys_msg_flags[0]==42)
    bits|=4;
  Adam("RegDft(\"Local\",\"sys_msg_flags[0]=sys_registry_doc->owning_task==Fs;\",TRUE);");
  if (sys_msg_flags[0]==1 && !doc->owning_task)
    bits|=8;
  if (DocLock(doc)) {
    if (!RegDft("Parent/A","1;\n") && RegDft("Parent/A","") &&
        doc->owning_task==Fs && doc->locked_flags&1)
      bits|=16;
    DocUnlock(doc);
  }
  RegDft("Parent/B/Leaf","");
  if (RegCnt("/Parent//B/Leaf/")==2 && !RegCnt("Parent/B/Leaf//") &&
      !RegCnt("parent") && !RegCnt("Parent/C"))
    bits|=32;
  if (DocTreeFind(doc,"Parent",,&start,&end)) {
    count=0;
    for (entry=start;entry!=end->next;entry=entry->next)
      count++;
    if (count>RegCnt("Parent/B") && RegCnt("Parent")==count &&
        RegCnt("Parent/A")==4)
      bits|=64;
  }
  if (RegWrite("Parent","") && RegCnt("Parent")==2 &&
      !RegCnt("Parent/B") && !doc->owning_task)
    bits|=128;
  sys_registry_doc=saved;
  sys_msg_flags[0]=flags;
  DocDel(doc);
  "Registry defaults %X DONE\n",bits;
}

RegistryDefaultsProbe;
