// Check the member records used by Terry A. Davis's FunRep in Adam/ADbg.HC.
Bool BuiltinMembers(U8 *name,I64 type,I64 count)
{
  CHashClass *c=HashFind(name,Fs->hash_table,type);
  CMemberLst *m;
  I64 i;

  if (!c)
    return FALSE;
  m=c->member_lst_and_root;
  for (i=0;i<count;i++) {
    if (!m || m->reg!=REG_UNDEF)
      return FALSE;
    if (type==HTT_FUN && m->offset!=16+8*i)
      return FALSE;
    m=m->next;
  }
  return TRUE;
}

U0 BuiltinMembersProbe()
{
  I64 checks=0;

  if (BuiltinMembers("CAlloc",HTT_FUN,2)) checks|=1;
  if (BuiltinMembers("MAlloc",HTT_FUN,2)) checks|=2;
  if (BuiltinMembers("Print",HTT_FUN,3)) checks|=4;
  if (BuiltinMembers("QSort",HTT_FUN,4)) checks|=8;
  if (BuiltinMembers("CTask",HTT_CLASS,5)) checks|=16;
  if (BuiltinMembers("CDate",HTT_CLASS,2)) checks|=32;
  if (BuiltinMembers("CHash",HTT_CLASS,4)) checks|=64;
  if (BuiltinMembers("CDoc",HTT_CLASS,5)) checks|=128;
  if (BuiltinMembers("CMemberLst",HTT_CLASS,5)) checks|=256;
  "Builtin members %X DONE\n",checks;
}

BuiltinMembersProbe;
