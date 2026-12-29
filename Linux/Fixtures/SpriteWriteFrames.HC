// Follow the stack in Terry A. Davis's Adam/Gr/SpriteCode.HC while
// DolDoc evaluates the name of the current element.
I64 sw_hits,sw_bits;
CDoc *sw_doc;
U8 *sw_elems;

Bool SwPC(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && !StrCmp(h->str,name);
}

I64 SwTrace()
{
  I64 i,*bp=GetRBP;
  U8 *pc[9],path[128],name[32];
  if (++sw_hits!=1) return 4;
  for (i=0;i<9;i++) pc[i]=Caller(i);
  StrCpy(path,"LexExpressionI64 PrsDollarCmd DocPutS DocPrint "
              "SpriteElem2Code Sprite2Code SpriteWriteProbe");
  if (bp[1]!=pc[1]) return 4;
  bp=*bp;
  for (i=2;i<=8;i++) {
    if (!ChkPtr(bp) || bp[1]!=pc[i]) return 4;
    bp=*bp;
    StrFirstRem(path," ",name);
    if (!SwPC(pc[i],name) || !ChkPtr(bp)) return 4;
    if (3<=i<=7 && bp[2]!=sw_doc) return 4;
    if (i==5 && (StrCmp(bp[3],"%Z") || bp[4]!=2 ||
        bp[5]!=SPT_TRANSFORM_ON || StrCmp(bp[6],"ST_SPRITE_ELEM_CODES")))
      return 4;
    if (i==6 && bp[3]!=sw_elems-offset(CSprite.start)) return 4;
    if (i==7 && bp[3]!=sw_elems) return 4;
    Bts(&sw_bits,i-2);
  }
  try {
    throw('SwTrace',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && SwPC(Fs->except_callers[0],"SwTrace")) Bts(&sw_bits,7);
  }
  return 4;
}

U0 SpriteWriteProbe()
{
  U8 tmp[40],*saved;
  I64 n=GetRSP;
  CHashDefineStr *h=HashFind("ST_SPRITE_ELEM_CODES",Fs->hash_table,HTT_DEFINE_STR);
  sw_hits=sw_bits=0;
  sw_doc=DocNew;
  sw_elems=tmp+offset(CSprite.start);
  sw_elems[0]=SPT_TRANSFORM_ON;
  sw_elems[1]=SPT_END;
  saved=h->sub_idx[SPT_TRANSFORM_ON];
  h->sub_idx[SPT_TRANSFORM_ON]="$$FG,SwTrace()$$";
  try {
    Sprite2Code(sw_doc,sw_elems);
  } catch {
    h->sub_idx[SPT_TRANSFORM_ON]=saved;
  }
  h->sub_idx[SPT_TRANSFORM_ON]=saved;
  DocDel(sw_doc);
  if (sw_hits==1 && n==GetRSP) Bts(&sw_bits,8);
  "Sprite writer %X DONE\n",sw_bits;
}
SpriteWriteProbe;
