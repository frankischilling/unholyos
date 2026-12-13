#include "../Kernel/KernelB.hpp"
#include "../Adam/DolDoc/DocGr.hpp"
#include "../Adam/Ctrls/CtrlsBttn.hpp"
#include "../Adam/Ctrls/CtrlsSlider.hpp"
#include "../Adam/God/GodBible.hpp"
#include "../Adam/God/GodSong.hpp"
#include "../Adam/Gr/Gr.hpp"
#include "../Adam/Gr/GrExt.hpp"
#include "../Adam/Menu.hpp"
#include "../Adam/Opt/Utils/FileBMP.hpp"
#include "../Adam/Opt/Utils/Profiler.hpp"
#include "../Adam/Snd/MakeSnd.hpp"
#include "CompilerA.hpp"
#include "CompilerB.hpp"
#include "RuntimeHeaders.hpp"

static bool CmpProgressData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CProgress", sizeof(CProgress));
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *f64 = FindType("F64", table);
  auto *u8 = FindType("U8", table);
  auto *progress =
      reinterpret_cast<CProgress *>(CmpSysExport("sys_progresses"));
  if (!cls || !i64 || !f64 || !u8 || !progress)
    return false;
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
  } members[]{
      {"val", i64, offsetof(CProgress, val)},
      {"max", i64, offsetof(CProgress, max)},
      {"t0", f64, offsetof(CProgress, t0)},
      {"tf", f64, offsetof(CProgress, tf)},
      {"desc", u8, offsetof(CProgress, desc)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry =
        name ? MemberAdd(*cls, name, *member.type, member.offset) : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.type == u8) {
      auto *axis =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = PROGRESS_DESC_LEN;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = PROGRESS_DESC_LEN;
      entry->size = PROGRESS_DESC_LEN;
    }
  }
  const char *names[PROGRESS_BARS_NUM][5]{
      {"progress1", "progress1_max", "progress1_t0", "progress1_tf",
       "progress1_desc"},
      {"progress2", "progress2_max", "progress2_t0", "progress2_tf",
       "progress2_desc"},
      {"progress3", "progress3_max", "progress3_t0", "progress3_tf",
       "progress3_desc"},
      {"progress4", "progress4_max", "progress4_t0", "progress4_tf",
       "progress4_desc"},
  };
  for (int64_t i = 0; i < PROGRESS_BARS_NUM; i++) {
    auto &p = progress[i];
    const auto &name = names[i];
    if (!CmpKernelGlobal(table, name[0], i64, &p.val) ||
        !CmpKernelGlobal(table, name[1], i64, &p.max) ||
        !CmpKernelGlobal(table, name[2], f64, &p.t0) ||
        !CmpKernelGlobal(table, name[3], f64, &p.tf) ||
        !CmpKernelGlobal(table, name[4], u8, p.desc, PROGRESS_DESC_LEN))
      return false;
  }
  return CmpKernelGlobal(table, "sys_progresses", cls, progress,
                         PROGRESS_BARS_NUM);
}

static bool CmpTransformFormData(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CTransformForm",sizeof(CTransformForm));
  auto *f64=FindType("F64",table);
  if (!cls || !f64)
    return false;
  auto *heap=CurrentTask()->data_heap;
  const struct
  {
    const char *name;
    size_t offset;
    const char *format;
  } fields[]{
    {"x_scale",offsetof(CTransformForm,x_scale),"$DA-TRM,A=\"X Scale :%12.6f\"$\n"},
    {"y_scale",offsetof(CTransformForm,y_scale),"$DA-TRM,A=\"Y Scale :%12.6f\"$\n"},
    {"z_scale",offsetof(CTransformForm,z_scale),"$DA-TRM,A=\"Z Scale :%12.6f\"$\n"},
    {"\xE9_z",offsetof(CTransformForm,theta_z),
      "\nAngles are in degrees\n$DA-TRM,A=\"Z-Axis  :%12.6f\"$\n"},
    {"\xE9_y",offsetof(CTransformForm,theta_y),"$DA-TRM,A=\"Y-Axis  :%12.6f\"$\n"},
    {"\xE9_x",offsetof(CTransformForm,theta_x),"$DA-TRM,A=\"X-Axis  :%12.6f\"$\n"},
    {"x_offset",offsetof(CTransformForm,x_offset),"\n$DA-TRM,A=\"X Offset:%12.6f\"$\n"},
    {"y_offset",offsetof(CTransformForm,y_offset),"$DA-TRM,A=\"Y Offset:%12.6f\"$\n"},
    {"z_offset",offsetof(CTransformForm,z_offset),"$DA-TRM,A=\"Z Offset:%12.6f\"$\n"},
  };
  for (const auto &field:fields) {
    auto *name=StrNew(field.name,heap);
    auto *member=name ? MemberAdd(*cls,name,*f64,field.offset) : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    if (!CmpMemberFormat(*member,field.format,heap))
      return false;
  }
  return true;
}

static bool CmpInsRegData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CInsReg", sizeof(CInsReg));
  if (!cls)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
    const char *format;
    unsigned count;
  } fields[]{
      {"registered", FindType("Bool", table), offsetof(CInsReg, registered), nullptr, 0},
      {"host_os", i64, offsetof(CInsReg, host_os),
       "$PURPLE$Install Registration$FG$\n\nHost OS:$LS,D=\"ST_HOST_OSES\"$\n", 0},
      {"host_vm", i64, offsetof(CInsReg, host_vm),
       "Host VM:$LS,D=\"ST_HOST_VMS\"$\n", 0},
      {"initials", u8, offsetof(CInsReg, initials),
       "$DA-P,A=\"Your Initials:%s\"$\n", sizeof(CInsReg::initials)},
      {"machine_num", i64, offsetof(CInsReg, machine_num),
       "$DA-TRM,A=\"This Machine Num (Choose Any):%d\"$\n", 0},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    auto *member = name ? MemberAdd(*cls, name, *field.type, field.offset) : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    if (field.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = field.count;
      axis->total_cnt = 1;
      member->dim.next = axis;
      member->dim.total_cnt = field.count;
      member->size = field.count * field.type->size;
    }
    if (field.format && !CmpMemberFormat(*member, field.format, heap))
      return false;
  }
  return CmpKernelGlobal(table, "ins_reg", cls,
                         reinterpret_cast<void *>(CmpSysExport("ins_reg")));
}

static bool CmpACData(CHashTable *table, CHashClass *task)
{
  auto *word = CmpKernelClass(table, "CHashAC", sizeof(CHashAC));
  auto *state = CmpKernelClass(table, "CAutoCompleteGlbls", sizeof(CAutoCompleteGlbls));
  auto *dict = CmpKernelClass(table, "CAutoCompleteDictGlbls",
                              sizeof(CAutoCompleteDictGlbls));
  auto *hash = FindType("CHash", table);
  auto *ht = FindType("CHashTable", table);
  if (!word || !state || !dict || !hash || !ht)
    return false;
  word->base_class = hash;
  auto *heap = CurrentTask()->data_heap;
  auto *i32 = FindType("I32", table), *u32 = FindType("U32", table);
  auto *i64 = FindType("I64", table), *ptr = FindType("U8", table) + 1;
  auto *boolean = FindType("Bool", table);
  const struct {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
    int64_t count = 0;
  } members[]{
      {"num", word, i32, offsetof(CHashAC, num)},
      {"hits", word, u32, offsetof(CHashAC, hits)},
      {"num_words", state, i64, offsetof(CAutoCompleteGlbls, num_words)},
      {"hash_table", state, ht + 1, offsetof(CAutoCompleteGlbls, hash_table)},
      {"cur_word", state, ptr, offsetof(CAutoCompleteGlbls, cur_word)},
      {"flags", state, i64, offsetof(CAutoCompleteGlbls, flags)},
      {"task", state, task + 1, offsetof(CAutoCompleteGlbls, task)},
      {"partial_len", state, i64, offsetof(CAutoCompleteGlbls, partial_len)},
      {"num_fillins", state, i64, offsetof(CAutoCompleteGlbls, num_fillins)},
      {"fillin_hits", state, i64, offsetof(CAutoCompleteGlbls, fillin_hits), AC_FILLINS_NUM + 1},
      {"fillin_matches", state, word + 1, offsetof(CAutoCompleteGlbls, fillin_matches), AC_FILLINS_NUM + 1},
      {"word_lst", dict, ptr, offsetof(CAutoCompleteDictGlbls, word_lst)},
      {"word_lst_size", dict, i64, offsetof(CAutoCompleteDictGlbls, word_lst_size)},
      {"num_words", dict, i64, offsetof(CAutoCompleteDictGlbls, num_words)},
      {"num_fillins", dict, i64, offsetof(CAutoCompleteDictGlbls, num_fillins)},
      {"fillins", dict, ptr, offsetof(CAutoCompleteDictGlbls, fillins), ACD_FILLINS_NUM},
      {"has_words", dict, boolean, offsetof(CAutoCompleteDictGlbls, has_words)},
      {"has_defs", dict, boolean, offsetof(CAutoCompleteDictGlbls, has_defs)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry = name ? MemberAdd(*member.record, name, *member.type, member.offset) : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = member.count;
      entry->size = member.type->size * member.count;
    }
  }
  return CmpKernelGlobal(table, "ac", state,
                         reinterpret_cast<void *>(CmpSysExport("ac"))) &&
         CmpKernelGlobal(table, "acd", dict,
                         reinterpret_cast<void *>(CmpSysExport("acd")));
}

static bool CmpTextData(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CTextGlbls",sizeof(CTextGlbls));
  if (!cls)
    return false;
  auto *heap=CurrentTask()->data_heap;
  auto *i64=FindType("I64",table);
  auto *u8=FindType("U8",table);
  auto *u64=FindType("U64",table);
  const struct {
    const char *name;
    CHashClass *type;
    size_t offset;
    size_t count=0;
  } members[]{
    {"raw_col",i64,offsetof(CTextGlbls,raw_col)},
    {"raw_flags",i64,offsetof(CTextGlbls,raw_flags)},
    {"raw_scrn_image",u8+1,offsetof(CTextGlbls,raw_scrn_image)},
    {"rows",i64,offsetof(CTextGlbls,rows)},
    {"cols",i64,offsetof(CTextGlbls,cols)},
    {"font",u64+1,offsetof(CTextGlbls,font)},
    {"aux_font",u64+1,offsetof(CTextGlbls,aux_font)},
    {"vga_alias",u8+1,offsetof(CTextGlbls,vga_alias)},
    {"vga_text_alias",u8+1,offsetof(CTextGlbls,vga_text_alias)},
    {"border_chars",u8,offsetof(CTextGlbls,border_chars),16},
  };
  for (const auto &member:members) {
    auto *name=StrNew(member.name,heap);
    auto *entry=name ? MemberAdd(*cls,name,*member.type,member.offset) : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis=reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim),heap));
      if (!axis)
        return false;
      axis->cnt=member.count;
      axis->total_cnt=1;
      entry->dim.next=axis;
      entry->dim.total_cnt=member.count;
      entry->size=member.count*member.type->size;
    }
  }
  return CmpKernelGlobal(table,"text",cls,&text);
}

static bool CmpMouseData(CHashTable *table)
{
  auto *i_pt = CmpKernelClass(table, "CD3I64", sizeof(CD3I64));
  auto *f_pt = CmpKernelClass(table, "CD3", sizeof(CD3));
  auto *state = CmpKernelClass(table, "CMsStateGlbls", sizeof(CMsStateGlbls));
  auto *last = reinterpret_cast<CMsStateGlbls *>(CmpSysExport("ms_last"));
  auto *old = reinterpret_cast<CMsStateGlbls *>(CmpSysExport("old_ms"));
  auto *hard_last =
      reinterpret_cast<CMsHardStateGlbls *>(CmpSysExport("ms_hard_last"));
  auto *hard = CmpKernelClass(table, "CMsHardStateGlbls", sizeof(CMsHardStateGlbls));
  auto *grid = CmpKernelClass(table, "CGridGlbls", sizeof(CGridGlbls));
  if (!i_pt || !f_pt || !state || !last || !old || !hard || !hard_last || !grid)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *f64 = FindType("F64", table);
  auto *boolean = FindType("Bool", table);
  const struct {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
    const char *format = nullptr;
    unsigned count = 0;
  } members[]{
      {"x", i_pt, i64, offsetof(CD3I64, x)},
      {"y", i_pt, i64, offsetof(CD3I64, y)},
      {"z", i_pt, i64, offsetof(CD3I64, z)},
      {"x", f_pt, f64, offsetof(CD3, x)},
      {"y", f_pt, f64, offsetof(CD3, y)},
      {"z", f_pt, f64, offsetof(CD3, z)},
      {"pos", state, i_pt, offsetof(CMsStateGlbls, pos)},
      {"pos_text", state, i_pt, offsetof(CMsStateGlbls, pos_text)},
      {"presnap", state, i_pt, offsetof(CMsStateGlbls, presnap)},
      {"offset", state, i_pt, offsetof(CMsStateGlbls, offset)},
      {"scale", state, f_pt, offsetof(CMsStateGlbls, scale)},
      {"speed", state, f64, offsetof(CMsStateGlbls, speed)},
      {"timestamp", state, i64, offsetof(CMsStateGlbls, timestamp)},
      {"dbl_time", state, f64, offsetof(CMsStateGlbls, dbl_time)},
      {"left_dbl_time", state, f64, offsetof(CMsStateGlbls, left_dbl_time)},
      {"right_dbl_time", state, f64, offsetof(CMsStateGlbls, right_dbl_time)},
      {"lb", state, boolean, offsetof(CMsStateGlbls, lb)},
      {"rb", state, boolean, offsetof(CMsStateGlbls, rb)},
      {"show", state, boolean, offsetof(CMsStateGlbls, show)},
      {"has_wheel", state, boolean, offsetof(CMsStateGlbls, has_wheel)},
      {"left_dbl", state, boolean, offsetof(CMsStateGlbls, left_dbl)},
      {"left_down_sent", state, boolean, offsetof(CMsStateGlbls, left_down_sent)},
      {"right_dbl", state, boolean, offsetof(CMsStateGlbls, right_dbl)},
      {"right_down_sent", state, boolean, offsetof(CMsStateGlbls, right_down_sent)},
      {"pos", hard, i_pt, offsetof(CMsHardStateGlbls, pos)},
      {"prescale", hard, i_pt, offsetof(CMsHardStateGlbls, prescale)},
      {"scale", hard, f_pt, offsetof(CMsHardStateGlbls, scale)},
      {"speed", hard, f64, offsetof(CMsHardStateGlbls, speed)},
      {"timestamp", hard, i64, offsetof(CMsHardStateGlbls, timestamp)},
      {"install_attempts", hard, i64, offsetof(CMsHardStateGlbls, install_attempts)},
      {"pkt_size", hard, i64, offsetof(CMsHardStateGlbls, pkt_size)},
      {"fifo", hard, FindType("CFifoU8", table) + 1, offsetof(CMsHardStateGlbls, fifo)},
      {"fifo2", hard, FindType("CFifoU8", table) + 1, offsetof(CMsHardStateGlbls, fifo2)},
      {"bttns", hard, boolean, offsetof(CMsHardStateGlbls, bttns),
       nullptr, sizeof(CMsHardStateGlbls::bttns)},
      {"has_wheel", hard, boolean, offsetof(CMsHardStateGlbls, has_wheel)},
      {"has_ext_bttns", hard, boolean, offsetof(CMsHardStateGlbls, has_ext_bttns)},
      {"evt", hard, boolean, offsetof(CMsHardStateGlbls, evt)},
      {"installed", hard, boolean, offsetof(CMsHardStateGlbls, installed)},
      {"install_in_progress", hard, boolean, offsetof(CMsHardStateGlbls, install_in_progress)},
      {"irqs_working", hard, boolean, offsetof(CMsHardStateGlbls, irqs_working)},
      {"snap", grid, boolean, offsetof(CGridGlbls, snap), "$CB,\"Snap Grid\"$\n"},
      {"show", grid, boolean, offsetof(CGridGlbls, show), "$CB,\"Show Grid\"$\n"},
      {"coord", grid, boolean, offsetof(CGridGlbls, coord), "$CB,\"Show Coordinates\"$\n"},
      {"pad", grid, FindType("U8", table), offsetof(CGridGlbls, pad),
       nullptr, sizeof(CGridGlbls::pad)},
      {"x", grid, f64, offsetof(CGridGlbls, x), "$DA-TRM,A=\"X Spacing:%6.3f\"$\n"},
      {"y", grid, f64, offsetof(CGridGlbls, y), "$DA-TRM,A=\"Y Spacing:%6.3f\"$\n"},
      {"z", grid, f64, offsetof(CGridGlbls, z), "$DA-TRM,A=\"Z Spacing:%6.3f\"$\n"},
      {"x_offset", grid, f64, offsetof(CGridGlbls, x_offset), "$DA-TRM,A=\"X Offset :%6.3f\"$\n"},
      {"y_offset", grid, f64, offsetof(CGridGlbls, y_offset), "$DA-TRM,A=\"Y Offset :%6.3f\"$\n"},
      {"z_offset", grid, f64, offsetof(CGridGlbls, z_offset), "$DA-TRM,A=\"Z Offset :%6.3f\"$\n"},
      {"x_speed", grid, f64, offsetof(CGridGlbls, x_speed), "$DA-TRM,A=\"X Speed  :%6.3f\"$\n"},
      {"y_speed", grid, f64, offsetof(CGridGlbls, y_speed), "$DA-TRM,A=\"Y Speed  :%6.3f\"$\n"},
      {"z_speed", grid, f64, offsetof(CGridGlbls, z_speed), "$DA-TRM,A=\"Z Speed  :%6.3f\"$\n"},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry = name ? MemberAdd(*member.record, name, *member.type, member.offset)
                       : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = entry->size = member.count;
    }
    if (member.format && !CmpMemberFormat(*entry, member.format, heap))
      return false;
  }
  return CmpKernelGlobal(table, "ms", state, &ms) &&
         CmpKernelGlobal(table, "ms_last", state, last, 0, nullptr, nullptr,
                         false) &&
         CmpKernelGlobal(table, "old_ms", state, old, 0, nullptr, nullptr,
                         false) &&
         CmpKernelGlobal(table, "ms_hard", hard, &ms_hard) &&
         CmpKernelGlobal(table, "ms_hard_last", hard, hard_last, 0, nullptr,
                         nullptr, false) &&
         CmpKernelGlobal(table, "ms_grid", grid, &ms_grid);
}

static bool CmpPaletteClass(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CBGR48", sizeof(CBGR48));
  if (!cls)
    return false;
  cls->fwd_class = FindType("I64i", table);
  auto *heap = CurrentTask()->data_heap;
  auto *u16 = FindType("U16", table);
  constexpr struct
  {
    const char *name;
    size_t offset;
  } members[]{
      {"b", offsetof(CBGR48, b)},
      {"g", offsetof(CBGR48, g)},
      {"r", offsetof(CBGR48, r)},
      {"pad", offsetof(CBGR48, pad)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    if (!name || !MemberAdd(*cls, name, *u16, member.offset)) {
      Free(name);
      return false;
    }
  }
  return true;
}

static bool CmpBMPRecords(CHashTable *table)
{
  auto *bgr = CmpKernelClass(table, "CBGR24", sizeof(CBGR24));
  auto *bmp = CmpKernelClass(table, "CFileBMP", sizeof(CFileBMP));
  if (!bgr || !bmp)
    return false;
  bgr->fwd_class = FindType("U32i", table);
  auto *u8 = FindType("U8", table), *u16 = FindType("U16", table),
       *u32 = FindType("U32", table), *u0 = FindType("U0", table);
  auto *heap = CurrentTask()->data_heap;
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
  } fields[]{
      {"b", bgr, u8, offsetof(CBGR24, b)},
      {"g", bgr, u8, offsetof(CBGR24, g)},
      {"r", bgr, u8, offsetof(CBGR24, r)},
      {"pad", bgr, u8, offsetof(CBGR24, pad)},
      {"type", bmp, u16, offsetof(CFileBMP, type)},
      {"file_size", bmp, u32, offsetof(CFileBMP, file_size)},
      {"reserved", bmp, u32, offsetof(CFileBMP, reserved)},
      {"data_offset", bmp, u32, offsetof(CFileBMP, data_offset)},
      {"header_size", bmp, u32, offsetof(CFileBMP, header_size)},
      {"width", bmp, u32, offsetof(CFileBMP, width)},
      {"height", bmp, u32, offsetof(CFileBMP, height)},
      {"planes", bmp, u16, offsetof(CFileBMP, planes)},
      {"bit_cnt", bmp, u16, offsetof(CFileBMP, bit_cnt)},
      {"compression", bmp, u32, offsetof(CFileBMP, compression)},
      {"image_size", bmp, u32, offsetof(CFileBMP, image_size)},
      {"x_pixs_per_meter", bmp, u32, offsetof(CFileBMP, x_pixs_per_meter)},
      {"y_pixs_per_meter", bmp, u32, offsetof(CFileBMP, y_pixs_per_meter)},
      {"colors_used", bmp, u32, offsetof(CFileBMP, colors_used)},
      {"important_colors", bmp, u32, offsetof(CFileBMP, important_colors)},
      {"end", bmp, u0, offsetof(CFileBMP, palette)},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    if (!name || !MemberAdd(*field.record, name, *field.type, field.offset)) {
      Free(name);
      return false;
    }
  }
  auto *name = StrNew("palette", heap);
  auto *palette =
      name ? MemberAdd(*bmp, name, *bgr, offsetof(CFileBMP, palette)) : nullptr;
  if (!palette) {
    Free(name);
    return false;
  }
  auto *dim = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
  if (!dim)
    return false;
  dim->cnt = BMP_COLORS_NUM;
  dim->total_cnt = 1;
  palette->dim = {dim, 1, BMP_COLORS_NUM};
  palette->size = sizeof(CFileBMP::palette);
  auto *paint = reinterpret_cast<void *>(CmpSysExport("ms_paint_palette"));
  return paint && CmpKernelGlobal(table, "ms_paint_palette", u8, paint,
                                  BMP_COLORS_NUM, nullptr, nullptr, false);
}

static bool CmpSpriteData(CHashTable *table)
{
  auto *tri = CmpKernelClass(table, "CMeshTri", sizeof(CMeshTri));
  auto *base = CmpKernelClass(table, "CSpriteBase", sizeof(CSpriteBase));
  auto *color = CmpKernelClass(table, "CSpriteColor", sizeof(CSpriteColor));
  auto *dither = CmpKernelClass(table, "CSpriteDitherColor", sizeof(CSpriteDitherColor));
  auto *thick = CmpKernelClass(table, "CSpriteT", sizeof(CSpriteT));
  auto *pt = CmpKernelClass(table, "CSpritePt", sizeof(CSpritePt));
  auto *rad = CmpKernelClass(table, "CSpritePtRad", sizeof(CSpritePtRad));
  auto *pp = CmpKernelClass(table, "CSpritePtPt", sizeof(CSpritePtPt));
  auto *ppa = CmpKernelClass(table, "CSpritePtPtAng", sizeof(CSpritePtPtAng));
  auto *pwh = CmpKernelClass(table, "CSpritePtWH", sizeof(CSpritePtWH));
  auto *pwhu = CmpKernelClass(table, "CSpritePtWHU8s", sizeof(CSpritePtWHU8s));
  auto *pwha = CmpKernelClass(table, "CSpritePtWHAng", sizeof(CSpritePtWHAng));
  auto *pwhas =
      CmpKernelClass(table, "CSpritePtWHAngSides", sizeof(CSpritePtWHAngSides));
  auto *nu = CmpKernelClass(table, "CSpriteNumU8s", sizeof(CSpriteNumU8s));
  auto *npu = CmpKernelClass(table, "CSpriteNumPtU8s", sizeof(CSpriteNumPtU8s));
  auto *pt_str = CmpKernelClass(table, "CSpritePtStr", sizeof(CSpritePtStr));
  auto *mesh = CmpKernelClass(table, "CSpriteMeshU8s", sizeof(CSpriteMeshU8s));
  auto *shift =
      CmpKernelClass(table, "CSpritePtMeshU8s", sizeof(CSpritePtMeshU8s));
  auto *sprite = CmpKernelClass(table, "CSprite", sizeof(CSprite));
  auto *i32 = FindType("I32", table), *u8 = FindType("U8", table);
  auto *u0 = FindType("U0", table), *u16 = FindType("U16", table);
  auto *f64 = FindType("F64", table);
  auto *heap = CurrentTask()->data_heap;
  if (!tri || !base || !color || !dither || !thick || !pt || !rad || !pp ||
      !ppa || !pwh || !pwhu || !pwha || !pwhas || !nu || !npu || !pt_str ||
      !mesh || !shift || !sprite)
    return false;
  color->base_class = dither->base_class = thick->base_class = base;
  nu->base_class = npu->base_class = base;
  mesh->base_class = base;
  shift->base_class = base;
  pt->base_class = base;
  rad->base_class = pp->base_class = pwh->base_class = pt;
  ppa->base_class = pp;
  pwhu->base_class = pwha->base_class = pwh;
  pwhas->base_class = pwha;
  pt_str->base_class = pt;
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
    int64_t count = -1;
  } members[]{
      {"color", tri, i32, offsetof(CMeshTri, color)},
      {"nums", tri, i32, offsetof(CMeshTri, nums), 3},
      {"type", base, u8, offsetof(CSpriteBase, type)},
      {"color", color, u8, offsetof(CSpriteColor, color)},
      {"dither_color", dither, u16, offsetof(CSpriteDitherColor, dither_color)},
      {"thick", thick, i32, offsetof(CSpriteT, thick)},
      {"x1", pt, i32, offsetof(CSpritePt, x1)},
      {"y1", pt, i32, offsetof(CSpritePt, y1)},
      {"radius", rad, i32, offsetof(CSpritePtRad, radius)},
      {"x2", pp, i32, offsetof(CSpritePtPt, x2)},
      {"y2", pp, i32, offsetof(CSpritePtPt, y2)},
      {"angle", ppa, f64, offsetof(CSpritePtPtAng, angle)},
      {"width", pwh, i32, offsetof(CSpritePtWH, width)},
      {"height", pwh, i32, offsetof(CSpritePtWH, height)},
      {"u", pwhu, u8, sizeof(CSpritePtWHU8s), 0},
      {"angle", pwha, f64, offsetof(CSpritePtWHAng, angle)},
      {"sides", pwhas, i32, offsetof(CSpritePtWHAngSides, sides)},
      {"num", nu, i32, offsetof(CSpriteNumU8s, num)},
      {"u", nu, u8, sizeof(CSpriteNumU8s), 0},
      {"num", npu, i32, offsetof(CSpriteNumPtU8s, num)},
      {"x", npu, i32, offsetof(CSpriteNumPtU8s, x)},
      {"y", npu, i32, offsetof(CSpriteNumPtU8s, y)},
      {"u", npu, u8, sizeof(CSpriteNumPtU8s), 0},
      {"st", pt_str, u8, sizeof(CSpritePtStr), 0},
      {"vertex_cnt", mesh, i32, offsetof(CSpriteMeshU8s, vertex_cnt)},
      {"tri_cnt", mesh, i32, offsetof(CSpriteMeshU8s, tri_cnt)},
      {"u", mesh, u8, sizeof(CSpriteMeshU8s), 0},
      {"x", shift, i32, offsetof(CSpritePtMeshU8s, x)},
      {"y", shift, i32, offsetof(CSpritePtMeshU8s, y)},
      {"z", shift, i32, offsetof(CSpritePtMeshU8s, z)},
      {"vertex_cnt", shift, i32, offsetof(CSpritePtMeshU8s, vertex_cnt)},
      {"tri_cnt", shift, i32, offsetof(CSpritePtMeshU8s, tri_cnt)},
      {"u", shift, u8, sizeof(CSpritePtMeshU8s), 0},
      {"next", sprite, sprite + 1, offsetof(CSprite, next)},
      {"last", sprite, sprite + 1, offsetof(CSprite, last)},
      {"start", sprite, u0, offsetof(CSprite, type)},
      {"type", sprite, u8, offsetof(CSprite, type)},
      {"b", sprite, base, offsetof(CSprite, b)},
      {"c", sprite, color, offsetof(CSprite, c)},
      {"d", sprite, dither, offsetof(CSprite, d)},
      {"t", sprite, thick, offsetof(CSprite, t)},
      {"p", sprite, pt, offsetof(CSprite, p)},
      {"pp", sprite, pp, offsetof(CSprite, pp)},
      {"ppa", sprite, ppa, offsetof(CSprite, ppa)},
      {"pr", sprite, rad, offsetof(CSprite, pr)},
      {"pwhu", sprite, pwhu, offsetof(CSprite, pwhu)},
      {"pwha", sprite, pwha, offsetof(CSprite, pwha)},
      {"pwhas", sprite, pwhas, offsetof(CSprite, pwhas)},
      {"nu", sprite, nu, offsetof(CSprite, nu)},
      {"npu", sprite, npu, offsetof(CSprite, npu)},
      {"mu", sprite, mesh, offsetof(CSprite, mu)},
      {"pmu", sprite, shift, offsetof(CSprite, pmu)},
      {"ps", sprite, pt_str, offsetof(CSprite, ps)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry =
        name ? MemberAdd(*member.record, name, *member.type, member.offset)
             : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count >= 0) {
      auto *dim =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!dim)
        return false;
      dim->cnt = member.count;
      dim->total_cnt = 1;
      entry->dim.next = dim;
      entry->dim.total_cnt = member.count;
      entry->size = member.type->size * member.count;
    }
  }
  auto *sizes =
      reinterpret_cast<void *>(CmpSysExport("sprite_elem_base_sizes"));
  return sizes && CmpKernelGlobal(table, "sprite_elem_base_sizes",
                                  FindType("I64", table), sizes, SPT_TYPES_NUM);
}

static bool CmpDCData(CHashTable *table)
{
  auto *color16 = CmpKernelClass(table, "CColorROPU16", sizeof(CColorROPU16));
  auto *color32 = CmpKernelClass(table, "CColorROPU32", sizeof(CColorROPU32));
  auto *p = CmpKernelClass(table, "CD3I32", sizeof(CD3I32));
  auto *p2 = CmpKernelClass(table, "CD2I32", sizeof(CD2I32));
  auto *point_queue = CmpKernelClass(table, "CQueD3I32", sizeof(CQueD3I32));
  auto *sym = CmpKernelClass(table, "CGrSym", sizeof(CGrSym));
  auto *dc = CmpKernelClass(table, "CDC", sizeof(CDC));
  if (!color16 || !color32 || !p || !p2 || !point_queue || !sym || !dc)
    return false;
  color16->fwd_class = FindType("U16i", table);
  color32->fwd_class = FindType("U32i", table);
  auto *heap = CurrentTask()->data_heap;
  auto *u0 = FindType("U0", table);
  auto *u8 = FindType("U8", table);
  auto *u32 = FindType("U32", table);
  auto *i32 = FindType("I32", table);
  auto *u64 = FindType("U64", table);
  auto *i64 = FindType("I64", table);
  auto *boolean = FindType("Bool", table);
  auto *bgr48 = FindType("CBGR48", table);
  auto *task = FindType("CTask", table) + 1;
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
    size_t count = 0;
  } members[]{
      {"color", color16, u8, offsetof(CColorROPU16, color)},
      {"rop", color16, u8, offsetof(CColorROPU16, rop)},
      {"c0", color32, color16, offsetof(CColorROPU32, c0)},
      {"c1", color32, color16, offsetof(CColorROPU32, c1)},
      {"x", p, i32, offsetof(CD3I32, x)},
      {"y", p, i32, offsetof(CD3I32, y)},
      {"z", p, i32, offsetof(CD3I32, z)},
      {"x", p2, i32, offsetof(CD2I32, x)},
      {"y", p2, i32, offsetof(CD2I32, y)},
      {"next", point_queue, point_queue+1, offsetof(CQueD3I32, next)},
      {"last", point_queue, point_queue+1, offsetof(CQueD3I32, last)},
      {"p", point_queue, p, offsetof(CQueD3I32, p)},
      {"sx", sym, i32, offsetof(CGrSym, sx)},
      {"sy", sym, i32, offsetof(CGrSym, sy)},
      {"sz", sym, i32, offsetof(CGrSym, sz)},
      {"pad", sym, i32, offsetof(CGrSym, pad)},
      {"snx", sym, i64, offsetof(CGrSym, snx)},
      {"sny", sym, i64, offsetof(CGrSym, sny)},
      {"snz", sym, i64, offsetof(CGrSym, snz)},
      {"start", dc, u0, 0},
      {"cdt", dc, u64, offsetof(CDC, cdt)},
      {"x0", dc, i32, offsetof(CDC, x0)},
      {"y0", dc, i32, offsetof(CDC, y0)},
      {"width", dc, i32, offsetof(CDC, width)},
      {"width_internal", dc, i32, offsetof(CDC, width_internal)},
      {"height", dc, i32, offsetof(CDC, height)},
      {"flags", dc, i32, offsetof(CDC, flags)},
      {"end", dc, u0, offsetof(CDC, palette)},
      {"palette", dc, bgr48, offsetof(CDC, palette), COLORS_NUM},
      {"color", dc, color32, offsetof(CDC, color)},
      {"bkcolor", dc, color32, offsetof(CDC, bkcolor)},
      {"color2", dc, color32, offsetof(CDC, color2)},
      {"ls", dc, p, offsetof(CDC, ls)},
      {"dither_probability_u16", dc, u64,
       offsetof(CDC, dither_probability_u16)},
      {"brush", dc, dc + 1, offsetof(CDC, brush)},
      {"r", dc, i64 + 1, offsetof(CDC, r)},
      {"r_norm", dc, i64, offsetof(CDC, r_norm)},
      {"x", dc, i32, offsetof(CDC, x)},
      {"y", dc, i32, offsetof(CDC, y)},
      {"z", dc, i32, offsetof(CDC, z)},
      {"thick", dc, i32, offsetof(CDC, thick)},
      {"sym", dc, sym, offsetof(CDC, sym)},
      {"cur_x", dc, i32, offsetof(CDC, cur_x)},
      {"cur_y", dc, i32, offsetof(CDC, cur_y)},
      {"cur_z", dc, i32, offsetof(CDC, cur_z)},
      {"collision_cnt", dc, i64, offsetof(CDC, collision_cnt)},
      {"nearest_dist", dc, i64, offsetof(CDC, nearest_dist)},
      {"min_x", dc, i64, offsetof(CDC, min_x)},
      {"max_x", dc, i64, offsetof(CDC, max_x)},
      {"min_y", dc, i64, offsetof(CDC, min_y)},
      {"max_y", dc, i64, offsetof(CDC, max_y)},
      {"dc_signature", dc, u32, offsetof(CDC, dc_signature)},
      {"mem_task", dc, task, offsetof(CDC, mem_task)},
      {"win_task", dc, task, offsetof(CDC, win_task)},
      {"alias", dc, dc + 1, offsetof(CDC, alias)},
      {"body", dc, u8 + 1, offsetof(CDC, body)},
      {"depth_buf", dc, i32 + 1, offsetof(CDC, depth_buf)},
      {"db_z", dc, i64, offsetof(CDC, db_z)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry =
        name ? MemberAdd(*member.record, name, *member.type, member.offset)
             : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = member.count;
      entry->size = member.type->size * entry->dim.total_cnt;
    }
  }
  const char *transform_args[]{"dc", "_x", "_y", "_z"};
  CHashClass *transform_types[]{dc + 1, i64 + 1, i64 + 1, i64 + 1};
  if (!CmpKernelCallback(table, *dc, "transform", offsetof(CDC, transform),
                         *u0, 4, transform_args, transform_types))
    return false;

  const char *lighting_args[]{"dc", "p1", "p2", "p3", "color"};
  CHashClass *lighting_types[]{dc + 1, p + 1, p + 1, p + 1, color32};
  if (!CmpKernelCallback(table, *dc, "lighting", offsetof(CDC, lighting), *u0,
                         5, lighting_args, lighting_types))
    return false;

  auto *timing = CmpKernelClass(table, "CWinMgrTimingGlbls", sizeof(CWinMgrTimingGlbls));
  if (!timing)
    return false;
  const struct {
    const char *name;
    size_t offset;
    CHashClass *type;
    int64_t count = 0;
  } times[]{
      {"last_total_jiffies", offsetof(CWinMgrTimingGlbls, last_total_jiffies), i64},
      {"last_idle_pt_hits", offsetof(CWinMgrTimingGlbls, last_idle_pt_hits), i64, MP_PROCESSORS_NUM},
      {"last_swap_cnter", offsetof(CWinMgrTimingGlbls, last_swap_cnter), i64, MP_PROCESSORS_NUM},
      {"last_calc_idle_time", offsetof(CWinMgrTimingGlbls, last_calc_idle_time), FindType("F64", table)},
      {"calc_idle_delta_time", offsetof(CWinMgrTimingGlbls, calc_idle_delta_time), FindType("F64", table)},
      {"calc_idle_cnt", offsetof(CWinMgrTimingGlbls, calc_idle_cnt), i64},
  };
  for (const auto &field : times) {
    auto *name = StrNew(field.name, heap);
    auto *member = name ? MemberAdd(*timing, name, *field.type, field.offset) : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    if (field.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = field.count;
      axis->total_cnt = 1;
      member->dim.next = axis;
      member->dim.total_cnt = field.count;
      member->size = field.type->size * field.count;
    }
  }

  auto *wm = CmpKernelClass(table, "CWinMgrGlbls", sizeof(CWinMgrGlbls));
  if (!wm)
    return false;
  const struct
  {
    const char *name;
    size_t offset;
    CHashClass *type;
  } options[]{
      {"updates", offsetof(CWinMgrGlbls, updates), i64},
      {"ode_time", offsetof(CWinMgrGlbls, ode_time), FindType("F64", table)},
      {"last_ode_time", offsetof(CWinMgrGlbls, last_ode_time), FindType("F64", table)},
      {"fps", offsetof(CWinMgrGlbls, fps), FindType("F64", table)},
      {"ideal_refresh_tS", offsetof(CWinMgrGlbls, ideal_refresh_tS), FindType("F64", table)},
      {"last_refresh_tS", offsetof(CWinMgrGlbls, last_refresh_tS),
       FindType("F64", table)},
      {"t", offsetof(CWinMgrGlbls, t), timing + 1},
      {"show_menu", offsetof(CWinMgrGlbls, show_menu), boolean},
      {"grab_scroll", offsetof(CWinMgrGlbls, grab_scroll), boolean},
      {"grab_scroll_closed", offsetof(CWinMgrGlbls, grab_scroll_closed), boolean},
  };
  for (const auto &member : options) {
    auto *name = StrNew(member.name, heap);
    if (!name || !MemberAdd(*wm, name, *member.type, member.offset)) {
      Free(name);
      return false;
    }
  }
  auto *ascii_task = reinterpret_cast<CTask **>(CmpSysExport("ext_ASCII_task"));
  return CmpKernelGlobal(table, "winmgr", wm, &winmgr) && ascii_task &&
         CmpKernelGlobal(table, "ext_ASCII_task", task, ascii_task, 0, nullptr,
                         nullptr, false);
}

static bool CmpScrnCastData(CHashTable *table)
{
  auto *au = CmpKernelClass(table, "CAUData", sizeof(CAUData));
  auto *snd = CmpKernelClass(table, "CSndData", sizeof(CSndData));
  auto *sc = CmpKernelClass(table, "CScrnCastGlbls", sizeof(CScrnCastGlbls));
  if (!au || !snd || !sc)
    return false;
  auto *date = FindType("CDate", table);
  auto *f64 = FindType("F64", table);
  auto *i8 = FindType("I8", table);
  auto *boolean = FindType("Bool", table);
  auto *dc = FindType("CDC", table);
  const struct
  {
    CHashClass *record;
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      {au, "cdt", date, offsetof(CAUData, cdt)},
      {au, "ona", i8, offsetof(CAUData, ona)},
      {snd, "next", snd + 1, offsetof(CSndData, next)},
      {snd, "last", snd + 1, offsetof(CSndData, last)},
      {snd, "tS", f64, offsetof(CSndData, tS)},
      {snd, "ona", i8, offsetof(CSndData, ona)},
      {sc, "snd_head", snd, offsetof(CScrnCastGlbls, snd_head)},
      {sc, "t0_now", date, offsetof(CScrnCastGlbls, t0_now)},
      {sc, "t0_tS", f64, offsetof(CScrnCastGlbls, t0_tS)},
      {sc, "print_fmt", FindType("U8", table) + 1,
       offsetof(CScrnCastGlbls, print_fmt)},
      {sc, "dc", dc + 1, offsetof(CScrnCastGlbls, dc)},
      {sc, "dc2_alias", dc + 1, offsetof(CScrnCastGlbls, dc2_alias)},
      {sc, "record", boolean, offsetof(CScrnCastGlbls, record)},
      {sc, "just_audio", boolean, offsetof(CScrnCastGlbls, just_audio)},
      {sc, "ona", i8, offsetof(CScrnCastGlbls, ona)},
  };
  auto *heap = CurrentTask()->data_heap;
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    if (!name || !MemberAdd(*field.record, name, *field.type, field.offset)) {
      Free(name);
      return false;
    }
  }
  return CmpKernelGlobal(table, "scrncast", sc, &scrncast);
}

static bool CmpMusicData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CMusicGlbls", sizeof(CMusicGlbls));
  if (!cls)
    return false;
  auto *u8 = FindType("U8", table);
  auto *i64 = FindType("I64", table);
  auto *f64 = FindType("F64", table);
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      {"cur_song", u8 + 1, offsetof(CMusicGlbls, cur_song)},
      {"cur_song_task", FindType("CTask", table) + 1, offsetof(CMusicGlbls, cur_song_task)},
      {"octave", i64, offsetof(CMusicGlbls, octave)},
      {"note_len", f64, offsetof(CMusicGlbls, note_len)},
      {"note_map", u8, offsetof(CMusicGlbls, note_map)},
      {"mute", FindType("Bool", table), offsetof(CMusicGlbls, mute)},
      {"meter_top", i64, offsetof(CMusicGlbls, meter_top)},
      {"meter_bottom", i64, offsetof(CMusicGlbls, meter_bottom)},
      {"tempo", f64, offsetof(CMusicGlbls, tempo)},
      {"stacatto_factor", f64, offsetof(CMusicGlbls, stacatto_factor)},
      {"play_note_num", i64, offsetof(CMusicGlbls, play_note_num)},
      {"tM_correction", f64, offsetof(CMusicGlbls, tM_correction)},
      {"last_Beat", f64, offsetof(CMusicGlbls, last_Beat)},
      {"last_tM", f64, offsetof(CMusicGlbls, last_tM)},
  };
  auto *heap = CurrentTask()->data_heap;
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    auto *m = name ? MemberAdd(*cls, name, *field.type, field.offset) : nullptr;
    if (!m) {
      Free(name);
      return false;
    }
    if (field.offset == offsetof(CMusicGlbls, note_map)) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = m->dim.total_cnt = m->size = sizeof(music.note_map);
      axis->total_cnt = 1;
      m->dim.next = axis;
    }
  }
  return CmpKernelGlobal(table, "music", cls, &music);
}

static bool CmpSndWaveCtrlData(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CSndWaveCtrl",sizeof(CSndWaveCtrl));
  if (!cls)
    return false;
  auto *heap=CurrentTask()->data_heap;
  auto *i64=FindType("I64",table), *f64=FindType("F64",table);
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      {"sample_rate",i64,offsetof(CSndWaveCtrl,sample_rate)},
      {"sample_bits",i64,offsetof(CSndWaveCtrl,sample_bits)},
      {"channels",i64,offsetof(CSndWaveCtrl,channels)},
      {"freq_multiplier",f64,offsetof(CSndWaveCtrl,freq_multiplier)},
      {"amp_multiplier",f64,offsetof(CSndWaveCtrl,amp_multiplier)},
      {"phase",f64,offsetof(CSndWaveCtrl,phase)},
      {"last_y",f64,offsetof(CSndWaveCtrl,last_y)},
      {"last_dydt",f64,offsetof(CSndWaveCtrl,last_dydt)},
      {"next_y",f64,offsetof(CSndWaveCtrl,next_y)},
  };
  for (const auto &field:fields) {
    auto *name=StrNew(field.name,heap);
    if (!name || !MemberAdd(*cls,name,*field.type,field.offset)) {
      Free(name);
      return false;
    }
  }
  return true;
}

static bool CmpSoundEffectFrameData(CHashTable *table)
{
  auto *cls=CmpKernelClass(table,"CSoundEffectFrame",sizeof(CSoundEffectFrame),false);
  if (!cls)
    return false;
  auto *heap=CurrentTask()->data_heap;
  const struct
  {
    const char *name,*type;
    size_t offset;
  } fields[]{
      {"type","I32",offsetof(CSoundEffectFrame,type)},
      {"ona1","I8",offsetof(CSoundEffectFrame,ona1)},
      {"ona2","I8",offsetof(CSoundEffectFrame,ona2)},
      {"duration","F64",offsetof(CSoundEffectFrame,duration)},
  };
  for (const auto &field:fields) {
    auto *name=StrNew(field.name,heap);
    if (!name || !MemberAdd(*cls,name,*FindType(field.type,table),field.offset)) {
      Free(name);
      return false;
    }
  }
  return true;
}

bool CmpAdamSourceLinks(CHashTable *table)
{
  enum {Screen,Shortcut,Movie,Audio,Sound,Wave,Music,Clock};
  const char *index[]{"Graphics/Scrn","Graphics/Scrn",
      "ScrnCast;Graphics/Device Contexts;Graphics/GR Files","ScrnCast;Snd/AU Files",
      "Snd","Snd/Math;Math","Snd/Music","Snd/Music;Time/Seconds"};
  const char *gr_files[]{"Gr/GrScrn.HC","Gr/GrEnd.HC","Gr/ScrnCast.HC","Gr/ScrnCast.HC"};
  // These links open Terry A. Davis's original declarations and help comments.
  const struct {
    const char *name;
    uint16_t line;
    uint8_t section;
    bool is_public;
    uint32_t type=HTT_FUN;
  } symbols[]{
    {"GrUpdateTaskODEs",3,Screen,false}, {"GrUpdateTaskWin",18,Screen,false},
    {"GrUpdateTasks",58,Screen,false}, {"GrFixZoomScale",95,Screen,false},
    {"GrScaleZoom",107,Screen,true}, {"GrZoomInScrn",124,Screen,false},
    {"GrUpdateTextBG",166,Screen,false}, {"GrUpdateTextFG",255,Screen,false},
    {"DCBlotColor8",314,Screen,false}, {"GrUpdateTextModeText",327,Screen,false},
    {"GrUpdateVGAGraphics",366,Screen,false}, {"GrUpdateScrn",398,Screen,false},
    {"CtrlAltZ",3,Shortcut,false}, {"Scrn2Clip",13,Shortcut,false},
    {"CtrlAltS",25,Shortcut,false},
    {"MV_FILE_MAX",3,Movie,false,HTT_DEFINE_STR}, {"GR2MV",5,Movie,true},
    {"SndShift",61,Audio,true}, {"AUWrite",78,Audio,true},
    {"SndTaskEndCB",2,Sound,true},
    {"Saw",9,Wave,true}, {"FullSaw",20,Wave,true},
    {"Caw",31,Wave,true}, {"FullCaw",42,Wave,true},
    {"Tri",53,Wave,true}, {"FullTri",65,Wave,true},
    {"CMusicGlbls",88,Music,true,HTT_CLASS},
    {"music",104,Music,true,HTT_GLBL_VAR},
    {"tM",107,Clock,true}, {"Beat",112,Clock,true},
    {"MusicSetOctave",132,Music,false}, {"MusicSetMeter",143,Music,false},
    {"MusicSetNoteLen",163,Music,false}, {"Note2Ona",183,Music,true},
    {"Ona2Note",191,Music,true}, {"Ona2Octave",196,Music,true},
    {"Play",205,Music,true}, {"MusicSettingsRst",300,Music,false},
    {"CurSongTask",323,Music,false},
    {"SE_NOISE",332,Sound,false,HTT_DEFINE_STR},
    {"SE_SWEEP",333,Sound,false,HTT_DEFINE_STR},
    {"CSoundEffectFrame",335,Sound,false,HTT_CLASS},
    {"SoundEffectEndTaskCB",342,Sound,false}, {"SoundEffectTask",349,Sound,false},
    {"Noise",381,Sound,true}, {"Sweep",396,Sound,true},
  };
  auto *heap=CurrentTask()->data_heap;
  for (const auto &entry:symbols) {
    auto *sym=reinterpret_cast<CHashSrcSym *>(
        HashSingleTableFind(entry.name,table,entry.type));
    if (!sym)
      return false;
    char link[40];
    const char *file=entry.section<=Audio ? gr_files[entry.section] : "ASnd.HC";
    const uint64_t args[]{reinterpret_cast<uintptr_t>(file),entry.line};
    StrPrintJoin(link,"FL:::/Adam/%s,%d",2,args);
    sym->src_link=StrNew(link,heap);
    sym->idx=StrNew(index[entry.section],heap);
    if (!sym->src_link || !sym->idx)
      return false;
    if (!entry.is_public)
      sym->hash.type&=~HTF_PUBLIC;
  }
  return true;
}

static bool CmpGodData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CGodGlbls", sizeof(CGodGlbls));
  if (!cls)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *u8 = FindType("U8", table);
  auto *i64 = FindType("I64", table);
  auto *fifo = FindType("CFifoU8", table) + 1;
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      {"words", u8 + 2, offsetof(CGodGlbls, words)},
      {"word_file_mask", u8 + 1, offsetof(CGodGlbls, word_file_mask)},
      {"word_fuf_flags", i64, offsetof(CGodGlbls, word_fuf_flags)},
      {"num_words", i64, offsetof(CGodGlbls, num_words)},
      {"fifo", fifo, offsetof(CGodGlbls, fifo)},
      {"doodle_dc", FindType("CDC", table) + 1, offsetof(CGodGlbls, doodle_dc)},
      {"doodle_ch", i64, offsetof(CGodGlbls, doodle_ch)},
      {"doodle_fifo", fifo, offsetof(CGodGlbls, doodle_fifo)},
      {"doodle_done", FindType("Bool", table), offsetof(CGodGlbls, doodle_done)},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    if (!name || !MemberAdd(*cls, name, *field.type, field.offset)) {
      Free(name);
      return false;
    }
  }
  return CmpKernelGlobal(table, "god", cls, &god);
}

static bool CmpMakeSongSettings(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CMakeSongSettings", sizeof(CMakeSongSettings));
  if (!cls)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *boolean = FindType("Bool", table);
  const struct
  {
    const char *name;
    CHashClass *type;
    size_t offset;
    const char *format;
  } fields[]{
      {"complexity", i64, offsetof(CMakeSongSettings, complexity),
       "$LS,D=\"ST_RHYTHM_COMPLEXITY\"$\n"},
      {"rests", boolean, offsetof(CMakeSongSettings, rests), "$CB,\"Rests\"$\n"},
      {"six_eight", boolean, offsetof(CMakeSongSettings, six_eight),
       "$CB,\"Six Eight\"$\n"},
      {"octave", i64, offsetof(CMakeSongSettings, octave),
       "$DA-TRM,A=\"Octave:%d\"$\n"},
      {"octave_state", i64, offsetof(CMakeSongSettings, octave_state), nullptr},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    auto *member = name ? MemberAdd(*cls, name, *field.type, field.offset) : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    if (field.format) {
      auto *meta = reinterpret_cast<CMemberLstMeta *>(CAlloc(sizeof(CMemberLstMeta), heap));
      if (!meta)
        return false;
      member->meta = meta;
      meta->str = StrNew("format", heap);
      meta->flags = MLMF_IS_STR;
      meta->user_data = reinterpret_cast<uintptr_t>(StrNew(field.format, heap));
      if (!meta->str || !meta->user_data)
        return false;
    }
  }
  return true;
}

static bool CmpTaskSettingsData(CHashTable *table)
{
  auto *cls = CmpKernelClass(table, "CTaskSettings", sizeof(CTaskSettings));
  if (!cls)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *task = FindType("CTask", table);
  auto *dc = FindType("CDC", table);
  auto *u0 = FindType("U0", table);
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  auto *boolean = FindType("Bool", table);
  const struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset;
    size_t count = 0;
  } members[]{
      {"next_settings", task, cls + 1, offsetof(CTask, next_settings)},
      {"next", cls, cls + 1, offsetof(CTaskSettings, next)},
      {"cur_dir", cls, u8 + 1, offsetof(CTaskSettings, cur_dir)},
      {"left", cls, i64, offsetof(CTaskSettings, left)},
      {"right", cls, i64, offsetof(CTaskSettings, right)},
      {"top", cls, i64, offsetof(CTaskSettings, top)},
      {"bottom", cls, i64, offsetof(CTaskSettings, bottom)},
      {"song_task", cls, task + 1, offsetof(CTaskSettings, song_task)},
      {"animate_task", cls, task + 1, offsetof(CTaskSettings, animate_task)},
      {"scroll_x", cls, i64, offsetof(CTaskSettings, scroll_x)},
      {"scroll_y", cls, i64, offsetof(CTaskSettings, scroll_y)},
      {"scroll_z", cls, i64, offsetof(CTaskSettings, scroll_z)},
      {"palette", cls, FindType("CBGR48", table),
       offsetof(CTaskSettings, palette), COLORS_NUM},
      {"win_inhibit", cls, FindType("U32", table),
       offsetof(CTaskSettings, win_inhibit)},
      {"text_attr", cls, u8, offsetof(CTaskSettings, text_attr)},
      {"title_src", cls, u8, offsetof(CTaskSettings, title_src)},
      {"border_attr", cls, u8, offsetof(CTaskSettings, border_attr)},
      {"border_src", cls, u8, offsetof(CTaskSettings, border_src)},
      {"task_title", cls, u8, offsetof(CTaskSettings, task_title),
       sizeof(CTaskSettings::task_title)},
      {"border", cls, boolean, offsetof(CTaskSettings, border)},
      {"hide_cursor", cls, boolean, offsetof(CTaskSettings, hide_cursor)},
      {"highlight_cursor", cls, boolean,
       offsetof(CTaskSettings, highlight_cursor)},
      {"scroll", cls, boolean, offsetof(CTaskSettings, scroll)},
      {"autocomplete", cls, boolean, offsetof(CTaskSettings, autocomplete)},
      {"pad", cls, boolean, offsetof(CTaskSettings, pad), 3},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *entry =
        name ? MemberAdd(*member.record, name, *member.type, member.offset)
             : nullptr;
    if (!entry) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      entry->dim.next = axis;
      entry->dim.total_cnt = member.count;
      entry->size = member.type->size * member.count;
    }
  }
  const char *args[]{"task", "dc"};
  CHashClass *types[]{task + 1, dc + 1};
  return CmpKernelCallback(table, *task, "draw_it", offsetof(CTask, draw_it),
                           *u0, 2, args, types) &&
         CmpKernelCallback(table, *task, "task_end_cb",
                           offsetof(CTask, task_end_cb), *u0, 0, nullptr,
                           nullptr) &&
         CmpKernelCallback(table, *cls, "draw_it",
                           offsetof(CTaskSettings, draw_it), *u0, 2, args,
                           types) &&
         CmpKernelCallback(table, *cls, "task_end_cb",
                           offsetof(CTaskSettings, task_end_cb), *u0, 0,
                           nullptr, nullptr);
}

static bool CmpMenuData(CHashTable *table, CHashClass *task)
{
  auto *entry = CmpKernelClass(table, "CMenuEntry", sizeof(CMenuEntry));
  auto *menu = CmpKernelClass(table, "CMenu", sizeof(CMenu));
  if (!entry || !menu)
    return false;
  auto *i64 = FindType("I64", table);
  auto *u8 = FindType("U8", table);
  auto *boolean = FindType("Bool", table);
  auto *heap = CurrentTask()->data_heap;
  struct
  {
    const char *name;
    CHashClass *cls, *type;
    size_t offset, count = 0;
  } members[]{
      {"next", entry, entry + 1, offsetof(CMenuEntry, next)},
      {"sub", entry, entry + 1, offsetof(CMenuEntry, sub)},
      {"name", entry, u8, offsetof(CMenuEntry, name), sizeof(CMenuEntry::name)},
      {"msg_code", entry, i64, offsetof(CMenuEntry, msg_code)},
      {"arg1", entry, i64, offsetof(CMenuEntry, arg1)},
      {"arg2", entry, i64, offsetof(CMenuEntry, arg2)},
      {"checked", entry, boolean, offsetof(CMenuEntry, checked)},
      {"dir", entry, boolean, offsetof(CMenuEntry, dir)},
      {"pad", entry, boolean, offsetof(CMenuEntry, pad), 6},
      {"next", menu, menu + 1, offsetof(CMenu, next)},
      {"sub", menu, entry + 1, offsetof(CMenu, sub)},
      {"task", menu, task + 1, offsetof(CMenu, task)},
      {"flags", menu, i64, offsetof(CMenu, flags)},
      {"attr", menu, u8, offsetof(CMenu, attr)},
      {"pad", menu, u8, offsetof(CMenu, pad), 7},
      {"cur_menu", task, menu + 1, offsetof(CTask, cur_menu)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *field = name ? MemberAdd(*member.cls, name, *member.type, member.offset)
                       : nullptr;
    if (!field) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis =
          reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      field->dim.next = axis;
      field->dim.total_cnt = member.count;
      field->size = member.type->size * member.count;
    }
  }
  return CmpKernelGlobal(table, "sys_cur_submenu_entry", entry + 1,
                          &sys_cur_submenu_entry);
}

static bool CmpCtrlData(CHashTable *table, CHashClass *task)
{
  auto *ctrl = CmpKernelClass(table, "CCtrl", sizeof(CCtrl));
  auto *scroll = CmpKernelClass(table, "CWinScroll", sizeof(CWinScroll));
  auto *view = CmpKernelClass(table, "CViewAngles", sizeof(CViewAngles));
  auto *bttn = CmpKernelClass(table, "CCtrlBttnState", sizeof(CCtrlBttnState));
  auto *slider = CmpKernelClass(table, "CTemplateCSSlider", sizeof(CTemplateCSSlider));
  auto *tmpl = CmpKernelClass(table, "CTemplateCS", sizeof(CTemplateCS));
  if (!ctrl || !scroll || !view || !bttn || !slider || !tmpl)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *u32 = FindType("U32", table);
  auto *u8 = FindType("U8", table);
  auto *u0 = FindType("U0", table);
  auto *boolean = FindType("Bool", table);
  auto *dc = FindType("CDC", table);
  auto *f64 = FindType("F64", table);
  auto *color_rop = FindType("CColorROPU32", table);
  struct
  {
    const char *name;
    CHashClass *record, *type;
    size_t offset, count = 0;
  } members[]{
      {"next", ctrl, ctrl + 1, offsetof(CCtrl, next)},
      {"last", ctrl, ctrl + 1, offsetof(CCtrl, last)},
      {"win_task", ctrl, task + 1, offsetof(CCtrl, win_task)},
      {"type", ctrl, i64, offsetof(CCtrl, type)},
      {"flags", ctrl, i64, offsetof(CCtrl, flags)},
      {"left", ctrl, i64, offsetof(CCtrl, left)},
      {"right", ctrl, i64, offsetof(CCtrl, right)},
      {"top", ctrl, i64, offsetof(CCtrl, top)},
      {"bottom", ctrl, i64, offsetof(CCtrl, bottom)},
      {"scrn_left", ctrl, i64, offsetof(CCtrl, scrn_left)},
      {"scrn_right", ctrl, i64, offsetof(CCtrl, scrn_right)},
      {"scrn_top", ctrl, i64, offsetof(CCtrl, scrn_top)},
      {"scrn_bottom", ctrl, i64, offsetof(CCtrl, scrn_bottom)},
      {"state", ctrl, u8 + 1, offsetof(CCtrl, state)},
      {"min", scroll, i64, offsetof(CWinScroll, min)},
      {"pos", scroll, i64, offsetof(CWinScroll, pos)},
      {"max", scroll, i64, offsetof(CWinScroll, max)},
      {"flags", scroll, u32, offsetof(CWinScroll, flags)},
      {"color", scroll, u8, offsetof(CWinScroll, color)},
      {"pad", scroll, u8, offsetof(CWinScroll, pad), 3},
      {"sx", view, i64, offsetof(CViewAngles, sx)},
      {"sy", view, i64, offsetof(CViewAngles, sy)},
      {"sz", view, i64, offsetof(CViewAngles, sz)},
      {"ax", view, f64, offsetof(CViewAngles, ax)},
      {"ay", view, f64, offsetof(CViewAngles, ay)},
      {"az", view, f64, offsetof(CViewAngles, az)},
      {"cx", view, color_rop, offsetof(CViewAngles, cx)},
      {"cy", view, color_rop, offsetof(CViewAngles, cy)},
      {"cz", view, color_rop, offsetof(CViewAngles, cz)},
      {"cbd", view, color_rop, offsetof(CViewAngles, cbd)},
      {"cbg", view, color_rop, offsetof(CViewAngles, cbg)},
      {"cfg", view, color_rop, offsetof(CViewAngles, cfg)},
      {"state", bttn, i64, offsetof(CCtrlBttnState, state)},
      {"num_states", bttn, i64, offsetof(CCtrlBttnState, num_states)},
      {"flags", bttn, i64, offsetof(CCtrlBttnState, flags)},
      {"state_texts", bttn, u8 + 1, offsetof(CCtrlBttnState, state_texts)},
      {"state_colors", bttn, color_rop + 1, offsetof(CCtrlBttnState, state_colors)},
      {"next", slider, slider + 1, offsetof(CTemplateCSSlider, next)},
      {"last", slider, slider + 1, offsetof(CTemplateCSSlider, last)},
      {"name", slider, u8 + 1, offsetof(CTemplateCSSlider, name)},
      {"num", slider, i64, offsetof(CTemplateCSSlider, num)},
      {"next_slider", tmpl, slider + 1, offsetof(CTemplateCS, next_slider)},
      {"last_slider", tmpl, slider + 1, offsetof(CTemplateCS, last_slider)},
      {"num_sliders", tmpl, i64, offsetof(CTemplateCS, num_sliders)},
      {"range", tmpl, i64, offsetof(CTemplateCS, range)},
      {"spacing", tmpl, i64, offsetof(CTemplateCS, spacing)},
      {"border", tmpl, i64, offsetof(CTemplateCS, border)},
      {"glbl_name", tmpl, u8 + 1, offsetof(CTemplateCS, glbl_name)},
      {"next_ctrl", task, ctrl + 1, offsetof(CTask, next_ctrl)},
      {"last_ctrl", task, ctrl + 1, offsetof(CTask, last_ctrl)},
      {"horz_scroll", task, scroll, offsetof(CTask, horz_scroll)},
      {"vert_scroll", task, scroll, offsetof(CTask, vert_scroll)},
  };
  for (const auto &member : members) {
    auto *name = StrNew(member.name, heap);
    auto *field = name ? MemberAdd(*member.record, name, *member.type, member.offset)
                       : nullptr;
    if (!field) {
      Free(name);
      return false;
    }
    if (member.count) {
      auto *axis = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!axis)
        return false;
      axis->cnt = member.count;
      axis->total_cnt = 1;
      field->dim.next = axis;
      field->dim.total_cnt = member.count;
      field->size = member.type->size * member.count;
    }
  }
  const char *coords[]{"c", "x", "y", "down"};
  CHashClass *coord_types[]{ctrl + 1, i64, i64, boolean};
  const char *draw_args[]{"dc", "c"};
  CHashClass *draw_types[]{dc + 1, ctrl + 1};
  const char *wheel_args[]{"c", "delta"};
  CHashClass *wheel_types[]{ctrl + 1, i64};
  return CmpKernelCallback(table, *ctrl, "update_derived_vals",
                           offsetof(CCtrl, update_derived_vals), *u0, 1,
                           coords, coord_types) &&
         CmpKernelCallback(table, *ctrl, "draw_it", offsetof(CCtrl, draw_it),
                           *u0, 2, draw_args, draw_types) &&
         CmpKernelCallback(table, *ctrl, "inside_ctrl",
                           offsetof(CCtrl, inside_ctrl), *boolean, 3,
                           coords, coord_types) &&
         CmpKernelCallback(table, *ctrl, "left_click",
                           offsetof(CCtrl, left_click), *u0, 4,
                           coords, coord_types) &&
         CmpKernelCallback(table, *ctrl, "right_click",
                           offsetof(CCtrl, right_click), *u0, 4,
                           coords, coord_types) &&
         CmpKernelCallback(table, *ctrl, "wheel_chg", offsetof(CCtrl, wheel_chg),
                           *u0, 2, wheel_args, wheel_types);
}

static bool CmpClassReportData(CHashTable *table, CHashClass &task)
{
  auto *cpu = CmpKernelClass(table, "CCPU", sizeof(CCPU));
  auto *dying = CmpKernelClass(table, "CTaskDying", sizeof(CTaskDying), false);
  auto *tss = CmpKernelClass(table, "CTSS", sizeof(CTSS));
  auto *fpu = CmpKernelClass(table, "CFPU", sizeof(CFPU), false);
  auto *fixed = CmpKernelClass(table, "CSysFixedArea", sizeof(CSysFixedArea));
  if (!cpu || !dying || !tss || !fpu || !fixed)
    return false;
  auto *heap = CurrentTask()->data_heap;
  auto *i64 = FindType("I64", table);
  auto *f64 = FindType("F64", table);
  auto *u8 = FindType("U8", table);
  auto *u16 = FindType("U16", table);
  auto *u32 = FindType("U32", table);
  auto *boolean = FindType("Bool", table);
  auto *u0 = FindType("U0", table);
  const struct {
    const char *name;
    CHashClass *cls, *type;
    size_t offset, count = 0;
  } fields[]{
      {"body", fpu, u8, offsetof(CFPU, body), sizeof(CFPU::body)},
      {"init_fpu_mmx", fixed, fpu, offsetof(CSysFixedArea, init_fpu_mmx)},
      {"boot_cpu", fixed, cpu, offsetof(CSysFixedArea, boot_cpu)},
      {"adam", fixed, &task, offsetof(CSysFixedArea, adam)},
      {"sys_code_bp", fixed, FindType("CBlkPool", table), offsetof(CSysFixedArea, sys_code_bp)},
      {"adam_hc", fixed, FindType("CHeapCtrl", table), offsetof(CSysFixedArea, adam_hc)},
      {"res1", tss, u32, offsetof(CTSS, res1)},
      {"rsp0", tss, i64, offsetof(CTSS, rsp0)},
      {"rsp1", tss, i64, offsetof(CTSS, rsp1)},
      {"rsp2", tss, i64, offsetof(CTSS, rsp2)},
      {"res2", tss, i64, offsetof(CTSS, res2)},
      {"ist1", tss, i64, offsetof(CTSS, ist1)},
      {"ist2", tss, i64, offsetof(CTSS, ist2)},
      {"ist3", tss, i64, offsetof(CTSS, ist3)},
      {"ist4", tss, i64, offsetof(CTSS, ist4)},
      {"ist5", tss, i64, offsetof(CTSS, ist5)},
      {"ist6", tss, i64, offsetof(CTSS, ist6)},
      {"ist7", tss, i64, offsetof(CTSS, ist7)},
      {"res3", tss, i64, offsetof(CTSS, res3)},
      {"res4", tss, u16, offsetof(CTSS, res4)},
      {"io_map_offset", tss, u16, offsetof(CTSS, io_map_offset)},
      {"io_map", tss, u8, offsetof(CTSS, io_map), sizeof(CTSS::io_map)},
      {"st0", tss, i64 + 1, offsetof(CTSS, st0)},
      {"st1", tss, i64 + 1, offsetof(CTSS, st1)},
      {"st2", tss, i64 + 1, offsetof(CTSS, st2)},
      {"tr", tss, u16, offsetof(CTSS, tr)},
      {"tr_ring3", tss, u16, offsetof(CTSS, tr_ring3)},
      {"addr", cpu, cpu + 1, offsetof(CCPU, addr)},
      {"num", cpu, i64, offsetof(CCPU, num)},
      {"cpu_flags", cpu, i64, offsetof(CCPU, cpu_flags)},
      {"startup_rip", cpu, i64, offsetof(CCPU, startup_rip)},
      {"idle_pt_hits", cpu, i64, offsetof(CCPU, idle_pt_hits)},
      {"idle_factor", cpu, f64, offsetof(CCPU, idle_factor)},
      {"total_jiffies", cpu, i64, offsetof(CCPU, total_jiffies)},
      {"seth_task", cpu, &task + 1, offsetof(CCPU, seth_task)},
      {"idle_task", cpu, &task + 1, offsetof(CCPU, idle_task)},
      {"tr", cpu, i64, offsetof(CCPU, tr)},
      {"swap_cnter", cpu, i64, offsetof(CCPU, swap_cnter)},
      {"next_dying", cpu, dying + 1, offsetof(CCPU, next_dying)},
      {"last_dying", cpu, dying + 1, offsetof(CCPU, last_dying)},
      {"kill_jiffy", cpu, i64, offsetof(CCPU, kill_jiffy)},
      {"tss", cpu, tss + 1, offsetof(CCPU, tss)},
      {"start_stk", cpu, i64, offsetof(CCPU, start_stk), 16},
      {"next", dying, &task + 1, offsetof(CTaskDying, next)},
      {"last", dying, &task + 1, offsetof(CTaskDying, last)},
      {"wake_jiffy", dying, i64, offsetof(CTaskDying, wake_jiffy)},
      {"gs", &task, cpu + 1, offsetof(CTask, gs)},
      {"next_input_filter_task", &task, &task + 1, offsetof(CTask, next_input_filter_task)},
      {"last_input_filter_task", &task, &task + 1, offsetof(CTask, last_input_filter_task)},
      {"next_sibling_task", &task, &task + 1, offsetof(CTask, next_sibling_task)},
      {"last_sibling_task", &task, &task + 1, offsetof(CTask, last_sibling_task)},
      {"rip", &task, i64, offsetof(CTask, rip)},
      {"rflags", &task, i64, offsetof(CTask, rflags)},
      {"rsp", &task, i64, offsetof(CTask, rsp)},
      {"rsi", &task, i64, offsetof(CTask, rsi)},
      {"rax", &task, i64, offsetof(CTask, rax)},
      {"rcx", &task, i64, offsetof(CTask, rcx)},
      {"rdx", &task, i64, offsetof(CTask, rdx)},
      {"rbx", &task, i64, offsetof(CTask, rbx)},
      {"rbp", &task, i64, offsetof(CTask, rbp)},
      {"rdi", &task, i64, offsetof(CTask, rdi)},
      {"r8", &task, i64, offsetof(CTask, r8)},
      {"r9", &task, i64, offsetof(CTask, r9)},
      {"r10", &task, i64, offsetof(CTask, r10)},
      {"r11", &task, i64, offsetof(CTask, r11)},
      {"r12", &task, i64, offsetof(CTask, r12)},
      {"r13", &task, i64, offsetof(CTask, r13)},
      {"r14", &task, i64, offsetof(CTask, r14)},
      {"r15", &task, i64, offsetof(CTask, r15)},
      {"fpu_mmx", &task, fpu + 1, offsetof(CTask, fpu_mmx)},
      {"task_name", &task, u8, offsetof(CTask, task_name), sizeof(CTask::task_name)},
      {"wallpaper_data", &task, u8, offsetof(CTask, wallpaper_data), sizeof(CTask::wallpaper_data)},
      {"pad", &task, u16, offsetof(CTask, pad)},
      {"new_answer", &task, boolean, offsetof(CTask, new_answer)},
      {"answer_type", &task, u8, offsetof(CTask, answer_type)},
      {"answer", &task, i64, offsetof(CTask, answer)},
      {"answer_time", &task, f64, offsetof(CTask, answer_time)},
      {"last_fun", &task, FindType("CHashFun", table) + 1, offsetof(CTask, last_fun)},
      {"last_ode_time", &task, f64, offsetof(CTask, last_ode_time)},
      {"fault_num", &task, i64, offsetof(CTask, fault_num)},
      {"fault_err_code", &task, i64, offsetof(CTask, fault_err_code)},
      {"popup_task", &task, &task + 1, offsetof(CTask, popup_task)},
      {"dbg_task", &task, &task + 1, offsetof(CTask, dbg_task)},
  };
  for (const auto &field : fields) {
    auto *name = StrNew(field.name, heap);
    auto *member = name ? MemberAdd(*field.cls, name, *field.type, field.offset) : nullptr;
    if (!member) {
      Free(name);
      return false;
    }
    if (field.count) {
      auto *dim = reinterpret_cast<CArrayDim *>(CAlloc(sizeof(CArrayDim), heap));
      if (!dim)
        return false;
      dim->cnt = field.count;
      dim->total_cnt = 1;
      member->dim = {dim, 1, int64_t(field.count)};
      member->size = field.type->size * field.count;
    }
  }
  const char *names[]{"task"};
  CHashClass *types[]{&task + 1};
  if (!CmpKernelCallback(table, *cpu, "profiler_timer_irq",
                         offsetof(CCPU, profiler_timer_irq), *u0, 1, names, types))
    return false;
  // Keep these native records in storage order, including fields added by
  // the separate kernel header initializers. Rebuild the lookup tree.
  CHashClass *records[]{&task, cpu};
  for (auto *cls : records) {
    CMemberLst *sorted = nullptr;
    for (auto *m = cls->member_lst_and_root; m;) {
      auto *next = m->next;
      auto **link = &sorted;
      while (*link && (*link)->offset <= m->offset)
        link = &(*link)->next;
      m->next = *link;
      *link = m;
      m = next;
    }
    cls->member_lst_and_root = sorted;
    for (auto *m = sorted; m; m = m->next) {
      m->left = m->right = nullptr;
      if (m != sorted) {
        auto **link = &cls->member_lst_and_root;
        while (*link) {
          auto cmp = StrCmpCpp(reinterpret_cast<const uint8_t *>((*link)->str),
                               reinterpret_cast<const uint8_t *>(m->str));
          link = cmp < 0 ? &(*link)->left : &(*link)->right;
        }
        *link = m;
      }
      cls->last_in_member_lst = m;
    }
  }
  auto *cpus = reinterpret_cast<void *>(CmpSysExport("cpu_structs"));
  auto *count = reinterpret_cast<void *>(CmpSysExport("mp_cnt"));
  auto *sys_gdt = reinterpret_cast<void *>(CmpSysExport("SYS_GDT"));
  return cpus && count && sys_gdt &&
         CmpKernelGlobal(table, "cpu_structs", cpu + 1, cpus) &&
         CmpKernelGlobal(table, "mp_cnt", i64, count) &&
         CmpKernelGlobal(table, "sys_gdt", FindType("CGDT", table), sys_gdt);
}

bool CmpODERecords(CHashTable *table,CHashClass *task);

static bool CmpProfilerData(CHashTable *table)
{
  auto *i64=FindType("I64",table);
  return i64 && CmpDefine(table,"PF_ARRAY_CNT","0x100000") &&
         CmpKernelGlobal(table,"pf_jiffy_start",i64,&pf_jiffy_start) &&
         CmpKernelGlobal(table,"pf_jiffy_end",i64,&pf_jiffy_end) &&
         CmpKernelGlobal(table,"pf_array",i64+1,&pf_array) &&
         CmpKernelGlobal(table,"pf_cpu",i64,&pf_cpu) &&
         CmpKernelGlobal(table,"pf_buf_in_ptr",i64,&pf_buf_in_ptr) &&
         CmpKernelGlobal(table,"pf_depth",i64,&pf_depth) &&
         CmpKernelGlobal(table,"pf_prof_active",i64,&pf_prof_active);
}

bool CmpAdamRecords(CHashTable *table, CHashClass *task)
{
  return CmpACData(table, task) &&
         CmpTextData(table) &&
         CmpMouseData(table) && CmpPaletteClass(table) && CmpDCData(table) &&
         CmpBMPRecords(table) &&
         CmpSpriteData(table) && CmpScrnCastData(table) && CmpMusicData(table) &&
         CmpSndWaveCtrlData(table) && CmpSoundEffectFrameData(table) && CmpGodData(table) &&
         CmpMakeSongSettings(table) &&
         CmpTaskSettingsData(table) && CmpMenuData(table, task) &&
         CmpCtrlData(table, task) && CmpTransformFormData(table) &&
         CmpInsRegData(table) &&
         CmpProgressData(table) && CmpODERecords(table,task) && CmpProfilerData(table) &&
         CmpClassReportData(table, *task);
}
