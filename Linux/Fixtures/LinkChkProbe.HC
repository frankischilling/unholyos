Bool LinkChkUnwind(CDoc *out,U8 *cwd)
{
  U8 *src="$$LK,\"throw\",A=\"AD:throw('BadLink')\"$$\n",*after;
  Bool caught=FALSE,restored;

  if (!FileWrite("B:/LinkProbe/Sub/Throw.DD",src,StrLen(src)))
    return FALSE;
  try {
    LinkChk("B:/LinkProbe/Sub/Throw.DD");
  } catch {
    caught=Fs->except_ch=='BadLink';
    Fs->catch_except=TRUE;
  }
  after=DirCur;
  restored=!StrCmp(cwd,after) && Fs->put_doc==out && !progress2_max;
  Free(after);
  if (!DocLock(out))
    return FALSE;
  DocUnlock(out);
  return caught && restored;
}

U0 LinkChkProbe()
{
  U8 *src="$$LK,\"parent\",A=\"FI:Target.DD\"$$\n"
          "$$LK,\"line\",A=\"FL:Target.DD,9000\"$$\n"
          "$$LK,\"found\",A=\"FF:../Target.DD,Needle\"$$\n"
          "$$LK,\"missing\",A=\"FI:Missing.DD\"$$\n"
          "$$LK,\"find\",A=\"FF:../Target.DD,Other\"$$\n"
          "$$LK,\"book\",A=\"BF:Genesis,1:1\"$$\n"
          "$$QQ$$\n";
  U8 *cwd=DirCur,*after,*report,*before;
  CDoc *doc,*out=DocNew,*old=Fs->put_doc;
  I64 bits=0,total=-1,cancel=-1,filtered=-1;
  Bool old_raw=Raw(OFF),unwind_ok=TRUE;

  if (DirMk("B:/LinkProbe") && DirMk("B:/LinkProbe/Sub") &&
      FileWrite("B:/LinkProbe/Target.DD.Z","Needle\n",7) &&
      FileWrite("B:/LinkProbe/Sub/Check.DD",src,StrLen(src)) &&
      FileWrite("B:/LinkProbe/Sub/Skip.TXT",src,StrLen(src))) {
    doc=DocRead("B:/LinkProbe/Sub/Check.DD",DOCF_NO_CURSOR);
    if (DocLinkChk(doc,"FI:Target.DD") &&
        DocLinkChk(doc,"FL:Target.DD,9000") &&
        DocLinkChk(doc,"PL:Target.DD,9000"))
      bits|=1;
    if (DocLinkChk(doc,"FF:../Target.DD,Needle") &&
        !DocLinkChk(doc,"FF:../Target.DD,Other") &&
        !DocLinkChk(doc,"FI:Missing.DD"))
      bits|=2;
    if (DocLinkChk(doc,"BF:Genesis,1:1") &&
        !DocLinkChk(doc,"BF:Invalid,1:1") &&
        DocLinkChk(doc,"HI:Any") && DocLinkChk(doc,"DN:Any") &&
        !DocLinkChk(doc,"ZZ:Invalid") && !DocLinkChk(doc,NULL))
      bits|=4;
    DocDel(doc);

    Fs->put_doc=out;
    total=LinkChk("B:/LinkProbe/*");
    report=DocSave(out);
    if (report && StrFind("FI:Missing.DD",report) &&
        StrFind("FF:../Target.DD,Other",report) &&
        StrFind("FL:B:/LinkProbe/Sub/Check.DD",report) &&
        StrFind("Doc Error",report) &&
        !StrFind("Skip.TXT",report))
      bits|=8;
    Free(report);
    filtered=LinkChk("B:/LinkProbe/*","-r");
    PostMsg(Fs,MSG_KEY_DOWN,'x',0);
    cancel=LinkChk("B:/LinkProbe/Sub/Check.DD");
    if (Fs->put_doc==out && progress2_max==0)
      bits|=16;
    // The native boot probe enters in raw mode. Its separate exception
    // check exercises cleanup around an address link that throws.
    if (old_raw)
      unwind_ok=LinkChkUnwind(out,cwd);
    Fs->put_doc=old;

    after=DirCur;
    if (!StrCmp(cwd,after))
      bits|=32;
    Free(after);
    before=FileRead("B:/LinkProbe/Sub/Check.DD");
    if (before && !MemCmp(before,src,StrLen(src)))
      bits|=64;
    Free(before);
  }
  DocDel(out);
  Free(cwd);
  Raw(old_raw);
  if (!unwind_ok)
    throw('LnChk');
  "Link check %X %d %d %d\n",bits,total,filtered,cancel;
  "Link check done\n";
}

LinkChkProbe;
