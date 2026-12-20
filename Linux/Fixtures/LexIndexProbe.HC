// Terry A. Davis's Adam/DolDoc/DocFile.HC and Sup1Snd/SndMusic.HC
// use continued and single-string help indices.
U0 LexIndexProbe()
{
  CCmpCtrl *cc;
  I64 bits=0,size=-1;
  Bool old_silent;
  U8 *src="#help_index \"Graphics/GR Files;\"\\\n"
    "\"File/Cmd Line (Typically);DolDoc/Cmd Line (Typically);\"\\\n"
    "\"StdOut;Cmd Line (Typically)\"\n;"
    "#help_index \"Snd/Music\" \"note\";"
    "#help_index \"A\\0B\";"
    "#help_index \"\";";
  cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  if (Lex(cc)==';' && !StrCmp(cc->cur_help_idx,
      "Graphics/GR Files;File/Cmd Line (Typically);DolDoc/Cmd Line (Typically);"
      "StdOut;Cmd Line (Typically)"))
    bits|=1;
  if (Lex(cc)==TK_STR && !StrCmp(cc->cur_str,"note") &&
      !StrCmp(cc->cur_help_idx,"Snd/Music") && Lex(cc)==';')
    bits|=2;
  if (Lex(cc)==';' && !MemCmp(cc->cur_help_idx,"A\0B",4))
    bits|=4;
  if (Lex(cc)==';' && cc->cur_help_idx && !*cc->cur_help_idx && !Lex(cc))
    bits|=8;
  CmpCtrlDel(cc);

  old_silent=Silent(TRUE);
  cc=CmpCtrlNew("\"a\" \"b\" 'ABCDEFGHI'",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  try {
    Lex(cc);
    Free(LexExtStr(cc,&size));
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1)
      bits|=16;
    Fs->catch_except=TRUE;
  }
  if (size==-1) bits|=32;
  QueRem(cc);
  CmpCtrlDel(cc);
  Silent(old_silent);
  "Lex index %X DONE\n",bits;
}

LexIndexProbe;
