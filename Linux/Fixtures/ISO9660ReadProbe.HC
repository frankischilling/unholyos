CDirEntry od_found;
I64 od_read_size;
U64 od_read_attr;
U8 *od_read=FileRead("T:/Nested/Deep/Mixed.TXT",&od_read_size,&od_read_attr);
Bool od_read_ok=od_read && od_read_size==6 && !MemCmp(od_read,"nested",6);
Free(od_read);
od_read_ok=od_read_ok && Cd("T:/Nested/Deep") &&
    FileFind("Mixed.TXT",&od_found) && od_found.size==6;
Free(od_found.full_name);
od_read=FileRead("T:/Nested/Empty.BIN",&od_read_size);
od_read_ok=od_read_ok && od_read && !od_read_size && !*od_read;
Free(od_read);

CFile *od_in=FOpen("T:/Large.BIN","r");
U8 *od_last=MAlloc(BLK_SIZE);
od_read_ok=od_read_ok && od_in && FSize(od_in)==70001 &&
    FBlkRead(od_in,od_last,136,1) &&
    od_last[0]==((69632*13+7)&255) && od_last[368]==((70000*13+7)&255) &&
    !FBlkRead(od_in,od_last,137,1) && !FileWrite("T:/ReadOnly.TXT","x",1);
FClose(od_in);
Free(od_last);

CDirEntry *od_tree=FilesFind("T:/Nested/*",FUF_RECURSE);
od_read_ok=od_read_ok && od_tree && !StrCmp(od_tree->name,"Deep") &&
    od_tree->sub && od_tree->sub->parent==od_tree &&
    !StrCmp(od_tree->sub->name,"Mixed.TXT") && od_tree->next &&
    !StrCmp(od_tree->next->name,"Empty.BIN");
DirTreeDel(od_tree);
"ODREAD %d\n",od_read_ok;
