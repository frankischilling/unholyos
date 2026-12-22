// Run Terry A. Davis's Sup1Utils/CmpChk.HC against a disposable Home.
I64 cmp_chk_ran=0;

U0 CmpChkProbe(U8 *script,U8 *help)
{
  U8 *home=StrNew(blkdev.home_dir),*src;
  I64 bits=0,links=0,size;
  CDoc *doc=DocPut;
  CDocEntry *e;
  DirMk("B:/Check");
  DirMk("B:/Check/Sup1");
  DirMk("B:/Check/Sup1/More");
  src="I64 ChkPlain(){return 7;}\ncmp_chk_ran++;\n";
  FileWrite("B:/Check/Sup1/First.HC",src,StrLen(src));
  src="CmpChkUnknownName;\n";
  FileWrite("B:/Check/Sup1/Missing.HC.Z",src,StrLen(src));
  src="I64 ChkNested(){return 42;}\ncmp_chk_ran++;\n";
  FileWrite("B:/Check/Sup1/More/Next.HC.Z",src,StrLen(src));
  src="I64 ChkText(){return 3;}\n";
  FileWrite("B:/Check/Sup1/More/Ignore.TXT",src,StrLen(src));
  // The final statement in PressKeyHelp.HC waits for keyboard input.
  // CCF_JUST_LOAD must define the command without entering its loop.
  src=FileRead(help,&size);
  if (src && !HashFind("PressKeyHelp",Fs->hash_table,HTT_FUN) &&
      FileWrite("B:/Check/Sup1/More/PressKeyHelp.HC.Z",src,size))
    bits|=64;
  Free(src);
  HomeSet("B:/Check");
  try {
    ExeFile(script);
  } catch {
    Fs->catch_except=TRUE;
    bits|=256;
  }
  HomeSet(home);
  Free(home);
  if (HashFind("ChkPlain",Fs->hash_table,HTT_FUN)) bits|=1;
  if (HashFind("ChkNested",Fs->hash_table,HTT_FUN)) bits|=2;
  if (!HashFind("ChkText",Fs->hash_table,HTT_FUN)) bits|=4;
  if (!cmp_chk_ran) bits|=8;
  if (HashFind("PressKeyHelp",Fs->hash_table,HTT_FUN)) bits|=128;
  for (e=doc->head.next;e!=doc;e=e->next)
    if (e->type_u8==DOCT_LINK && e->aux_str && !StrNCmp(e->aux_str,"FI:B:/Check/",12)) {
      links++;
      if (!StrCmp(e->aux_str,"FI:B:/Check/Sup1/Missing.HC.Z")) bits|=16;
    }
  if (links==1) bits|=32;
  "CmpChk %X DONE\n",bits;
}
