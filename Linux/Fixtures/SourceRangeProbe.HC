// Check sparse line tables and count boundaries in Terry A. Davis's Kernel/FunSeg.HC.
I64 SourceRangeBody(I64 x)
{
  x=x*43;
  x=x+7;
  return x^5;
}

U0 SourceRangeProbe(Bool reference=FALSE)
{
  CHashFun *fun=HashFind("SourceRangeBody",Fs->hash_table,HTT_FUN);
  CDbgInfo *old;
  U8 *pc=&SourceRangeBody,*src,*s;
  U32 rows[8];
  I64 bits=0;
  if (fun) {
    old=fun->dbg_info;
    src=fun->src_link;
    rows[0]=40;
    rows[1]=44;
    rows[2]=pc;
    rows[3]=0;
    rows[4]=rows[5]=pc+6;
    rows[6]=pc+10;
    rows[7]=pc+12;
    fun->dbg_info=rows;
    fun->src_link="FL:B:/Source,Range.HC,18";
    if (SrcLineNum(pc)==40 && SrcLineNum(pc+6)==42 &&
        SrcLineNum(pc+7)==44) bits|=1;
    if (SrcLineNum(pc,0)==-1 && SrcLineNum(pc+1,0)==42) bits|=2;
    if (SrcLineNum(pc+1,-4)==42 && SrcLineNum(pc+1,-5)==-1) bits|=4;
    if (!SrcFileName(pc+1,0) && !SrcFileName(pc+1,-4) &&
        !SrcEdLink(pc+1,1)) bits|=8;
    s=SrcEdLink(pc+1,2,Fs);
    if (s && !StrCmp(s,"FL:B:/Source,Range.HC,42")) bits|=16;
    Free(s);
    s=SrcFileName(pc+11,2);
    if (s && !StrCmp(s,"B:/Source,Range.HC") &&
        !SrcEdLink(pc+12,64)) bits|=32;
    Free(s);
    rows[0]=0;
    rows[1]=4;
    s=SrcEdLink(pc);
    if (s && !StrCmp(s,"FL:B:/Source,Range.HC,1")) bits|=64;
    Free(s);
    fun->dbg_info=NULL;
    s=SrcEdLink(pc,0);
    if (s && !StrCmp(s,"FL:B:/Source,Range.HC,18") &&
        SrcLineNum(pc,-1)==18) bits|=128;
    Free(s);
    fun->dbg_info=old;
    fun->src_link=src;
  }
  "Source ranges %X DONE\n",bits;
}
