#include "::/Adam/Opt/Utils/MemRep.HC"

U0 MemoryReportProbe()
{
  I64 checks=0,bytes;
  Bool raw;
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  U8 *source=StrNew("MemoryReportName;"),*text;
  CCmpCtrl *cc;
  CLexFile *file;
  I64 (*ctrl_size)(CCmpCtrl *cc);
  ctrl_size=&CmpCtrlSize;

  if (Fs->fpu_mmx && !(Fs->fpu_mmx(U64)&15) && MSize(Fs->fpu_mmx)>=512)
    checks|=1;

  cc=CmpCtrlNew(source,CCF_DONT_FREE_BUF);
  file=cc->lex_include_stk;
  Lex(cc);
  bytes=MSize2(cc)+MSize2(file)+MSize2(file->full_name)+MSize2(cc->cur_str);
  if ((*ctrl_size)(cc)==bytes) checks|=2;
  cc->flags&=~CCF_DONT_FREE_BUF;
  if ((*ctrl_size)(cc)==bytes+MSize2(source)) checks|=4;
  CmpCtrlDel(cc);

  if (ExePutS("Fs->last_cc!=&Fs->next_cc && MSize2(Fs->last_cc)>0 && "
              "MSize2(Fs->last_cc->lex_include_stk)>0;")==1)
    checks|=8;

  DocPrint(doc,"40+2;\n");
  DocRecalc(doc);
  cc=CmpCtrlNew(,CCF_DONT_FREE_BUF);
  file=cc->lex_include_stk;
  Free(file->full_name);
  LexAttachDoc(cc,file,doc);
  bytes=(*ctrl_size)(cc);
  cc->flags&=~CCF_DONT_FREE_BUF;
  if (file->doc==doc && (*ctrl_size)(cc)==bytes+DocSize(doc))
    checks|=16;
  cc->flags|=CCF_DONT_FREE_BUF;
  CmpCtrlDel(cc);
  DocDel(doc);

  doc=DocNew;
  cc=CmpCtrlNew(,CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  raw=Raw(OFF);
  Fs->put_doc=doc;
  MemRep;
  Fs->put_doc=saved;
  Raw(raw);
  QueRem(cc);
  CmpCtrlDel(cc);
  text=DocSave(doc);
  if (StrMatch("Low Memory",text) && StrMatch("High Memory",text) &&
      StrMatch("CPU0",text) && StrMatch("HeapCtrls",text))
    checks|=32;
  if (StrMatch("FPU",text) && StrMatch("HashTable",text) &&
      StrMatch("CmpCtrl",text) && StrMatch("TSSes",text))
    checks|=64;
  if (StrMatch("BlkDevs",text) && StrMatch("Drvs",text) &&
      StrMatch("gr.scrn_zoom_tbles",text))
    checks|=128;
  Free(text);
  DocDel(doc);
  "Memory report %X DONE\n",checks;
}
MemoryReportProbe;
