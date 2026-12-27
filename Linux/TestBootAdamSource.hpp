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

  std::array<uint64_t, 2> Verify(uint64_t table, uint64_t classes,
                                 uint64_t kernel, uint64_t graphics, uint64_t music,
                                 uint64_t retained, const CCompilerState &compiler,
                                 const CBootSymbols &symbols,
                                 std::span<const CNativeSourceMap> maps,
                                 bool heap_log,bool mem_rep,const CBootHelpFiles &files)
  {
    help_files=files;
    compiler_payload={compiler.payload_begin,compiler.payload_end};
    kernel_payload=KernelPayloadBounds(vm);
    define_loader=symbols.exports.at("__unholyos_sysv.DefineLstLoadCpp");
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
    VerifyTable(table, classes, false);
    VerifyTable(classes, kernel, true);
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
    for (const auto &name : adam_runtime)
      if (declared.contains(name))
        available.insert(name);
    for (const auto &name:sound_functions)
      if (declared.contains(name))
        available.insert(name);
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
              << ", native definitions reused " << available.size() - adam_declarations.size()
              << ", new bindings " << adam_bound.size() << '\n';
    constexpr const char *mem_rep_functions[]{"TSSSize","PenBrushesSize",
        "ScrnZoomTablesSize","TaskStkSize","TaskQueSize","BlkDevsSize","DrvsSize",
        "MemRepTask","MemRep"};
    Check(mesh_functions.size() == 44 &&
              sources.size() == 271 + mesh_functions.size() + (heap_log ? 5 : 0) +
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
              startup_defines.size() == 30 + std::size(adam_defines) + std::size(adam_doc_defines) +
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
    Check(home_functions.size() == std::size(home_signatures) &&
              home_functions == home_exports,
          "Adam startup hooks did not bind to their native exports");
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
                  fun[3] && ReadGuestName(vm,fun[3])==root+std::string(entry.source) &&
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
  static constexpr std::string_view registry_link="FL:::/Doc/Source/Adam/ARegistry.HC.Z,",
                                    install_link="FL:::/Doc/Source/Adam/InsReg.HC.Z,",
                                    term_link="FL:::/Doc/Source/Adam/DolDoc/DocTerm.HC.Z,",
                                    doc_link="FL:::/Doc/Source/Adam/DolDoc/DocLink.HC.Z,",
                                    find_link="FL:::/Doc/Source/Adam/DolDoc/DocFind.HC.Z,",
                                    make_doc_link="FL:::/Doc/Source/Adam/DolDoc/MakeDoc.HC.Z,",
                                    debug_link="FL:::/Doc/Source/Adam/ADbg.HC.Z,",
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
  uint64_t define_loader=0;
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
          const auto link="FL:::/Doc/Source/Kernel/"+file+".Z,"+std::to_string(i+1);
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

  void NativeMap(const CNativeSourceMap &map)
  {
    std::string link;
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
          "Unexpected or duplicate original Adam function");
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
    auto entry = first;
    if (auto native=native_entries.find(name); native!=native_entries.end())
      entry=native->second;
    const auto code_size = Allocation(first, 0);
    Check(entry && entry == fun[19] && end > first && end - first <= code_size,
          "Adam source line table has the wrong code extent");
    if (entry!=first)
      Check((fun[18]&0x033F0000033FULL)==0x033F0000033FULL,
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
      Check(uint32_t(def[2]) == 4 && def[10] == list->count && !def[4] &&
                link.starts_with("AD:0x"),
            ("Invalid Adam startup list " + name).c_str());
      if (!sprite) {
        auto pc=DefineListCaller(vm,link,kernel_payload.first,kernel_payload.second,define_loader);
        Check(native_list_callers.insert(pc).second,"Adam lists share a source address");
      }
      if (sprite)
        sprite_list_callers.insert(DefineListCaller(vm,link,compiler_payload.first,
                                                   compiler_payload.second,define_loader));
      Allocation(def[8], 1, list->data.size());
      Allocation(def[9], 1, list->count * sizeof(uint64_t));
      const auto literal = Read<1>(def[9])[0];
      if (sprite)
        Check(Contains(compiler_payload,literal,list->data.size()),"Sprite literal outside Compiler.BIN");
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
                Contains(compiler_payload, std::stoull(link.substr(5), nullptr, 16), 1),
            ("Invalid native DolDoc definition "+name+" = "+value).c_str());
      return;
    }
    static const std::map<std::string,std::pair<int,std::string_view>> editor_results{
        {"SPE_ABORT",{19,"(-1)"}},{"SPE_EXIT",{20,"0"}},{"SPE_CONT",{21,"1"}}};
    if (auto it = editor_results.find(name); it != editor_results.end()) {
      Check(uint32_t(def[2]) == HTT_DEFINE_STR && def[10] == UINT64_MAX && !def[9] &&
                link=="FL:::/Doc/Source/Adam/Gr/MakeGr.HC.Z,"+std::to_string(it->second.first) &&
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
                !def[4] && link.starts_with("AD:0x") && value == "100110",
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

  void VerifyTable(uint64_t table, uint64_t parent, bool classes)
  {
    Allocation(table, 1, 32);
    const auto header = Read<4>(table);
    Check(header[0] == parent && header[1] == 1023 && !header[2],
          "Adam startup namespace inherited the wrong table");
    Allocation(header[3], 1, 1024 * 8);
    for (size_t i = 0; i < 1024; i += 64) {
      const auto buckets = Read<64>(header[3] + i * 8);
      for (auto address : buckets)
        while (address) {
          const auto entry = Read<3>(address);
          const auto type = uint32_t(entry[2]) & 0x1FFFF;
          if (type == 0x10 || type == 0x20) {
            Allocation(address, 0, 5 * 128);
            const auto cls = Read<16>(address);
            String(cls[1]);
            String(cls[3]);
            String(cls[4]);
            String(cls[6]);
            Check(!cls[5] && !cls[7], "Unexpected Adam class relocation metadata");
            const auto name=!classes || cls[3] ? ReadGuestName(vm,cls[1]) : std::string{};
            if (classes && cls[3]) {
              InputHeaders::Record(vm,name,cls,input_symbols);
              SoundHeaders::Record(vm,name,cls,split_sound);
              kernel_header.Record(vm,name,cls);
            }
            if (name=="CPlannedDrv") {
              Check(classes && uint32_t(cls[2])==HTT_CLASS && cls[8]==25 &&
                        ReadGuestName(vm,cls[3])=="FL:::/Adam/ABlkDev/DskPrt.HC,6" &&
                        ReadGuestName(vm,cls[4])==DiskHeaders::partition_index &&
                        disk_symbols.insert(name).second,"Invalid partition plan declaration");
            } else if (name=="CFMUncollapsedLst") {
              FileManagerHeaders::List(vm,classes,cls,fm_symbols);
            } else if (name=="CWho" || name=="CCPURep") {
              Check(classes,"Report class in the wrong Adam table");
              ReportHeaders::Declaration(vm,report_symbols,name,ReadGuestName(vm,cls[3]),cls[4],cls[2],0);
            } else if (name=="CEdLineGoTo" || name=="CEdFindText") {
              const auto link=ReadGuestName(vm,cls[3]);
              const bool line=name=="CEdLineGoTo";
              Check(classes && uint32_t(cls[2])==HTT_CLASS && cls[8]==(line ? 8 : 304) &&
                        (line ? NativeDeclaration(name,link,cls[4])=="class CEdLineGoTo"
                              : link=="FL:::/Kernel/KernelA.HH,1234" &&
                                ReadGuestName(vm,cls[4])=="DolDoc") &&
                        doc_symbols.insert(name).second,
                    "Invalid editor form definition");
            } else if (name=="CMusicGlbls" || name=="CSoundEffectFrame") {
              const bool music=name=="CMusicGlbls";
              const auto line=NativeDeclaration(name,ReadGuestName(vm,cls[3]),cls[4]);
              Check(classes && (music ? !music_class : !sound_class) &&
                        cls[8]==(music ? sizeof(CMusicGlbls) : sizeof(CSoundEffectFrame)) &&
                        line.starts_with(music ? "public class " : "class ") &&
                        uint32_t(cls[2])==(HTT_CLASS | (music ? HTF_PUBLIC : 0)),
                    "Invalid native sound class");
              if (music)
                music_class=address;
              else
                sound_class=true;
            } else if (!classes) {
              const auto link = ReadGuestName(vm, cls[3]);
              if (name == "CGrGlbls") {
                Check(!gr_class && cls[8] == sizeof(CGrGlbls) &&
                          uint32_t(cls[2]) == (HTT_CLASS | HTF_PUBLIC) &&
                          link.find("/Adam/Gr/GrGlbls.HC,") != std::string::npos,
                      "Invalid original CGrGlbls declaration");
                gr_class = address;
              } else if (name == "CHeapLog" || name == "CHeapLogHash") {
                Check(HeapLogSource(link) && uint32_t(cls[2]) == HTT_CLASS &&
                          cls[8] == (name == "CHeapLog" ? 72 : 16) &&
                          heap_log_classes.insert(name).second,
                      "Invalid original heap logger class");
              } else if (name == "CFFRay")
                FloodRayClass(cls, link);
              else if (name == "CEdSprite") {
                Check(!edit_class && cls[8] == 88 && uint32_t(cls[2]) == HTT_CLASS &&
                          link.starts_with("FL:") &&
                          link.find("/Adam/Gr/SpriteEd.HC,") != std::string::npos &&
                          cls[4] && ReadGuestName(vm, cls[4]) == "Graphics/Sprite;Sprites",
                      "Invalid original sprite control point class");
                edit_class=true;
              }
              else if (link.find("/Adam/Gr/SpriteMesh.HC,") != std::string::npos) {
                static const std::map<std::string, uint64_t> sizes{
                    {"CMeshEdVertex", sizeof(CMeshEdVertex)},
                    {"CMeshEdTri", sizeof(CMeshEdTri)}, {"CMeshFrame", sizeof(CMeshFrame)}};
                const auto mesh = sizes.find(name);
                Check(mesh != sizes.end() && cls[8] == mesh->second &&
                          uint32_t(cls[2]) == HTT_CLASS && link.starts_with("FL:") &&
                          cls[4] && ReadGuestName(vm, cls[4]) == "Graphics/Mesh" &&
                          mesh_classes.insert(name).second,
                      ("Invalid mesh editor class " + name).c_str());
              } else
                Check(sprite_classes.insert(name).second && link.starts_with("FL:") &&
                        link.find("/Adam/Gr/Gr.HH,") != std::string::npos &&
                        bool(cls[2] & HTF_PUBLIC) == name.starts_with("CSprite"),
                    ("Invalid original sprite class " + name).c_str());
            }
            if (address==gr_class)
              Members(cls[11],0,graphics_callbacks,cls[3]);
            else
              Members(cls[11],0);
          } else if (type == 0x40) {
            Check(!classes, "Typed function in the wrong Adam table");
            FunctionRecord(address);
            const auto fun = Read<21>(address);
            String(fun[1]);
            String(fun[3]);
            String(fun[4]);
            String(fun[6]);
            Check(!fun[7] && !fun[20],
                  "Unexpected Adam function relocation metadata");
            const auto name = ReadGuestName(vm, fun[1]);
            std::span<const CAdamCallback> handlers;
            if (fun[5]) {
              if (name=="KeyMapKeyMStrPrint" || name=="KeyMapKeyPrint")
                handlers={&key_handler,1};
              else
                for (const auto &[parent,plot] : plot_handlers)
                  if (name==parent) {
                    handlers={&plot,1};
                    break;
                  }
            }
            Members(fun[11],0,handlers,fun[3]);
            if (TaskHeaders::Match(vm,*boot_symbols,task_symbols,name,type,fun[3],fun[19],fun[10]>>48,fun[6]) ||
                FunctionBinding(name,fun,KernelBindings::functions,"FL:::/",kernel_symbols) ||
                CompilerHeaders::Match(vm,*boot_symbols,name,fun,compiler_symbols) ||
                FunctionBinding(name,fun,BootHeaders::bindings,BootHeaders::root,installers.functions) ||
                FunctionBinding(name,fun,GodHeaders::functions,GodHeaders::root,god_symbols) ||
                FunctionBinding(name,fun,JobHeaders::bindings,"FL:::/Doc/Source/Kernel/",job_symbols) ||
                FunctionBinding(name,fun,SoundHeaders::functions,SoundHeaders::root,split_sound) ||
                FunctionBinding(name,fun,DiskHeaders::bindings,"FL:::/Doc/Source/Kernel/BlkDev/",disk_symbols) ||
                FunctionBinding(name,fun,DiskHeaders::checks,"FL:::/Adam/ABlkDev/",disk_symbols) ||
                FunctionBinding(name,fun,DiskHeaders::paths,"FL:::/Doc/Source/Kernel/",disk_symbols) ||
                FunctionBinding(name,fun,DiskHeaders::commands,"FL:::/Doc/Source/Adam/ABlkDev/",disk_symbols) ||
                FunctionBinding(name,fun,ControlHeaders::adam,"FL:::/Doc/Source/Adam/",control_symbols) ||
                FunctionBinding(name,fun,ControlHeaders::functions,
                                "FL:::/Doc/Source/Adam/Ctrls/",control_symbols) ||
                FunctionBinding(name,fun,MacroHeaders::functions,
                                "FL:::/Doc/Source/Adam/DolDoc/",macro_symbols) ||
                FunctionBinding(name,fun,WidgetHeaders::functions,
                                "FL:::/Doc/Source/Adam/DolDoc/",widget_symbols) ||
                FunctionBinding(name,fun,FileManagerHeaders::functions,
                                "FL:::/Doc/Source/Adam/ABlkDev/",fm_symbols) ||
                FunctionBinding(name,fun,DiskHeaders::images,"FL:::/Adam/Opt/Boot/",disk_symbols) ||
                FunctionBinding(name,fun,DiskHeaders::iso_paths,"FL:::/Doc/Source/Adam/Opt/Boot/",disk_symbols) ||
                FunctionBinding(name,fun,DiskHeaders::reports,"FL:::/Adam/Opt/Utils/",disk_symbols) ||
                FunctionBinding(name,fun,InputHeaders::desktop,InputHeaders::adam_root,input_symbols) ||
                FunctionBinding(name,fun,InputHeaders::functions,"FL:::/Doc/Source/Kernel/",input_symbols) ||
                FunctionBinding(name,fun,PopUpHeaders::editing,PopUpHeaders::root,popup_symbols) ||
                FunctionBinding(name,fun,PopUpHeaders::bindings,PopUpHeaders::root,popup_symbols) ||
                PopUpHeaders::DrawIt(vm,*boot_symbols,name,fun,popup_symbols) ||
                MathHeaders::Match(vm,*boot_symbols,name,fun,math_symbols) ||
                MemoryHeaders::Match(vm,*boot_symbols,name,fun,memory_symbols) ||
                ProcessorHeaders::Match(vm,*boot_symbols,name,fun,processor_symbols))
              adam_runtime.insert(name);
            else if (name=="ProgressBarsRegTf") {
              Check(uint32_t(fun[2])==HTT_FUN && fun[3] && fun[4] && !fun[5] && !fun[6] &&
                        ReadGuestName(vm,fun[3])=="FL:::/Doc/Source/Adam/Win.HC.Z,13" &&
                        ReadGuestName(vm,fun[4])=="Windows" && (fun[10]>>48)==FF_RET1 &&
                        uint32_t(fun[17])==1 && Contains(compiler_payload,fun[19],1) &&
                        control_symbols.insert(name).second,"Invalid progress registry callback");
            } else if (name=="MakeAll") {
              installers.MakeAll(vm,fun);
              Check(Contains(compiler_payload,fun[19],1),"Invalid MakeAll address");
            } else if (name=="CInit") {
              Check(fun[3] && ReadGuestName(vm,fun[3])=="FL:::/Doc/Source/Compiler/CMain.HC.Z,691" &&
                        fun[4] && ReadGuestName(vm,fun[4])=="Compiler" && !fun[5] && !fun[6] &&
                        !(fun[2]&(HTF_PUBLIC|HTF_UNRESOLVED)) && (fun[10]>>48)==FF_RET1 &&
                        uint32_t(fun[17])==1 && fun[19]==boot_symbols->exports.at(name) &&
                        adam_runtime.insert(name).second,
                    "Invalid CInit binding");
            } else if (const auto *home=HomeSignature(name)) {
              Check(home->Matches(vm,fun) &&
                        Read<1>(fun[16] + offsetof(CHashClass, size))[0]==home->return_size &&
                        home_functions.emplace(home->Label(),fun[19]).second,
                    ("Invalid Home function " + name).c_str());
            } else if (fun[3]) {
              const auto link = ReadGuestName(vm, fun[3]);
              const bool shortcut=link.starts_with(shortcut_link);
              const bool screen=link.starts_with(screen_link);
              const bool recording=link.starts_with(recording_link);
              if (link.starts_with(term_link) || link.starts_with(doc_link) ||
                  link.starts_with(find_link) || link.starts_with(debug_link)) {
                auto &symbols=link.starts_with(debug_link) ? debug_symbols : doc_symbols;
                const auto line=NativeDeclaration(name,link,fun[4]);
                Check(uint16_t(fun[10]>>48)==(name=="DocTermNew" ? 0 : FF_RET1) &&
                          !fun[5] && !fun[6] && !(fun[2]&HTF_UNRESOLVED) &&
                          fun[19]==boot_symbols->exports.at(name) &&
                          bool(fun[2]&HTF_PUBLIC)==line.starts_with("public ") &&
                          line.find(name+"(")!=std::string_view::npos &&
                          symbols.insert(name).second,
                      ("Invalid Adam binding "+name).c_str());
                adam_runtime.insert(name);
              } else if (link.starts_with(registry_link) || link.starts_with(install_link)) {
                const auto line=NativeDeclaration(name,link,fun[4]);
                const bool variadic=name=="RegWrite" || name=="RegAppend" || name=="AOnce" ||
                    name=="Once" || name=="AOnceDrv" || name=="OnceDrv";
                const auto flags=variadic ? FF_DOT_DOT_DOT : uint32_t(fun[17]) ? FF_RET1 : 0;
                Check(uint16_t(fun[10]>>48)==flags && !fun[5] && !fun[6] && !(fun[2]&HTF_UNRESOLVED) &&
                          fun[19]==boot_symbols->exports.at(name) &&
                          bool(fun[2]&HTF_PUBLIC)==line.starts_with("public ") &&
                          line.find(name+"(")!=std::string_view::npos,
                      ("Invalid registry binding "+name).c_str());
                adam_runtime.insert(name);
              } else if (name=="LoadDocDefines") {
                Check(link=="FL:::/Doc/Source/Adam/ADefine.HC.Z,3" && fun[4] &&
                          ReadGuestName(vm,fun[4])=="Define;Char/Define" && !fun[5] &&
                          uint32_t(fun[2])==HTT_FUN && !(fun[10]>>48) && !fun[17] &&
                          fun[19]==boot_symbols->exports.at(name) && report_symbols.insert(name).second,
                      "Invalid LoadDocDefines binding");
                adam_runtime.insert(name);
              } else if (link.starts_with("FL:::/Doc/Source/Adam/AHash.HC.Z,") ||
                  link.starts_with("FL:::/Doc/Source/Adam/CPURep.HC.Z,")) {
                ReportHeaders::Declaration(vm,report_symbols,name,link,fun[4],fun[2],fun[17]);
                Check((fun[10]>>48)==FF_RET1 &&
                          !fun[5] && fun[19]==boot_symbols->exports.at(name),
                      ("Invalid report binding "+name).c_str());
                adam_runtime.insert(name);
              } else if (auto it=kernel_debug.find(name);it!=kernel_debug.end()) {
                const auto &entry=it->second;
                Check(link==entry.link && fun[4] && ReadGuestName(vm,fun[4])==entry.help &&
                          bool(fun[2]&HTF_PUBLIC)==entry.published && !(fun[2]&HTF_UNRESOLVED) &&
                          !fun[5] && !fun[6] && uint32_t(fun[17])==entry.argc &&
                          uint16_t(fun[10]>>48)==entry.flags &&
                          fun[19]==boot_symbols->exports.at(name) &&
                          kernel_debug_symbols.insert(name).second,
                      ("Invalid kernel debugger binding "+name).c_str());
                adam_runtime.insert(name);
              } else if (link.starts_with("FL:::/Doc/Source/Kernel/KMisc.HC.Z,")) {
                Check(uint16_t(fun[10]>>48)==(uint32_t(fun[17]) ? FF_RET1 : 0) && !fun[6] &&
                          (fun[2]&(HTF_PUBLIC|HTF_UNRESOLVED))==HTF_PUBLIC && !fun[5] &&
                          fun[19]==boot_symbols->exports.at(name) &&
                          ReadGuestName(vm,fun[4])==(name=="ScrnCast" ?
                              "ScrnCast;Cmd Line (Typically)" : "Snd") &&
                          speaker_functions.insert(name).second,
                      ("Invalid kernel sound function "+name).c_str());
                adam_runtime.insert(name);
              } else if (recording || screen || shortcut || link.starts_with(sound_link)) {
                const auto line=NativeDeclaration(name,link,fun[4]);
                auto &functions=recording ? recording_functions : screen ? screen_functions :
                    shortcut ? shortcut_functions : sound_functions;
                const auto argc=recording ? (name=="GR2MV" ? 3U : name=="SndShift" ? 2U : 4U) :
                    screen && name=="DCBlotColor8" ? 2U :
                    unsigned(shortcut || name=="GrScaleZoom" ||
                             name=="GrUpdateTaskODEs" || name=="GrUpdateTaskWin");
                Check(uint16_t(fun[10]>>48)==(uint32_t(fun[17]) ? FF_RET1 : 0) &&
                          !(fun[2]&HTF_UNRESOLVED) && !fun[5] && !fun[6] &&
                          fun[19]==boot_symbols->exports.at(name) &&
                          bool(fun[2]&HTF_PUBLIC)==line.starts_with("public ") &&
                          line.find(name+"(")!=std::string_view::npos &&
                          (!(shortcut || screen || recording) || uint32_t(fun[17])==argc) &&
                          functions.insert(name).second,
                      ("Invalid native Adam function " + name).c_str());
              } else if (link.find("/Adam/Gr/GrExt.HC,") != std::string::npos) {
                Check(link.starts_with("FL:") && !fun[5] && fun[19] &&
                          !(fun[2] & HTF_UNRESOLVED) &&
                          !(uint16_t(fun[10]>>48)&(CF_EXTERN|FF__EXTERN)) &&
                          fun[19]==boot_symbols->exports.at(name) &&
                          graphics_declarations.contains(name) && graphics_bound.insert(name).second,
                      ("Invalid graphics binding " + name).c_str());
              } else if (auto *image = AsmSource(link);
                         image && (uint16_t(fun[10] >> 48) & FF__EXTERN)) {
                const bool exported = image->aliases.data() == text_aliases ||
                                      name == "IsPixCovered0";
                Check(link.starts_with("FL:") && bool(fun[2] & HTF_PUBLIC) == exported &&
                          fun[4] && ReadGuestName(vm,fun[4])==image->help &&
                          !(fun[2] & HTF_UNRESOLVED) && !fun[5] && fun[19] &&
                          image->functions.emplace(name, fun[19]).second,
                      ("Invalid Adam assembler function " + name).c_str());
              } else if (link.find("/Adam/AExts.HC,") == std::string::npos)
                SourceFunction(name, fun);
              else {
                const auto flags = uint16_t(fun[10] >> 48);
                const bool unresolved=flags&CF_EXTERN;
                Check(link.starts_with("FL:") && !fun[5] && fun[19] &&
                          !(flags&FF__EXTERN) && !(fun[2]&HTF_UNRESOLVED) &&
                          fun[19]==boot_symbols->exports.at(unresolved ? "UndefinedExtern" : name) &&
                          adam_declarations.insert(name).second,
                      ("Invalid declaration from Adam/AExts.HC "+name).c_str());
                if (!unresolved)
                  adam_bound.insert(name);
              }
            } else {
              Check((uint16_t(fun[10] >> 48) & 0x2000) && fun[19] && !fun[5],
                    "Adam runtime header is unbound or has a source map");
              adam_runtime.insert(name);
            }
          } else if (type == 8) {
            Check(!classes, "Typed global in the wrong Adam table");
            const auto var = Read<17>(address);
            const auto name = ReadGuestName(vm, var[1]);
            const bool registry=name=="sys_registry_doc" || name=="sys_msg_flags" ||
                                name=="registry_version" || name=="ins_reg";
            const bool colors=name=="highlight_hash_type_colors";
            const bool bound=colors || TaskHeaders::Match(vm,*boot_symbols,task_symbols,name,type,var[3],var[15],var[9],var[6]) ||
                             MemoryHeaders::Alias(vm,*boot_symbols,name,var,memory_symbols) ||
                             InputHeaders::Alias(vm,*boot_symbols,name,var,input_symbols) ||
                             ControlHeaders::MenuAlias(vm,*boot_symbols,name,var,control_symbols) ||
                             MacroHeaders::Alias(vm,*boot_symbols,name,var,macro_symbols) ||
                             WidgetHeaders::Footer(vm,*boot_symbols,name,var,widget_symbols) ||
                             FileManagerHeaders::Alias(vm,*boot_symbols,name,var,fm_symbols) ||
                             ReportHeaders::ProfileAlias(vm,*boot_symbols,name,var,report_symbols) ||
                             GlobalHeaders::Alias(vm,*boot_symbols,name,var,global_symbols) ||
                             GodHeaders::SongTable(vm,*boot_symbols,name,var,god_symbols) ||
                             ProcessorHeaders::Alias(vm,*boot_symbols,name,var,processor_symbols);
            const bool from_source = var[3] && !registry && !bound &&
                                     (name!="winmgr" || !(var[2]&HTF_PUBLIC)) &&
                                     name!="music" && name!="scrncast";
            Allocation(address, from_source ? 0 : 1, sizeof(CHashGlblVar), name);
            String(var[1]);
            String(var[3]);
            String(var[4]);
            String(var[6]);
            Check(!var[5] && !var[7], "Unexpected Adam global relocation metadata");
            if (!from_source)
              Check(bool(var[9]&GVF_ARRAY)==bool(var[12]),
                    ("Array flag and dimensions disagree for "+name).c_str());
            const auto data = var[offsetof(CHashGlblVar, data_addr) / 8];
            if (registry) {
              const auto line=NativeDeclaration(name,ReadGuestName(vm,var[3]),var[4]);
              Check(data==boot_symbols->exports.at(name) && !var[6] &&
                        var[9]==(name=="sys_msg_flags" ? GVF_ARRAY : 0) &&
                        bool(var[2]&HTF_PUBLIC)==line.starts_with("public "),
                    ("Invalid registry global "+name).c_str());
            } else if (colors) {
              Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] && ReadGuestName(vm,var[3])==
                        "FL:::/Doc/Source/Adam/DolDoc/DocHighlight.HC.Z,3" &&
                        var[4] && ReadGuestName(vm,var[4])=="DolDoc/Misc" &&
                        !var[6] &&
                        var[8]==68 && var[9]==GVF_ARRAY &&
                        var[12] && Read<3>(var[12])[1]==17 && data==boot_symbols->exports.at(name) &&
                        popup_symbols.insert(name).second,"Invalid DocHighlight color table");
            } else if (name == "gr") {
              Check(!gr_data && var[8] == sizeof(CGrGlbls) &&
                        !var[6] && !var[9] && data==boot_symbols->exports.at(name) &&
                        ReadGuestName(vm, var[3]).find("/Adam/Gr/GrGlbls.HC,") !=
                            std::string::npos,
                    "Invalid graphics storage alias");
              gr_data = data;
              gr_type = var[offsetof(CHashGlblVar, var_class) / 8];
            } else if (name=="scrncast") {
              Check(!capture_data && data==boot_symbols->exports.at(name) &&
                        var[8]==sizeof(CScrnCastGlbls) && !var[6] && var[9]==GVF_ALIAS &&
                        ReadGuestName(vm,var[3])=="FL:::/Doc/Source/Kernel/KGlbls.HC.Z,29" &&
                        ReadGuestName(vm,var[4])=="ScrnCast;Cmd Line (Typically)",
                    "Invalid screen recording storage alias");
              capture_data=true;
            } else if (name=="music") {
              const auto link=ReadGuestName(vm,var[3]);
              const auto line=NativeDeclaration(name,link,var[4]);
              Check(!music_data && data && var[8]==sizeof(CMusicGlbls) &&
                        !var[6] && !var[9] && data==boot_symbols->exports.at(name) &&
                        line.starts_with("} music="),
                    "Invalid music storage alias");
              music_data=data;
              music_type=var[offsetof(CHashGlblVar,var_class)/8];
            } else if (name == "gr_palette_std" || name == "gr_palette_gray" ||
                       name == "gr_rainbow_10") {
              const auto link = ReadGuestName(vm, var[3]);
              const auto count = name == "gr_rainbow_10" ? 10 : COLORS_NUM;
              const auto size = name == "gr_rainbow_10" ? 10 : COLORS_NUM * sizeof(CBGR48);
              Check(link.starts_with("FL:") && link.find("/Adam/Gr/GrPalette.HC,") !=
                          std::string::npos && uint32_t(var[2]) == (HTT_GLBL_VAR | HTF_PUBLIC) &&
                        var[8] == size && var[9] == GVF_ARRAY && !var[6] && var[12] &&
                        Read<3>(var[12])[1] == uint64_t(count) && palette_arrays.insert(name).second,
                    "Invalid original palette global");
              Allocation(data, 0, size);
            } else if (name == "gr_x_offsets" || name == "gr_y_offsets" ||
                       name == "gr_x_offsets2" || name == "gr_y_offsets2") {
              const auto link=ReadGuestName(vm,var[3]);
              const uint64_t count=name.ends_with('2')?4:8;
              Check(link.starts_with("FL:") &&
                        link.find("/Adam/Gr/GrMath.HC,")!=std::string::npos &&
                        uint32_t(var[2])==(HTT_GLBL_VAR|HTF_PUBLIC) &&
                        var[8]==count*sizeof(uint64_t) && var[9]==GVF_ARRAY && !var[6] &&
                        var[12] && Read<3>(var[12])[1]==count && math_arrays.insert(name).second,
                    "Invalid original graphics offsets");
              Allocation(data,0,var[8]);
            } else if (var[3] && (name == "polypt_map" || name == "sprite_elem_base_sizes")) {
              SpriteArray(name, var, data);
            } else if (name == "sys_clip_vertex_head" || name == "sys_clip_tri_head") {
              const auto size = name == "sys_clip_vertex_head" ?
                                sizeof(CMeshEdVertex) : sizeof(CMeshEdTri);
              const auto link = ReadGuestName(vm, var[3]);
              Check(uint32_t(var[2]) == HTT_GLBL_VAR && var[8] == size && !var[9] &&
                        link.starts_with("FL:") &&
                        link.find("/Adam/Gr/SpriteMesh.HC,") != std::string::npos &&
                        mesh_clipboards.insert(name).second,
                    "Invalid original mesh clipboard declaration");
              Allocation(data, 0, size);
              Check(Read<2>(data) == std::array<uint64_t, 2>{data,data},
                    "Original mesh clipboard was not initialized");
            } else if (name == "heaplog_head" || name == "heaplog_hc" ||
                       name == "heaplog_hc_watched") {
              Check(uint32_t(var[2]) == HTT_GLBL_VAR && var[8] == sizeof(uint64_t) &&
                        !var[9] && HeapLogSource(ReadGuestName(vm, var[3])) &&
                        heap_log_globals.insert(name).second,
                    "Invalid original heap logger global");
              Allocation(data, 0, sizeof(uint64_t));
              if (name != "heaplog_hc_watched")
                Check(!Read<1>(data)[0], "Heap logger initialized global starts nonzero");
            } else if (name == "ode_alloced_factor") {
              const auto link = ReadGuestName(vm, var[3]);
              Check(!ode_factor && var[8] == sizeof(double) && !var[9] &&
                        link.starts_with("FL:") &&
                        link.find("/Adam/AMathODE.HC,") != std::string::npos,
                    "ODE time budget is not owned by the original source");
              Allocation(data, 0, sizeof(double));
              ode_factor = true;
            } else if (!bound && name!="winmgr")
              Check(!var[6] && (var[9]&GVF_ALIAS), ("Invalid kernel alias "+name).c_str());
            if (name=="winmgr")
              ControlHeaders::WinManager(vm,*boot_symbols,var,adam_winmgr,native_winmgr);
            Dimensions(var[12]);
            if (var[11])
              Callback(var[11], 0);
          } else if (type == 4) {
            const auto before=used[1];
            Allocation(address, 1, 88);
            const auto def = Read<11>(address);
            std::string name;
            String(def[1],classes ? &name : nullptr);
            Check(!def[5] && !def[6] && !def[7],
                  "Unexpected Adam define relocation metadata");
            if (classes) {
              std::string link,help,value;
              String(def[3],&link);
              String(def[4],&help);
              String(def[8],def[3] ? &value : nullptr);
              if (link.starts_with("FL:::/Kernel/KernelA.HH,")) {
                kernel_header.CheckSource(kernel_lines,name,link,help,value,def);
              } else if (link.starts_with("FL:::/Compiler/CompilerA.HH,")) {
                kernel_header.CheckSource(compiler_lines,name,link,help,value,def);
              } else if (link.starts_with("FL:::/Adam/ABlkDev/DskPrt.HC,") ||
                         link.starts_with("FL:::/Adam/Opt/Utils/Diff.HC,") || link.starts_with("FL:::/Adam/Opt/Utils/Find.HC,")) {
                DiskHeaders::DiskDefine(vm,def,disk_symbols);
              } else if (ControlHeaders::IsControlDefine(link)) {
                Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX,
                      "Invalid control define");
                ControlHeaders::Define(name,link,help,value,control_symbols);
              } else if (link.starts_with(MacroHeaders::source)) {
                MacroHeaders::Define(def,name,link,help,value,macro_symbols);
              } else if (link.starts_with(WidgetHeaders::source)) {
                Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX,
                      "Invalid widget define");
                WidgetHeaders::Define(name,link,help,value,widget_symbols);
              } else if (link.starts_with(FileManagerHeaders::source)) {
                Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX,"Invalid file manager define");
                FileManagerHeaders::Define(name,link,help,value,fm_symbols);
              } else if (link.starts_with(GodHeaders::song)) {
                GodHeaders::Duration(def,name,link,help,value,god_symbols);
              } else if (link.starts_with(SoundHeaders::root)) {
                SoundHeaders::Define(def,name,link,help,value,split_sound);
              } else if (name=="GOD_BAD_BITS" || name=="GOD_GOOD_BITS") {
                GodHeaders::Bits(def,name,link,help,value,god_symbols);
              } else if (name=="PCI_DEV_FILE") {
                ProcessorHeaders::DeviceFile(def,link,help,value,processor_symbols);
              } else if (name=="HDR_NUM") {
                Check(link=="FL:::/Doc/Source/Adam/AHash.HC.Z,327" && value=="16" &&
                          help=="Info;Hash;Cmd Line (Typically)" && uint32_t(def[2])==HTT_DEFINE_STR &&
                          !def[9] && def[10]==UINT64_MAX && report_symbols.insert(name).second,
                      "Invalid hash depth bound");
              } else if (name=="PF_ARRAY_CNT") {
                Check(link==std::string(ReportHeaders::profile_source)+"4" &&
                          help==ReportHeaders::profiler && value=="0x100000" &&
                          uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
                          report_symbols.insert(name).second,"Invalid profiler array bound");
              } else if ((def[3] || def[4]) &&
                         !PopUpHeaders::EditorDefine(def,name,link,help,value,popup_symbols)) {
                const auto line=NativeDeclaration(name,link,def[4]);
                Check(line.starts_with("#define ") && uint32_t(def[2])==HTT_DEFINE_STR &&
                          def[10]==UINT64_MAX && !def[9],"Invalid native Adam define");
                if (link.starts_with(registry_link) || link.starts_with(install_link)) {
                  Check(line.starts_with("#define "+name+"\t") ||
                            line.starts_with("#define "+name+" "),
                        "Invalid registry definition");
                } else if (link.starts_with(find_link) || link.starts_with(term_link) ||
                           link.starts_with(make_doc_link)) {
                  Check(line.starts_with("#define "+name+"\t") && line.ends_with("\t"+value) &&
                            doc_symbols.insert(name).second,
                        ("Invalid editor constant "+name).c_str());
                } else if (name=="MV_FILE_MAX") {
                  Check(!movie_limit && link.starts_with(recording_link) &&
                            value=="0x007FF000","Invalid movie file size define");
                  movie_limit=true;
                } else {
                  Check((name=="SE_NOISE" || name=="SE_SWEEP") &&
                            link.starts_with(sound_link) && value==(name=="SE_NOISE" ? "0" : "1") &&
                            sound_defines.insert(name).second,
                        "Invalid native sound effect define");
                }
              } else
                Check(!def[9] && def[10] == UINT64_MAX,
                      "Unexpected compiler namespace definition");
            } else
              StartupDefine(def,before);
          } else if (!classes && type == HTT_HELP_FILE) {
            Allocation(address, 1, sizeof(CHashSrcSym));
            const auto help = Read<8>(address);
            for (auto i:{1,3,4}) String(help[i]);
            const auto name = ReadGuestName(vm, help[1]);
            const auto link=ReadGuestName(vm,help[3]),idx=ReadGuestName(vm,help[4]);
            const struct {
              std::string_view name, source, index;
              bool *registered;
            } docs[]{
                {"/Doc/ODE.DD.Z", "/Adam/AMathODE.HC,", "Math/ODE", &ode_help},
                {"/Doc/TextBase.DD.Z", "/Adam/Gr/GrTextBase.HC,",
                 "TextBase Layer;Char/TextBase Layer", &text_help},
                {"/Doc/Transform.DD.Z", "/Adam/Gr/GrDC.HC,",
                 "Graphics/Math/3D Transformation", &transform_help},
                {"/Doc/GRFiles.DD.Z", "/Adam/Gr/GrDC.HC,", "Graphics/GR Files", &gr_files_help},
                {"/Doc/Sprite.DD.Z", "/Adam/Gr/SpriteNew.HC,", "Graphics/Sprite;Sprites", &sprite_help},
                {"/Doc/HeapDbg.DD.Z", "/Adam/Opt/Utils/HeapLog.HC,",
                 "Debugging/Heap;Memory/Debugging", &heap_log_help},
                {"/Doc/Profiler.DD.Z", "/Adam/Opt/Utils/Profiler.HC,3",
                 ReportHeaders::profiler, &profiler_help},
                {"/Doc/DolDoc.DD.Z", "/Doc/Source/Adam/DolDoc/MakeDoc.HC.Z,5", "DolDoc", &doldoc_help},
                {"/Doc/Ctrls.DD.Z", "/Doc/Source/Adam/Ctrls/MakeCtrls.HC.Z,5", "Ctrls", &ctrls_help},
                {"/Doc/God.DD.Z", "/Doc/Source/Adam/God/MakeGod.HC.Z,5", "God", &god_help},
            };
            const auto *doc=std::find_if(std::begin(docs),std::end(docs),[&](const auto &item) {
              return name.ends_with(item.name);
            });
            const bool valid=doc==std::end(docs) ? help_files.erase({name,link,idx})==1 :
                !*doc->registered && link.find(doc->source)!=link.npos && idx==doc->index;
            Check(valid && uint32_t(help[2])==(HTT_HELP_FILE|HTF_PUBLIC) &&
                      !help[5] && !help[6] && !help[7],
                  ("Invalid Adam help registration " + name).c_str());
            if (doc!=std::end(docs)) *doc->registered=true;
          } else if (!classes && type == HTT_EXPORT_SYS_SYM) {
            Allocation(address, 1, sizeof(CHashExport));
            String(entry[1]);
            const auto name = ReadGuestName(vm, entry[1]);
            const auto symbol = Read<9>(address);
            const auto link = symbol[3] ? ReadGuestName(vm, symbol[3]) : std::string{};
            if (name.starts_with("BHD_") || name.starts_with("BDVD_") ||
                name.starts_with("BMHD_") || name.starts_with("BMHD2_")) {
              String(symbol[3]);
              installers.Label(name,link,symbol);
            } else if (auto *image = AsmSource(link)) {
              String(symbol[3]);
              // CmpFixUpJITAsm copies the source link into a fresh immediate
              // export. The typed _extern keeps the help index.
              Check(uint32_t(symbol[2])==(HTT_EXPORT_SYS_SYM|HTF_IMM) &&
                        link.starts_with("FL:") && !symbol[4] &&
                        !symbol[5] && !symbol[6] && !symbol[7] &&
                        image->exports.emplace(name, symbol[8]).second,
                    ("Invalid Adam assembler label " + name).c_str());
            } else {
              String(symbol[3]);
              Check(std::ranges::any_of(home_signatures,[&](const CHomeSignature &s) {
                        return s.MatchesLabel(name,link);
                      }) && !symbol[4] && !symbol[5] && !symbol[6] && !symbol[7] &&
                      uint32_t(symbol[2]) == (HTT_EXPORT_SYS_SYM | HTF_IMM) &&
                      Contains(compiler_payload,symbol[8],1) &&
                      home_exports.emplace(name, symbol[8]).second,
                  "Invalid native Home export");
            }
          } else {
            if (!classes || (type != 1 && type != 0x200))
              throw std::runtime_error("Unexpected Adam namespace entry " +
                                       ReadGuestName(vm, entry[1]));
            Allocation(address, 1, type == 1 ? 72 : 48);
            String(entry[1]);
          }
          address = entry[0];
        }
    }
  }
};
