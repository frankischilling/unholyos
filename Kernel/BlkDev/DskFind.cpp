#include "../KernelB.hpp"

extern "C" void PrintErrCpp(const char *fmt, int64_t argc,
                            const uint64_t *argv, const uintptr_t *frame);

bool FilesFindReadDir(CDrv &dv,const char *dir,const char *mask,uint64_t flags,
                       CDirEntry *parent,CDirEntry *&res,uint64_t &dir_size)
{
  CDiskLock lock(dv,CDiskLock::Mode::Ownership);
  uint64_t clus,parent_clus;
  if (!Name2DirClus(dv,dir+2,StrLen(dir+2),clus,parent_clus))
    return parent!=nullptr; // Keep the entry if descending into it failed.
  if (parent) {
    if (clus==parent_clus || clus==uint64_t(dv.root_clus))
      return false;
    for (auto *p=parent->parent;p;p=p->parent)
      if (uint64_t(p->clus)==clus) return false;
  }
  if (dv.fs_type==FSt_ISO9660)
    return ISO1FilesFind(dv,clus,dir,mask,flags,res);
  if (dv.fs_type==FSt_FAT32)
    return FAT32FilesFind(dv,lock,clus,dir,mask,flags,parent,res,dir_size);
  return RedSeaFilesFind(dv,lock,clus,parent_clus,dir,mask,flags,parent,res);
}

static CDirEntry *FilesFindInDir(CDrv &dv, const char *dir, const char *mask,
                                uint64_t flags)
{
  if (!ReadableFS(dv)) {
    PrintErrCpp("File System Not Supported\n", 0, nullptr, nullptr);
    return nullptr;
  }
  CDirEntry *res = nullptr;
  uint64_t dir_size;
  if (!FilesFindReadDir(dv,dir,mask,flags,nullptr,res,dir_size) ||
      !DirFilesSort(res, false)) {
    DirTreeDelCpp(res);
    return nullptr;
  }
  if (flags & (FUF_FLATTEN_TREE | FUF_JUST_FILES))
    DirFilesFlatten(res, flags);
  if ((flags & FUF_CLUS_ORDER) && !DirFilesSort(res, true)) {
    DirTreeDelCpp(res);
    return nullptr;
  }
  return res;
}

extern "C" CDirEntry *FilesFind2Cpp(const char *mask, uint64_t flags)
{
  constexpr uint64_t fuf_error = 'F' | uint64_t('U') << 8 | uint64_t('F') << 16;
  if (flags & ~FUG_FILES_FIND)
    RaiseHolyC(fuf_error);
  auto &task = *CurrentTask();
  auto *directory = DirCurCpp(nullptr, nullptr);
  auto *res = directory ? FilesFindInDir(*task.cur_dv, directory, mask, flags)
                        : nullptr;
  Free(directory);
  return res;
}

CDirEntry *FilesFindChecked(const char *mask,uint64_t flags,bool *bad_drive)
{
  constexpr uint64_t fuf_error = 'F' | uint64_t('U') << 8 | uint64_t('F') << 16;
  if (flags & ~FUG_FILES_FIND)
    RaiseHolyC(fuf_error);
  auto &task = *CurrentTask();
  if (flags & FUF_SINGLE) {
    auto *entry = reinterpret_cast<CDirEntry *>(
        MAlloc(sizeof(CDirEntry), task.data_heap));
    if (entry && FileFindCpp(mask, entry, 0))
      return entry;
    Free(entry);
    return nullptr;
  }

  auto *dirc = DirContextNewChecked(mask,true,false,false,bad_drive);
  if (!dirc)
    return nullptr;
  auto *res = FilesFind2Cpp(dirc->mask, flags);
  DirContextDelCpp(dirc, true);
  return res;
}

extern "C" CDirEntry *FilesFindCpp(const char *mask,uint64_t flags)
{
  return FilesFindChecked(mask,flags,nullptr);
}

extern "C" CDirEntry *FilesFindGuestCpp(const char *mask,uint64_t flags)
{
  bool bad_drive=false;
  auto *res=FilesFindChecked(mask,flags,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}

static bool FileFind2(const char *path, CDirEntry *res, uint64_t flags,
                      bool parents)
{
  if (!path)
    return false;
  const bool old_silent=SilentCpp(true);
  auto *dirc = DirContextNewCpp(path, false, false, false);
  SilentCpp(old_silent);
  if (!dirc)
    return false;
  auto &task = *CurrentTask();
  bool found = false;
  while (task.cur_dir) {
    if (parents && (!task.cur_dir[1] || !CdCpp("..", false)))
      break;
    uint64_t clus;
    CRedSeaDirEntry de;
    if (!Name2DirClus(*dirc->dv, task.cur_dir, StrLen(task.cur_dir), clus))
      break;
    if (dirc->dv->fs_type!=FSt_ISO9660 && !FileNameChk(dirc->mask))
      FileNameError(dirc->mask);
    else if (FsFileFind(*dirc->dv, clus, dirc->mask, de, flags)) {
      found = true;
      if (res) {
        auto *cwd = DirCurCpp(nullptr, nullptr);
        auto *full_name = cwd ? DirEntryFullName(cwd, de.name) : nullptr;
        Free(cwd);
        found = full_name != nullptr;
        if (found) {
          MemCpy(&res->attr, &de, sizeof(de));
          res->full_name = full_name;
        }
      }
      break;
    }
    if (!parents)
      break;
  }
  DirContextDelCpp(dirc, true);
  return found;
}

extern "C" uint64_t FileFindCpp(const char *name, CDirEntry *entry,
                                uint64_t flags)
{
  constexpr uint64_t fuf_error = 'F' | uint64_t('U') << 8 | uint64_t('F') << 16;
  if (flags & ~FUG_FILE_FIND)
    RaiseHolyC(fuf_error);
  if (!name || (*name && name[1] == ':' && !Let2DrvCpp(*name, false)))
    return false;
  auto &task = *CurrentTask();
  auto *filename = StrNew(name, task.data_heap);
  if (!filename)
    return false;
  auto *alt = flags & FUF_Z_OR_NOT_Z ? ToggleZorNotZ(filename, task.data_heap)
                                     : nullptr;
  CDirEntry de{};
  auto *res = entry ? &de : nullptr;
  bool found = FileFind2(filename, res, flags, false) ||
               FileFind2(alt, res, flags, false);
  if (!found && (flags & FUF_SCAN_PARENTS))
    found = FileFind2(filename, res, flags, true) ||
            FileFind2(alt, res, flags, true);
  if (entry)
    *entry = de;
  Free(filename);
  Free(alt);
  return found;
}
