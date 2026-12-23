// Source ownership during DocTreeExe in Terry A. Davis's DocTree.HC.
public U0 TreeLockProbe()
{
  CDoc *saved=sys_registry_doc,*doc=DocNew("T:/Lock.HC.Z");
  I64 bits=0;
  sys_registry_doc=doc;
  DocTreeWrite(doc,"Owner",FALSE,"sys_registry_doc->owning_task==Fs && "
               "sys_registry_doc->locked_flags&1;\n");
  if (DocTreeExe(doc,"Owner")==1)
    bits|=1;
  if (!doc->owning_task && !(doc->locked_flags&1))
    bits|=2;
  if (DocLock(doc)) {
    if (DocTreeExe(doc,"Owner")==1 && doc->owning_task==Fs && DocUnlock(doc))
      bits|=4;
  }
  if (!DocTreeExe(doc,"Missing") && !doc->owning_task)
    bits|=8;
  DocTreeWrite(doc,"Nested",FALSE,"DocTreeExe(sys_registry_doc,\"Owner\");\n");
  if (DocTreeExe(doc,"Nested")==1 && !doc->owning_task)
    bits|=16;
  DocTreeWrite(doc,"Break",FALSE,"throw('Break',TRUE);\n");
  if (!DocTreeExe(doc,"Break") && !doc->owning_task && !(doc->locked_flags&1))
    bits|=32;
  if (RegExe("Owner")==1 && !doc->owning_task)
    bits|=64;
  sys_registry_doc=saved;
  DocDel(doc);
  "Tree lock %X DONE\n",bits;
}

TreeLockProbe;
