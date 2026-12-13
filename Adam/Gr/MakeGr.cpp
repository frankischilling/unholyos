#include "MakeGr.hpp"
#include "../../Kernel/KernelB.hpp"
#include "../../Compiler/CompilerA.hpp"
#include "../../Compiler/CompilerB.hpp"
#include "../../Compiler/RuntimeHeaders.hpp"
#include "GrExt.hpp"
#include "GrGlbls.hpp"
#include "SpriteMesh.hpp"

extern "C" {
uintptr_t gr_hline_source, gr_vline_source;
uintptr_t gr_plot_source, gr_peek_source, gr_plot3b_source, gr_plot3_source;
void GrHLineGuestHC(), GrVLineGuestHC();
void GrPlotGuestHC(), GrPeekGuestHC(), GrPlot3BGuestHC(), GrPlot3GuestHC();
void Code2SpriteElemHC(), Code2SpriteHC();
void MeshVertexNewGuestHC();
void MeshTriNewGuestHC();
void MeshVertexFindScrPtGuestHC();
void MeshVertexFindNumGuestHC();
void MeshTriDelGuestHC();
void MeshVertexDelGuestHC();
void MeshFenceGuestHC();
void MeshPolygonGuestHC();
void MeshPrismGuestHC();
void MeshVertexSelAllGuestHC();
void MeshTriSelAllGuestHC();
void MeshVertexIgnoreSetGuestHC();
void MeshP0CaptureGuestHC();
void MeshP0OffsetGuestHC();
void MeshVertexSelRectGuestHC();
void MeshTriSelRectGuestHC();
void MeshSelCntGuestHC();
void MeshSwapAxesGuestHC();
void MeshInvertAxisGuestHC();
void MeshTransformSelGuestHC();
void MeshColorTrisGuestHC();
void MeshRevTrisGuestHC();
void MeshRecalcCxCyGuestHC();
void MeshCurSnapGuestHC();
void MeshScaleZoomGuestHC();
void MeshMPDrawItHC();
void MeshW2SGuestHC();
void MeshS2WGuestHC();
void MeshSetW2SGuestHC();
void MeshCursorWGuestHC();
void MeshClipInitGuestHC();
void MeshClipRstGuestHC();
void MeshClipCopyGuestHC();
void MeshClipCutGuestHC();
void MeshClipDelGuestHC();
void MeshClipPasteGuestHC();
void MeshDrawGuestHC();
void MeshInitGuestHC();
void MeshLoadGuestHC();
void MeshSizeGuestHC();
void MeshSaveGuestHC();
void MeshCleanUpGuestHC();
void MeshUpdateMenuGuestHC();
void SpriteMeshEdGuestHC();
const char *sprite_bitmap_menu;
void GrInit4GuestHC();
void PopUpSpriteBitMapGuestHC();
void GrBitMapEdPrepPersistentDCGuestHC();
void GrBitMapEdTrimToExtentsGuestHC();
void GrBitMapEdAddOutlineGuestHC();
void GrBitMapEdEtchGuestHC();
void SpriteBitMapEdGuestHC();
void SpriteSideBar2SpriteQueHC(), SpriteSideBarPickNewHC();
void SpriteSideBarTask2HC(), SpriteSideBarTaskHC();
void SpriteSetSettingsHC(), SpritePolyPtPlotHC();
void Sprite2SpriteQueHC(), SpriteQue2SpriteHC(), SpriteEdUpdateHC();
void SpriteSetOriginHC(), SpriteTransformCircleHC(), SpriteTransformEllipseHC();
void SpriteTransformRectHC(), SpriteTransformBitMapHC(), SpriteTransformQueHC();
void SpriteQueSelCntHC(), SpriteQueSelAllHC(), SpriteEdTextHC();
const char *sprite_edit_menu;
void GrInit3GuestHC(), PopUpSpriteEdHC(), EdSpriteNewHC(), SpritePtQueNewHC();
void SpriteCtrlPtsDrawHC(), SpriteCtrlPtsMoveHC(), SpriteSelUnselShiftPtsHC();
void SpriteEdHC(), SpriteTransformHC();
void PopUpSpriteMainHC(), PopUpExtentsHC(), SpriteScrnInitHC(), SMLineHC();
void SMArrowHC(), SMPlanarSymmetryHC(), SMRectHC(), SMScrnBitMapHC();
void SMCircleHC(), SMEllipseHC(), SMPolygonHC(), SMPolyLineFamilyHC();
void SMPolyPointHC(), SMTextFamilyHC(), SMBitMapHC(), SMMeshHC();
void SMShiftableMeshHC(), SMTaskTitleSetHC(), SpriteMainEdHC(), EdSpriteInsHC();
void EdSpriteEdHC();
}

// GrPrimativesPoints.asm reads the packed HolyC color and context directly.
static_assert(offsetof(CDC, bkcolor) == 164 && offsetof(CDC, brush) == 192 &&
              offsetof(CDC, thick) == 228 &&
              offsetof(CDC, collision_cnt) == 304 &&
              offsetof(CDC, win_task) == 368);
static_assert(offsetof(CTask, pix_left) == 0xD0 &&
              offsetof(CTask, pix_right) == 0xD8 &&
              offsetof(CTask, pix_top) == 0xE8 &&
              offsetof(CTask, pix_bottom) == 0xF0);
static_assert(DCF_TRANSFORMATION == 0x100 && DCF_SYMMETRY == 0x200 &&
              DCF_LOCATE_NEAREST == 0x800 && DCF_DONT_DRAW == 0x1000 &&
              DCF_SCRN_BITMAP == 0x4000 && DCF_RECORD_EXTENTS == 0x10000 &&
              DCF_ON_TOP == 0x20000);
static_assert(ROPB_EQU == 0 && ROPB_XOR == 1 && ROPB_COLLISION == 2 &&
              ROPB_MONO == 3 && ROPF_DITHER == 0x40000000 &&
              ROPF_PROBABILITY_DITHER == 0x80000000 && TRANSPARENT == 0xFF);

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

static constexpr CAdamGraphicsArray adam_sprite_arrays[]{
    {"polypt_map", "U8", 9}, {"sprite_elem_base_sizes", "I64", SPT_TYPES_NUM}};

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
  constexpr const char *text_base_source = "/Adam/Gr/GrTextBase.HC";
  constexpr const char *palette_source = "/Adam/Gr/GrPalette.HC";
  constexpr const char *dc_source = "/Adam/Gr/GrDC.HC";
  const char *files[]{sprite_source,    "/Adam/Gr/Gr.HH", "/Adam/Gr/GrExt.HC",
                      graphics_globals, text_base_source, "/Adam/Gr/GrAsm.HC",
                      palette_source,   dc_source};
  static constexpr CAdamKernelSource text_base[]{
      {"TextPrint", 5, true}, {"TextBorder", 7}, {"TextRect", 5}};
  static constexpr CAdamKernelSource palette[]{
      {"GrPaletteIndicesSet", 0}, {"GrPaletteColorSet", 2},
      {"GrPaletteColorGet", 1},   {"GrPaletteGet", 1},
      {"GrPaletteSet", 1},        {"PaletteSetStd", 0}};
  if (!AdamGrDimensions(table))
    return graphics_globals;
  for (const char *file : files) {
    if (!AdamSourceLoad(file,retained_code))
      return file;
    if (file==graphics_globals && !AdamGrBind(table,CurrentTask()->data_heap))
      return file;
    if (file == text_base_source &&
        !AdamStageKernelSources(table, startup.text_base, text_base))
      return file;
    if (file == palette_source &&
        !AdamStageKernelSources(table, startup.palette, palette))
      return file;
  }
  static constexpr CAdamKernelSource contexts[]{{"Mat4x4MulXYZ", 4},
                                                {"DCTransform", 4},
                                                {"Mat4x4IdentEqu", 1},
                                                {"Mat4x4IdentNew", 1},
                                                {"Mat4x4NormSqr65536", 1},
                                                {"DCMat4x4Set", 2},
                                                {"DCLighting", 5},
                                                {"DCFill", 2},
                                                {"DCClear", 1},
                                                {"DCRst", 1},
                                                {"DCExtentsInit", 1},
                                                {"DCAlias", 2},
                                                {"DCNew", 4},
                                                {"DCDel", 1},
                                                {"DCSize", 1},
                                                {"DCDepthBufRst", 1},
                                                {"DCDepthBufAlloc", 1},
                                                {"DCCopy", 2},
                                                {"DCMono", 4},
                                                {"DCColorChg", 3},
                                                {"DCSave", 3},
                                                {"DCLoad", 3},
                                                {"GRWrite", 3},
                                                {"GRRead", 2},
                                                {"DocGR", 2},
                                                {"DCScrnCapture", 2}};
  if (!AdamStageKernelSources(table, startup.contexts, contexts))
    return dc_source;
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
  startup.prepared = true;
  constexpr const char *graphics_math = "/Adam/Gr/GrMath.HC";
  static constexpr CAdamKernelSource geometry[]{{"Line", 10},
                                                {"Mat4x4MulMat4x4Equ", 3},
                                                {"Mat4x4MulMat4x4New", 3},
                                                {"Mat4x4Equ", 2},
                                                {"Mat4x4New", 2},
                                                {"Mat4x4RotX", 2},
                                                {"Mat4x4RotY", 2},
                                                {"Mat4x4RotZ", 2},
                                                {"Mat4x4Scale", 2},
                                                {"DCThickScale", 1},
                                                {"Mat4x4TranslationEqu", 4},
                                                {"Mat4x4TranslationAdd", 4},
                                                {"DCSymmetrySet", 5},
                                                {"DCSymmetry3Set", 10},
                                                {"DCReflect", 4},
                                                {"Circle", 9},
                                                {"Ellipse", 11},
                                                {"RegPoly", 12},
                                                {"D3I32Dist", 2},
                                                {"D3I32DistSqr", 2},
                                                {"D3I32Norm", 1},
                                                {"D3I32NormSqr", 1},
                                                {"Bezier2", 4},
                                                {"Bezier3", 4},
                                                {"BSpline2", 5},
                                                {"BSpline3", 5},
                                                {"ClipLine", 8}};
  if (!AdamSourceLoad(graphics_math, retained_code) ||
      !AdamGraphicsArrays(table, nullptr, adam_math_arrays) ||
      !AdamStageKernelSources(table, startup.geometry, geometry))
    return graphics_math;
  constexpr const char *graphics_bitmap = "/Adam/Gr/GrBitMap.HC";
  auto kernel_adapter = [](const char *name, uint32_t argc, const char *entry,
                           const char *source) {
    return CAdamAdapter{name, argc,
                        reinterpret_cast<void (*)()>(CmpSysExport(entry)),
                        reinterpret_cast<uintptr_t *>(CmpSysExport(source))};
  };
  const CAdamAdapter bitmap_adapters[]{
      kernel_adapter("GrBlot", 4, "GrBlot", "gr_blot_source"),
      kernel_adapter("DCDiff", 2, "DCDiff", "dc_diff_source"),
      {"GrHLine", 6, GrHLineGuestHC, &gr_hline_source},
      {"GrVLine", 6, GrVLineGuestHC, &gr_vline_source}};
  for (const auto &adapter : bitmap_adapters)
    if (!adapter.entry || !adapter.source)
      return graphics_bitmap;
  static constexpr CAdamKernelSource bitmap[]{{"GrPlot0", 3},
                                              {"GrPeek0", 3},
                                              {"GrBitMap4ToBitMap8", 4},
                                              {"GrBitMap1ToBitMap8", 4},
                                              {"DCExt", 6},
                                              {"GrPutChar", 4},
                                              {"GrPutS", 4},
                                              {"GrVPutS", 4},
                                              {"GrPrint", 4, true},
                                              {"GrVPrint", 4, true},
                                              {"GrRect", 5},
                                              {"GrRayLenMinus", 3},
                                              {"GrRayLen", 5}};
  if (!AdamSourceLoad(graphics_bitmap, retained_code) ||
      !AdamStageSources(table, startup.bitmap_adapters, bitmap_adapters) ||
      !AdamStageKernelSources(table, startup.bitmap, bitmap))
    return graphics_bitmap;
  constexpr const char *graphics_primitives="/Adam/Gr/GrPrimatives.HC";
  const CAdamAdapter points[]{
      {"GrPlot", 3, GrPlotGuestHC, &gr_plot_source},
      {"GrPeek", 3, GrPeekGuestHC, &gr_peek_source},
      {"GrPlot3B", 4, GrPlot3BGuestHC, &gr_plot3b_source},
      {"GrPlot3", 4, GrPlot3GuestHC, &gr_plot3_source},
      kernel_adapter("GrFloodFill", 6, "__unholyos_holyc.GrFloodFillGuest",
                     "gr_flood_fill_source"),
      kernel_adapter("GrLine", 7, "__unholyos_holyc.GrLineGuest",
                     "gr_line_source"),
      kernel_adapter("GrBlot3", 5, "__unholyos_holyc.GrBlot3Guest",
                     "gr_blot3_source")};
  for (const auto &adapter : points)
    if (!adapter.entry || !adapter.source)
      return graphics_primitives;
  static constexpr CAdamKernelSource primitives[]{
      {"GrClamp", 7},        {"DCClipLine", 7},       {"GrPlot1", 3},
      {"GrFloodFillRay", 5}, {"GrFillSemiCircle", 6}, {"GrFillCircle", 5},
      {"GrLinePlot0", 4},    {"GrLinePlot", 4},       {"GrCircle", 7},
      {"GrEllipse", 9},      {"GrRegPoly", 10},       {"Gr2Bezier", 2},
      {"Gr3Bezier", 2},      {"Gr2BSpline", 4},       {"Gr3BSpline", 4},
      {"GrLineFat3", 9},     {"GrLine3", 9},          {"GrPutChar3", 5},
      {"GrPrint3", 5, true}, {"GrVPrint3", 5, true},  {"GrEllipse3", 10},
      {"GrCircle3", 8},      {"GrRegPoly3", 11},      {"GrFloodFill3", 5},
      {"Gr2Bezier3", 2},     {"Gr3Bezier3", 2},       {"Gr2BSpline3", 4},
      {"Gr3BSpline3", 4},    {"GrFillTri0", 4}};
  if (!AdamSourceLoad(graphics_primitives, retained_code) ||
      !AdamStageSources(table, startup.points, points) ||
      !AdamStageKernelSources(table, startup.primitives, primitives))
    return graphics_primitives;
  constexpr const char *graphics_composites = "/Adam/Gr/GrComposites.HC";
  static constexpr CAdamKernelSource composites[]{
      {"GrFillPoly3", 3},    {"GrRectB", 5},   {"GrRect3", 6},
      {"GrBorder", 7},       {"GrArrow3", 10}, {"GrTextBox3", 6},
      {"GrTextDiamond3", 6}, {"Gr3Mesh", 5}};
  static constexpr CAdamKernelSource cursors[]{{"DrawStdMs", 3},
                                               {"DrawWaitMs", 3}};
  static constexpr CAdamKernelSource captures[]{{"GRScrnCaptureRead", 4},
                                                {"GRScrnCaptureWrite", 2}};
  if (!AdamSourceLoad(graphics_composites, retained_code) ||
      !AdamStageKernelSources(table, startup.composites, composites) ||
      !AdamStageKernelSources(table, startup.cursors, cursors) ||
      !AdamStageKernelSources(table, startup.captures, captures))
    return graphics_composites;
  // GrComposites.HC installed the original DrawStdMs while it loaded.
  const auto &cursor = startup.cursors[0];
  if (gr.fp_draw_ms == reinterpret_cast<uintptr_t>(cursor.original))
    gr.fp_draw_ms = reinterpret_cast<uintptr_t>(cursor.fun->exe_addr);
  constexpr const char *sprite_records = "/Adam/Gr/SpriteNew.HC";
  static constexpr CAdamKernelSource records[]{
      {"SpriteElemQuedBaseSize", 1}, {"SpriteElemSize", 1}, {"SpriteSize", 1},
      {"SpriteTypeMask", 1},         {"SpriteSelAll", 2},   {"DC2Sprite", 1},
      {"SpriteElem2Summary", 1}};
  if (!CmpDefine(table, "SPE_ABORT", "(-1)") ||
      !CmpDefine(table, "SPE_EXIT", "0") ||
      !CmpDefine(table, "SPE_CONT", "1") ||
      !AdamSourceLoad(sprite_records, retained_code) ||
      !AdamGraphicsArrays(table, nullptr, adam_sprite_arrays) ||
      !AdamStageKernelSources(table, startup.sprite_records, records))
    return sprite_records;
  startup.sprite_sizes =
      reinterpret_cast<const int64_t **>(CmpSysExport("sprite_source_sizes"));
  if (!startup.sprite_sizes)
    return sprite_records;
  const auto *sizes = reinterpret_cast<const int64_t *>(
      AdamSourceGlobal(table, "sprite_elem_base_sizes")->data_addr);
  startup.old_sprite_sizes =
      __atomic_exchange_n(startup.sprite_sizes, sizes, __ATOMIC_ACQ_REL);
  constexpr const char *sprite_plot = "/Adam/Gr/GrSpritePlot.HC";
  static constexpr CAdamKernelSource plot[]{
      {"Sprite3", 6},       {"Sprite3B", 5},  {"Sprite3Mat4x4B", 6},
      {"Sprite3XB", 6},     {"Sprite3YB", 6}, {"Sprite3ZB", 6},
      {"SpriteExtents", 5}, {"Sprite2DC", 1}, {"SpriteInterpolate", 3},
      {"DocSprite", 3},     {"Sprite", 2}};
  if (!AdamSourceLoad(sprite_plot, retained_code) ||
      !AdamStageKernelSources(table, startup.sprite_plot, plot))
    return sprite_plot;
  constexpr const char *sprite_mesh = "/Adam/Gr/SpriteMesh.HC";
  static constexpr CAdamAdapter mesh[]{
      {"MeshVertexNew", 4, MeshVertexNewGuestHC},
      {"MeshTriNew", 5, MeshTriNewGuestHC},
      {"MeshVertexFindScrPt", 3, MeshVertexFindScrPtGuestHC},
      {"MeshVertexFindNum", 2, MeshVertexFindNumGuestHC},
      {"MeshTriDel", 2, MeshTriDelGuestHC},
      {"MeshVertexDel", 2, MeshVertexDelGuestHC},
      {"MeshFence", 1, MeshFenceGuestHC},
      {"MeshPolygon", 4, MeshPolygonGuestHC},
      {"MeshPrism", 1, MeshPrismGuestHC},
      {"MeshVertexSelAll", 2, MeshVertexSelAllGuestHC},
      {"MeshTriSelAll", 2, MeshTriSelAllGuestHC},
      {"MeshVertexIgnoreSet", 2, MeshVertexIgnoreSetGuestHC},
      {"MeshP0Capture", 1, MeshP0CaptureGuestHC},
      {"MeshP0Offset", 4, MeshP0OffsetGuestHC},
      {"MeshVertexSelRect", 6, MeshVertexSelRectGuestHC},
      {"MeshTriSelRect", 6, MeshTriSelRectGuestHC},
      {"MeshSelCnt", 1, MeshSelCntGuestHC},
      {"MeshSwapAxes", 3, MeshSwapAxesGuestHC},
      {"MeshInvertAxis", 2, MeshInvertAxisGuestHC},
      {"MeshTransformSel", 1, MeshTransformSelGuestHC},
      {"MeshColorTris", 1, MeshColorTrisGuestHC},
      {"MeshRevTris", 1, MeshRevTrisGuestHC},
      {"MeshRecalcCxCy", 2, MeshRecalcCxCyGuestHC},
      {"MeshCurSnap", 1, MeshCurSnapGuestHC},
      {"MeshScaleZoom", 2, MeshScaleZoomGuestHC},
      {"MPDrawIt", 1, MeshMPDrawItHC},
      {"MeshW2S", 2, MeshW2SGuestHC},
      {"MeshS2W", 2, MeshS2WGuestHC},
      {"MeshSetW2S", 2, MeshSetW2SGuestHC},
      {"MeshCursorW", 5, MeshCursorWGuestHC},
      {"MeshClipInit", 0, MeshClipInitGuestHC},
      {"MeshClipRst", 0, MeshClipRstGuestHC},
      {"MeshClipCopy", 1, MeshClipCopyGuestHC},
      {"MeshClipCut", 1, MeshClipCutGuestHC},
      {"MeshClipDel", 1, MeshClipDelGuestHC},
      {"MeshClipPaste", 1, MeshClipPasteGuestHC},
      {"DrawIt", 2, MeshDrawGuestHC},
      {"MeshInit", 2, MeshInitGuestHC},
      {"MeshLoad", 2, MeshLoadGuestHC},
      {"MeshSize", 1, MeshSizeGuestHC},
      {"MeshSave", 2, MeshSaveGuestHC},
      {"MeshCleanUp", 1, MeshCleanUpGuestHC},
      {"MeshUpdateMenu", 1, MeshUpdateMenuGuestHC},
      {"SpriteMeshEd", 3, SpriteMeshEdGuestHC}};
  if (!AdamSourceLoad(sprite_mesh, retained_code) ||
      !AdamStageSources(table, startup.mesh, mesh))
    return sprite_mesh;
  constexpr const char *sprite_bitmap = "/Adam/Gr/SpriteBitMap.HC";
  static constexpr CAdamAdapter bitmap_editor[]{
      {"GrInit4", 0, GrInit4GuestHC},
      {"PopUpSpriteBitMap", 2, PopUpSpriteBitMapGuestHC},
      {"GrBitMapEdPrepPersistentDC", 4, GrBitMapEdPrepPersistentDCGuestHC},
      {"GrBitMapEdTrimToExtents", 6, GrBitMapEdTrimToExtentsGuestHC},
      {"GrBitMapEdAddOutline", 4, GrBitMapEdAddOutlineGuestHC},
      {"GrBitMapEdEtch", 3, GrBitMapEdEtchGuestHC},
      {"SpriteBitMapEd", 9, SpriteBitMapEdGuestHC}};
  if (!AdamSourceLoad(sprite_bitmap, retained_code) ||
      !AdamStageSources(table, startup.bitmap_editor, bitmap_editor))
    return sprite_bitmap;
  auto *bitmap_menu=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_SPRITE_BITMAP_MENU",table,HTT_DEFINE_STR));
  if (!bitmap_menu || bitmap_menu->cnt != 27 || !bitmap_menu->data ||
      !bitmap_menu->sub_idx || !bitmap_menu->sub_idx[0])
    return sprite_bitmap;
  startup.bitmap_menu = bitmap_menu->sub_idx[0];
  constexpr const char *sprite_code = "/Adam/Gr/SpriteCode.HC";
  static constexpr CAdamKernelSource write[]{
      {"SpriteElem2Code", 2}, {"Sprite2Code", 2}};
  static constexpr CAdamAdapter read[]{
      {"Code2SpriteElem", 2, Code2SpriteElemHC},
      {"Code2Sprite", 2, Code2SpriteHC}};
  if (!AdamSourceLoad(sprite_code, retained_code) ||
      !AdamStageKernelSources(table, startup.sprite_write, write) ||
      !AdamStageSources(table, startup.sprite_read, read))
    return sprite_code;
  constexpr const char *sprite_sidebar = "/Adam/Gr/SpriteSideBar.HC";
  static constexpr CAdamAdapter sidebar[]{
      {"SpriteSideBar2SpriteQue", 3, SpriteSideBar2SpriteQueHC},
      {"SpriteSideBarPickNew", 3, SpriteSideBarPickNewHC},
      {"SpriteSideBarTask2", 1, SpriteSideBarTask2HC},
      {"SpriteSideBarTask", 3, SpriteSideBarTaskHC}};
  if (!AdamSourceLoad(sprite_sidebar, retained_code) ||
      !AdamStageSources(table, startup.sidebar, sidebar))
    return sprite_sidebar;
  constexpr const char *sprite_edit = "/Adam/Gr/SpriteEd.HC";
  static constexpr CAdamAdapter edit_queue[]{
      {"SpriteSetSettings", 9, SpriteSetSettingsHC},
      {"SpritePolyPtPlot", 4, SpritePolyPtPlotHC},
      {"Sprite2SpriteQue", 1, Sprite2SpriteQueHC},
      {"SpriteQue2Sprite", 2, SpriteQue2SpriteHC},
      {"SpriteEdUpdate", 3, SpriteEdUpdateHC},
      {"SpriteSetOrigin", 4, SpriteSetOriginHC},
      {"SpriteTransformCircle", 2, SpriteTransformCircleHC},
      {"SpriteTransformEllipse", 2, SpriteTransformEllipseHC},
      {"SpriteTransformRect", 3, SpriteTransformRectHC},
      {"SpriteTransformBitMap", 2, SpriteTransformBitMapHC},
      {"SpriteTransformQue", 2, SpriteTransformQueHC},
      {"SpriteQueSelCnt", 2, SpriteQueSelCntHC},
      {"SpriteQueSelAll", 2, SpriteQueSelAllHC},
      {"SpriteEdText", 2, SpriteEdTextHC},
      {"GrInit3", 0, GrInit3GuestHC},
      {"PopUpSpriteEd", 2, PopUpSpriteEdHC},
      {"EdSpriteNew", 2, EdSpriteNewHC},
      {"SpritePtQueNew", 4, SpritePtQueNewHC},
      {"SpriteCtrlPtsDraw", 2, SpriteCtrlPtsDrawHC},
      {"SpriteCtrlPtsMove", 3, SpriteCtrlPtsMoveHC},
      {"SpriteSelUnselShiftPts", 5, SpriteSelUnselShiftPtsHC},
      {"SpriteEd", 6, SpriteEdHC},
      {"SpriteTransform", 2, SpriteTransformHC}};
  if (!AdamSourceLoad(sprite_edit, retained_code) ||
      !AdamStageSources(table, startup.edit_queue, edit_queue))
    return sprite_edit;
  auto *edit_menu=reinterpret_cast<const CHashDefineStr *>(
      HashSingleTableFind("ST_SPRITE_ED_MENU",table,HTT_DEFINE_STR));
  if (!edit_menu || edit_menu->cnt != 15 || !edit_menu->data ||
      !edit_menu->sub_idx || !edit_menu->sub_idx[0])
    return sprite_edit;
  startup.edit_menu = edit_menu->sub_idx[0];
  constexpr const char *sprite_main = "/Adam/Gr/SpriteMain.HC";
  static constexpr CAdamAdapter main_editor[]{
      {"PopUpSpriteMain", 4, PopUpSpriteMainHC},
      {"PopUpExtents", 4, PopUpExtentsHC},
      {"SpriteScrnInit", 3, SpriteScrnInitHC},
      {"SMLine", 6, SMLineHC},
      {"SMArrow", 6, SMArrowHC},
      {"SMPlanarSymmetry", 5, SMPlanarSymmetryHC},
      {"SMRect", 6, SMRectHC},
      {"SMScrnBitMap", 8, SMScrnBitMapHC},
      {"SMCircle", 6, SMCircleHC},
      {"SMEllipse", 6, SMEllipseHC},
      {"SMPolygon", 7, SMPolygonHC},
      {"SMPolyLineFamily", 7, SMPolyLineFamilyHC},
      {"SMPolyPoint", 6, SMPolyPointHC},
      {"SMTextFamily", 12, SMTextFamilyHC},
      {"SMBitMap", 16, SMBitMapHC},
      {"SMMesh", 4, SMMeshHC},
      {"SMShiftableMesh", 8, SMShiftableMeshHC},
      {"SMTaskTitleSet", 1, SMTaskTitleSetHC},
      {"SpriteMainEd", 1, SpriteMainEdHC},
      {"EdSpriteIns", 1, EdSpriteInsHC},
      {"EdSpriteEd", 1, EdSpriteEdHC}};
  if (!AdamSourceLoad(sprite_main, retained_code) ||
      !AdamStageSources(table, startup.main_editor, main_editor))
    return sprite_main;
  startup.vertices=AdamMeshClipboard<CMeshEdVertex>(table,"sys_clip_vertex_head","CMeshEdVertex");
  startup.triangles=AdamMeshClipboard<CMeshEdTri>(table,"sys_clip_tri_head","CMeshEdTri");
  if (!startup.vertices || !startup.triangles)
    return sprite_mesh;
  return nullptr;
}

const char *MakeGrStart(CHashTable *table,const CGrStartup &startup)
{
  // Finish the remaining native adapters after all startup source files have loaded.
  if (!GrInitStart(table))
    return "/Adam/Gr/GrInitB.HC";
  MeshClipBind(startup.vertices,startup.triangles);
  sprite_bitmap_menu = startup.bitmap_menu;
  sprite_edit_menu = startup.edit_menu;
  polypt_map = static_cast<const uint8_t *>(
      AdamSourceGlobal(table, "polypt_map")->data_addr);
  gr_point_offsets={
      reinterpret_cast<const int64_t *>(AdamSourceGlobal(table,"gr_x_offsets")->data_addr),
      reinterpret_cast<const int64_t *>(AdamSourceGlobal(table,"gr_y_offsets")->data_addr)};
  return nullptr;
}

void MakeGrAbort(const CGrStartup &startup)
{
  AdamUnstageSources(startup.main_editor);
  AdamUnstageSources(startup.edit_queue);
  AdamUnstageSources(startup.sidebar);
  AdamUnstageSources(startup.sprite_read);
  AdamUnstageSources(startup.sprite_write);
  AdamUnstageSources(startup.bitmap_editor);
  AdamUnstageSources(startup.mesh);
  AdamUnstageSources(startup.sprite_plot);
  if (startup.sprite_sizes)
    __atomic_store_n(startup.sprite_sizes, startup.old_sprite_sizes,
                     __ATOMIC_RELEASE);
  AdamUnstageSources(startup.sprite_records);
  AdamUnstageSources(startup.captures);
  AdamUnstageSources(startup.cursors);
  AdamUnstageSources(startup.composites);
  AdamUnstageSources(startup.primitives);
  AdamUnstageSources(startup.points);
  AdamUnstageSources(startup.bitmap);
  AdamUnstageSources(startup.bitmap_adapters);
  AdamUnstageSources(startup.geometry);
  if (startup.prepared)
    GrInitAbort(startup.old_palette);
  AdamUnstageSources(startup.contexts);
  AdamUnstageSources(startup.palette);
  AdamUnstageSources(startup.text_base);
}
