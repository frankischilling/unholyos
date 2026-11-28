// Exercises Terry A. Davis's register and timed raw reports from Kernel/KDbg.HC.

Bool RawReportText(I64 cell,U8 *str)
{
  I64 i,j,k,b,in,out;
  U8 *image=text.raw_scrn_image;
  for (i=0;str[i];i++,cell++) {
    U64 glyph=text.font[str[i]];
    k=(cell/text.cols)*text.cols*8+cell%text.cols;
    for (j=0;j<8;j++) {
      in=glyph&255;
      out=0;
      for (b=0;b<8;b++) {
        out=(out<<1)|(in&1);
        in>>=1;
      }
      if (image[k+j*text.cols]!=out)
        return FALSE;
      glyph>>=8;
    }
  }
  return TRUE;
}

U0 RawReportProbe()
{
  I64 checks=0,i,col=text.raw_col,flags=text.raw_flags;
  I64 screen=text.cols*text.rows*8,old_rip;
  U8 bytes[16],address[32],*report,*saved;
  CDoc *doc=DocNew,*old_doc=Fs->put_doc;
  CTask *task=CAlloc(sizeof(CTask));
  I64 *regs[16];
  Bool raw=Raw(FALSE),single=SingleUser(TRUE),filter,interrupts;

  if (!doc || !task || !(saved=MAlloc(screen))) {
    SingleUser(single);
    Raw(raw);
    Free(task);
    if (doc)
      DocDel(doc);
    "Raw report checks %X\n",checks;
    return;
  }
  MemCpy(saved,text.raw_scrn_image,screen);
  regs[0]=&task->rax; regs[1]=&task->rcx; regs[2]=&task->rdx; regs[3]=&task->rbx;
  regs[4]=&task->rsp; regs[5]=&task->rbp; regs[6]=&task->rsi; regs[7]=&task->rdi;
  regs[8]=&task->r8; regs[9]=&task->r9; regs[10]=&task->r10; regs[11]=&task->r11;
  regs[12]=&task->r12; regs[13]=&task->r13; regs[14]=&task->r14; regs[15]=&task->r15;
  for (i=0;i<16 && TaskRegAddr(task,i)==regs[i];i++)
    *regs[i]=0x40+i;
  if (i==16 && !TaskRegAddr(task,-1) && !TaskRegAddr(task,16))
    checks|=1;

  task->rip=0xAA;
  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  Dr(task);
  Fs->put_doc=old_doc;
  report=DocSave(doc);
  if (report && StrMatch("RAX:0000000000000040",report) &&
      StrMatch("R15:000000000000004F",report) &&
      StrMatch("RIP:00000000000000AA",report))
    checks|=2;
  Free(report);
  DocDel(doc);

  text.raw_flags=0;
  text.raw_col=25*text.cols;
  filter=Bts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  interrupts=!!(GetRFlags&0x200);
  RawPrint(0,"A%X%s",0x38,"Z");
  if (!IsRaw && Bt(&Fs->task_flags,TASKf_INPUT_FILTER_TASK) &&
      !!(GetRFlags&0x200)==interrupts &&
      text.raw_col==25*text.cols+4 && RawReportText(25*text.cols,"A38Z"))
    checks|=4;
  if (!filter)
    Btr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);

  bytes[0]='A';
  bytes[1]=0x24;
  text.raw_col=26*text.cols;
  RawD(0,bytes,2);
  if (!IsRaw && RawReportText(26*text.cols,"00000000 41 24") &&
      RawReportText(26*text.cols+57,"A") &&
      RawReportText(26*text.cols+58,"\x24"))
    checks|=8;

  Raw(TRUE);
  text.raw_col=27*text.cols;
  StrPrint(address,"%010X 41 24",bytes);
  RawDm(0,bytes,2);
  if (IsRaw && RawReportText(27*text.cols,address))
    checks|=0x10;
  Raw(FALSE);

  MemSet(bytes,0xC3,sizeof(bytes));
  PUSHFD
  CLI
  old_rip=Fs->rip;
  Fs->rip=bytes;
  text.raw_col=28*text.cols;
  RawDr(task);
  Fs->rip=old_rip;
  POPFD
  if (!IsRaw && text.raw_col==28*text.cols &&
      RawReportText(41,"RAX:0000000000000040") &&
      RawReportText(16*text.cols+41,"RIP:00000000000000AA") &&
      RawReportText(18*text.cols+41,"RET") &&
      RawReportText(19*text.cols+40,"\xC8\xCD"))
    checks|=0x20;

  MemCpy(text.raw_scrn_image,saved,screen);
  Free(saved);
  Free(task);
  text.raw_col=col;
  text.raw_flags=flags;
  Raw(raw);
  SingleUser(single);
  "Raw report checks %X\n",checks;
}
