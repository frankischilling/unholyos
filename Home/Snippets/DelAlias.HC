// DelAlias.HC
// Unix-style del commands for TempleOS and UnholyOS.

// eg. use "del -r /path/to/folder" to delete a folder and all its contents.

// Intercept the TempleOS input routine to expand del commands.
U8 *(*del_alias_prev_getstr2)(I64 flags);

// Return true if the character is whitespace.
Bool del_alias_installed=FALSE;

// Return true if the character is whitespace.
Bool DelAliasSpace(U8 ch)
{
    return ch==' ' || ch=='\t' || ch=='\r' || ch=='\n';
}

// Return true if the character is a valid path character.
Bool DelAliasPathChar(U8 ch)
{
    return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
           (ch>='0' && ch<='9') || ch==' ' || ch=='/' ||
           ch==':' || ch=='.' || ch=='~' || ch=='_' || ch=='-';
}

// Delete a folder, optionally recursively.
// With -r, delete the folder and all its contents. Without -r, only delete an empty folder.
U0 DelAliasDeleteFolder(U8 *path,Bool recursive)
{
    U8 *mask;
    CDirEntry *entries,*entry;
    Bool empty;

    if (recursive)
        DelTree(path);
    else {
        mask=MStrPrint("%s/*",path);
        if (!mask)
            return;
        entries=FilesFind(mask);
        Free(mask);

        // An empty folder still lists . and .. on RedSea and FAT32.
        empty=entries!=NULL;
        for (entry=entries;entry;entry=entry->next)
            if (StrCmp(entry->name,".") && StrCmp(entry->name,".."))
                empty=FALSE;
        DirTreeDel(entries);
        if (!empty) {
            "Folder contains entries or could not be read: %s\n",path;
            "Use del -r to delete a folder and its contents.\n";
            return;
        }
        Del(path,FALSE,TRUE,TRUE);
    }

    // Del and DelTree count files, so check the folder itself.
    if (FileFind(path,NULL,FUF_JUST_DIRS))
        "Folder could not be removed: %s\n",path;
}

// Expand a del command into native HolyC code.
public U0 DelAliasDelete(U8 *path,Bool recursive)
{
    U8 *absolute,*end,*tail,*leaf;
    I64 len;
    CDrv *drive;
    Bool locked;

    end=path+StrLen(path);
    tail=end;
    while (tail>path && tail[-1]=='/')
        tail--;
    leaf=tail;
    while (leaf>path && leaf[-1]!='/' && leaf[-1]!=':')
        leaf--;
    len=tail-leaf;
    if (!len || (len==1 && (*leaf=='.' || *leaf=='~')) ||
        (len==2 && leaf[0]=='.' && leaf[1]=='.')) {
        "del requires a named file or folder.\n";
        return;
    }

    // A drive-relative path on the current drive uses its current directory.
    if (path[1]==':' && path[2]!='/' && Let2Drv(*path,FALSE)==Fs->cur_dv)
        absolute=DirNameAbs(path+2);
    else
        absolute=DirNameAbs(path);
    if (!absolute)
        return;
    if (StrLen(absolute)<4 || absolute[1]!=':' || absolute[2]!='/' ||
        StrOcc(absolute,';') || StrOcc(absolute,'*') || StrOcc(absolute,'?') ||
        *leaf=='!') {
        Free(absolute);
        "del requires one literal file or folder path.\n";
        return;
    }
    drive=Let2Drv(*absolute,FALSE);
    if (!drive || !DrvIsWritable(*absolute,FALSE)) {
        "Drive is unavailable or read-only: %s\n",absolute;
        Free(absolute);
        return;
    }

    // Keep the emptiness check and the deletion under the same drive lock.
    locked=DrvLock(drive);
    try {
        if (FileFind(absolute,NULL,FUF_JUST_DIRS))
            DelAliasDeleteFolder(absolute,recursive);
        else if (tail!=end)
            "Folder not found: %s\n",path;
        else if (!Del(absolute,FALSE,FALSE,TRUE))
            "No file deleted: %s\n",path;
    } catch {
        if (locked)
            DrvUnlock(drive);
        Free(absolute);
        throw;
    }
    if (locked)
        DrvUnlock(drive);
    Free(absolute);
}

// Expand a del command into native HolyC code.
U8 *DelAliasExpand(U8 *line)
{
    U8 *path,*end,*p,*expanded;
    I64 saved;
    Bool recursive=FALSE;

    while (DelAliasSpace(*line))
        line++;
    if (StrNCmp(line,"del",3) || (line[3] && !DelAliasSpace(line[3])))
        return NULL;

    path=line+3;
    while (DelAliasSpace(*path))
        path++;
    if (!StrNCmp(path,"-r",2) && (!path[2] || DelAliasSpace(path[2]))) {
        recursive=TRUE;
        path+=2;
        while (DelAliasSpace(*path))
            path++;
    }
    end=path+StrLen(path);
    while (end>path && DelAliasSpace(end[-1]))
        end--;
    if (end==path)
        return StrNew("\"Usage: del [-r] <path>\\n\";");

    // Keep file masks and HolyC string syntax out of the generated call.
    for (p=path;p<end;p++)
        if (!DelAliasPathChar(*p))
            return StrNew("\"del expects one literal file or folder path.\\n\";");

    saved=*end;
    *end=0;
    expanded=MStrPrint("DelAliasDelete(\"%s\",%d);",path,recursive);
    *end=saved;
    return expanded;
}

// Intercept the TempleOS input routine to expand del commands.
U8 *DelAliasGetStr2(I64 flags)
{
    U8 *line,*expanded;

    line=(*del_alias_prev_getstr2)(flags);
    if (line && del_alias_installed && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT)) {
        expanded=DelAliasExpand(line);
        if (expanded) {
            Free(line);
            return expanded;
        }
    }
    return line;
}

// Enable the del alias hook.
public U0 DelAliasOn()
{
    if (Fs!=adam_task) {
        "Load with AdamFile(). To re-enable, run Adam(\"DelAliasOn;\");\n";
        return;
    }
    if (del_alias_installed) {
        "DelAlias is already installed.\n";
        return;
    }
    if (!fp_getstr2) {
        "DelAlias needs an active input handler.\n";
        return;
    }

    del_alias_prev_getstr2=fp_getstr2;
    del_alias_installed=TRUE;
    fp_getstr2=&DelAliasGetStr2;
    "DelAlias enabled.\n";
}

// Disable the del alias hook.
public U0 DelAliasOff()
{
    if (!del_alias_installed) {
        "DelAlias is already off.\n";
        return;
    }
    if (fp_getstr2!=&DelAliasGetStr2) {
        "Disable the newer input hook before DelAlias.\n";
        return;
    }

    fp_getstr2=del_alias_prev_getstr2;
    del_alias_installed=FALSE;
    "DelAlias disabled.\n";
}

DelAliasOn;
