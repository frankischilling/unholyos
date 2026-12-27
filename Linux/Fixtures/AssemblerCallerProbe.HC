// Compare the assembler diagnostics from Terry A. Davis's Compiler/Asm.HC.
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);

Bool AsmReject(U8 *src)
{
  I64 errors=-1,warnings=-1;
  CAOT *a=CmpBuf(src,,&errors,&warnings);
  return !a && errors==1 && !warnings;
}

U0 AsmFree(CAOT *a)
{
  CAOT *child;
  CAOTImportExport *ie;
  while ((child=a->next)!=a) {
    QueRem(child);
    if (child->rip)
      Free(child);
    else {
      QueInit(child);
      AsmFree(child);
    }
  }
  while ((ie=a->next_ie)!=&a->next_ie) {
    QueRem(ie);
    Free(ie->str);
    Free(ie->src_link);
    Free(ie);
  }
  LinkedLstDel(a->abss);
  Free(a->buf);
  Free(a);
}

Bool AsmAccept(U8 *src,I64 warn,I64 size,I64 offset,I64 op)
{
  I64 errors=-1,warnings=-1;
  CAOT *a=CmpBuf(src,,&errors,&warnings);
  Bool okay=FALSE;
  if (a) {
    if (!errors && warnings==warn && a->aot_U8s==size && a->buf[offset](U16)==op)
      okay=TRUE;
    AsmFree(a);
  }
  return okay;
}

Bool AsmSkipped()
{
  I64 errors=-1,warnings=-1;
  CAOT *a=CmpBuf("I64i ASkip(I64i x){goto end_a;asm {a0: NOP DU32 a0;} "
                  "asm {IMPORT foo; CALL foo} end_a:return x;}\n",,&errors,&warnings),*b,*c;
  Bool okay=FALSE;
  if (a) {
    b=a->next;
    c=b->next;
    if (!errors && !warnings && a->aot_U8s==24 && b!=a && c!=a && c->next==a &&
        b->parent_aot==a && !b->rip && !b->rip2 && b->aot_U8s==5 && b->buf[0]==0x90 &&
        b->abss && c->parent_aot==a && !c->rip && !c->rip2 && c->aot_U8s==5 &&
        c->buf[0]==0xE8 && c->next_ie!=&c->next_ie)
      okay=TRUE;
    AsmFree(a);
  }
  return okay;
}

U0 AssemblerCallerProbe()
{
  I64 bits=0,scope=0;
  U8 *src="asm { JMP UnresolvedJump }\n";
  if (AsmReject("asm 42;\n")) bits|=1<<0;
  if (AsmReject("asm { MOV RAX RBX }\n")) bits|=1<<1;
  if (AsmReject("asm { MOV RAX,[RBX*RDX] }\n")) bits|=1<<2;
  if (AsmReject("asm { MOV RAX,[RBX\n")) bits|=1<<3;
  if (AsmReject("asm { MOV RAX,8[RBX+16] }\n")) bits|=1<<4;
  if (AsmReject("asm { MOV AL,RBX }\n")) bits|=1<<5;
  if (AsmReject("asm { MOV RAX,ALIGN }\n")) bits|=1<<6;
  if (AsmReject("asm { JMP I8 300 }\n")) bits|=1<<7;
  if (AsmReject("asm { DU8 2 DUP 7; }\n")) bits|=1<<8;
  if (AsmReject("asm { DU16 2 DUP(7; }\n")) bits|=1<<9;
  if (AsmReject("asm { DU32 NO_COUNT DUP(7); }\n")) bits|=1<<10;
  if (AsmReject("asm { DU8 42\n")) bits|=1<<11;
  if (AsmReject("asm { BINFILE 9; }\n")) bits|=1<<12;
  if (AsmReject("asm { ORG 0x1000 ORG 0x2000 }\n")) bits|=1<<13;
  if (AsmReject("asm { NOP ORG 0x1000 }\n")) bits|=1<<14;
  if (AsmReject("asm { ALIGN 3,0 }\n")) bits|=1<<15;
  if (AsmReject("asm { ALIGN 4 }\n")) bits|=1<<16;
  if (AsmReject("asm { ALIGN NO_ALIGN,0 }\n")) bits|=1<<17;
  if (AsmReject("asm { DU8 2 DUP(NO_VALUE); }\n")) bits|=1<<18;
  if (AsmReject("asm { IMPORT 7; }\n")) bits|=1<<19;
  if (AsmReject("asm { IMPORT IMP_TEST; IMP_TEST: }\n")) bits|=1<<20;
  if (AsmReject("asm { GLABEL: NOP GLABEL: }\n")) bits|=1<<21;
  if (AsmReject("asm { @@x:: }\n")) bits|=1<<22;
  if (AsmReject("asm { MissingColon NOP }\n")) bits|=1<<23;
  if (AsmReject("asm { 3 }\n")) bits|=1<<24;
  if (AsmReject("U0 AFoo(){asm { ORG 100 }}\n")) bits|=1<<25;
  if (AsmReject("U0 ABar(){asm { ALIGN 2,0 }}\n")) bits|=1<<26;
  if (AsmReject("asm { JMP @@miss }\n")) bits|=1<<27;
  if (AsmReject("asm { JMP MissingName }\n")) bits|=1<<28;
  if (AsmReject("I64i AJmp(I64i x){goto a0; x+=5; asm { a0: NOP } return x;}\n"))
    scope|=1;
  if (AsmAccept("I64i ASame(I64i x){a1: x+=1; asm {a1: NOP} return x;}\n",1,24,12,0x4890))
    scope|=2;
  if (AsmAccept("I64i ADup(I64i x){asm {a2: NOP} a2: return x;}\n",1,24,9,0x4890))
    scope|=4;
  if (AsmReject("I64i ABack(I64i x){asm {a3: NOP} if(--x>0) goto a3; return x;}\n"))
    scope|=8;
  if (AsmAccept("I64i ALocal(I64i x){asm { @@L: NOP JMP @@L } return x;}\n",0,24,10,0xFDEB))
    scope|=16;
  if (AsmAccept("I64i ARes(I64i x){L1: x+=1;asm {NOP} if (x<3) goto L1;return x;}\n",0,32,19,0xF4EB))
    scope|=32;
  if (AsmAccept("I64i ATwice(I64i x){asm { a4: NOP } asm { a4: NOP } return x;}\n",0,24,9,0x9090))
    scope|=64;
  if (FileWrite("B:/Miss.PRJ",src,StrLen(src)) && Cmp("B:/Miss.PRJ")==1)
    scope|=128;
  if (AsmSkipped)
    scope|=256;
  ExePutS("asm { ALIGN 16,0 }\n");
  ExePutS("asm { #assert 0\nNOP }\n");
  ExePutS("asm { MOV RAX,[RBX*RSI] }\n");
  ExePutS("extern I64 AsmLate; I64 AsmLate=42;");
  DocPut->line_start_col=0;
  "Asm callers %X %X DONE\n",bits,scope;
}
AssemblerCallerProbe;
