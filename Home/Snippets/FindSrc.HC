// FindSrc.HC
// Searches source files by language and links to matching lines.

I64 FindSrc(U8 *needle,U8 *folder=".",U8 *language="all",
            Bool whole_label=FALSE,Bool case_sensitive=FALSE,
            Bool recursive=TRUE)
{
  U8 *extensions,*mask,flags[9];
  I64 count;

  if (!*needle) {
    "Enter a search string.\n";
    return 0;
  }
  if (!StrICmp(language,"hc"))
    extensions="*.HC;*.HC.Z;*.HH;*.HH.Z";
  else if (!StrICmp(language,"ucpp"))
    extensions="*.UCPP;*.UCPP.Z;*.UHPP;*.UHPP.Z";
  else if (!StrICmp(language,"asm"))
    extensions="*.ASM;*.ASM.Z;*.INC;*.INC.Z";
  else if (!StrICmp(language,"all"))
    extensions="*.HC;*.HC.Z;*.HH;*.HH.Z;*.UCPP;*.UCPP.Z;*.UHPP;*.UHPP.Z;*.ASM;*.ASM.Z;*.INC;*.INC.Z";
  else {
    "Choose all, hc, ucpp, or asm.\n";
    return 0;
  }
  if (!IsDir(folder)) {
    "Choose an existing source directory.\n";
    return 0;
  }
  mask=MStrPrint("%s/%s",folder,extensions);
  // The explicit masks include ASM, which Find's default text filter omits.
  StrCpy(flags,"-T");
  if (whole_label)
    StrCpy(flags+StrLen(flags),"+l");
  if (case_sensitive)
    StrCpy(flags+StrLen(flags),"-i");
  if (!recursive)
    StrCpy(flags+StrLen(flags),"-r");
  if (!mask)
    return 0;
  count=Find(needle,mask,flags);
  Free(mask);
  "%d matches\n",count;
  return count;
}
