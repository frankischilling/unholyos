// LsAlias.HC
// Adds ls and ls -l to the UnholyOS prompt.

U8 *(*ls_alias_previous)(I64 flags);
Bool ls_alias_active=FALSE;

Bool LsAliasSpace(U8 ch)
{
  return ch==' ' || ch=='\t' || ch=='\r' || ch=='\n';
}

U0 LsAliasHelp()
{
  "Usage: ls [-l] [path or mask]\n";
}

U8 *LsAliasExpand(U8 *line)
{
  U8 *p=line,*end,*q,*path,*expanded;
  Bool full=FALSE;
  I64 len;

  while (LsAliasSpace(*p))
    p++;
  if (StrNCmp(p,"ls",2))
    return NULL;
  p+=2;
  if (*p && !LsAliasSpace(*p))
    return NULL;
  while (LsAliasSpace(*p))
    p++;
  end=p+StrLen(p);
  while (end>p && LsAliasSpace(end[-1]))
    end--;
  len=end-p;
  if ((len==6 && !StrNCmp(p,"--help",6)) || (len==1 && *p=='?'))
    return StrNew("LsAliasHelp;");
  if (len>=2 && !StrNCmp(p,"-l",2) && (len==2 || LsAliasSpace(p[2]))) {
    full=TRUE;
    p+=2;
    while (p<end && LsAliasSpace(*p))
      p++;
  }
  if (p==end) {
    if (full)
      return StrNew("Dir(\"*\",TRUE);");
    return StrNew("Dir;");
  }
  if (*p=='-')
    return StrNew("LsAliasHelp;");

  for (q=p;q<end;q++)
    if (!(('a'<=*q && *q<='z') || ('A'<=*q && *q<='Z') ||
          ('0'<=*q && *q<='9') || StrOcc(" /_-.~:*?",*q)))
      return NULL;
  len=end-p;
  path=MAlloc(len+1);
  if (!path)
    return NULL;
  MemCpy(path,p,len);
  path[len]=0;
  expanded=MStrPrint("Dir(\"%s\",%d);",path,full);
  Free(path);
  return expanded;
}

U8 *LsAliasGetStr2(I64 flags)
{
  U8 *line=(*ls_alias_previous)(flags),*expanded;

  if (line && ls_alias_active && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT)) {
    expanded=LsAliasExpand(line);
    if (expanded) {
      Free(line);
      return expanded;
    }
  }
  return line;
}

public U0 LsAliasOn()
{
  if (Fs!=adam_task) {
    "Load with AdamFile(). To re-enable, run Adam(\"LsAliasOn;\");\n";
    return;
  }
  if (!ls_alias_active && fp_getstr2) {
    ls_alias_previous=fp_getstr2;
    ls_alias_active=TRUE;
    fp_getstr2=&LsAliasGetStr2;
    "LsAlias enabled.\n";
  }
}

public U0 LsAliasOff()
{
  if (!ls_alias_active)
    return;
  if (fp_getstr2!=&LsAliasGetStr2) {
    "Disable the newer input hook before LsAlias.\n";
    return;
  }
  fp_getstr2=ls_alias_previous;
  ls_alias_active=FALSE;
  "LsAlias disabled.\n";
}

LsAliasOn;
