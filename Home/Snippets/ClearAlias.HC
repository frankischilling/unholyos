// ClearAlias.HC
// Adds a lowercase clear command to the UnholyOS prompt.

U8 *(*clear_alias_prev_getstr2)(I64 flags);
Bool clear_alias_installed=FALSE;

Bool ClearAliasSpace(U8 ch)
{
    return ch==' ' || ch=='\t' || ch=='\r' || ch=='\n';
}

U8 *ClearAliasGetStr2(I64 flags)
{
    U8 *line,*p,*expanded;

    line=(*clear_alias_prev_getstr2)(flags);
    if (!line || !clear_alias_installed || !Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
        return line;

    p=line;
    while (ClearAliasSpace(*p))
        p++;
    if (StrNCmp(p,"clear",5))
        return line;
    p+=5;
    while (ClearAliasSpace(*p))
        p++;
    if (*p)
        return line;

    expanded=StrNew("DocClear;");
    if (!expanded)
        return line;
    Free(line);
    return expanded;
}

public U0 ClearAliasOn()
{
    if (Fs!=adam_task) {
        "Load with AdamFile(). To re-enable, run Adam(\"ClearAliasOn;\");\n";
        return;
    }
    if (clear_alias_installed)
        return;
    if (!fp_getstr2) {
        "ClearAlias needs an active input handler.\n";
        return;
    }

    clear_alias_prev_getstr2=fp_getstr2;
    clear_alias_installed=TRUE;
    fp_getstr2=&ClearAliasGetStr2;
    "ClearAlias enabled.\n";
}

public U0 ClearAliasOff()
{
    if (!clear_alias_installed)
        return;
    if (fp_getstr2!=&ClearAliasGetStr2) {
        "Disable the newer input hook before ClearAlias.\n";
        return;
    }

    fp_getstr2=clear_alias_prev_getstr2;
    clear_alias_installed=FALSE;
    "ClearAlias disabled.\n";
}

ClearAliasOn;
