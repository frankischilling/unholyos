#include "../KernelB.hpp"

extern "C" void PrintErrCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                            const uintptr_t *frame);

void FileNameError(const char *name)
{
  const uint64_t arg=reinterpret_cast<uintptr_t>(name);
  PrintErrCpp("Invalid FileName: \"%s\".\n",1,&arg,nullptr);
}

void FileNotFoundError(const char *name)
{
  const uint64_t arg=reinterpret_cast<uintptr_t>(name);
  PrintErrCpp("File not found: \"%s\".\n",1,&arg,nullptr);
}

extern "C" uint64_t CFileNameToCpp(char *dst, const char *src)
{
  MemSet(dst, 0, CDIR_FILENAME_LEN);
  if (!FileNameChk(src))
    return false;
  MemCpy(dst, src, StrLen(src) + 1);
  return true;
}

static bool Name2DirClus2(const CDrv &dv, const char *path, size_t count,
                          uint64_t &dir, uint64_t &parent,
                          size_t *prefix = nullptr)
{
  if (!ReadableFS(dv))
    return false;
  auto *bd = dv.bd;
  CDiskLock lock(const_cast<CDrv &>(dv));
  if (dv.bd != bd || !ReadableFS(dv))
    return false;
  dir = parent = dv.root_clus;
  for (size_t pos = 0; pos < count;) {
    parent = dir;
    size_t start = pos;
    while (pos < count && path[pos] != '/')
      pos++;
    size_t len = pos - start;
    if (pos < count)
      pos++;
    if (!len)
      continue;
    char name[CDIR_FILENAME_LEN];
    if (len < sizeof(name)) {
      MemCpy(name, path + start, len);
      name[len] = 0;
      CRedSeaDirEntry entry;
      if (FsFileFind(dv, dir, name, entry, FUF_JUST_DIRS)) {
        dir = entry.clus;
        continue;
      }
    }
    if (prefix)
      *prefix = start > 1 ? start - 1 : 1;
    return false;
  }
  return true;
}

size_t Name2DirPrefix(const CDrv &dv, const char *path)
{
  uint64_t dir, parent;
  size_t count = StrLen(path), prefix = 1;
  return Name2DirClus2(dv, path, count, dir, parent, &prefix) ? count : prefix;
}

bool Name2DirClus(const CDrv &dv, const char *path, size_t count,
                   uint64_t &dir)
{
  uint64_t parent;
  return Name2DirClus(dv,path,count,dir,parent);
}

bool Name2DirClus(const CDrv &dv,const char *path,size_t count,
                   uint64_t &dir,uint64_t &parent)
{
  return count && *path == '/' && Name2DirClus2(dv, path, count, dir, parent);
}

bool Name2ParentDirClus(const CDrv &dv, const char *path, size_t count,
                         uint64_t &parent)
{
  uint64_t dir;
  return count && *path == '/' && Name2DirClus2(dv, path, count, dir, parent);
}

static uint64_t Name2DirClusPrint(CDrv *dv, const char *dirname,
                                  bool want_parent)
{
  DrvChkCpp(dv, true);
  uint64_t dir, parent;
  if (dirname &&
      Name2DirClus2(*dv, dirname, StrLen(dirname), dir, parent))
    return want_parent ? parent : dir;
  FileNotFoundError(dirname);
  return 0;
}

extern "C" uint64_t Name2DirClusCpp(CDrv *dv, const char *dirname)
{
  return Name2DirClusPrint(dv, dirname, false);
}

extern "C" uint64_t Name2ParentDirClusCpp(CDrv *dv, const char *dirname)
{
  return Name2DirClusPrint(dv, dirname, true);
}
