// Size rules from Terry A. Davis, Compiler/PrsExp.HC::PrsSizeOf and PrsOffsetOf,
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c.
class CSqRow
{
  U8 tag;
  U16 words[3];
};

CSqRow sq_rows[4];

#ifjit
// Change only our symbol's recorded byte size while compiling the queries.
CHashGlblVar *sq_var=HashFind("sq_rows",Fs->hash_table,8);
I64 sq_saved=sq_var->size;
sq_var->size=71;
#endif

I64 SqAsm()
{
  I64 noreg n;
  asm {
    MOV RAX,sizeof(sq_rows)
    MOV U64 &n[RBP],RAX
  }
  return n;
}

#ifjit
// The line table stores U32 addresses. A descending span exposes the
// width of the subtraction in sizeof(function).
U32 sq_map[4]={1,1,40,2};
CHashFun *sq_fn=HashFind("SqAsm",Fs->hash_table,64);
U8 *sq_info=sq_fn->dbg_info;
sq_fn->dbg_info=sq_map;
#endif

I64 SqCheck()
{
  CSqRow local[2];
  I64 bits=0;
#ifjit
  if (sizeof((sq_rows))==71) bits|=1;
  if (SqAsm==71) bits|=2;
  if (sizeof(SqAsm)==-38) bits|=64;
  if (sizeof(SqAsm *)==8) bits|=128;
#else
  if (sizeof((sq_rows))==28) bits|=1;
  if (SqAsm==28) bits|=2;
#endif
  if (sizeof(sq_rows.words)==6 && sizeof(local.words)==6) bits|=4;
  if (offset(sq_rows.words)==1 && offset(local.words)==1) bits|=8;
  if (sizeof(sq_rows ******)==8 && sizeof(local)==14) bits|=16;
  if (sizeof(CSqRow)==7 && CSqRow.words==1) bits|=32;
  return bits;
}

#ifjit
// With no source lines, both endpoints are body[0].
sq_map[0]=2;
I64 SqEmpty() {return sizeof(SqAsm);}
sq_fn->dbg_info=sq_info;
sq_var->size=sq_saved;
"Recorded sizes %X %d %d DONE\n",SqCheck,sizeof(sq_rows),SqEmpty;
#else
"Recorded sizes %X %d DONE\n",SqCheck,sizeof(sq_rows);
#endif
