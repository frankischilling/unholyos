#include "../Kernel/KernelB.hpp"
#include "../Compiler/CompilerA.hpp"
#include "../Compiler/CompilerB.hpp"
#include "../Compiler/RuntimeHeaders.hpp"
#include "AMathODE.hpp"
#include "ASnd.hpp"
#include "Gr/GrGlbls.hpp"
#include "Gr/SpriteMesh.hpp"

CExeCode *adam_source_code;
static CHashTable *adam_source_table;

// These tables are private until all startup declarations succeed. Release
// generated functions before their metadata; borrowed native entry points
// and internal opcodes are not allocations of the source namespace.
static void AdamSourceDel(CHashTable *table, CHashTable *kernel)
{
  while (table != kernel) {
    auto *next = table->next;
    for (int64_t i = 0; i <= table->mask; ++i)
      for (auto *entry = table->body[i]; entry; entry = entry->next)
        if (entry->type & HTT_FUN) {
          auto *fun = reinterpret_cast<CHashFun *>(entry);
          if (!(fun->cls.flags & (CF_EXTERN | FF__EXTERN | FF_INTERNAL)))
            Free(fun->exe_addr);
          for (auto *member = fun->cls.member_lst_and_root; member;
               member = member->next)
            if (member->flags & MLF_STATIC)
              Free(member->static_data);
        } else if (entry->type & HTT_DEFINE_STR)
          Free(reinterpret_cast<CHashDefineStr *>(entry)->sub_idx);
    HashTableDelCpp(table);
    table = next;
  }
}

static bool AdamGrDimensions(CHashTable *table)
{
  char text[16];
  const uint64_t width = GR_WIDTH, height = GR_HEIGHT;
  return CmpDefine(table, "GR_WIDTH", StrPrintJoin(text, "%d", 1, &width)) &&
         CmpDefine(table, "GR_HEIGHT", StrPrintJoin(text, "%d", 1, &height));
}

// Give the original HolyC declaration the same address as the VGA renderer.
// The raw kernel export also supplies relocations for AOT modules.
static bool AdamGrBind(CHashTable *table, CHeapCtrl *heap)
{
  auto *cls = reinterpret_cast<CHashClass *>(
      HashSingleTableFind("CGrGlbls", table, HTT_CLASS));
  auto *var = reinterpret_cast<CHashGlblVar *>(
      HashSingleTableFind("gr", table, HTT_GLBL_VAR));
  auto *addr = reinterpret_cast<uint8_t *>(CmpSysExport("gr"));
  if (!cls || !var || !addr || var->var_class != cls || !var->data_addr ||
      var->size != int64_t(sizeof(CGrGlbls)) || var->flags || var->sym.import_name)
    return false;
  var->sym.import_name = StrNew("gr", heap);
  if (!var->sym.import_name)
    return false;
  Free(var->data_addr);
  var->data_addr = addr;
  var->flags = GVF_ALIAS | GVF_IMPORT;
  return true;
}

struct CAdamGraphicsArray
{
  const char *name,*type;
  int64_t count;
};

static constexpr CAdamGraphicsArray adam_palette_arrays[]{
    {"gr_rainbow_10","U8",10},
    {"gr_palette_std","CBGR48",COLORS_NUM},
    {"gr_palette_gray","CBGR48",COLORS_NUM},
};

static constexpr CAdamGraphicsArray adam_math_arrays[]{
    {"gr_x_offsets","I64",8}, {"gr_y_offsets","I64",8},
    {"gr_x_offsets2","I64",4}, {"gr_y_offsets2","I64",4},
};

static const CHashGlblVar *AdamSourceGlobal(CHashTable *table,const char *name)
{
  return reinterpret_cast<const CHashGlblVar *>(
      HashSingleTableFind(name,table,HTT_GLBL_VAR));
}

template<class T>
static T *AdamMeshClipboard(CHashTable *table,const char *name,const char *type)
{
  auto *var=AdamSourceGlobal(table,name);
  auto *cls=FindType(type,table);
  if (!var || !cls || var->var_class!=cls || var->size!=int64_t(sizeof(T)) || var->flags ||
      var->dim.next)
    return nullptr;
  auto *head=reinterpret_cast<T *>(var->data_addr);
  return head && head->next==head && head->last==head ? head : nullptr;
}

template<size_t Count>
static bool AdamGraphicsArrays(CHashTable *source,CHashTable *aot,
                              const CAdamGraphicsArray (&arrays)[Count])
{
  for (const auto &array : arrays) {
    auto *cls=FindType(array.type,source);
    auto *var=AdamSourceGlobal(source,array.name);
    if (!cls || !var || !var->data_addr || var->var_class!=cls || var->flags!=GVF_ARRAY ||
        var->size!=cls->size*array.count || !var->dim.next ||
        var->dim.next->cnt!=array.count || var->dim.next->next)
      return false;
    if (aot) {
      auto *aot_cls=FindType(array.type,aot);
      if (!aot_cls || !CmpKernelGlobal(aot,array.name,aot_cls,var->data_addr,array.count))
        return false;
    }
  }
  return true;
}

static bool AdamMemAOTHeaders(CHashTable *table)
{
  auto *heap=CurrentTask()->data_heap;
  CHashClass *types[]{FindType("CTask",table)+1,FindType("Bool",table)};
  const char *names[]{"TaskMemAlloced","TaskMemUsed"};
  for (const auto *name : names) {
    auto *source=reinterpret_cast<const CHashFun *>(
        HashSingleTableFind(name,adam_source_table,HTT_FUN));
    if (!source || !source->exe_addr || source->arg_cnt!=2 || !FunPopsArgs(*source))
      return false;
    auto *fun=PrsFunNew();
    if (!fun)
      return false;
    auto &hash=fun->cls.sym.hash;
    hash.type=HTT_FUN|HTF_PUBLIC;
    hash.str=StrNew(name,heap);
    const auto *arg=source->cls.member_lst_and_root;
    for (auto *type : types) {
      auto *str=arg && hash.str ? StrNew(arg->str,heap) : nullptr;
      auto *member=str ? MemberAdd(fun->cls,str,*type,16+8*fun->arg_cnt) : nullptr;
      if (!member) {
        Free(str);
        HashDel(&hash);
        return false;
      }
      member->flags|=arg->flags&MLF_DFT_AVAILABLE;
      member->dft_val=arg->dft_val;
      arg=arg->next;
      fun->arg_cnt++;
    }
    fun->cls.flags=FF__EXTERN|FF_RET1;
    fun->return_class=FindType("I64",table);
    fun->exe_addr=source->exe_addr;
    HashAdd(&hash,table);
  }
  return true;
}

bool AdamAOTHeaders(CHashTable *table)
{
  if (!adam_source_table)
    return true;
  auto *var = reinterpret_cast<CHashGlblVar *>(
      HashSingleTableFind("gr", adam_source_table, HTT_GLBL_VAR));
  if (!var || !var->var_class || !var->data_addr)
    return false;
  auto *cls = CmpKernelClass(table, "CGrGlbls", var->size);
  if (!cls)
    return false;
  // The temporary compiler table owns the alias. Adam owns its fields.
  cls->base_class = var->var_class;
  if (!CmpKernelGlobal(table, "gr", cls, var->data_addr))
    return false;
  const char *names[]{"GR_WIDTH", "GR_HEIGHT", "TEXT_ROWS", "TEXT_COLS",
                      "SPHT_ELEM_CODE", "GR_PEN_BRUSHES_NUM", "GR_SCRN_ZOOM_MAX",
                      "GR_FILE_MAX"};
  for (const char *name : names) {
    auto *define = reinterpret_cast<const CHashDefineStr *>(
        HashSingleTableFind(name, adam_source_table, HTT_DEFINE_STR));
    if (!define || !CmpDefine(table, name, define->data))
      return false;
  }
  return AdamGraphicsArrays(adam_source_table,table,adam_palette_arrays) &&
         AdamGraphicsArrays(adam_source_table,table,adam_math_arrays) &&
         AdamMemAOTHeaders(table);
}

static bool AdamSourceLoad(const char *file,CExeCode **retained_code,int64_t flags=0,
                           const CExeGlblAlias *glbl_alias=nullptr)
{
  SerialPutS("UnholyOS: loading Adam source ");
  SerialPutS(file);
  SerialPutS("\r\n");
  // A missing include is normally treated as empty by the HolyC lexer.
  auto *source=FileReadCpp(file,nullptr,nullptr);
  if (!source)
    return false;
  Free(source);
  const uint64_t name=reinterpret_cast<uintptr_t>(file);
  auto *program=MStrPrintCpp(
      "#exe {Option(OPTf_WARN_PAREN,ON);Option(OPTf_WARN_DUP_TYPES,ON);}\n"
      "#include \"%s\";",1,&name);
  if (!program)
    return false;
  const auto result=ExePutSRetained(program,file,flags,nullptr,retained_code,glbl_alias);
  Free(program);
  return result.okay && !result.exception;
}

// The original MakeAdam.HC also loads graphics, DolDoc and the remaining
// Adam subsystems. Compile the implemented original sources in
// their reference order before starting the native desktop providers.
bool MakeAdam()
{
  auto *task = CurrentTask();
  auto *old_fun = task->last_fun;
  auto *kernel = task->hash_table;
  auto *code_heap = task->code_heap;
  auto *data_heap = task->data_heap;
  const auto code_used = code_heap->used_u8s;
  const auto data_used = data_heap->used_u8s;
  auto *table = HashTableNew(1024, data_heap);
  if (!table)
    return false;
  table->next = kernel;
  task->hash_table = table;
  CExeCode *retained_code = nullptr;
  uintptr_t old_palette=0;
  bool graphics_prepared=false;

  auto fail = [&](const char *file) {
    if (graphics_prepared)
      GrInitAbort(old_palette);
    // No child may inherit partially initialized compiler symbols.
    task->hash_table = kernel;
    task->last_fun = old_fun;
    AdamSourceDel(table, kernel);
    while (retained_code) {
      auto *record = retained_code;
      retained_code = record->next;
      Free(record->machine);
      Free(record);
    }
    SerialPutS("UnholyOS: Adam source failed ");
    SerialPutS(file);
    SerialPutS("\r\n");
    SerialPutS("UnholyOS: Adam source rollback, code bytes ");
    SerialPutHex(code_heap->used_u8s - code_used);
    SerialPutS(", data bytes ");
    SerialPutHex(data_heap == code_heap ? 0 : data_heap->used_u8s - data_used);
    SerialPutS("\r\n");
    return false;
  };

  constexpr const char *ode_source = "/Adam/AMathODE.HC";
  constexpr const char *sprite_source = "/Adam/Gr/GrInitA.HC";
  constexpr const char *graphics_globals = "/Adam/Gr/GrGlbls.HC";
  constexpr const char *palette_source = "/Adam/Gr/GrPalette.HC";
  const char *files[]{"/Adam/AExts.HC", "/Adam/AMath.HC", "/Adam/Training.HC",
                      "/Adam/AMem.HC", "/Adam/TaskRep.HC", ode_source,
                      sprite_source, "/Adam/Gr/Gr.HH", "/Adam/Gr/GrExt.HC",
                      graphics_globals, "/Adam/Gr/GrTextBase.HC", "/Adam/Gr/GrAsm.HC",
                      palette_source, "/Adam/Gr/GrDC.HC"};
  if (!AdamGrDimensions(table))
    return fail(graphics_globals);
  for (const char *file : files) {
    if (!AdamSourceLoad(file,&retained_code))
      return fail(file);
    if (file == graphics_globals && !AdamGrBind(table, data_heap))
      return fail(file);
  }
  if (!GrInitListsReady(table))
    return fail(sprite_source);
  auto *rainbow=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_RAINBOW_10",table,HTT_DEFINE_STR));
  if (!rainbow || rainbow->cnt!=10 || !rainbow->data || !rainbow->sub_idx ||
      !AdamGraphicsArrays(table,nullptr,adam_palette_arrays))
    return fail(palette_source);

  auto *factor = reinterpret_cast<CHashGlblVar *>(
      HashSingleTableFind("ode_alloced_factor", table, HTT_GLBL_VAR));
  if (!factor || !factor->data_addr || factor->size != int64_t(sizeof(COdeF64)) ||
      ClassRawType(*factor->var_class) != RT_F64)
    return fail(ode_source);
  // Compile the entire file before its GrInit2 entry changes the shared gr.
  constexpr const char *graphics_init="/Adam/Gr/GrInitB.HC";
  if (!AdamSourceLoad(graphics_init,&retained_code,CCF_JUST_LOAD))
    return fail(graphics_init);
  if (!GrInitPrepare(table,&old_palette))
    return fail(graphics_init);
  graphics_prepared=true;
  constexpr const char *graphics_math="/Adam/Gr/GrMath.HC";
  if (!AdamSourceLoad(graphics_math,&retained_code) ||
      !AdamGraphicsArrays(table,nullptr,adam_math_arrays))
    return fail(graphics_math);
  constexpr const char *graphics_screen="/Adam/Gr/GrScrn.HC";
  if (!AdamSourceLoad(graphics_screen,&retained_code))
    return fail(graphics_screen);
  constexpr const char *graphics_bitmap="/Adam/Gr/GrBitMap.HC";
  if (!AdamSourceLoad(graphics_bitmap,&retained_code))
    return fail(graphics_bitmap);
  constexpr const char *graphics_primitives="/Adam/Gr/GrPrimatives.HC";
  if (!AdamSourceLoad(graphics_primitives,&retained_code))
    return fail(graphics_primitives);
  constexpr const char *graphics_composites="/Adam/Gr/GrComposites.HC";
  if (!AdamSourceLoad(graphics_composites,&retained_code))
    return fail(graphics_composites);
  constexpr const char *screencast="/Adam/Gr/ScrnCast.HC";
  if (!AdamSourceLoad(screencast,&retained_code))
    return fail(screencast);
  constexpr const char *sprite_records="/Adam/Gr/SpriteNew.HC";
  if (!CmpDefine(table,"SPE_ABORT","(-1)") || !CmpDefine(table,"SPE_EXIT","0") ||
      !CmpDefine(table,"SPE_CONT","1") || !AdamSourceLoad(sprite_records,&retained_code))
    return fail(sprite_records);
  constexpr const char *sprite_plot="/Adam/Gr/GrSpritePlot.HC";
  if (!AdamSourceLoad(sprite_plot,&retained_code))
    return fail(sprite_plot);
  constexpr const char *sprite_mesh="/Adam/Gr/SpriteMesh.HC";
  if (!AdamSourceLoad(sprite_mesh,&retained_code))
    return fail(sprite_mesh);
  constexpr const char *sprite_bitmap="/Adam/Gr/SpriteBitMap.HC";
  if (!AdamSourceLoad(sprite_bitmap,&retained_code))
    return fail(sprite_bitmap);
  auto *bitmap_menu=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_SPRITE_BITMAP_MENU",table,HTT_DEFINE_STR));
  if (!bitmap_menu || bitmap_menu->cnt!=27 || !bitmap_menu->data || !bitmap_menu->sub_idx)
    return fail(sprite_bitmap);
  constexpr const char *sprite_code="/Adam/Gr/SpriteCode.HC";
  if (!AdamSourceLoad(sprite_code,&retained_code))
    return fail(sprite_code);
  constexpr const char *sprite_sidebar="/Adam/Gr/SpriteSideBar.HC";
  if (!AdamSourceLoad(sprite_sidebar,&retained_code))
    return fail(sprite_sidebar);
  constexpr const char *sprite_edit="/Adam/Gr/SpriteEd.HC";
  if (!AdamSourceLoad(sprite_edit,&retained_code))
    return fail(sprite_edit);
  auto *edit_menu=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_SPRITE_ED_MENU",table,HTT_DEFINE_STR));
  if (!edit_menu || edit_menu->cnt!=15 || !edit_menu->data || !edit_menu->sub_idx)
    return fail(sprite_edit);
  constexpr const char *sprite_main="/Adam/Gr/SpriteMain.HC";
  if (!AdamSourceLoad(sprite_main,&retained_code))
    return fail(sprite_main);
  auto *vertices=AdamMeshClipboard<CMeshEdVertex>(table,"sys_clip_vertex_head","CMeshEdVertex");
  auto *triangles=AdamMeshClipboard<CMeshEdTri>(table,"sys_clip_tri_head","CMeshEdTri");
  if (!vertices || !triangles)
    return fail(sprite_mesh);
  constexpr const char *graphics_end="/Adam/Gr/GrEnd.HC";
  auto *keys=reinterpret_cast<CKeyDevGlbls *>(CmpSysExport("keydev"));
  if (!keys || !keys->fp_ctrl_alt_cbs)
    return fail(graphics_end);
  auto &zoom_cb=keys->fp_ctrl_alt_cbs['Z'-'A'];
  auto &clip_cb=keys->fp_ctrl_alt_cbs['S'-'A'];
  const auto old_zoom_cb=zoom_cb,old_clip_cb=clip_cb;
  auto shortcut=[&](const char *name,uintptr_t entry) {
    auto *fun=reinterpret_cast<const CHashFun *>(HashSingleTableFind(name,table,HTT_FUN));
    return fun && entry && reinterpret_cast<uintptr_t>(fun->exe_addr)==entry;
  };
  const char *failed=nullptr;
  if (!AdamSourceLoad(graphics_end,&retained_code) ||
      !shortcut("CtrlAltZ",zoom_cb) || !shortcut("CtrlAltS",clip_cb))
    failed=graphics_end;
  constexpr const char *sound="/Adam/ASnd.HC";
  struct {
    const char *name;
    CHashFun *source;
    uint8_t *native;
  } effects[]{{"Noise",nullptr,nullptr},{"Sweep",nullptr,nullptr}};
  if (!failed) {
    auto *music_data=reinterpret_cast<uint8_t *>(CmpSysExport("music"));
    const CExeGlblAlias sound_music{"music",music_data,sizeof(CMusicGlbls)};
    if (!music_data || !AdamSourceLoad(sound,&retained_code,CCF_JUST_LOAD,&sound_music))
      failed=sound;
    else if (const auto *var=AdamSourceGlobal(table,"music");
             !var || var->data_addr!=music_data || var->flags!=(GVF_ALIAS|GVF_IMPORT))
      failed=sound;
    for (auto &effect:effects) {
      effect.source=reinterpret_cast<CHashFun *>(HashSingleTableFind(effect.name,table,HTT_FUN));
      effect.native=reinterpret_cast<uint8_t *>(CmpSysExport(effect.name));
      if (!effect.source || !effect.source->exe_addr || !effect.native)
        failed=sound;
    }
  }
  if (!failed && !LoadDocDefines())
    failed="/Adam/ADefine.cpp";
  // The graphics bindings replace source entry points with native adapters.
  // Install them after the last source file that can fail to load.
  if (!failed && !GrInitStart(table))
    failed=graphics_init;
  if (failed) {
    // The descriptions and IRQ modes of the two registrations match GrEnd.cpp.
    zoom_cb=old_zoom_cb;
    clip_cb=old_clip_cb;
    return fail(failed);
  }
  // The native spawners release the frame and restore mute if Spawn fails.
  for (auto &effect:effects)
    effect.source->exe_addr=effect.native;
  MeshClipBind(vertices,triangles);
  gr_point_offsets={
      reinterpret_cast<const int64_t *>(AdamSourceGlobal(table,"gr_x_offsets")->data_addr),
      reinterpret_cast<const int64_t *>(AdamSourceGlobal(table,"gr_y_offsets")->data_addr)};
  // The native window manager smooths the budget in Adam's HolyC storage.
  ode_alloced_factor_ptr = reinterpret_cast<COdeF64 *>(factor->data_addr);

  // The idle task was created before the compiler was loaded.
  CurrentCPU()->idle_task->hash_table->next = table;
  adam_source_table = table;
  adam_source_code = retained_code;
  SerialPutS("UnholyOS: Adam source ready, table ");
  SerialPutHex(reinterpret_cast<uintptr_t>(table));
  SerialPutS(", code bytes ");
  SerialPutHex(code_heap->used_u8s - code_used);
  SerialPutS(", data bytes ");
  SerialPutHex(data_heap == code_heap ? 0 : data_heap->used_u8s - data_used);
  SerialPutS(", retained code ");
  SerialPutHex(reinterpret_cast<uintptr_t>(adam_source_code));
  SerialPutS("\r\n");
  return true;
}
