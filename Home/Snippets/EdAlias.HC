// EdAlias.HC
// Open the native editor with ed [path] at the UnholyOS prompt.

// Intercept the TempleOS input routine to expand ed commands.
U8 *(*ed_alias_prev_getstr2)(I64 flags);
Bool ed_alias_installed=FALSE;

Bool EdAliasSpace(U8 ch)
{
    return ch==' ' || ch=='\t' || ch=='\r' || ch=='\n';
}

Bool EdAliasPathChar(U8 ch)
{
    return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
           (ch>='0' && ch<='9') || ch==' ' || ch=='/' ||
           ch==':' || ch=='.' || ch=='~' || ch=='_' || ch=='-';
}

U8 *EdAliasExpand(U8 *line)
{
    U8 *path,*end,*p,*expanded;
    I64 len,saved;

    while (EdAliasSpace(*line))
        line++;
    if (StrNICmp(line,"ed",2) || (line[2] && !EdAliasSpace(line[2])))
        return NULL;

    path=line+2;
    while (EdAliasSpace(*path))
        path++;
    if (!*path)
        return StrNew("Ed(NULL);");

    end=path+StrLen(path);
    while (end>path && EdAliasSpace(end[-1]))
        end--;
    len=end-path;
    if ((len==1 && *path=='?') || (len==6 && !StrNCmp(path,"--help",6)))
        return StrNew("\"Usage: ed [path]\\nWithout a path, ed opens the temporary editor file.\\n\";");

    for (p=path;p<end;p++)
        if (!EdAliasPathChar(*p))
            return NULL;

    saved=*end;
    *end=0;
    expanded=MStrPrint("Ed(\"%s\");",path);
    *end=saved;
    return expanded;
}

U8 *EdAliasGetStr2(I64 flags)
{
    U8 *line,*expanded;

    line=(*ed_alias_prev_getstr2)(flags);
    if (line && ed_alias_installed && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT)) {
        expanded=EdAliasExpand(line);
        if (expanded) {
            Free(line);
            return expanded;
        }
    }
    return line;
}

public U0 EdAliasOn()
{
    if (Fs!=adam_task) {
        "Load with AdamFile(). To re-enable, run Adam(\"EdAliasOn;\");\n";
        return;
    }
    if (ed_alias_installed)
        return;
    if (!fp_getstr2) {
        "EdAlias needs an active input handler.\n";
        return;
    }

    ed_alias_prev_getstr2=fp_getstr2;
    ed_alias_installed=TRUE;
    fp_getstr2=&EdAliasGetStr2;
    "EdAlias enabled.\n";
}

public U0 EdAliasOff()
{
    if (!ed_alias_installed)
        return;
    if (fp_getstr2!=&EdAliasGetStr2) {
        "Disable the newer input hook before EdAlias.\n";
        return;
    }

    fp_getstr2=ed_alias_prev_getstr2;
    ed_alias_installed=FALSE;
    "EdAlias disabled.\n";
}

EdAliasOn;
