class CAsmMemberInner
{
  U16 tag;
  I64 value;
};

class CAsmMemberOuter
{
  U8 header[3];
  CAsmMemberInner inner;
  U16 tail[2];
};

CAsmMemberOuter asm_member_global;

asm {
_ASM_MEMBER_READ::
  MOV RDX,U64 8[RSP]
  MOV RAX,U64 CAsmMemberOuter.inner.value[RDX]
  RET1 8

_ASM_MEMBER_READ_BRACKET::
  MOV RDX,U64 8[RSP]
  MOV RAX,U64 [RDX+offset(CAsmMemberOuter.inner.value)]
  RET1 8

_ASM_MEMBER_TASK_SIGNATURE::
  XOR RAX,RAX
  MOV EAX,FS:CTask.task_signature[RAX]
  RET

_ASM_MEMBER_GLOBAL::
  MOV RAX,U64 [&asm_member_global.inner.value]
  RET

ASM_MEMBER_DATA::
  DU32 CAsmMemberOuter.inner.value,
       sizeof(CAsmMemberOuter.tail),
       offset(CAsmMemberOuter.inner.value)-6,
       CTask.last_fun,CHashFun.exe_addr;
}

_extern _ASM_MEMBER_READ I64 AsmMemberRead(CAsmMemberOuter *entry);
_extern _ASM_MEMBER_READ_BRACKET I64 AsmMemberReadBracket(CAsmMemberOuter *entry);
_extern _ASM_MEMBER_TASK_SIGNATURE U32 AsmMemberTaskSignature();
_extern _ASM_MEMBER_GLOBAL I64 AsmMemberGlobal();
_extern ASM_MEMBER_DATA I32 asm_member_data;

U0 AsmMemberCheck()
{
  CAsmMemberOuter entry;
  I32 *p=&asm_member_data;
  I64 checks=0;
  entry.inner.value=0x123456789ABCDEF0;
  if (AsmMemberRead(&entry)==entry.inner.value) checks|=1;
  if (AsmMemberReadBracket(&entry)==entry.inner.value) checks|=2;
  if (AsmMemberTaskSignature()==Fs->task_signature) checks|=4;
  if (p[0]==5 && p[1]==4 && p[2]==-1) checks|=8;
  if (p[3]==offset(CTask.last_fun) && p[4]==offset(CHashFun.exe_addr)) checks|=16;
  if (CAsmMemberOuter.inner.value==5 && sizeof(CAsmMemberOuter)==17) checks|=32;
  asm_member_global.inner.value=0x123456789ABCDEF0;
  if (AsmMemberGlobal==asm_member_global.inner.value) checks|=64;
  "Asm member offsets %X DONE\n",checks;
}
AsmMemberCheck;
