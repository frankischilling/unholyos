#include "MakeGr.hpp"
#include "../MakeAdam.hpp"
#include "../../Kernel/KernelB.hpp"
#include "../../Compiler/CompilerA.hpp"
#include "../../Compiler/CompilerB.hpp"
#include "../../Compiler/RuntimeHeaders.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"
#include "SpriteMesh.hpp"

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

bool GrAOTHeaders(CHashTable *source,CHashTable *table)
{
  const auto *var=AdamSourceGlobal(source,"gr");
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
        HashSingleTableFind(name, source, HTT_DEFINE_STR));
    if (!define || !CmpDefine(table, name, define->data))
      return false;
  }
  return AdamGraphicsArrays(source,table,adam_palette_arrays) &&
         AdamGraphicsArrays(source,table,adam_math_arrays);
}

const char *MakeGr(CHashTable *table,CExeCode **retained_code,CGrStartup &startup)
{
  constexpr const char *sprite_source="/Adam/Gr/GrInitA.HC";
  constexpr const char *graphics_globals="/Adam/Gr/GrGlbls.HC";
  constexpr const char *palette_source="/Adam/Gr/GrPalette.HC";
  const char *files[]{sprite_source,"/Adam/Gr/Gr.HH","/Adam/Gr/GrExt.HC",
                      graphics_globals,"/Adam/Gr/GrTextBase.HC","/Adam/Gr/GrAsm.HC",
                      palette_source,"/Adam/Gr/GrDC.HC"};
  if (!AdamGrDimensions(table))
    return graphics_globals;
  for (const char *file : files) {
    if (!AdamSourceLoad(file,retained_code))
      return file;
    if (file==graphics_globals && !AdamGrBind(table,CurrentTask()->data_heap))
      return file;
  }
  if (!GrInitListsReady(table))
    return sprite_source;
  auto *rainbow=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_RAINBOW_10",table,HTT_DEFINE_STR));
  if (!rainbow || rainbow->cnt!=10 || !rainbow->data || !rainbow->sub_idx ||
      !AdamGraphicsArrays(table,nullptr,adam_palette_arrays))
    return palette_source;

  // Compile the entire file before its GrInit2 entry changes the shared gr.
  constexpr const char *graphics_init="/Adam/Gr/GrInitB.HC";
  if (!AdamSourceLoad(graphics_init,retained_code,CCF_JUST_LOAD))
    return graphics_init;
  if (!GrInitPrepare(table,&startup.old_palette))
    return graphics_init;
  startup.prepared=true;
  constexpr const char *graphics_math="/Adam/Gr/GrMath.HC";
  if (!AdamSourceLoad(graphics_math,retained_code) ||
      !AdamGraphicsArrays(table,nullptr,adam_math_arrays))
    return graphics_math;
  constexpr const char *graphics_bitmap="/Adam/Gr/GrBitMap.HC";
  if (!AdamSourceLoad(graphics_bitmap,retained_code))
    return graphics_bitmap;
  constexpr const char *graphics_primitives="/Adam/Gr/GrPrimatives.HC";
  if (!AdamSourceLoad(graphics_primitives,retained_code))
    return graphics_primitives;
  constexpr const char *graphics_composites="/Adam/Gr/GrComposites.HC";
  if (!AdamSourceLoad(graphics_composites,retained_code))
    return graphics_composites;
  constexpr const char *sprite_records="/Adam/Gr/SpriteNew.HC";
  if (!CmpDefine(table,"SPE_ABORT","(-1)") || !CmpDefine(table,"SPE_EXIT","0") ||
      !CmpDefine(table,"SPE_CONT","1") || !AdamSourceLoad(sprite_records,retained_code))
    return sprite_records;
  constexpr const char *sprite_plot="/Adam/Gr/GrSpritePlot.HC";
  if (!AdamSourceLoad(sprite_plot,retained_code))
    return sprite_plot;
  constexpr const char *sprite_mesh="/Adam/Gr/SpriteMesh.HC";
  if (!AdamSourceLoad(sprite_mesh,retained_code))
    return sprite_mesh;
  constexpr const char *sprite_bitmap="/Adam/Gr/SpriteBitMap.HC";
  if (!AdamSourceLoad(sprite_bitmap,retained_code))
    return sprite_bitmap;
  auto *bitmap_menu=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_SPRITE_BITMAP_MENU",table,HTT_DEFINE_STR));
  if (!bitmap_menu || bitmap_menu->cnt!=27 || !bitmap_menu->data || !bitmap_menu->sub_idx)
    return sprite_bitmap;
  constexpr const char *sprite_code="/Adam/Gr/SpriteCode.HC";
  if (!AdamSourceLoad(sprite_code,retained_code))
    return sprite_code;
  constexpr const char *sprite_sidebar="/Adam/Gr/SpriteSideBar.HC";
  if (!AdamSourceLoad(sprite_sidebar,retained_code))
    return sprite_sidebar;
  constexpr const char *sprite_edit="/Adam/Gr/SpriteEd.HC";
  if (!AdamSourceLoad(sprite_edit,retained_code))
    return sprite_edit;
  auto *edit_menu=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_SPRITE_ED_MENU",table,HTT_DEFINE_STR));
  if (!edit_menu || edit_menu->cnt!=15 || !edit_menu->data || !edit_menu->sub_idx)
    return sprite_edit;
  constexpr const char *sprite_main="/Adam/Gr/SpriteMain.HC";
  if (!AdamSourceLoad(sprite_main,retained_code))
    return sprite_main;
  startup.vertices=AdamMeshClipboard<CMeshEdVertex>(table,"sys_clip_vertex_head","CMeshEdVertex");
  startup.triangles=AdamMeshClipboard<CMeshEdTri>(table,"sys_clip_tri_head","CMeshEdTri");
  if (!startup.vertices || !startup.triangles)
    return sprite_mesh;
  return nullptr;
}

const char *MakeGrStart(CHashTable *table,const CGrStartup &startup)
{
  // Publish native adapters only after all startup source files have loaded.
  if (!GrInitStart(table))
    return "/Adam/Gr/GrInitB.HC";
  auto *line=reinterpret_cast<CHashFun *>(HashSingleTableFind("GrHLine",table,HTT_FUN));
  if (line && line->exe_addr && line->cls.sym.dbg_info)
    GrBindHLineSource(*line);
  line=reinterpret_cast<CHashFun *>(HashSingleTableFind("GrVLine",table,HTT_FUN));
  if (line && line->exe_addr && line->cls.sym.dbg_info)
    GrBindVLineSource(*line);
  MeshClipBind(startup.vertices,startup.triangles);
  gr_point_offsets={
      reinterpret_cast<const int64_t *>(AdamSourceGlobal(table,"gr_x_offsets")->data_addr),
      reinterpret_cast<const int64_t *>(AdamSourceGlobal(table,"gr_y_offsets")->data_addr)};
  return nullptr;
}

void MakeGrAbort(const CGrStartup &startup)
{
  if (startup.prepared)
    GrInitAbort(startup.old_palette);
}
