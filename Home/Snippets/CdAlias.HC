// CdAlias.HC
// Unix-style cd commands for TempleOS.

U8 *(*cd_alias_old_getstr2)(I64 flags);

Bool CdAliasSpace(U8 ch)
{
    return ch==' ' || ch=='\t' ||
           ch=='\r' || ch=='\n';
}

Bool CdAliasPathChar(U8 ch)
{
    return (ch>='a' && ch<='z') ||
           (ch>='A' && ch<='Z') ||
           (ch>='0' && ch<='9') ||
           ch=='/' || ch==':' ||
           ch=='.' || ch=='~' ||
           ch=='_' || ch=='-' ||
           ch==' ';
}

U8 *CdAliasExpand(U8 *line)
{
    U8 *p,*end,*q,*path,*res;
    I64 len;

    p=line;

    // Skip leading whitespace.
    while (CdAliasSpace(*p))
        p++;

    // Match only the lowercase cd command.
    if (p[0]!='c' || p[1]!='d')
        return NULL;

    p+=2;

    // Do not match identifiers such as cdrom.
    if (*p && !CdAliasSpace(*p))
        return NULL;

    // Skip whitespace before the path.
    while (CdAliasSpace(*p))
        p++;

    // cd without arguments goes home.
    if (!*p)
        return StrNew("Cd;");

    // Remove trailing whitespace.
    end=p+StrLen(p);

    while (end>p && CdAliasSpace(end[-1]))
        end--;

    len=end-p;
    if ((len==1 && *p=='?') || (len==6 && !StrNCmp(p,"--help",6)))
        return StrNew("\"Usage: cd [path]\\nWithout a path, cd returns to the home directory.\\n\";");

    // Only permit ordinary path characters.
    for (q=p;q<end;q++)
        if (!CdAliasPathChar(*q))
            return NULL;

    path=MAlloc(len+1);

    MemCpy(path,p,len);
    path[len]=0;

    // Generate native HolyC code.
    res=MStrPrint("Cd(\"%s\");",path);

    Free(path);
    return res;
}

U8 *CdAliasGetStr2(I64 flags)
{
    U8 *line,*expanded;

    // Use the original TempleOS input routine.
    line=(*cd_alias_old_getstr2)(flags);

    // Only intercept command-line input.
    if (line && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    {
        expanded=CdAliasExpand(line);

        if (expanded)
        {
            Free(line);
            return expanded;
        }
    }

    return line;
}

public U0 CdAliasOn()
{
    // The hook must live in the immortal Adam task.
    if (Fs!=adam_task)
    {
        "Load CdAlias.HC using AdamFile().\n";
        return;
    }

    if (fp_getstr2!=&CdAliasGetStr2)
    {
        cd_alias_old_getstr2=fp_getstr2;
        fp_getstr2=&CdAliasGetStr2;
    }

    "CD alias enabled.\n";
}

public U0 CdAliasOff()
{
    if (fp_getstr2==&CdAliasGetStr2)
        fp_getstr2=cd_alias_old_getstr2;

    "CD alias disabled.\n";
}

CdAliasOn;
