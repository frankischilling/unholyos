// Inspect the linked jump table before the optimizer chooses a byte width.
#ifaot
import Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

I64 RangeTable(I64 high,I64 *used)
{
  CCmpCtrl *cc=CmpCtrlNew(MStrPrint(
      "switch(1){case %d...-1: break;\n"
      "#exe {*(0x%X)(I64 *)+=Fs->data_heap->used_u8s;}\n"
      "case: break; case %d: break; default: break;} 42;",high,used,high+3));
  CCodeMisc *jt,**t;
  I64 i,res=0;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  *used=-Fs->data_heap->used_u8s;
  PrsStmt(cc);
  if (!cc->error_cnt && !cc->warning_cnt && cc->token==TK_I64 && cc->cur_i64==42)
    res|=1;
  jt=cc->coc.coc_next_misc;
  while (jt!=&cc->coc.coc_next_misc && jt->type!=CMT_JMP_TABLE)
    jt=jt->next;
  if (jt!=&cc->coc.coc_next_misc && jt->range==high+5) {
    res|=2;
    t=jt->jmp_table;
    for (i=0;i<=high+1;i++)
      if (t[i]!=t[0]) break;
    if (i==high+2 && t[0]!=jt->dft) res|=4;
    if (t[i]!=jt->dft && t[i]!=t[0] && t[i+1]==jt->dft &&
        t[i+2]!=jt->dft && t[i+2]!=t[i]) res|=8;
  }
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 SwitchRangeProbe()
{
  I64 small,large,mask=RangeTable(10,&small);
  mask|=RangeTable(65530,&large)<<4;
  if (small>0 && large>0 && AbsI64(large-small)<4096) mask|=256;
  if (mask!=511) "Range bytes %d %d\n",small,large;
  "Switch ranges %X DONE\n",mask;
}

SwitchRangeProbe;
