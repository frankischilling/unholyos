#include "../KernelB.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

extern "C" void HomeSetCpp(const char *dirname)
{
  auto *abs = DirNameAbs(dirname, *CurrentTask());
  if (!abs)
    return;
  auto *home = StrNew(abs, adam_task->data_heap);
  Free(abs);
  if (home) {
    Free(blkdev.home_dir);
    blkdev.home_dir = home;
  }
}

uint64_t CdChecked(const char *name,uint8_t make_dirs,bool *bad_drive)
{
  if (!name)
    name = "~";
  else if (!*name)
    return true;
  auto &task = *CurrentTask();
  auto *dv = task.cur_dv;
  const char *cwd = task.cur_dir ? task.cur_dir : "/";
  if (name[1] == ':') {
    auto *selected = Let2DrvCpp(*name, false);
    if (!selected) {
      if (bad_drive)
        *bad_drive = true;
      return false;
    }
    if (selected != dv) {
      if (!BlkDevChkCpp(selected->bd, false)) {
        if (bad_drive)
          *bad_drive = true;
        return false;
      }
      // Cd uses Drv when the drive changes, including its failure state.
      if (!DrvCpp(*name))
        return false;
      cwd = "/";
    }
    dv = selected;
    name += 2;
  }
  if (*name == '/' || !*name) {
    cwd = "/";
    if (*name)
      name++;
  }
  auto *input = PathTrim(name, task.data_heap);
  if (!input)
    return false;
  const char *home = blkdev.home_dir ? blkdev.home_dir + 2 : HOME_DIR;
  size_t len = StrLen(cwd), home_len = StrLen(home);
  auto *dir = reinterpret_cast<char *>(
      MAlloc(len + home_len + StrLen(input) + 2, task.data_heap));
  if (!dir) {
    Free(input);
    return false;
  }
  MemCpy(dir, cwd, len + 1);
  bool res = true;
  for (char *part = input; *part && res;) {
    char *end = part;
    while (*end && *end != '/')
      end++;
    size_t size = end - part;
    if (*end)
      *end++ = 0;
    if (!size) {
      len = 1;
      dir[1] = 0;
    } else if (size == 2 && part[0] == '.' && part[1] == '.') {
      while (len > 1 && dir[len - 1] != '/')
        len--;
      if (len > 1)
        len--;
      dir[len] = 0;
    } else if (size == 1 && *part == '~') {
      auto *selected = Let2DrvCpp('~', false);
      if (selected) {
        if (selected != dv) {
          if (!BlkDevChkCpp(selected->bd, false)) {
            if (bad_drive)
              *bad_drive = true;
            Free(dir);
            Free(input);
            return false;
          }
          if (!DrvCpp('~')) {
            Free(dir);
            Free(input);
            return false;
          }
        }
        dv = selected;
        len = home_len;
        MemCpy(dir, home, len + 1);
      } else {
        if (bad_drive)
          *bad_drive = true;
        res = false;
      }
    } else if (size != 1 || *part != '.') {
      size_t pos = len;
      if (pos > 1)
        dir[pos++] = '/';
      MemCpy(dir + pos, part, size + 1);
      bool exists = dv && FsIsDir(*dv, dir);
      if (!exists) {
        if (dv && dv->fs_type!=FSt_ISO9660 && !FileNameChk(part))
          FileNameError(part);
        FileNotFoundError(part);
      }
      if (!exists && dv && make_dirs) {
        uint64_t arg = reinterpret_cast<uintptr_t>(part);
        if (!FileNameChk(part))
          FileNameError(part);
        else {
          PrintCpp("Make Directory:%s\n", 1, &arg);
          if (WritableFS(*dv))
            exists = FsMkDir(*dv, dir);
        }
      }
      if (exists) {
        len = pos + size;
      } else {
        dir[len] = 0;
        res = false;
      }
    }
    part = end;
  }
  Free(input);
  if (auto *path = StrNew(dir, task.data_heap)) {
    Free(dir);
    dir = path;
  }
  Free(task.cur_dir);
  task.cur_dir = dir;
  task.cur_dv = dv;
  return res;
}

extern "C" uint64_t CdCpp(const char *name,uint8_t make_dirs)
{
  return CdChecked(name,make_dirs,nullptr);
}

extern "C" uint64_t CdGuestCpp(const char *name,uint8_t make_dirs)
{
  bool bad_drive=false;
  auto res=CdChecked(name,make_dirs,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}

uint64_t IsDirChecked(const char *name,bool *bad_drive)
{
  if (!name)
    return false;
  const bool old_silent=SilentCpp(true);
  auto *context = DirContextNewChecked(name,false,false,true,bad_drive);
  bool res = context != nullptr;
  DirContextDelCpp(context, true);
  if (!bad_drive || !*bad_drive)
    SilentCpp(old_silent);
  return res;
}

extern "C" uint64_t IsDirCpp(const char *name)
{
  return IsDirChecked(name,nullptr);
}

extern "C" uint64_t IsDirGuestCpp(const char *name)
{
  bool bad_drive=false;
  auto res=IsDirChecked(name,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}

static int64_t DirChecked(const char *mask,uint8_t full,bool *bad_drive)
{
  auto *entries = FilesFindChecked(mask,0,bad_drive);
  if (bad_drive && *bad_drive)
    return 0;
  auto *cwd = DirCurCpp(nullptr, nullptr);
  if (!cwd) {
    PutS("Invalid Drive\n");
    DirTreeDelCpp(entries);
    return 0;
  }
  Free(cwd);
  if (!entries) {
    PutS("No matching entries\n");
    return 0;
  }

  uint64_t size = 0xFFFF, clus = 0xFFFF;
  for (auto *entry = entries; entry; entry = entry->next) {
    if (entry->size > int64_t(size))
      size = entry->size;
    if (entry->clus > int64_t(clus))
      clus = entry->clus;
  }
  size = (63 - __builtin_clzll(size)) / 4 + 1;
  clus = (63 - __builtin_clzll(clus)) / 4 + 1;
  auto *name = entries->full_name;
  auto *slash = name + 2;
  for (auto *p = slash; *p; p++)
    if (*p == '/')
      slash = p;
  auto *end = slash == name + 2 ? slash + 1 : slash;
  char saved = *end;
  *end = 0;
  const uint64_t dir_args[]{reinterpret_cast<uintptr_t>(name)};
  PrintCpp(IsRawCpp() ? " of %s\n"
                      : "$MA,T=\"Directory\",LM=\"PopUpCd;Dir;\n\"$ of %s\n",
           1, dir_args);
  *end = saved;
  const uint64_t heading[]{size, reinterpret_cast<uintptr_t>("SIZE"), clus,
                           reinterpret_cast<uintptr_t>("BLK")};
  PrintCpp(full ? "__DATE__ __TIME__ %*ts %*ts\n" : "DATE_ TIME_ %*ts\n",
           full ? 4 : 2, heading);
  int64_t count = 0;
  while (entries) {
    auto *entry = entries;
    entries = entry->next;
    if (full) {
      uint64_t datetime;
      MemCpy(&datetime, &entry->datetime, sizeof(datetime));
      const uint64_t args[]{datetime, datetime,
                            size,     uint64_t(entry->size),
                            clus,     uint64_t(entry->clus)};
      PrintCpp("%D %T %0*tX %0*tX ", 6, args);
    } else {
      CDateStruct ds;
      Date2Struct(ds, DateFromBits(DateBits(entry->datetime) +
                                   DateBits(local_time_offset)));
      const uint64_t args[]{ds.mon, ds.day_of_mon, ds.hour,
                            ds.min, size,          uint64_t(entry->size)};
      PrintCpp("%02d/%02d %02d:%02d %0*tX ", 6, args);
    }
    if (entry->attr & RS_ATTR_DIR)
      PutDirLinkCpp(entry->name, entry->full_name);
    else
      PutFileLinkCpp(entry->name, entry->full_name, 0, false);
    PutS("\n");
    DirEntryDelCpp(entry);
    count++;
  }
  return count;
}

extern "C" int64_t DirCpp(const char *mask,uint8_t full)
{
  return DirChecked(mask,full,nullptr);
}

extern "C" int64_t DirGuestCpp(const char *mask,uint8_t full)
{
  bool bad_drive=false;
  auto res=DirChecked(mask,full,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}

static uint64_t DirMkChecked(const char *filename,int64_t entry_cnt,bool *bad_drive)
{
  if (!filename || FileFindCpp(filename, nullptr, FUF_JUST_DIRS))
    return false;
  bool res = false;
  if (auto *dirc = DirContextNewChecked(filename,false,false,false,bad_drive)) {
    if (*dirc->mask) {
      if (!FileNameChk(dirc->mask))
        FileNameError(dirc->mask);
      else {
        uint64_t arg = reinterpret_cast<uintptr_t>(filename);
        PrintCpp("Make Directory:%s\n", 1, &arg);
        auto *name = PathTrim(dirc->mask, CurrentTask()->data_heap);
        auto *path = name ? DirEntryFullName(CurrentTask()->cur_dir, name)
                          : nullptr;
        if (path && WritableFS(*dirc->dv))
          res = FsMkDir(*dirc->dv, path, entry_cnt);
        Free(path);
        Free(name);
      }
    }
    DirContextDelCpp(dirc, true);
  }
  return res;
}

extern "C" uint64_t DirMkCpp(const char *filename,int64_t entry_cnt)
{
  return DirMkChecked(filename,entry_cnt,nullptr);
}

extern "C" uint64_t DirMkGuestCpp(const char *filename,int64_t entry_cnt)
{
  bool bad_drive=false;
  auto res=DirMkChecked(filename,entry_cnt,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}
