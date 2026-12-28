// Declaration order and types from Terry A. Davis's Kernel/KernelB.HH.
// Compile the wrappers without executing their port or stack operations.
I64 ib_mode,ib_bytes,ib_code,ib_regs,ib_alias,ib_types,ib_ops,ib_count;
U0 BuiltinCase(I64 index,U8 *name,I64 op,U8 *type,U8 *args,U8 *params)
{
  CHashFun *decl=HashFind(name,Fs->hash_table,HTT_FUN),*fn,*alt,*intr;
  CMemberLst *a,*b;
  I64 n,j;
  U8 *st=MStrPrint("BuiltinCheck%d_%s",ib_mode,name),*ret="return ",*body;
  U8 *alias=MStrPrint("BuiltinAlias%d_%s",ib_mode,name),
     *other=MStrPrint("BuiltinAlt%d_%s",ib_mode,name);
  Bool same;
  if (!StrCmp(type,"U0"))
    ret="";
  if (decl && Bt(&decl->flags,Ff_INTERNAL) && decl->exe_addr==op)
    Bts(&ib_ops,index);
  ExePrint("%s %s(%s){%s%s(%s);}\n",type,st,args,ret,name,params);
  fn=HashFind(st,Fs->hash_table,HTT_FUN);
  ExePrint("_intern (%d+1) %s %s(%s);\n"
           "%s %s(%s){%s%s(%s);}\n",op-1,type,alias,args,type,other,args,ret,alias,params);
  intr=HashFind(alias,Fs->hash_table,HTT_FUN);
  alt=HashFind(other,Fs->hash_table,HTT_FUN);
  Free(st);
  Free(alias);
  Free(other);
  if (!decl || !fn || !(body=fn->exe_addr) || (n=HashEntrySize(fn))<=0)
    return;
  same=decl->return_class==fn->return_class && decl->arg_cnt==fn->arg_cnt;
  a=decl->member_lst_and_root;
  b=fn->member_lst_and_root;
  for (j=0;same && j<decl->arg_cnt;j++) {
    if (!a || !b || a->member_class!=b->member_class ||
        a->offset!=b->offset || a->size!=b->size) {
      same=FALSE;
      break;
    }
    a=a->next;
    b=b->next;
  }
  if (same)
    Bts(&ib_types,index);
  if (intr && Bt(&intr->flags,Ff_INTERNAL) && intr->exe_addr==op &&
      intr->arg_cnt==decl->arg_cnt && intr->return_class==decl->return_class &&
      alt && alt->exe_addr && HashEntrySize(alt)==n && !MemCmp(body,alt->exe_addr,n) &&
      alt->used_reg_mask==fn->used_reg_mask && alt->clobbered_reg_mask==fn->clobbered_reg_mask)
    Bts(&ib_alias,index);
  ib_bytes+=n;
  ib_count++;
  ib_regs=ib_regs*131^fn->used_reg_mask;
  ib_regs=ib_regs*131^fn->clobbered_reg_mask;
  ib_code=ib_code*131^n;
  for (j=0;j<n;j++)
    ib_code=ib_code*131^body[j];
}

U0 BuiltinCases()
{
  BuiltinCase(0,"Bsf",IC_BSF,"I64","I64 a","a");
  BuiltinCase(1,"Bsr",IC_BSR,"I64","I64 a","a");
  BuiltinCase(2,"Bt",IC_BT,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(3,"Btc",IC_BTC,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(4,"Btr",IC_BTR,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(5,"Bts",IC_BTS,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(6,"LBtc",IC_LBTC,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(7,"LBtr",IC_LBTR,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(8,"LBts",IC_LBTS,"Bool","U8 *a,I64 b","a,b");
  BuiltinCase(9,"ToUpper",IC_TOUPPER,"I64","U8 a","a");
  BuiltinCase(10,"StrLen",IC_STRLEN,"I64","U8 *a","a");
  BuiltinCase(11,"QueInit",IC_QUE_INIT,"U0","CQue *a","a");
  BuiltinCase(12,"QueIns",IC_QUE_INS,"U0","CQue *a,CQue *b","a,b");
  BuiltinCase(13,"QueInsRev",IC_QUE_INS_REV,"U0","CQue *a,CQue *b","a,b");
  BuiltinCase(14,"QueRem",IC_QUE_REM,"U0","CQue *a","a");
  BuiltinCase(15,"InU16",IC_IN_U16,"U16","I64 a","a");
  BuiltinCase(16,"InU32",IC_IN_U32,"U32","I64 a","a");
  BuiltinCase(17,"InU8",IC_IN_U8,"U8","I64 a","a");
  BuiltinCase(18,"OutU16",IC_OUT_U16,"U0","I64 a,I64 b","a,b");
  BuiltinCase(19,"OutU32",IC_OUT_U32,"U0","I64 a,I64 b","a,b");
  BuiltinCase(20,"OutU8",IC_OUT_U8,"U0","I64 a,I64 b","a,b");
  BuiltinCase(21,"ATan",IC_ATAN,"F64","F64 a","a");
  BuiltinCase(22,"Abs",IC_ABS,"F64","F64 a","a");
  BuiltinCase(23,"AbsI64",IC_ABS_I64,"I64","I64 a","a");
  BuiltinCase(24,"Cos",IC_COS,"F64","F64 a","a");
  BuiltinCase(25,"MaxI64",IC_MAX_I64,"I64","I64 a,I64 b","a,b");
  BuiltinCase(26,"MaxU64",IC_MAX_U64,"U64","U64 a,U64 b","a,b");
  BuiltinCase(27,"MinI64",IC_MIN_I64,"I64","I64 a,I64 b","a,b");
  BuiltinCase(28,"MinU64",IC_MIN_U64,"U64","U64 a,U64 b","a,b");
  BuiltinCase(29,"ModU64",IC_MOD_U64,"U64","U64 *a,U64 b","a,b");
  BuiltinCase(30,"SignI64",IC_SIGN_I64,"I64","I64 a","a");
  BuiltinCase(31,"Sin",IC_SIN,"F64","F64 a","a");
  BuiltinCase(32,"Sqr",IC_SQR,"F64","F64 a","a");
  BuiltinCase(33,"SqrI64",IC_SQR_I64,"I64","I64 a","a");
  BuiltinCase(34,"SqrU64",IC_SQR_U64,"U64","U64 a","a");
  BuiltinCase(35,"Sqrt",IC_SQRT,"F64","F64 a","a");
  BuiltinCase(36,"SwapI64",IC_SWAP_I64,"U0","I64 *a,I64 *b","a,b");
  BuiltinCase(37,"SwapU16",IC_SWAP_U16,"U0","U16 *a,U16 *b","a,b");
  BuiltinCase(38,"SwapU32",IC_SWAP_U32,"U0","U32 *a,U32 *b","a,b");
  BuiltinCase(39,"SwapU8",IC_SWAP_U8,"U0","U8 *a,U8 *b","a,b");
  BuiltinCase(40,"Tan",IC_TAN,"F64","F64 a","a");
  BuiltinCase(41,"ToBool",IC_TO_BOOL,"Bool","I64 a","a");
  BuiltinCase(42,"ToF64",IC_TO_F64,"F64","I64 a","a");
  BuiltinCase(43,"ToI64",IC_TO_I64,"I64","F64 a","a");
  BuiltinCase(44,"Gs",IC_GS,"CCPU*","","");
  BuiltinCase(45,"Carry",IC_CARRY,"I64","","");
  BuiltinCase(46,"GetRAX",IC_GET_RAX,"I64","","");
  BuiltinCase(47,"GetRBP",IC_GET_RBP,"U8*","","");
  BuiltinCase(48,"GetRFlags",IC_GET_RFLAGS,"I64","","");
  BuiltinCase(49,"GetRSP",IC_GET_RSP,"U8*","","");
  BuiltinCase(50,"Pop",IC_POP,"I64","","");
  BuiltinCase(51,"Push",IC_PUSH,"U0","I64 a","a");
  BuiltinCase(52,"SetRAX",IC_SET_RAX,"U0","I64 a","a");
  BuiltinCase(53,"SetRBP",IC_SET_RBP,"U0","U8 *a","a");
  BuiltinCase(54,"SetRFlags",IC_SET_RFLAGS,"U0","I64 a","a");
  BuiltinCase(55,"SetRSP",IC_SET_RSP,"U0","U8 *a","a");
  BuiltinCase(56,"CLFlush",IC_CLFLUSH,"U0","U8 *a","a");
  BuiltinCase(57,"InvlPg",IC_INVLPG,"U0","U8 *a","a");
  BuiltinCase(58,"Fs",IC_FS,"CTask*","","");
  BuiltinCase(59,"GetTSC",IC_RDTSC,"I64","","");
}

U0 BuiltinTest()
{
  Bool old=GetOption(OPTf_NO_REG_VAR);
  for (ib_mode=0;ib_mode<2;ib_mode++) {
    ib_alias=ib_bytes=ib_types=ib_ops=ib_count=0;
    ib_code=ib_regs=1;
    Option(OPTf_NO_REG_VAR,ib_mode);
    BuiltinCases;
    "Intrinsic types %d %X %X\n",ib_mode,ib_ops,ib_types;
    "Intrinsic aliases %d %d %X\n",ib_mode,ib_count,ib_alias;
    "Intrinsic bytes %d %d %X %X DONE\n",ib_mode,ib_bytes,ib_code,ib_regs;
  }
  Option(OPTf_NO_REG_VAR,old);
}
BuiltinTest;
