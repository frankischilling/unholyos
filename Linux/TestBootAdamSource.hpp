#pragma once

#include "../Adam/ASnd.UHPP"
#include "../Adam/Gr/SpriteMesh.UHPP"
#include "../Kernel/NativeSourceMap.UHPP"
#include "TestBootHomeHeaders.hpp"
#include "TestBootInstallHeaders.hpp"
#include "TestBootJobHeaders.hpp"
#include "TestBootGodHeaders.hpp"
#include "TestBootTaskHeaders.hpp"
#include "TestBootReportHeaders.hpp"
#include "TestBootDiskHeaders.hpp"
#include "TestBootFileManager.hpp"
#include "TestBootWidgetHeaders.hpp"
#include "TestBootMacroHeaders.hpp"
#include "TestBootControlHeaders.hpp"
#include "TestBootInputHeaders.hpp"
#include "TestBootGlobalHeaders.hpp"
#include "TestBootKernelDefines.hpp"
#include "TestBootPopUpHeaders.hpp"
#include "TestBootMathHeaders.hpp"
#include "TestBootCompilerBindings.hpp"
#include "TestBootKernelBindings.hpp"
#include "TestBootMemoryHeaders.hpp"
#include "TestBootProcessorHeaders.hpp"
#include "TestBootSoundHeaders.hpp"

// Count the persistent compiler graph from actual allocation headers rather
// than using the guest's reported startup delta as the expected total.
class CAdamSourceAllocations
{
public:
  CAdamSourceAllocations(CMonitor &vm, const fs::path &dir,
                         uint64_t code_owner, uint64_t data_owner,
                         const CTestHeap &code, const CTestHeap &data)
      : vm(vm), dir(dir), owners{code_owner, data_owner},
        heaps{&code, &data}
  {
  }

  std::array<uint64_t, 2> Verify(uint64_t table,uint64_t graphics,uint64_t music,
                                 uint64_t retained, const CCompilerState &compiler,
                                 const CBootSymbols &symbols,
                                 std::span<const CNativeSourceMap> maps,
                                 bool heap_log,bool mem_rep,const CBootHelpFiles &files)
  {
    help_files=files;
    compiler_payload={compiler.payload_begin,compiler.payload_end};
    kernel_payload=KernelPayloadBounds(vm);
    define_loader=symbols.exports.at("__unholyos_sysv.DefineLstLoadCpp");
    define_list=symbols.exports.at("DefineLstLoad");
    define_print=symbols.exports.at("DefinePrint");
    define_print_end=symbols.exports.at("SysDefinesLoad");
    native_entries={{"GrBlot",compiler.gr_blot_export},{"DCDiff",compiler.dc_diff_export},
                    {"GrFloodFill",symbols.exports.at("GrFloodFill")},
                    {"GrLine",symbols.exports.at("__unholyos_holyc.GrLineGuest")},
                    {"GrBlot3",symbols.exports.at("__unholyos_holyc.GrBlot3Guest")}};
    sprite_sizes_slot = symbols.exports.at("sprite_source_sizes");
    saved_entries = {{"GrBlot", symbols.exports.at("gr_blot_source")},
                     {"DCDiff", symbols.exports.at("dc_diff_source")},
                     {"GrFloodFill", symbols.exports.at("gr_flood_fill_source")},
                     {"GrLine", symbols.exports.at("gr_line_source")},
                     {"GrBlot3", symbols.exports.at("gr_blot3_source")}};
    auto bind=[&](const std::string &name) {
      const auto entry=symbols.exports.at("__unholyos_holyc."+name+"Guest");
      Check(Contains(compiler_payload,entry,1),
            (name+" adapter is outside the compiler module").c_str());
      native_entries.emplace(name,entry);
    };
    for (const auto *name : adam_math_names)
      bind(name);
    for (const auto *name : adam_ode_names) {
      Check(!symbols.exports.contains(name),"Unexpected kernel ODE export");
      bind(name);
    }
    Check(ReadPhysical<1>(vm,symbols.exports.at("ode_update"))[0] ==
              native_entries.at("ODEsUpdate"),
          "The screen uses a different ODE solver from Adam");
    for (const auto *name : adam_task_names)
      bind(name);
    for (const auto *name : adam_mesh_names)
      bind(name);
    for (const auto *name : adam_gr_init_names)
      bind(name);
    for (const auto *name : adam_bitmap_editor_names)
      bind(name);
    for (const auto *name : adam_sprite_edit_names)
      bind(name);
    for (const auto *name : {"KeyMapKeyMStrPrint",
                             "KeyMapKeyPrint",
                             "KeyMapCtrlAltFamily",
                             "KMComparePrepare",
                             "KMCompare",
                             "KeyMapFamily2",
                             "KeyMapFamily",
                             "KeyMap",
                             "TipOfDay",
                             "LowPass1",
                             "TextPrint",
                             "TextBorder",
                             "TextRect",
                             "GrPaletteIndicesSet",
                             "GrPaletteColorSet",
                             "GrPaletteColorGet",
                             "GrPaletteGet",
                             "GrPaletteSet",
                             "PaletteSetStd",
                             "Mat4x4MulXYZ",
                             "DCTransform",
                             "Mat4x4IdentEqu",
                             "Mat4x4IdentNew",
                             "Mat4x4NormSqr65536",
                             "DCMat4x4Set",
                             "DCLighting",
                             "DCFill",
                             "DCClear",
                             "DCRst",
                             "DCExtentsInit",
                             "DCAlias",
                             "DCNew",
                             "DCDel",
                             "DCSize",
                             "DCDepthBufRst",
                             "DCDepthBufAlloc",
                             "DCCopy",
                             "DCMono",
                             "DCColorChg",
                             "DCSave",
                             "DCLoad",
                             "GRWrite",
                             "GRRead",
                             "DocGR",
                             "DCScrnCapture",
                             "Mat4x4MulMat4x4Equ",
                             "Mat4x4MulMat4x4New",
                             "Mat4x4Equ",
                             "Mat4x4New",
                             "Mat4x4RotX",
                             "Mat4x4RotY",
                             "Mat4x4RotZ",
                             "Mat4x4Scale",
                             "Mat4x4TranslationEqu",
                             "Mat4x4TranslationAdd",
                             "DCThickScale",
                             "DCSymmetrySet",
                             "DCSymmetry3Set",
                             "DCReflect",
                             "D3I32Dist",
                             "D3I32DistSqr",
                             "D3I32Norm",
                             "D3I32NormSqr",
                             "Line",
                             "Circle",
                             "Ellipse",
                             "RegPoly",
                             "Bezier2",
                             "Bezier3",
                             "BSpline2",
                             "BSpline3",
                             "ClipLine",
                             "GrPlot0",
                             "GrPeek0",
                             "GrBitMap4ToBitMap8",
                             "GrBitMap1ToBitMap8",
                             "DCExt",
                             "GrRect",
                             "GrRayLenMinus",
                             "GrRayLen",
                             "GrPutChar",
                             "GrPutS",
                             "GrVPutS",
                             "GrPrint",
                             "GrVPrint",
                             "GrClamp",
                             "DCClipLine",
                             "GrPlot1",
                             "GrFloodFillRay",
                             "GrFillSemiCircle",
                             "GrFillCircle",
                             "GrLinePlot0",
                             "GrLinePlot",
                             "GrCircle",
                             "GrEllipse",
                             "GrRegPoly",
                             "Gr2Bezier",
                             "Gr3Bezier",
                             "Gr2BSpline",
                             "Gr3BSpline",
                             "GrLineFat3",
                             "GrLine3",
                             "GrPutChar3",
                             "GrPrint3",
                             "GrVPrint3",
                             "GrEllipse3",
                             "GrCircle3",
                             "GrRegPoly3",
                             "GrFloodFill3",
                             "Gr2Bezier3",
                             "Gr3Bezier3",
                             "Gr2BSpline3",
                             "Gr3BSpline3",
                             "GrFillTri0",
                             "GrFillPoly3",
                             "GrRectB",
                             "GrRect3",
                             "GrBorder",
                             "GrArrow3",
                             "GrTextBox3",
                             "GrTextDiamond3",
                             "Gr3Mesh",
                             "DrawStdMs",
                             "DrawWaitMs",
                             "GRScrnCaptureRead",
                             "GRScrnCaptureWrite",
                             "SpriteElemQuedBaseSize",
                             "SpriteElemSize",
                             "SpriteSize",
                             "SpriteTypeMask",
                             "SpriteSelAll",
                             "DC2Sprite",
                             "SpriteElem2Summary",
                             "Sprite3",
                             "Sprite3B",
                             "Sprite3Mat4x4B",
                             "Sprite3XB",
                             "Sprite3YB",
                             "Sprite3ZB",
                             "SpriteExtents",
                             "Sprite2DC",
                             "SpriteInterpolate",
                             "DocSprite",
                             "Sprite",
                             "SpriteElem2Code",
                             "Sprite2Code",
                             "Code2SpriteElem",
                             "Code2Sprite",
                             "SpriteSideBarTask",
                             "SpriteSetSettings",
                             "Sprite2SpriteQue",
                             "SpriteQue2Sprite",
                             "SpriteEdUpdate",
                             "SpriteSetOrigin",
                             "SpriteEdText",
                             "SpriteSelUnselShiftPts",
                             "SpriteTransform"})
      native_entries.emplace(name, symbols.exports.at(name));
    for (const auto *name :
         {"GrHLine", "GrVLine", "GrPlot", "GrPeek", "GrPlot3B", "GrPlot3"})
      bind(name);
    sound_source=ReadSource("Adam/ASnd.HC");
    shortcut_source=ReadSource("Adam/Gr/GrEnd.HC");
    screen_source=ReadSource("Adam/Gr/GrScrn.HC");
    recording_source=ReadSource("Adam/Gr/ScrnCast.HC");
    registry_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/ARegistry.HC");
    install_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/InsReg.HC");
    term_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/DolDoc/DocTerm.HC");
    link_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/DolDoc/DocLink.HC");
    find_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/DolDoc/DocFind.HC");
    make_doc_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/DolDoc/MakeDoc.HC");
    debug_source=ReadSource("Linux/Fixtures/DocLinkSources/Adam/ADbg.HC");
    ReadKernelDebugger();
    boot_symbols=&symbols;
    const auto ode = ReadText("Adam/AMathODE.HC");
    const std::regex define(R"((?:^|\n)#define[ \t]+(\w+)[ \t]+([^\r\n]+))");
    for (std::sregex_iterator it(ode.begin(), ode.end(), define), end;
         it != end; ++it)
      ode_defines.emplace((*it)[1].str(), (*it)[2].str());
    const auto sprites = ReadText("Adam/Gr/Gr.HH");
    const std::regex sprite_define(R"((?:^|\n)#define[ \t]+(\w+)[ \t]+(\w+))");
    for (std::sregex_iterator it(sprites.begin(), sprites.end(), sprite_define), end;
         it != end; ++it)
      sprite_defines.emplace((*it)[1].str(), (*it)[2].str());
    const auto mesh = ReadText("Adam/Gr/SpriteMesh.HC");
    for (std::sregex_iterator it(mesh.begin(), mesh.end(), sprite_define), end;
         it != end; ++it)
      mesh_defines.emplace((*it)[1].str(), (*it)[2].str());
    const std::regex mesh_function(R"((?:^|\n)\w+[ \t*]+(\w+)\()");
    for (std::sregex_iterator it(mesh.begin(), mesh.end(), mesh_function), end;
         it != end; ++it)
      mesh_functions.insert((*it)[1].str());
    const auto bitmap = ReadText("Adam/Gr/SpriteBitMap.HC");
    for (std::sregex_iterator it(bitmap.begin(), bitmap.end(), sprite_define), end;
         it != end; ++it)
      bitmap_defines.emplace((*it)[1].str(), (*it)[2].str());
    const auto edit = ReadText("Adam/Gr/SpriteEd.HC");
    for (std::sregex_iterator it(edit.begin(), edit.end(), sprite_define), end;
         it != end; ++it)
      edit_defines.emplace((*it)[1].str(), (*it)[2].str());
    const auto main = ReadText("Adam/Gr/SpriteMain.HC");
    const std::regex main_define(R"((?:^|\n)#define[ \t]+(SPT_\w+)[ \t]+(-\d+))");
    for (std::sregex_iterator it(main.begin(), main.end(), main_define), end;
         it != end; ++it)
      main_defines.emplace((*it)[1].str(), (*it)[2].str());
    VerifyTable(table,Read<1>(symbols.exports.at("cmp"))[0]);
    Check(gr_data == graphics && gr_class && gr_class == gr_type,
          "The original gr declaration does not use the native graphics record");
    Check(music_data==music && music_class && music_class==music_type && sound_class &&
              sound_functions.size()==22 && sound_defines.size()==2 && split_sound.size()==16,
          "The sound declarations do not match the native sound providers");
    Check(shortcut_functions==std::set<std::string>{"CtrlAltS","CtrlAltZ","Scrn2Clip"},
          "Missing native graphics shortcut declarations");
    Check(screen_functions==std::set<std::string>{
              "GrUpdateTaskODEs","GrUpdateTaskWin","GrUpdateTasks","GrFixZoomScale",
              "GrScaleZoom","GrZoomInScrn","GrUpdateTextBG","GrUpdateTextFG",
              "DCBlotColor8","GrUpdateTextModeText","GrUpdateVGAGraphics","GrUpdateScrn"},
          "Missing native screen update declarations");
    Check(movie_limit && recording_functions==std::set<std::string>{"GR2MV","SndShift","AUWrite"},
          "Missing native recording declarations");
    Check(speaker_functions==std::set<std::string>{"Snd","SndRst","Ona2Freq","Freq2Ona",
              "ScrnCast","Beep","Mute","IsMute"} && capture_data,
          "Missing kernel speaker or capture bindings");
    Check(adam_runtime.contains("CInit"),"Missing compiler initialization header");
    Check(kernel_header.blocks.size()==std::size(KernelDefines::block_pool),"Missing block pool definition");
    Check(kernel_header.characters.size()==101,"Missing character or keyboard definition");
    kernel_header.Verify(kernel_lines,compiler_lines);
    Check(job_symbols.size()==std::size(JobHeaders::bindings),"Missing job or input binding");
    Check(kernel_symbols.size()==std::size(KernelBindings::functions),"Missing kernel binding");
    Check(compiler_symbols.size()==std::size(CompilerHeaders::bindings),"Missing compiler binding");
    Check(disk_symbols.size()==DiskHeaders::count,"Missing disk declaration");
    Check(fm_symbols.size()==FileManagerHeaders::count,"Missing file manager declaration");
    Check(widget_symbols.size()==WidgetHeaders::count,"Missing widget wizard declaration");
    Check(macro_symbols.size()==MacroHeaders::count,"Missing macro declaration");
    Check(control_symbols.size()==ControlHeaders::count,"Missing control declaration");
    Check(global_symbols.size()==GlobalHeaders::count,"Missing global");
    Check(input_symbols.size()==InputHeaders::binding_count,"Missing input binding");
    Check(popup_symbols.size()==PopUpHeaders::binding_count+1,"Missing DolDoc binding");
    Check(math_symbols.size()==std::size(MathHeaders::bindings),"Missing math binding");
    Check(memory_symbols.size()==std::size(MemoryHeaders::functions)+
                                 std::size(MemoryHeaders::aliases),"Missing memory binding");
    Check(god_symbols.size()==GodHeaders::binding_count,"Missing song or doodle binding");
    Check(processor_symbols.size()==ProcessorHeaders::binding_count,"Missing processor binding");
    installers.Verify();
    Check(task_symbols.size()==std::size(TaskHeaders::task_bindings),
          "Missing task or loader declarations");
    Check(report_symbols.size()==std::size(ReportHeaders::reports)+
                                 std::size(ReportHeaders::globals)+3,
          "Missing CPU report or help index declarations");
    Check(registry_symbols.size()==27,"Missing registry or install declarations");
    Check(doc_symbols.size()==40,"Missing terminal, link or editor definitions");
    Check(debug_symbols.size()==6,"Missing Adam debugger definitions");
    Check(kernel_debug_symbols.size()==37,"Missing kernel debugger definitions");
    Check(draw_std_ms &&
              ReadPhysical<1>(vm, graphics + offsetof(CGrGlbls, fp_draw_ms))[0] ==
                  draw_std_ms,
          "The cursor did not bind to the original DrawStdMs");
    unsigned retained_statements = 0;
    for (const auto &image : asm_sources) {
      Check(image.exports.size() == image.aliases.size() &&
                image.functions.size() == image.aliases.size(),
            "Missing Adam assembler labels or typed functions");
      for (const auto &[name, label] : image.aliases)
        Check(image.functions.at(name) == image.exports.at(label),
              "An Adam function did not bind to its assembler label");
    }
    while (retained) {
      Allocation(retained, 1, sizeof(CExeCode));
      const auto code = Read<2>(retained);
      const auto size = Allocation(code[1], 0);
      for (auto &image : asm_sources)
        if (code[1] == image.exports.at(image.aliases.front().second)) {
          image.retained = true;
          for (const auto &[name, address] : image.exports)
            Check(Contains({code[1], code[1] + size}, address, 1),
                  "An Adam label points outside its retained assembler block");
        }
      retained = code[0];
      ++retained_statements;
    }
    // KTask.HC retains CCF_HAS_MISC_DATA even for CCF_JUST_LOAD.
    Check(retained_statements==15,("Unexpected Adam statement count "+
                                   std::to_string(retained_statements)).c_str());
    Check(text_help && rainbow_init &&
              std::all_of(std::begin(asm_sources), std::end(asm_sources),
                          [](const auto &image) { return image.retained; }),
          "Missing retained Adam assembler blocks or text help registration");
    const auto aexts = ReadText("Adam/AExts.HC");
    const std::regex declaration(R"((?:^|\n)extern[ \t]+\w+[ \t*]+(\w+)\()");
    std::set<std::string> declared;
    for (std::sregex_iterator it(aexts.begin(), aexts.end(), declaration), end;
         it != end; ++it)
      declared.insert((*it)[1].str());
    auto available = adam_declarations;
    for (const auto &name:declared)
      if (adam_runtime.contains(name) || sound_functions.contains(name) || sources.contains(name))
        available.insert(name);
    for (const auto *name:{"DC2Sprite","DocSprite","GrPlot0"})
      Check(sources.contains(name) && !adam_runtime.contains(name) &&
                !adam_declarations.contains(name) &&
                boot_symbols->published.at(name)==boot_symbols->exports.at(name),
            ("AExts retained a second graphics declaration for "+std::string(name)).c_str());
    if (declared.empty() || declared != available || !adam_winmgr ||
        adam_winmgr != native_winmgr) {
      std::ostringstream error;
      error << "Adam/AExts.HC declarations " << available.size()
            << " of " << declared.size();
      for (const auto &name : declared)
        if (!available.contains(name))
          error << " missing " << name;
      for (const auto &name : available)
        if (!declared.contains(name))
          error << " unexpected " << name;
      if (!adam_winmgr || adam_winmgr != native_winmgr)
        error << " mismatched winmgr alias";
      throw std::runtime_error(error.str());
    }
    for (const auto *name:{"DrawCtrls","MenuFilePush","MenuPop","TemplateCtrlSlider",
                           "WinBorder","WinHorz","WinVert","WinMax","WinToTop","WinScrollNull",
                           "WinScrollRestore","Refresh","WinCursorPosSet","ACDFillin","ACDDefsPut",
                           "ACDDef","ACFillIn","ACMan"})
      Check(control_symbols.contains(name) && !adam_declarations.contains(name),
            ("AExts masked the "+std::string(name)+" definition").c_str());
    Check(widget_symbols.contains("EdSprite") && !adam_declarations.contains("EdSprite"),
          "AExts masked the EdSprite definition");
    for (const auto *name:{"DocDump","DocD","DocRecalc","DocUpdateTaskDocs","DocBinDel","DocBinsValidate"})
      Check(popup_symbols.contains(name) && !adam_declarations.contains(name),
            ("AExts masked the "+std::string(name)+" definition").c_str());
    std::cout << "Verified Adam forward declarations " << declared.size()
              << ", definitions reused " << available.size() - adam_declarations.size()
              << ", new bindings " << adam_bound.size() << '\n';
    constexpr const char *mem_rep_functions[]{"TSSSize","PenBrushesSize",
        "ScrnZoomTablesSize","TaskStkSize","TaskQueSize","BlkDevsSize","DrvsSize",
        "MemRepTask","MemRep"};
    Check(mesh_functions.size() == 44 &&
              sources.size() == 271 + mesh_functions.size() + std::size(PopUpHeaders::graphics) +
                                (heap_log ? 5 : 0) +
                                (mem_rep ? std::size(mem_rep_functions) : 0),
          "Missing original Adam startup functions");
    for (const auto *name : mem_rep_functions)
      Check(sources.contains(name)==mem_rep,
            "Memory report functions differ from the boot media");
    Check(heap_log_classes.size() == (heap_log ? 2u : 0u) &&
              heap_log_globals.size() == (heap_log ? 3u : 0u) &&
              heap_log_help == heap_log,
          "Heap logger records differ from the boot media");
    Check(doldoc_help && ctrls_help && god_help && help_files.empty(),
          "Missing Adam help registration");
    Check(ode_factor && ode_help && !ode_defines.empty() &&
              palette_arrays.size() == 3 && math_arrays.size() == 4 &&
              transform_help && gr_files_help && sprite_help && sprite_arrays.size() == 2 &&
              mesh_classes.size() == 3 && mesh_clipboards.size() == 2 &&
              mesh_defines.size() == 9 && bitmap_defines.size() == 27 &&
              edit_class && edit_defines.size() == 18 &&
              main_defines.size() == 5 &&
              startup_defines.size() == 31 + std::size(adam_defines) + std::size(adam_doc_defines) +
                                        (heap_log ? 2 : 0) +
                                        ode_defines.size() + sprite_defines.size() +
                                        mesh_defines.size() + bitmap_defines.size() +
                                        edit_defines.size() + main_defines.size(),
          "Missing Adam startup data or defines");
    Check(doldoc_used==DefineListTotals(adam_defines)[2],
          "Incorrect allocation total for Adam's DolDoc lists");
    std::cout<<"Verified Adam definitions "<<std::size(adam_defines)
             <<", heap bytes "<<doldoc_used<<'\n';
    Check(flood_ray_class && sprite_defines.size() == 34 && sprite_classes.size() == 20 &&
              sprite_list_callers.size()==4,
          "Missing original sprite classes, defines or list source links");
    for (const auto &name : graphics_declarations)
      Check(graphics_bound.contains(name) || adam_runtime.contains(name) || sources.contains(name),
            "A declaration from Adam/Gr/GrExt.HC is unbound");
    Check(home_functions.size()==std::size(home_signatures) && home_exports.size()==2,
          "Missing Home declaration or redundant Home export");
    for (const auto &signature:home_signatures) {
      const auto label=std::string(signature.Label());
      Check(signature.Label()==signature.name ? !home_exports.contains(label) :
                home_exports.at(label)==home_functions.at(label),
            ("Incorrect Home binding "+label).c_str());
    }
    std::cout << "Verified Adam source functions " << sources.size()
              << ", owned code allocations " << used[0]
              << ", owned data allocations " << used[1] << '\n';
    if (!maps.empty()) {
      const auto before = used[1];
      for (const auto &map : maps)
        NativeMap(map);
      std::cout << "Verified native source maps " << maps.size()
                << ", heap bytes " << used[1] - before << '\n';
    }
    return used;
  }

private:
  CMonitor &vm;
  const fs::path &dir;
  uint64_t owners[2];
  const CTestHeap *heaps[2];
  std::array<uint64_t, 2> used{};
  std::map<std::string, std::string> ode_defines;
  std::map<std::string, std::string> sprite_defines;
  std::map<std::string, std::string> mesh_defines;
  std::map<std::string, std::string> bitmap_defines, edit_defines, main_defines;
  std::set<std::string> mesh_functions, mesh_classes, mesh_clipboards;
  uint64_t gr_class = 0, gr_type = 0, gr_data = 0;
  uint64_t music_class=0,music_type=0,music_data=0;
  bool sound_class=false;
  const CBootSymbols *boot_symbols=nullptr;
  using CSourceLines=std::vector<std::pair<std::string,std::string>>;
  CSourceLines sound_source,shortcut_source,screen_source,recording_source;
  CSourceLines registry_source,install_source,term_source,link_source,find_source,make_doc_source,debug_source;
  std::set<std::string> registry_symbols,doc_symbols,debug_symbols;
  std::set<std::string> kernel_debug_symbols;
  struct CDebugDeclaration {
    std::string link,help;
    bool published;
    unsigned argc,flags;
  };
  std::map<std::string,CDebugDeclaration> kernel_debug;
  std::set<std::string> sound_functions,sound_defines,shortcut_functions,screen_functions;
  std::set<std::string> recording_functions,speaker_functions,split_sound;
  std::set<std::string> input_symbols,disk_symbols,global_symbols,fm_symbols;
  std::set<std::string> widget_symbols,macro_symbols,control_symbols;
  std::set<std::string> job_symbols,popup_symbols,math_symbols,memory_symbols,processor_symbols;
  bool FunctionBinding(const std::string &name,const std::array<uint64_t,21> &fun,
                       const auto &bindings,const char *root,std::set<std::string> &found)
  {
    for (const auto &entry:bindings)
      if (name==entry.name) {
        Check(uint32_t(fun[2])==(HTT_FUN|(entry.published ? HTF_PUBLIC : 0)) &&
                  fun[3] && ReadGuestName(vm,fun[3])==
                    boot_symbols->HeaderLink(name,entry.flags,root+std::string(entry.source)) &&
                  fun[4] && ReadGuestName(vm,fun[4])==entry.index && !fun[5] && !fun[6] &&
                  (fun[10]>>48)==entry.flags && uint32_t(fun[17])==entry.argc &&
                  fun[19]==boot_symbols->exports.at(name) && found.insert(name).second,
              ("Invalid function binding "+name).c_str());
        CheckBindingArguments(vm,name,fun[11]);
        return true;
      }
    return false;
  }

  std::set<std::string> task_symbols,god_symbols,compiler_symbols,kernel_symbols;
  KernelDefines::CHeader kernel_header;
  const CSourceLines kernel_lines=ReadSource("Linux/Fixtures/DocLinkSources/Kernel/KernelA.HH");
  const CSourceLines compiler_lines=ReadSource("Linux/Fixtures/DocLinkSources/Compiler/CompilerA.HH");
  std::set<std::string> report_symbols;
  bool profiler_help=false;
  bool capture_data=false;
  bool movie_limit=false;
  static constexpr std::string_view registry_link="FL:::/Adam/ARegistry.HC.Z,",
                                    install_link="FL:::/Adam/InsReg.HC.Z,",
                                    term_link="FL:::/Adam/DolDoc/DocTerm.HC.Z,",
                                    doc_link="FL:::/Adam/DolDoc/DocLink.HC.Z,",
                                    find_link="FL:::/Adam/DolDoc/DocFind.HC.Z,",
                                    make_doc_link="FL:::/Adam/DolDoc/MakeDoc.HC.Z,",
                                    debug_link="FL:::/Adam/ADbg.HC.Z,",
                                    sound_link="FL:::/Adam/ASnd.HC,",
                                    shortcut_link="FL:::/Adam/Gr/GrEnd.HC,",
                                    screen_link="FL:::/Adam/Gr/GrScrn.HC,",
                                    recording_link="FL:::/Adam/Gr/ScrnCast.HC,";
  using AsmAlias = std::pair<const char *, const char *>;
  static constexpr AsmAlias text_aliases[]{
      {"TextChar", "_TEXT_CHAR"}, {"TextLenStr", "_TEXT_LEN_STR"},
      {"TextLenAttrStr", "_TEXT_LEN_ATTR_STR"}, {"TextLenAttr", "_TEXT_LEN_ATTR"}};
  static constexpr AsmAlias graphics_aliases[]{
      {"GrUpdateLine64", "_GR_UPDATE_LINE64"},
      {"GrUpdateLine64FlushCache", "_GR_UPDATE_LINE64_FLUSH_CACHE"},
      {"DCBlotColor4", "_DC_BLOT_COLOR4"}, {"IsPixCovered0", "_IS_PIX_COVERED0"},
      {"GrRopEquU8NoClipping", "_GR_ROP_EQU_U8_NO_CLIPPING"}};
  struct CAdamAsmSource {
    std::string_view path, help;
    std::span<const AsmAlias> aliases;
    std::map<std::string, uint64_t> functions{}, exports{};
    bool retained = false;
  } asm_sources[2]{
      {"/Adam/Gr/GrTextBase.HC,", "TextBase Layer;Char/TextBase Layer", text_aliases},
      {"/Adam/Gr/GrAsm.HC,", "Graphics/Misc", graphics_aliases}};
  bool text_help = false, transform_help = false, gr_files_help = false;
  bool sprite_help = false;
  bool flood_ray_class = false;
  bool edit_class = false;
  uint64_t draw_std_ms = 0;
  std::set<std::string> sprite_classes, graphics_bound;
  const std::set<std::string> graphics_declarations{
      "GrBitMap4ToBitMap8", "GrBlot3", "Mat4x4New", "SpriteQue2Sprite", "SpriteSetSettings"};
  std::set<uint64_t> sprite_list_callers;
  uint64_t define_loader=0,define_list=0,define_print=0,define_print_end=0,print_caller=0;
  std::pair<uint64_t,uint64_t> kernel_payload{};
  std::set<uint64_t> native_list_callers;
  uint64_t doldoc_used=0;
  std::set<std::string> palette_arrays,math_arrays,sprite_arrays;
  bool rainbow_init = false;
  bool ode_factor = false, ode_help = false;
  CBootHelpFiles help_files;
  bool heap_log_help=false,doldoc_help=false,ctrls_help=false,god_help=false;
  std::set<std::string> heap_log_classes, heap_log_globals;
  std::map<uint64_t, uint64_t> allocations;
  std::map<uint64_t, Bytes> snapshots;
  std::set<std::string> sources;
  std::set<std::string> adam_declarations, adam_bound, adam_runtime;
  uint64_t adam_winmgr = 0, native_winmgr = 0;
  std::map<std::string,uint64_t> native_entries;
  std::map<std::string, uint64_t> saved_entries;
  uint64_t sprite_sizes_slot;
  BootHeaders::CInstall installers;
  std::set<std::string> startup_defines;
  std::pair<uint64_t, uint64_t> compiler_payload{};
  std::map<std::string, uint64_t> home_functions, home_exports;

  void ReadKernelDebugger()
  {
    const auto headers=ReadSource("Linux/Fixtures/DocLinkSources/Kernel/KernelC.HH");
    const std::regex definition(R"(^(public )?\w+ \*?(\w+)\(([^)]*)\))");
    for (std::string file:{"KDbg.HC","KMisc.HC","Display.HC"}) {
      const auto path="Linux/Fixtures/DocLinkSources/Kernel/"+file;
      const auto source=ReadSource(path.c_str());
      for (size_t i=0;i<source.size();i++) {
        std::smatch match;
        if (!std::regex_search(source[i].first,match,definition))
          continue;
        const auto name=match[2].str(),args=match[3].str();
        for (const auto &[line,help]:headers) {
          if (!help.starts_with("Debugging") ||
              !(line.starts_with("public extern ") || line.starts_with("extern ")) ||
              (line.find(" "+name+"(")==line.npos && line.find("*"+name+"(")==line.npos))
            continue;
          const bool variadic=args.ends_with(",...");
          const unsigned argc=!args.empty()+std::count(args.begin(),args.end(),',')-variadic;
          const unsigned flags=variadic ? FF_DOT_DOT_DOT : argc ? FF_RET1 : 0;
          const auto link="FL:::/Kernel/"+file+".Z,"+std::to_string(i+1);
          kernel_debug.emplace(name,CDebugDeclaration{
              link,help,line.starts_with("public "),argc,flags});
          break;
        }
      }
    }
    Check(kernel_debug.size()==37,"Kernel debugger declaration set changed");
  }

  static CSourceLines ReadSource(const char *path)
  {
    std::istringstream source(ReadText(path));
    CSourceLines lines;
    std::string index;
    for (std::string line; std::getline(source,line);) {
      if (line.starts_with("#help_index \""))
        index=line.substr(13,line.rfind('"')-13);
      lines.emplace_back(line,index);
    }
    return lines;
  }

  std::string_view NativeDeclaration(std::string_view name,std::string_view link,
                                     uint64_t index)
  {
    auto prefix=sound_link;
    auto *source=&sound_source;
    if (link.starts_with(registry_link)) {
      prefix=registry_link;
      source=&registry_source;
    } else if (link.starts_with(install_link)) {
      prefix=install_link;
      source=&install_source;
    } else if (link.starts_with(term_link)) {
      prefix=term_link;
      source=&term_source;
    } else if (link.starts_with(doc_link)) {
      prefix=doc_link;
      source=&link_source;
    } else if (link.starts_with(find_link)) {
      prefix=find_link;
      source=&find_source;
    } else if (link.starts_with(make_doc_link)) {
      prefix=make_doc_link;
      source=&make_doc_source;
    } else if (link.starts_with(debug_link)) {
      prefix=debug_link;
      source=&debug_source;
    } else if (link.starts_with(recording_link)) {
      prefix=recording_link;
      source=&recording_source;
    } else if (link.starts_with(screen_link)) {
      prefix=screen_link;
      source=&screen_source;
    } else if (link.starts_with(shortcut_link)) {
      prefix=shortcut_link;
      source=&shortcut_source;
    }
    Check(link.starts_with(prefix),"Missing native Adam source link");
    const auto number=std::stoull(std::string(link.substr(prefix.size())));
    Check(number && number<=source->size(),"Native Adam source line is out of range");
    const auto &[line,help]=(*source)[number-1];
    if (source==&registry_source || source==&install_source)
      Check(registry_symbols.emplace(name).second,"Duplicate registry declaration");
    Check(line.find(name)!=std::string::npos && ReadGuestName(vm,index)==help,
          "Native Adam source declaration or help index differs");
    return line;
  }

  static bool HeapLogSource(std::string_view link)
  {
    return link.starts_with("FL:") &&
           link.find("/Adam/Opt/Utils/HeapLog.HC,") != std::string_view::npos;
  }
  CAdamAsmSource *AsmSource(std::string_view link)
  {
    for (auto &image : asm_sources)
      if (link.find(image.path) != std::string_view::npos)
        return &image;
    return nullptr;
  }

  static bool Contains(const std::pair<uint64_t, uint64_t> &range,
                       uint64_t address, uint64_t size)
  {
    return address >= range.first && address <= range.second &&
           size <= range.second - address;
  }

  template <size_t N> std::array<uint64_t, N> Read(uint64_t address)
  {
    for (auto *heap : heaps)
      for (auto range : heap->ranges)
        if (Contains(range, address, N * 8)) {
          if (range.second - range.first >= 16 * 1024 * 1024)
            return ReadPhysical<N>(vm, address);
          auto it = snapshots.find(range.first);
          if (it == snapshots.end())
            it = snapshots.emplace(range.first, CaptureCompilerMemory(
                vm, dir / "adam-heap-block.bin", range.first,
                range.second - range.first)).first;
          std::array<uint64_t, N> words{};
          for (size_t i = 0; i < N; ++i)
            words[i] = ReadLE(it->second, address - range.first + i * 8, 8);
          return words;
        }
    throw std::runtime_error("Adam metadata points outside its heaps");
  }

  uint64_t Allocation(uint64_t address, unsigned kind, uint64_t requested = 0,
                       std::string_view name = {})
  {
    Check(address >= 16 && !(address & 7), "Invalid Adam allocation address");
    const auto head = address - 16;
    const auto header = Read<2>(head);
    const auto size = header[1];
    if (!(header[0] == owners[kind] && size >= 16 && !(size & 7) &&
          size < 16 * 1024 * 1024 &&
          (!requested || size == CompilerAllocationSize(requested)) &&
          std::any_of(heaps[kind]->ranges.begin(), heaps[kind]->ranges.end(),
                      [&](auto range) { return Contains(range, head, size); }))) {
      std::ostringstream message;
      message << "Adam allocation 0x" << std::hex << address << " owner 0x"
              << header[0] << " expected 0x" << owners[kind] << std::dec
              << ", size " << size << ", requested " << requested;
      if (!name.empty())
        message << " for " << name;
      throw std::runtime_error(message.str());
    }
    auto next = allocations.lower_bound(head);
    Check((next == allocations.end() || size <= next->first - head) &&
              (next == allocations.begin() ||
               std::prev(next)->second <= head),
          "Repeated or overlapping Adam startup allocation");
    allocations.emplace_hint(next, head, head + size);
    used[kind] += size;
    return size - 16;
  }

  void String(uint64_t address,std::string *text=nullptr)
  {
    if (!address)
      return;
    const auto size = Allocation(address, 1);
    bool ended = false;
    for (uint64_t i = 0; i < size && !ended; i += 8) {
      auto word = Read<1>(address + i)[0];
      for (unsigned b = 0; b < 8; ++b, word >>= 8) {
        if (!(word & 255)) {
          ended = true;
          break;
        }
        if (text) text->push_back(char(word));
      }
    }
    Check(ended, "Unterminated Adam startup string");
  }

  void NativeMap(const CNativeSourceMap &map,bool typed=false)
  {
    std::string link;
    if (typed)
      link=ReadGuestName(vm,map.link);
    else
      String(map.link,&link);
    constexpr uint64_t fl = uint64_t('F') | (uint64_t('L') << 8) |
                            (uint64_t(':') << 16);
    Check((Read<1>(map.link)[0] & 0xFFFFFF) == fl,
          "Invalid native source link");
    const auto bounds = Read<2>(map.lines);
    const CDbgInfo info{uint32_t(bounds[0]), uint32_t(bounds[0] >> 32),
                        {uint32_t(bounds[1])}};
    const auto size = info.Size();
    const auto first_address=map.start==map.base ? 0 : map.start;
    if (!info.min_line || !size || info.body[0]!=first_address)
      throw std::runtime_error("Native source map "+link+" starts at "+
          std::to_string(info.body[0])+" instead of "+std::to_string(first_address));
    const auto data=Read<2>(map.lines+size);
    const CNativeSourceRows rows{uint32_t(data[0]),uint32_t(data[0]>>32),uint32_t(data[1])};
    Check(rows.signature==NATIVE_SOURCE_ROWS && rows.size>=sizeof(rows) &&
              rows.count && rows.count<=(rows.size-sizeof(rows))/sizeof(CNativeSourceRow),
          "Invalid native address-ordered source map");
    Allocation(map.lines,1,size+rows.size);

    const auto sentinel = map.lines + size - sizeof(uint32_t);
    const auto end = uint32_t(Read<1>(sentinel & ~uint64_t{7})[0] >>
                              ((sentinel & 4) * 8));
    Check(map.start < end && end <= map.limit,
          "Native source map runs outside its module");
    for (uint64_t address = map.lines + offsetof(CDbgInfo, body);
         address < sentinel; address += sizeof(uint64_t)) {
      const auto pair = Read<1>(address)[0];
      const uint32_t first = pair, second = pair >> 32;
      Check((!first || (map.start <= first && first < end)) &&
                (address + sizeof(uint32_t) == sentinel || !second ||
                 (map.start <= second && second < end)),
            "Native source line address runs outside its function");
    }
  }

  void Dimensions(uint64_t address)
  {
    while (address) {
      Allocation(address, 1, 24);
      address = Read<3>(address)[0];
    }
  }

  struct CAdamCallback {
    std::string_view member,help;
    uint32_t argc,line;
  };

  static constexpr CAdamCallback key_handler{"fp_hndlr","Help System",1,0};
  static constexpr std::pair<std::string_view,CAdamCallback> plot_handlers[]{
      {"Line",{"fp_plot","Graphics/Math",4,9}},
      {"Circle",{"fp_plot","Graphics/Math",4,283}},
      {"Ellipse",{"fp_plot","Graphics/Math",4,322}},
      {"RegPoly",{"fp_plot","Graphics/Math",4,390}},
      {"Bezier2",{"fp_plot","Graphics/Math",4,470}},
      {"Bezier3",{"fp_plot","Graphics/Math",4,515}},
      {"BSpline2",{"fp_plot","Graphics/Math",4,564}},
      {"BSpline3",{"fp_plot","Graphics/Math",4,631}}};

  static constexpr CAdamCallback graphics_callbacks[]{
      {"fp_final_scrn_update","Graphics",1,22},
      {"fp_wall_paper","Graphics",1,23},
      {"fp_draw_ms","Graphics",3,24},
      {"fp_draw_grab_ms","Graphics",4,25}};

  void Members(uint64_t address,unsigned depth,std::span<const CAdamCallback> handlers={},
               uint64_t source=0)
  {
    Check(depth < 16, "Recursive Adam callback metadata");
    while (address) {
      Allocation(address, 1, 144);
      const auto member = Read<18>(address);
      String(member[5]);
      Dimensions(member[12]);
      const auto flags = uint16_t(member[9] >> 32);
      if (flags & 4)
        String(member[16]);
      if (flags & 8) {
        if (handlers.empty())
          Callback(member[17],depth+1);
        else {
          const auto &handler=handlers.front();
          Check(member[5] && ReadGuestName(vm,member[5])==handler.member,
                "Wrong Adam callback member");
          Callback(member[17],depth+1,&handler,source);
          handlers=handlers.subspan(1);
        }
      }
      if (flags & MLF_STATIC)
        Allocation(member[15], 0, member[11]);
      for (auto meta = member[8]; meta;) {
        Allocation(meta, 1, 32);
        const auto record = Read<4>(meta);
        String(record[1]);
        if (record[2] & 1)
          String(record[3]);
        meta = record[0];
      }
      address = member[0];
    }
    Check(handlers.empty(),"Missing Adam callback");
  }

  void Callback(uint64_t pointer,unsigned depth,const CAdamCallback *handler=nullptr,
                uint64_t source=0)
  {
    Check(pointer >= 168, "Missing Adam callback metadata");
    const auto stars = uint8_t(Read<1>(pointer + 80)[0] >> 32);
    Check(stars && stars <= 4 && pointer >= stars * 168,
          "Invalid Adam callback pointer companion");
    const auto base = pointer - stars * 168;
    FunctionRecord(base);
    const auto fun = Read<21>(base);
    Check((fun[2]&0x1FFFF)==0x40,"Invalid Adam callback signature");
    const auto flags=uint16_t(fun[10]>>48);
    const auto argc=uint32_t(fun[17]);
    const bool ret1=argc && argc<=INT16_MAX/8 && !(flags&FF_DOT_DOT_DOT);
    Check(fun[19]==boot_symbols->exports.at("UndefinedExtern") && (flags&CF_EXTERN) &&
              bool(flags&FF_RET1)==ret1,"Invalid Adam callback entry or cleanup flags");
    String(fun[3]);
    String(fun[4]);
    if (handler) {
      Check(source && fun[3] && fun[4],"Missing Adam callback source or help index");
      auto link=ReadGuestName(vm,source);
      if (handler->line) {
        const auto comma=link.rfind(',');
        Check(comma!=std::string::npos,"Missing graphics function line number");
        link.resize(comma+1);
        link+=std::to_string(handler->line);
      }
      Check(stars==1 && argc==handler->argc &&
                ReadGuestName(vm,fun[3])==link && ReadGuestName(vm,fun[4])==handler->help,
            ("Invalid Adam callback declaration at "+link).c_str());
    }
    Members(fun[11], depth);
  }

  void FunctionRecord(uint64_t address)
  {
    Allocation(address, 0, 5 * 168);
    for (uint64_t stars = 1; stars <= 4; ++stars) {
      const auto pointer = Read<21>(address + stars * 168);
      Check(pointer[2] == 0x40 && pointer[8] == 8 &&
                pointer[10] == ((10ULL << 40) | (stars << 32)),
            "Invalid Adam function pointer companion");
      for (size_t i = 0; i < pointer.size(); ++i)
        if (i != 2 && i != 8 && i != 10)
          Check(!pointer[i], "Unexpected Adam function companion storage");
    }
  }

  void DocGrFunction(const std::string &name,const std::string &link,
                     const std::array<uint64_t,21> &fun)
  {
    for (const auto &entry:PopUpHeaders::graphics)
      if (name==entry.name) {
        const auto key=name=="DrawIt" ? "DitherColorDrawIt" : name;
        Check(uint32_t(fun[2])==(HTT_FUN|(entry.published ? HTF_PUBLIC : 0)) &&
                  link.starts_with("FL:") && link.ends_with(":/Adam/DolDoc/"+std::string(entry.source)) &&
                  fun[4] && ReadGuestName(vm,fun[4])==entry.index && !fun[6] &&
                  (fun[10]>>48)==entry.flags && uint32_t(fun[17])==entry.argc &&
                  sources.insert(key).second && (name!="DrawIt" || !sources.contains("DrawIt")),
              ("Invalid DocGr definition "+name+" at "+link+" type "+std::to_string(uint32_t(fun[2]))+
               " flags "+std::to_string(fun[10]>>48)+" arguments "+std::to_string(uint32_t(fun[17]))).c_str());
        CheckBindingArguments(vm,name,fun[11]);
        SourceCode(key,fun,boot_symbols->exports.at(key));
        return;
      }
    throw std::runtime_error("Unexpected DocGr function "+name);
  }

  void SourceFunction(const std::string &name,
                      const std::array<uint64_t, 21> &fun)
  {
    static const std::map<std::string, std::string_view> expected{
        {"R2P", "AMath"}, {"P2R", "AMath"}, {"Wrap", "AMath"},
        {"DistSqrI64", "AMath"}, {"ASin", "AMath"}, {"ACos", "AMath"},
        {"Sinh", "AMath"}, {"Cosh", "AMath"}, {"CAdd", "AMath"},
        {"CSub", "AMath"}, {"CMul", "AMath"}, {"CDiv", "AMath"},
        {"CScale", "AMath"}, {"CCopy", "AMath"}, {"CEqu", "AMath"},
        {"CPoly", "AMath"},
        {"KeyMapKeyMStrPrint", "Training"}, {"KeyMapKeyPrint", "Training"},
        {"KeyMapCtrlAltFamily", "Training"}, {"KMComparePrepare", "Training"},
        {"KMCompare", "Training"}, {"KeyMapFamily2", "Training"},
        {"KeyMapFamily", "Training"}, {"KeyMap", "Training"},
        {"TipOfDay", "Training"}, {"TaskMemAlloced", "AMem"},
        {"TaskMemUsed", "AMem"}, {"HeapRep", "AMem"},
        {"IsInHeapCtrl", "AMem"}, {"HeapCtrlWalk", "AMem"},
        {"IsInHeap", "AMem"}, {"HeapWalk", "AMem"},
        {"HeapLogMAlloc", "Opt/Utils/HeapLog"}, {"HeapLogFree", "Opt/Utils/HeapLog"},
        {"HeapLog", "Opt/Utils/HeapLog"}, {"HeapLogAddrRep", "Opt/Utils/HeapLog"},
        {"HeapLogSizeRep", "Opt/Utils/HeapLog"},
        {"TSSSize", "Opt/Utils/MemRep"}, {"PenBrushesSize", "Opt/Utils/MemRep"},
        {"ScrnZoomTablesSize", "Opt/Utils/MemRep"}, {"TaskStkSize", "Opt/Utils/MemRep"},
        {"TaskQueSize", "Opt/Utils/MemRep"}, {"BlkDevsSize", "Opt/Utils/MemRep"},
        {"DrvsSize", "Opt/Utils/MemRep"}, {"MemRepTask", "Opt/Utils/MemRep"},
        {"MemRep", "Opt/Utils/MemRep"},
        {"TaskRepTask", "TaskRep"}, {"TaskRep", "TaskRep"},
        {"LowPass1", "AMathODE"}, {"ODERstPtrs", "AMathODE"},
        {"ODENew", "AMathODE"}, {"ODEPause", "AMathODE"}, {"ODEDel", "AMathODE"},
        {"ODESize", "AMathODE"}, {"ODESetMassesPtrs", "AMathODE"},
        {"ODEState2Internal", "AMathODE"}, {"ODEInternal2State", "AMathODE"},
        {"ODERenum", "AMathODE"}, {"MassFind", "AMathODE"}, {"SpringFind", "AMathODE"},
        {"MassOrSpringFind", "AMathODE"}, {"MassFindNum", "AMathODE"},
        {"ODERstInactive", "AMathODE"}, {"ODECalcSprings", "AMathODE"},
        {"ODECalcDrag", "AMathODE"}, {"ODEApplyAccelerationLimit", "AMathODE"},
        {"ODEMPTask", "AMathODE"}, {"ODEMPWake", "AMathODE"}, {"ODEMPSleep", "AMathODE"},
        {"ODECallMPDerivative", "AMathODE"}, {"ODECallDerivative", "AMathODE"},
        {"ODEOneStep", "AMathODE"}, {"ODERK4OneStep", "AMathODE"},
        {"ODECashKarp", "AMathODE"}, {"ODERK5OneStep", "AMathODE"}, {"ODEsUpdate", "AMathODE"},
        {"GrInit1", "Gr/GrInitA"}, {"TextPrint", "Gr/GrTextBase"},
        {"TextBorder", "Gr/GrTextBase"}, {"TextRect", "Gr/GrTextBase"},
        {"GrPaletteIndicesSet", "Gr/GrPalette"}, {"GrPaletteColorSet", "Gr/GrPalette"},
        {"GrPaletteColorGet", "Gr/GrPalette"}, {"GrPaletteGet", "Gr/GrPalette"},
        {"GrPaletteSet", "Gr/GrPalette"}, {"PaletteSetStd", "Gr/GrPalette"},
        {"Mat4x4MulXYZ", "Gr/GrDC"}, {"DCTransform", "Gr/GrDC"},
        {"Mat4x4IdentEqu", "Gr/GrDC"}, {"Mat4x4IdentNew", "Gr/GrDC"},
        {"Mat4x4NormSqr65536", "Gr/GrDC"}, {"DCMat4x4Set", "Gr/GrDC"},
        {"DCLighting", "Gr/GrDC"}, {"DCFill", "Gr/GrDC"}, {"DCClear", "Gr/GrDC"},
        {"DCRst", "Gr/GrDC"}, {"DCExtentsInit", "Gr/GrDC"}, {"DCAlias", "Gr/GrDC"},
        {"DCNew", "Gr/GrDC"}, {"DCDel", "Gr/GrDC"}, {"DCSize", "Gr/GrDC"},
        {"DCDepthBufRst", "Gr/GrDC"}, {"DCDepthBufAlloc", "Gr/GrDC"},
        {"DCCopy", "Gr/GrDC"}, {"DCMono", "Gr/GrDC"}, {"DCColorChg", "Gr/GrDC"},
        {"DCSave", "Gr/GrDC"}, {"DCLoad", "Gr/GrDC"}, {"GRWrite", "Gr/GrDC"},
        {"GRRead", "Gr/GrDC"}, {"DocGR", "Gr/GrDC"}, {"DCScrnCapture", "Gr/GrDC"},
        {"GrSetUpTables", "Gr/GrInitB"}, {"WinZBufFill", "Gr/GrInitB"},
        {"WinZBufUpdate", "Gr/GrInitB"}, {"GrInit2", "Gr/GrInitB"},
        {"Line", "Gr/GrMath"}, {"Mat4x4MulMat4x4Equ", "Gr/GrMath"},
        {"Mat4x4MulMat4x4New", "Gr/GrMath"}, {"Mat4x4Equ", "Gr/GrMath"},
        {"Mat4x4New", "Gr/GrMath"}, {"Mat4x4RotX", "Gr/GrMath"},
        {"Mat4x4RotY", "Gr/GrMath"}, {"Mat4x4RotZ", "Gr/GrMath"},
        {"Mat4x4Scale", "Gr/GrMath"}, {"DCThickScale", "Gr/GrMath"},
        {"Mat4x4TranslationEqu", "Gr/GrMath"}, {"Mat4x4TranslationAdd", "Gr/GrMath"},
        {"DCSymmetrySet", "Gr/GrMath"}, {"DCSymmetry3Set", "Gr/GrMath"},
        {"DCReflect", "Gr/GrMath"}, {"Circle", "Gr/GrMath"}, {"Ellipse", "Gr/GrMath"},
        {"RegPoly", "Gr/GrMath"}, {"D3I32Dist", "Gr/GrMath"}, {"D3I32DistSqr", "Gr/GrMath"},
        {"D3I32Norm", "Gr/GrMath"}, {"D3I32NormSqr", "Gr/GrMath"},
        {"Bezier2", "Gr/GrMath"}, {"Bezier3", "Gr/GrMath"}, {"BSpline2", "Gr/GrMath"},
        {"BSpline3", "Gr/GrMath"}, {"ClipLine", "Gr/GrMath"},
        {"GrPlot0", "Gr/GrBitMap"}, {"GrPeek0", "Gr/GrBitMap"},
        {"GrBlot", "Gr/GrBitMap"}, {"GrBitMap4ToBitMap8", "Gr/GrBitMap"},
        {"GrBitMap1ToBitMap8", "Gr/GrBitMap"}, {"DCExt", "Gr/GrBitMap"},
        {"DCDiff", "Gr/GrBitMap"}, {"GrPutChar", "Gr/GrBitMap"},
        {"GrPutS", "Gr/GrBitMap"}, {"GrVPutS", "Gr/GrBitMap"},
        {"GrPrint", "Gr/GrBitMap"}, {"GrVPrint", "Gr/GrBitMap"},
        {"GrRect", "Gr/GrBitMap"}, {"GrRayLenMinus", "Gr/GrBitMap"},
        {"GrRayLen", "Gr/GrBitMap"}, {"GrHLine", "Gr/GrBitMap"},
        {"GrVLine", "Gr/GrBitMap"},
        {"GrClamp", "Gr/GrPrimatives"}, {"DCClipLine", "Gr/GrPrimatives"},
        {"GrPlot", "Gr/GrPrimatives"}, {"GrPlot1", "Gr/GrPrimatives"},
        {"GrPeek", "Gr/GrPrimatives"}, {"GrFloodFillRay", "Gr/GrPrimatives"},
        {"GrFloodFill", "Gr/GrPrimatives"}, {"GrFillSemiCircle", "Gr/GrPrimatives"},
        {"GrFillCircle", "Gr/GrPrimatives"}, {"GrPlot3B", "Gr/GrPrimatives"},
        {"GrPlot3", "Gr/GrPrimatives"}, {"GrLinePlot0", "Gr/GrPrimatives"},
        {"GrLinePlot", "Gr/GrPrimatives"}, {"GrLine", "Gr/GrPrimatives"},
        {"GrCircle", "Gr/GrPrimatives"}, {"GrEllipse", "Gr/GrPrimatives"},
        {"GrRegPoly", "Gr/GrPrimatives"}, {"Gr2Bezier", "Gr/GrPrimatives"},
        {"Gr3Bezier", "Gr/GrPrimatives"}, {"Gr2BSpline", "Gr/GrPrimatives"},
        {"Gr3BSpline", "Gr/GrPrimatives"}, {"GrLineFat3", "Gr/GrPrimatives"},
        {"GrLine3", "Gr/GrPrimatives"}, {"GrPutChar3", "Gr/GrPrimatives"},
        {"GrPrint3", "Gr/GrPrimatives"}, {"GrVPrint3", "Gr/GrPrimatives"},
        {"GrEllipse3", "Gr/GrPrimatives"}, {"GrCircle3", "Gr/GrPrimatives"},
        {"GrRegPoly3", "Gr/GrPrimatives"}, {"GrFloodFill3", "Gr/GrPrimatives"},
        {"GrBlot3", "Gr/GrPrimatives"}, {"Gr2Bezier3", "Gr/GrPrimatives"},
        {"Gr3Bezier3", "Gr/GrPrimatives"}, {"Gr2BSpline3", "Gr/GrPrimatives"},
        {"Gr3BSpline3", "Gr/GrPrimatives"}, {"GrFillTri0", "Gr/GrPrimatives"},
        {"GrFillPoly3", "Gr/GrComposites"}, {"GrRectB", "Gr/GrComposites"},
        {"GrRect3", "Gr/GrComposites"}, {"GrBorder", "Gr/GrComposites"},
        {"GrArrow3", "Gr/GrComposites"}, {"GrTextBox3", "Gr/GrComposites"},
        {"GrTextDiamond3", "Gr/GrComposites"}, {"Gr3Mesh", "Gr/GrComposites"},
        {"DrawStdMs", "Gr/GrComposites"}, {"DrawWaitMs", "Gr/GrComposites"},
        {"GRScrnCaptureRead", "Gr/GrComposites"},
        {"GRScrnCaptureWrite", "Gr/GrComposites"},
        {"SpriteElemQuedBaseSize", "Gr/SpriteNew"}, {"SpriteElemSize", "Gr/SpriteNew"},
        {"SpriteSize", "Gr/SpriteNew"}, {"SpriteTypeMask", "Gr/SpriteNew"},
        {"SpriteSelAll", "Gr/SpriteNew"}, {"DC2Sprite", "Gr/SpriteNew"},
        {"SpriteElem2Summary", "Gr/SpriteNew"},
        {"Sprite3", "Gr/GrSpritePlot"}, {"Sprite3B", "Gr/GrSpritePlot"},
        {"Sprite3Mat4x4B", "Gr/GrSpritePlot"}, {"Sprite3XB", "Gr/GrSpritePlot"},
        {"Sprite3YB", "Gr/GrSpritePlot"}, {"Sprite3ZB", "Gr/GrSpritePlot"},
        {"SpriteExtents", "Gr/GrSpritePlot"}, {"Sprite2DC", "Gr/GrSpritePlot"},
        {"SpriteInterpolate", "Gr/GrSpritePlot"}, {"DocSprite", "Gr/GrSpritePlot"},
        {"Sprite", "Gr/GrSpritePlot"},
        {"GrInit4", "Gr/SpriteBitMap"}, {"PopUpSpriteBitMap", "Gr/SpriteBitMap"},
        {"GrBitMapEdPrepPersistentDC", "Gr/SpriteBitMap"},
        {"GrBitMapEdTrimToExtents", "Gr/SpriteBitMap"},
        {"GrBitMapEdAddOutline", "Gr/SpriteBitMap"}, {"GrBitMapEdEtch", "Gr/SpriteBitMap"},
        {"SpriteBitMapEd", "Gr/SpriteBitMap"},
        {"SpriteElem2Code", "Gr/SpriteCode"}, {"Sprite2Code", "Gr/SpriteCode"},
        {"Code2SpriteElem", "Gr/SpriteCode"}, {"Code2Sprite", "Gr/SpriteCode"},
        {"SpriteSideBar2SpriteQue", "Gr/SpriteSideBar"}, {"SpriteSideBarPickNew", "Gr/SpriteSideBar"},
        {"SpriteSideBarTask2", "Gr/SpriteSideBar"}, {"SpriteSideBarTask", "Gr/SpriteSideBar"},
        {"SpriteSetSettings", "Gr/SpriteEd"}, {"SpritePolyPtPlot", "Gr/SpriteEd"},
        {"Sprite2SpriteQue", "Gr/SpriteEd"}, {"SpriteQue2Sprite", "Gr/SpriteEd"},
        {"SpriteEdUpdate", "Gr/SpriteEd"}, {"SpriteSetOrigin", "Gr/SpriteEd"},
        {"SpriteTransformCircle", "Gr/SpriteEd"}, {"SpriteTransformEllipse", "Gr/SpriteEd"},
        {"SpriteTransformRect", "Gr/SpriteEd"}, {"SpriteTransformBitMap", "Gr/SpriteEd"},
        {"SpriteTransformQue", "Gr/SpriteEd"}, {"SpriteQueSelCnt", "Gr/SpriteEd"},
        {"SpriteQueSelAll", "Gr/SpriteEd"}, {"SpriteEdText", "Gr/SpriteEd"},
        {"GrInit3", "Gr/SpriteEd"}, {"PopUpSpriteEd", "Gr/SpriteEd"},
        {"EdSpriteNew", "Gr/SpriteEd"}, {"SpritePtQueNew", "Gr/SpriteEd"},
        {"SpriteCtrlPtsDraw", "Gr/SpriteEd"}, {"SpriteCtrlPtsMove", "Gr/SpriteEd"},
        {"SpriteSelUnselShiftPts", "Gr/SpriteEd"}, {"SpriteEd", "Gr/SpriteEd"},
        {"SpriteTransform", "Gr/SpriteEd"},
        {"PopUpSpriteMain", "Gr/SpriteMain"}, {"PopUpExtents", "Gr/SpriteMain"},
        {"SpriteScrnInit", "Gr/SpriteMain"}, {"SMLine", "Gr/SpriteMain"},
        {"SMArrow", "Gr/SpriteMain"}, {"SMPlanarSymmetry", "Gr/SpriteMain"},
        {"SMRect", "Gr/SpriteMain"}, {"SMScrnBitMap", "Gr/SpriteMain"},
        {"SMCircle", "Gr/SpriteMain"}, {"SMEllipse", "Gr/SpriteMain"},
        {"SMPolygon", "Gr/SpriteMain"}, {"SMPolyLineFamily", "Gr/SpriteMain"},
        {"SMPolyPoint", "Gr/SpriteMain"}, {"SMTextFamily", "Gr/SpriteMain"},
        {"SMBitMap", "Gr/SpriteMain"}, {"SMMesh", "Gr/SpriteMain"},
        {"SMShiftableMesh", "Gr/SpriteMain"}, {"SMTaskTitleSet", "Gr/SpriteMain"},
        {"SpriteMainEd", "Gr/SpriteMain"}, {"EdSpriteIns", "Gr/SpriteMain"},
        {"EdSpriteEd", "Gr/SpriteMain"}};
    const auto it = expected.find(name);
    const bool mesh = mesh_functions.contains(name);
    Check((mesh || it != expected.end()) && sources.insert(name).second,
          ("Unexpected or duplicate original Adam function "+name+" at "+
           ReadGuestName(vm,fun[3])).c_str());
    const auto source = mesh ? std::string_view("Gr/SpriteMesh") : it->second;
    const auto link = ReadGuestName(vm, fun[3]);
    bool is_public = !mesh && source != "Gr/SpriteBitMap" &&
        name != "TaskRepTask" && name != "GrInit1" &&
        name != "GrPaletteIndicesSet" &&
        (source != "Gr/GrInitB" || name == "WinZBufUpdate") &&
        (source != "Training" || name == "KeyMap" || name == "TipOfDay");
    if (source == "Training") {
      const auto help =
          name == "TipOfDay" ? "Help System/Training" : "Help System";
      Check(fun[4] && ReadGuestName(vm, fun[4]) == help,
            "Invalid training help index");
    }
    if (source == "AMathODE") {
      Check(fun[4] && ReadGuestName(vm, fun[4]) == "Math/ODE",
            "Invalid ODE help index");
      is_public = name == "ODENew" || name == "ODEPause" || name == "ODEDel" ||
                  name == "ODESize" || name == "ODERenum" ||
                  name == "MassFind" || name == "SpringFind" ||
                  name == "MassOrSpringFind" || name == "MassFindNum" ||
                  name == "ODERstInactive";
    }
    if (source == "Opt/Utils/HeapLog") {
      is_public = name != "HeapLogMAlloc" && name != "HeapLogFree";
      Check(fun[4] && ReadGuestName(vm, fun[4]) == "Debugging/Heap;Memory/Debugging",
            "Invalid heap logger help index");
    }
    if (source=="Opt/Utils/MemRep") {
      is_public=name=="MemRep";
      Check(fun[4] && ReadGuestName(vm,fun[4])=="Info;Memory/Info;Cmd Line (Typically)",
            "Invalid memory report help index");
    }
    if (source == "Gr/GrBitMap")
      is_public = !name.starts_with("GrBitMap") && !name.starts_with("GrRayLen") &&
          name != "GrPutS" && name != "GrVPutS";
    if (source == "Gr/GrPrimatives")
      is_public = name != "DCClipLine" && name != "GrPlot1" &&
          name != "GrFloodFillRay" && name != "GrFillSemiCircle" &&
          !name.starts_with("GrLinePlot") && name != "GrLineFat3";
    if (source == "Gr/SpriteNew")
      is_public = name == "SpriteSize" || name == "DC2Sprite" || name == "SpriteElem2Summary";
    if (source == "Gr/SpriteCode") {
      is_public = name == "Sprite2Code" || name == "Code2Sprite";
      Check(fun[4] && ReadGuestName(vm, fun[4]) == "Graphics/Sprite;Sprites",
            "Invalid sprite text help index");
    }
    if (source == "Gr/SpriteSideBar") {
      is_public=false;
      Check(fun[4] && ReadGuestName(vm, fun[4]) == "Graphics/Sprite;Sprites",
            "Invalid sprite sidebar help index");
    }
    if (source == "Gr/SpriteEd") {
      is_public=name=="SpriteTransform";
      const auto help=is_public ? "Graphics/Sprite;Sprites;Graphics/Math/3D Transformation" :
                                  "Graphics/Sprite;Sprites";
      Check(fun[4] && ReadGuestName(vm, fun[4]) == help, "Invalid sprite editor help index");
    }
    if (source == "Gr/SpriteMain") {
      is_public=false;
      Check(fun[4] && ReadGuestName(vm, fun[4])=="Graphics/Sprite;Sprites",
            "Invalid sprite main menu help index");
    }
    if (source == "Gr/GrSpritePlot") {
      const auto index = name == "DocSprite" || name == "Sprite" ?
          "Graphics/Sprite;DolDoc/Output;StdOut/DolDoc" : "Graphics/Sprite;Sprites";
      Check(fun[4] && ReadGuestName(vm, fun[4]) == index, "Invalid sprite renderer help index");
    }
    if (mesh)
      Check(fun[4] && ReadGuestName(vm, fun[4]) == "Graphics/Mesh",
            "Invalid mesh editor help index");
    Check(link.starts_with("FL:") &&
              link.find("/Adam/" + std::string(source) + ".HC,") !=
                  std::string::npos &&
              !(uint16_t(fun[10] >> 48) & 0x3001) &&
              bool(fun[2] & 0x01000000) == is_public,
          "Adam function did not retain its original source and definition");
    auto native=native_entries.find(name);
    SourceCode(name,fun,native==native_entries.end() ? 0 : native->second);
  }

  void SourceCode(const std::string &name,const std::array<uint64_t,21> &fun,uint64_t native)
  {
    const auto map = fun[5];
    Check(map, "Adam function has no source line table");
    const auto range = Read<1>(map)[0];
    const uint64_t min = uint32_t(range), max = range >> 32;
    Check(min && max >= min, "Invalid Adam source line range");
    const auto lines = max - min + 1;
    Allocation(map, 1, 8 + (lines + 1) * 4);
    auto address = [&](uint64_t index) {
      const auto pair = Read<1>(map + 8 + (index / 2) * 8)[0];
      return uint32_t(pair >> ((index % 2) * 32));
    };
    const uint64_t first = address(0), end = address(lines);
    const auto entry=native ? native : first;
    const auto code_size = Allocation(first, 0);
    Check(entry && entry == fun[19] && end > first && end - first <= code_size,
          "Adam source line table has the wrong code extent");
    if (entry!=first)
      Check(AdamEntryMasks(name,fun[18]),
            (name+" lost the native register masks").c_str());
    if (auto saved = saved_entries.find(name); saved != saved_entries.end())
      Check(ReadPhysical<1>(vm, saved->second)[0] == first,
            (name + " lost its compiled HolyC fallback").c_str());
    if (name == "DrawStdMs")
      draw_std_ms = entry;
    for (uint64_t i = 0; i < lines; i++) {
      const auto addr = address(i);
      // OptPass789A records the line after these infinite loops at the
      // first byte past the last jump. Neither function has an epilogue.
      if ((name=="ODEMPTask" || name=="SpriteSideBarTask2") && i+1==lines)
        Check(addr==end,(name+" closing line lost its end address").c_str());
      else
        Check(!addr || (addr>=first && addr<end),
              (name+" source line points outside its function").c_str());
    }
  }

  bool PrintedDefinition(const std::string &link)
  {
    const auto pc=DefineAddress(link,define_print,define_print_end);
    if (!print_caller) {
      // DefinePrintHC calls DefineLoad through the frame dispatcher.
      Check((ReadPhysical<1>(vm,pc-2)[0]&0xFFFF)==0xD2FF,"Expected CALL RDX in DefinePrint");
      print_caller=pc;
    }
    return pc==print_caller;
  }

  void StartupDefine(const std::array<uint64_t, 11> &def,uint64_t before)
  {
    String(def[3]);
    String(def[4]);
    const auto name = ReadGuestName(vm, def[1]);
    if (installers.Define(vm,name,def)) {
      String(def[8]);
      return;
    }
    Check(startup_defines.insert(name).second,
          ("Duplicate startup define " + name).c_str());
    const auto list = std::find_if(std::begin(adam_startup_lists), std::end(adam_startup_lists),
                                   [&](const auto &item) { return item.name == name; });
    if (list != std::end(adam_startup_lists)) {
      const auto link = ReadGuestName(vm, def[3]);
      const bool sprite=name.starts_with("ST_SPRITE_ELEM_") ||
                        name=="ST_SPRITE_BITMAP_MENU" || name=="ST_SPRITE_ED_MENU";
      const bool god=name=="ST_RHYTHM_COMPLEXITY" || name=="ST_BIBLE_BOOKS" ||
                     name=="ST_BIBLE_BOOK_LINES";
      const auto &payload=sprite || god ? compiler_payload : kernel_payload;
      Check(uint32_t(def[2]) == 4 && def[10] == list->count && !def[4] &&
                link.starts_with("AD:0x"),
            ("Invalid Adam startup list " + name).c_str());
      const bool list_call=sprite || name.starts_with("ST_BIBLE_") ||
                           name=="ST_DOC_CMDS" || name=="ST_DOC_FLAGS" || name=="ST_LINK_TYPES";
      const auto loader=list_call ? define_list : define_loader;
      const auto pc=DefineListCaller(vm,link,payload.first,payload.second,loader);
      if (sprite)
        sprite_list_callers.insert(pc);
      else
        Check(native_list_callers.insert(pc).second,"Adam lists share a source address");
      Allocation(def[8], 1, list->data.size());
      Allocation(def[9], 1, list->count * sizeof(uint64_t));
      const auto literal = Read<1>(def[9])[0];
      if (sprite || god)
        Check(Contains(payload,literal,list->data.size()),
              ("Literal outside Compiler.BIN for "+name).c_str());
      if (name=="ST_RAINBOW_10") {
        Check(Contains(kernel_payload,literal,list->data.size()),"Rainbow literal outside the kernel");
        rainbow_init=true;
      }
      Check(GuestBytesEqual(vm, def[8], list->data) &&
                GuestBytesEqual(vm, literal, list->data),
            "Adam startup list bytes differ");
      if (std::any_of(std::begin(adam_defines),std::end(adam_defines),
                      [&](const auto &item) { return item.name==name; })) {
        Check(Contains(kernel_payload,literal,list->data.size()),"DolDoc literal outside the kernel");
        doldoc_used+=used[1]-before;
      }
      for (size_t i = 0, offset = 0; i < list->count; ++i) {
        Check(Read<1>(def[9] + i * sizeof(uint64_t))[0] == literal + offset,
              "Adam startup list offset differs");
        offset = list->data.find('\0', offset) + 1;
      }
      return;
    }

    String(def[8]);
    const auto idx = def[4] ? ReadGuestName(vm, def[4]) : std::string{};
    const auto link = def[3] ? ReadGuestName(vm, def[3]) : std::string{};
    const auto value = ReadGuestName(vm, def[8]);
    if (name=="PU_SPACING") {
      Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
                link.ends_with(":/Adam/DolDoc/DocGr.HC,101") && idx=="Graphics/Input" && value=="10",
            "Invalid original dither cell spacing");
      return;
    }
    if (name == "HL_CALLER_DEPTH" || name == "HL_HASH_SIZE") {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX &&
                !def[9] && HeapLogSource(link) && idx == "Debugging/Heap;Memory/Debugging" &&
                value.substr(0, value.find_first_of(" \t")) ==
                    (name == "HL_CALLER_DEPTH" ? "5" : "0x1000"),
            "Invalid heap logger definition");
      return;
    }
    if (std::ranges::find(adam_doc_defines, name) != std::end(adam_doc_defines)) {
      Check(uint32_t(def[2])==HTT_DEFINE_STR && def[10]==UINT64_MAX && !def[9] &&
                idx.empty() && DocDefineValue(name,value) && link.starts_with("AD:0x") &&
                PrintedDefinition(link),
            ("Invalid native DolDoc definition "+name+" = "+value).c_str());
      return;
    }
    static const std::map<std::string,std::pair<int,std::string_view>> editor_results{
        {"SPE_ABORT",{19,"(-1)"}},{"SPE_EXIT",{20,"0"}},{"SPE_CONT",{21,"1"}}};
    if (auto it = editor_results.find(name); it != editor_results.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX && !def[9] &&
                link=="FL:::/Adam/Gr/MakeGr.HC.Z,"+std::to_string(it->second.first) &&
                idx=="ScrnCast;Snd/AU Files" && value==it->second.second,
            "Invalid sprite editor result define");
      return;
    }
    static const std::map<std::string, std::string> dimensions{
        {"TEXT_ROWS", std::to_string(TEXT_ROWS)}, {"TEXT_COLS", std::to_string(TEXT_COLS)}};
    static const std::map<std::string, std::string_view> gr_defines{
        {"SPHT_ELEM_CODE", "1"}, {"GR_PEN_BRUSHES_NUM", "64"}, {"GR_SCRN_ZOOM_MAX", "8"}};
    static const std::map<std::string, std::string_view> math_defines{
        {"GR_SCALE1_BITS", "24"}, {"GR_SCALE2_BITS", "8"}, {"CC_LEFT", "1"},
        {"CC_RIGHT", "2"}, {"CC_TOP", "4"}, {"CC_BOTTOM", "8"}};
    if (auto it=math_defines.find(name); it!=math_defines.end()) {
      Check(uint32_t(def[2])==HTT_DEFINE_STR && value==it->second &&
                def[10]==UINT64_MAX && !def[9] &&
                link.find("/Adam/Gr/GrMath.HC,")!=std::string::npos,
            ("Invalid original graphics math define " + name).c_str());
      return;
    }
    if (name == "GR_SCALE" || name == "GR_FILE_MAX") {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX && !def[9] &&
                link.starts_with("FL:") && link.find("/Adam/Gr/GrDC.HC,") != std::string::npos &&
                (name == "GR_SCALE" ? value == "(1<<32)" : value.find("GR_WIDTH*GR_HEIGHT") !=
                                                               std::string::npos),
            ("Invalid original device context define " + name).c_str());
      return;
    }
    if (name == "DIAMOND_SLOPE_MAX") {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && value == "2.75" &&
                def[10] == UINT64_MAX && !def[9] &&
                idx == "Graphics/Char;Char/Graphics" &&
                link.find("/Adam/Gr/GrComposites.HC,") != std::string::npos,
            "Invalid original diamond slope define");
      return;
    }
    if (auto it = dimensions.find(name); it != dimensions.end()) {
      Check(uint32_t(def[2]) == (HTT_DEFINE_STR | HTF_PUBLIC) && value == it->second &&
                def[10] == UINT64_MAX && !def[9] &&
                link.find("/Adam/Gr/GrGlbls.HC,") != std::string::npos &&
                idx == "Char;TextBase Layer/Char",
            ("Invalid published graphics dimension " + name).c_str());
      return;
    }
    if (auto it = gr_defines.find(name); it != gr_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && value == it->second &&
                def[10] == UINT64_MAX && !def[9] && idx == "Graphics" &&
                link.find("/Adam/Gr/GrGlbls.HC,") != std::string::npos,
            ("Invalid original graphics define " + name).c_str());
      return;
    }
    if (auto it = ode_defines.find(name); it != ode_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX &&
                !def[9] && idx == "Math/ODE" && link.starts_with("FL:") &&
                link.find("/Adam/AMathODE.HC,") != std::string::npos &&
                value == it->second,
            ("Invalid ODE coefficient " + name).c_str());
      return;
    }
    if (auto it = sprite_defines.find(name); it != sprite_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX &&
                !def[9] && idx == "Sprites/Binary" && link.starts_with("FL:") &&
                link.find("/Adam/Gr/Gr.HH,") != std::string::npos &&
                value.substr(0, value.find_first_of(" \t")) == it->second,
            ("Invalid sprite define " + name).c_str());
      return;
    }
    if (auto it = mesh_defines.find(name); it != mesh_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX &&
                !def[9] && idx == "Graphics/Mesh" && link.starts_with("FL:") &&
                link.find("/Adam/Gr/SpriteMesh.HC,") != std::string::npos &&
                value == it->second,
            ("Invalid mesh editor define " + name).c_str());
      return;
    }
    if (auto it = bitmap_defines.find(name); it != bitmap_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX && !def[9] &&
                idx == "Graphics/Sprite;Sprites" && link.starts_with("FL:") &&
                link.find("/Adam/Gr/SpriteBitMap.HC,") != std::string::npos &&
                value == it->second,
            ("Invalid bitmap editor define " + name).c_str());
      return;
    }
    if (auto it = edit_defines.find(name); it != edit_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX && !def[9] &&
                idx == "Graphics/Sprite;Sprites" && link.starts_with("FL:") &&
                link.find("/Adam/Gr/SpriteEd.HC,") != std::string::npos && value == it->second,
            ("Invalid sprite editor define " + name).c_str());
      return;
    }
    if (auto it = main_defines.find(name); it != main_defines.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX && !def[9] &&
                idx == "Graphics/Sprite;Sprites" && link.starts_with("FL:") &&
                link.find("/Adam/Gr/SpriteMain.HC,") != std::string::npos && value == it->second,
            ("Invalid sprite main menu define " + name).c_str());
      return;
    }
    if (name == "ST_BIBLE_LINES") {
      Check(uint32_t(def[2]) == 4 && def[10] == UINT64_MAX && !def[9] &&
                !def[4] && link.starts_with("AD:0x") && value == "100110" &&
                PrintedDefinition(link),
            "Invalid Bible line count");
      return;
    }
    Check((name == "INS_REG_PERSONAL_INITIALS" || name == "INS_REG_MACHINE_NUM") &&
              uint32_t(def[2]) == 0x01000004 && def[10] == UINT64_MAX && !def[9] &&
              idx == "Registry/Install Registration" &&
              link.starts_with("FL:~/Tmp.DD.Z,") &&
              value == (name == "INS_REG_MACHINE_NUM" ? "0" : "\"\""),
          ("Invalid startup registration define " + name).c_str());
  }

  void FloodRayClass(const std::array<uint64_t, 16> &cls, std::string_view link)
  {
    constexpr std::string_view names[]{"state", "x", "y", "j", "x1", "ray_len", "ray_len2"};
    Check(!flood_ray_class && cls[8] == std::size(names) * sizeof(int64_t) &&
              uint32_t(cls[2]) == HTT_CLASS && uint32_t(cls[10]) == std::size(names) &&
              link.starts_with("FL:") &&
              link.find("/Adam/Gr/GrPrimatives.HC,") != std::string_view::npos,
          "Invalid original flood fill ray declaration");
    auto field = cls[11];
    for (size_t i = 0; i < std::size(names); i++) {
      Check(field, "Missing flood fill ray field");
      const auto member = Read<18>(field);
      Check(member[10] == i * sizeof(int64_t) && member[11] == sizeof(int64_t) &&
                ReadGuestName(vm, member[5]) == names[i] &&
                ReadGuestName(vm, Read<2>(member[6])[1]) == "I64",
            "Invalid flood fill ray field layout");
      field = member[0];
    }
    Check(!field, "Unexpected flood fill ray fields");
    flood_ray_class = true;
  }

  void SpriteArray(const std::string &name, const std::array<uint64_t, 17> &var,
                   uint64_t data)
  {
    constexpr char points[]{0,1,2,3,0,4,5,6,7};
    constexpr std::array<uint64_t, SPT_TYPES_NUM> sizes{
        sizeof(CSpriteBase), sizeof(CSpriteColor), sizeof(CSpriteDitherColor),
        sizeof(CSpriteT), sizeof(CSpritePtPt), sizeof(CSpriteBase), sizeof(CSpriteBase),
        sizeof(CSpritePt), sizeof(CSpritePt), sizeof(CSpriteNumPtU8s), sizeof(CSpritePtPt),
        sizeof(CSpriteNumU8s), sizeof(CSpritePtPt), sizeof(CSpritePtPtAng),
        sizeof(CSpritePtRad), sizeof(CSpritePtWHAng), sizeof(CSpritePtWHAngSides),
        sizeof(CSpriteNumU8s), sizeof(CSpriteNumU8s), sizeof(CSpriteNumU8s),
        sizeof(CSpriteNumU8s), sizeof(CSpritePt), sizeof(CSpritePt), sizeof(CSpritePtWHU8s),
        sizeof(CSpriteMeshU8s), sizeof(CSpritePtMeshU8s), sizeof(CSpritePtPt),
        sizeof(CSpritePtStr), sizeof(CSpritePtStr), sizeof(CSpritePtStr)};
    const bool point_map = name == "polypt_map";
    if (!point_map)
      Check(ReadPhysical<1>(vm, sprite_sizes_slot)[0] == data,
            "Native sprite routines lost Adam's element sizes");
    const auto count = point_map ? sizeof(points) : sizes.size();
    const auto size = point_map ? sizeof(points) : sizeof(sizes);
    const auto link = ReadGuestName(vm, var[3]);
    const auto type = var[offsetof(CHashGlblVar, var_class) / 8];
    Check(sprite_arrays.insert(name).second && link.starts_with("FL:") &&
              link.find("/Adam/Gr/SpriteNew.HC,") != std::string::npos &&
              uint32_t(var[2]) == HTT_GLBL_VAR && var[4] &&
              ReadGuestName(vm, var[4]) == "Graphics/Sprite;Sprites" &&
              var[8] == size && var[9] == GVF_ARRAY &&
              !var[6] && var[12] && Read<3>(var[12])[1] == count && type &&
              ReadGuestName(vm, Read<2>(type)[1]) == (point_map ? "U8" : "I64"),
          ("Invalid original sprite array " + name).c_str());
    Allocation(data, 0, size);
    Check(point_map ? GuestBytesEqual(vm, data, {points, sizeof(points)}) :
                      Read<sizes.size()>(data) == sizes,
          ("Invalid contents of original sprite array " + name).c_str());
  }

  void VerifyTable(uint64_t table,uint64_t dictionary);
};

#include "TestBootAdamTable.hpp"
