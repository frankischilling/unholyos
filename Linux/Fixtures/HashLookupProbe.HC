// Exercise the register entries in Terry A. Davis's Kernel/KHashA.HC.
asm {
  IMPORT SYS_HASH_STR,SYS_HASH_SINGLE_TABLE_FIND1,SYS_HASH_SINGLE_TABLE_FIND;
  IMPORT SYS_HASH_FIND1,SYS_HASH_FIND,SYS_HASH_BUCKET_FIND;
_HASH_LOOKUP_PROBE::
  PUSH RBP
  MOV RBP,RSP
  PUSH RSI
  PUSH RDI
  MOV RSI,U64 16[RBP]
  MOV RDI,U64 24[RBP]
  MOV RBX,U64 32[RBP]
  MOV RCX,U64 40[RBP]
  MOV RAX,U64 48[RBP]
  CMP RAX,0
  JE @@05
  CMP RAX,1
  JE @@10
  CMP RAX,2
  JE @@20
  CMP RAX,3
  JE @@30
  CMP RAX,4
  JE @@40
  MOV RDX,0x1234
  CALL SYS_HASH_BUCKET_FIND
  JMP @@50
@@05:
  CALL SYS_HASH_STR
  JMP @@50
@@10:
  CALL SYS_HASH_STR
  CALL SYS_HASH_SINGLE_TABLE_FIND1
  JMP @@50
@@20:
  CALL SYS_HASH_STR
  CALL SYS_HASH_SINGLE_TABLE_FIND
  JMP @@50
@@30:
  CALL SYS_HASH_FIND1
  JMP @@50
@@40:
  CALL SYS_HASH_FIND
@@50:
  PUSHFD
  POP RBX
  MOV R8,U64 56[RBP]
  MOV U64 [R8],RDX
  MOV U64 8[R8],RCX
  MOV U64 16[R8],RBX
  MOV U64 24[R8],RSI
  MOV U64 32[R8],RDI
  POP RDI
  POP RSI
  POP RBP
  RET1 48
}
_extern _HASH_LOOKUP_PROBE I64 LookupRegs(U8 *st,CHashTable *table,I64 mask,
                                          I64 instance,I64 mode,I64 *regs);

I64 HashLookupProbe()
{
  I64 regs[5],res=0;
  CHashTable *table=HashTableNew(1),*parent=HashTableNew(1);
  CHash first,second,third,other;
  U8 *st="TempleOS";
  first.str=second.str=third.str=st;
  other.str="collision";
  first.type=second.type=third.type=other.type=HTT_KEYWORD;
  first.use_cnt=second.use_cnt=third.use_cnt=other.use_cnt=0;
  table->next=parent;
  HashAdd(&first,table);
  HashAddAfter(&second,&first,table);
  HashAdd(&other,table);
  HashAdd(&third,parent);
  if (LookupRegs(st,table,0,0,0,regs)==0x5DC5 && regs[3]==st &&
        HashStr(st)==0x5DC5 && !HashStr(NULL))
    res|=1;
  if (LookupRegs(st,table,0,0,5,regs)==table->body && regs[0]==0x1234 &&
        *HashBucketFind(st,table)==&other)
    res|=2;
  if (LookupRegs(st,table,HTT_KEYWORD,9,1,regs)==&first && !regs[1] &&
        regs[0]==&other.next && !(regs[2]&0x40) && first.use_cnt==1)
    res|=4;
  if (LookupRegs(st,table,HTT_KEYWORD,2,2,regs)==&second &&
        regs[0]==&first.next && !regs[1] && second.use_cnt==1)
    res|=8;
  if (!LookupRegs(st,table,HTT_KEYWORD,3,2,regs) && regs[1]==1 &&
        regs[0]==&second.next && regs[2]&0x40)
    res|=16;
  if (LookupRegs(st,table,HTT_KEYWORD,0,3,regs)==&first &&
        regs[4]==table && first.use_cnt==2)
    res|=32;
  if (LookupRegs(st,table,HTT_KEYWORD,3,4,regs)==&third &&
        regs[0]==parent->body && regs[3]==st && regs[4]==table &&
        !(regs[2]&0x40) && third.use_cnt==1)
    res|=64;
  if (!LookupRegs(st,table,HTT_FUN,1,4,regs) && regs[1]==1 &&
        regs[2]&0x40 && !LookupRegs(st,table,HTT_KEYWORD,0,2,regs) &&
        regs[2]&0x40 && !other.use_cnt)
    res|=128;
  *table->body=NULL;
  *parent->body=NULL;
  HashTableDel(table);
  HashTableDel(parent);
  return res;
}
"Hash lookup %X DONE\n",HashLookupProbe;
