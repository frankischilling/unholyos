// Linked expression calls from Terry A. Davis's Compiler/PrsExp.HC.
#ifaot
import CHashFun *PrsFunJoin(CCmpCtrl *cc,CHashClass *c,U8 *name,I64 flags);
import CHashClass *PrsClass(CCmpCtrl *cc,I64 keyword,I64 flags,Bool ext);
#else
extern CHashFun *PrsFunJoin(CCmpCtrl *cc,CHashClass *c,U8 *name,I64 flags);
extern CHashClass *PrsClass(CCmpCtrl *cc,I64 keyword,I64 flags,Bool ext);
#endif

I64 PcCombine(I64 a,I64 b,I64 c)
{
  return a*100+b*10+c;
}

I64 PcMore(I64 a,...)
{
  I64 j;
  for (j=0;j<argc;j++) a=a*10+argv[j];
  return a;
}

I64 PcRun(U8 *src)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  I64 res;
  Lex(cc);
  res=LexExpression(cc);
  if (cc->token!=';' || cc->error_cnt) res=I64_MIN;
  CmpCtrlDel(cc);
  return res;
}

I64 PcArgs()
{
  CCmpCtrl *cc=CmpCtrlNew("(I64 a,I64 b=2,I64 c=3);(I64 a,...);",CCF_DONT_FREE_BUF);
  CHashFun *f,*g;
  I64 res=0;
  Lex(cc);
  f=PrsFunJoin(cc,cmp.internal_types[RT_I64],StrNew("PcF"),0);
  f->exe_addr=&PcCombine;
  Lex(cc);
  g=PrsFunJoin(cc,cmp.internal_types[RT_I64],StrNew("PcG"),0);
  g->exe_addr=&PcMore;
  if (PcRun("PcF(1,4,7);")==147) res|=1;
  if (PcRun("PcF(9);")==923) res|=2;
  if (PcRun("PcF(2,,8);")==228) res|=4;
  if (PcRun("PcF(2.75,5.25,7);")==257) res|=8;
  if (PcRun("&PcF;")==&PcCombine) res|=16;
  f->flags&=~1;
  g->flags&=~1;
  if (PcRun("PcF(4,3,1);")==431) res|=32;
  if (PcRun("PcF(2,1+6,PcF(0,0,5));")==275) res|=64;
  if (PcRun("PcG(9);")==9) res|=128;
  if (PcRun("PcG(3,1,4,1,5);")==31415) res|=256;
  if (PcRun("PcG(3,PcF(0,0,8),2+3);")==385) res|=512;
  if (PcRun("&PcF;")==&PcCombine) res|=1024;
  if (PcRun("defined(PcF)&&defined(PcG);")==1) res|=2048;
  HashRemDel(f,cc->htc.glbl_hash_table);
  HashRemDel(g,cc->htc.glbl_hash_table);
  CmpCtrlDel(cc);
  return res;
}

I64 PcFields()
{
  CCmpCtrl *cc=CmpCtrlNew("PcRec {U8 tag; U16 cells[2][3]; I64 num;};",CCF_DONT_FREE_BUF);
  CHashClass *c;
  CHashGlblVar *g=CAlloc(sizeof(CHashGlblVar));
  I64 res=0;
  U8 *p=CAlloc(24);
  Lex(cc);
  g->var_class=c=PrsClass(cc,4,0,FALSE);
  g->type=HTT_GLBL_VAR;
  g->str=StrNew("pc_rec");
  g->data_addr=p;
  g->size=c->size;
  g->dim.total_cnt=1;
  HashAdd(g,cc->htc.glbl_hash_table);
  p[0]=88;
  p[11]=67;
  p[13]=9;
  if (PcRun("offset(PcRec.cells);")==1) res|=1;
  if (PcRun("PcRec.num;")==13) res|=2;
  if (PcRun("offset(pc_rec.num);")==13) res|=4;
  if (PcRun("sizeof(pc_rec.cells);")==12) res|=8;
  if (PcRun("sizeof(PcRec *);")==8) res|=16;
  if (PcRun("pc_rec.tag;")==88) res|=32;
  if (PcRun("pc_rec.cells[1][2];")==67) res|=64;
  if (PcRun("&pc_rec.cells[1][2];")==p+11) res|=128;
  if (PcRun("pc_rec.num++;")==9 && p[13]==10) res|=256;
  if (PcRun("--pc_rec.num;")==9 && p[13]==9) res|=512;
  if (PcRun("pc_rec.cells[0][1]=123;")==123 && p[3]==123) res|=1024;
  if (PcRun("pc_rec.num*=4;")==36 && p[13]==36) res|=2048;
  HashRemDel(g,cc->htc.glbl_hash_table);
  HashRemDel(c,cc->htc.glbl_hash_table);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsCallProbe()
{
  I64 res=PcArgs;
  res|=PcFields<<12;
  "Prs call %X DONE\n",res;
}
PrsCallProbe;
