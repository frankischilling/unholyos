#pragma once

static const char *TextProbeAccel(std::string_view mode)
{
  if (mode=="--processor-services" || mode=="--function-records" ||
      mode=="--storage-iso" || mode=="--source-map" || mode=="--progress" || mode=="--database")
    return std::getenv("FRAME_ACCEL");
  return mode.ends_with("-reference") ? nullptr : std::getenv("TEXT_PROBE_ACCEL");
}

static CMonitorCPU TextProbeCPU(std::string_view mode)
{
  // KVM can expose the host vendor. ProcessorServices checks qemu64's TCG vendor.
  if (mode=="--processor-services")
    return {"1","qemu64,vendor=AuthenticAMD"};
  if (mode.starts_with("--disk-cache-smp") || mode.starts_with("--task-wait-smp"))
    return "4";
  return "1";
}

constexpr CTextProbe doc_dbl_buf_probe{
    "doc-dbl-buf", "/DocDblBufProbe.HC", "", "Double buffer ",
    "DONE", "Double buffer 7F DONE\n", {}, true};
constexpr CTextProbe doc_key_swap_probe{
    "doc-key-swap", "/DocKeySwapProbe.HC", "", "Key swaps ",
    "DONE", "Key swaps 7F 0 2 codes FF DONE\n", {}, true};

constexpr CTextProbe doc_term_links_probe{
    "doc-term-links", "/DocTermLinksProbe.HC", "", "Terminal links ",
    "DONE", "Terminal links 3FFF DONE\n", {}, true};
constexpr CTextProbe doc_global_links_probe{
    "doc-global-links", "/DocGlobalLinksProbe.HC", "", "Global links ",
    "DONE", "Global links FFFFF DONE\n", {}, true};
constexpr CTextProbe doc_show_flags_probe{
    "doc-show-flags", "/DocShowFlagsProbe.HC", "", "Doc flags ",
    "DONE", "Doc flags 1BE 1BE 1BE 3FF 3 1BE F 1 -128 DONE\n", {}, true};

constexpr CTextProbe rect_probe{
    "rect", "/RectProbe.HC", "", "Rectangle errors",
    "Rectangle errors", "Rectangle errors 0\n", {}, true};
constexpr CTextProbe curve_flags_probe{
    "curve-flags", "/CurveFlagsProbe.HC", "", "Curve flags ",
    "DONE", curve_flags_output, {}, true};

constexpr CTextProbe launch_path_probe{
    "launch-path", "/LaunchPathProbe.HC", "", "Launch path ",
    "DONE", "Launch path FFFF 7F DONE\n", {}, true};

constexpr CTextProbe prompt_path_probe{
    "prompt-path", "/PromptPathProbe.HC", "", "Prompt path ",
    "DONE", "Prompt path 7FF DONE\n", {}, true};

constexpr CTextProbe asm_context_probe{
    "asm-context", "/AsmContextProbe.HC", "", "Asm context ",
    "DONE", "Asm context 1FF DONE\n", {}, true};

constexpr CTextProbe stream_context_probe{
    "stream-context", "/StreamContextProbe.HC", "", "Stream context ",
    "DONE", "Stream context FFF DONE\n", {}, true};

static const CTextProbe *TextProgramProbe(std::string_view mode)
{
  constexpr std::string_view suffix = "-reference";
  if (mode == "--rax-pointer-reference")
    return &rax_pointer_probe;
  if (mode.ends_with(suffix))
    mode.remove_suffix(suffix.size());
  if (mode == "--launch-path")
    return &launch_path_probe;
  if (mode == "--prompt-path")
    return &prompt_path_probe;
  if (mode == "--asm-context")
    return &asm_context_probe;
  if (mode == "--stream-context")
    return &stream_context_probe;
  if (mode == "--uasm-rows")
    return &uasm_rows_probe;
  if (mode == "--uasm-fields")
    return &uasm_fields_probe;
  if (mode == "--uasm-address")
    return &uasm_address_probe;
  if (mode == "--uasm-cache")
    return &uasm_cache_probe;
  if (mode == "--uasm-source")
    return &uasm_source_probe;
  if (mode == "--segment-print")
    return &segment_print_probe;
  if (mode == "--gr-composite")
    return &composite_probe;
  if (mode == "--rect")
    return &rect_probe;
  if (mode == "--curve-flags")
    return &curve_flags_probe;
  if (mode == "--doc-dbl-buf")
    return &doc_dbl_buf_probe;
  if (mode == "--doc-term-links")
    return &doc_term_links_probe;
  if (mode == "--doc-global-links")
    return &doc_global_links_probe;
  if (mode == "--doc-live-links")
    return &doc_live_links_probe;
  if (mode == "--doc-show-flags")
    return &doc_show_flags_probe;
  if (mode == "--doc-key-swap")
    return &doc_key_swap_probe;
  return nullptr;
}

static int TestTextProgram(int argc, char **argv, bool reference,
                           std::span<const CTextProbe> probes,
                           std::span<const CModuleFile> sources={},const char *cpus="1")
{
  char path[] = "/tmp/unholyos-text-program-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    fs::create_directories(dir);
    if (!reference)
      for (const auto &probe:probes)
        VerifyHostModuleMedia(argv[3],std::string("Linux/Fixtures")+probe.source,
                              probe.source+1);
    const auto *accel=reference ? nullptr : TextProbeAccel(argv[1]);
    CMonitor vm(argv[2],argv[3],dir,FrameMachine(accel),"512",false,{},false,
                reference,false,{},cpus);
    vm.Connect(accel);
    std::string boot;
    if (!reference) {
      // A single requested result can share a DVD with many startup probes.
      vm.ResetDeadline(60s);
      boot=vm.WaitSerial(dir/"serial.log",BOOT_MARKER,0,30s,{},true);
    }
    DriveCharacterGraphics(
        vm, dir, boot, reference, false,
        false, false, false, false, false, false, false, probes, sources);
    vm.Quit();
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}

static int TestTextProgram(int argc,char **argv,bool reference,const CTextProbe &probe)
{
  return TestTextProgram(argc,argv,reference,{&probe,1});
}

#include "TestNativeKernelImage.hpp"
#include "TestNativeRawCompiler.hpp"
#include "TestStartOS.hpp"

static int TestNativeLink(int argc,char **argv)
{
  char path[]="/tmp/unholyos-native-link-XXXXXX";
  if (argc==4 && !mkdtemp(path))
    return 1;
  const fs::path dir=argc==5?fs::absolute(argv[4]):fs::path(path);
  const auto first=dir/"first",second=dir/"second";
  const auto image=dir/"NativeBuild.ISO.C";
  try {
    fs::create_directories(first);
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeLinkProbe.HC","NativeLinkProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeLinkMultiProbe.HC","NativeLinkMultiProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeWeakProbe.HC","NativeWeakProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeComdatProbe.HC","NativeComdatProbe.HC");
    {
      CMonitor vm(argv[2],argv[3],first,"pc","512",false,{},false,true);
      vm.Connect();
      const auto boot=vm.Boot(first/"serial.log");
      auto test=OriginalKernelTerminal(vm,first,boot,false);
      test.WaitDesktop("T:/Home>");
      vm.ResetDeadline(180s);
      test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
      test.cmd(R"(ExeFile2("::/NativeLinkProbe.HC");)");
      test.wait_text("Native link FF DONE");
      test.cmd(R"(ExeFile2("::/NativeLinkMultiProbe.HC");)");
      test.wait_text("Native multi link FF DONE");
      test.cmd(R"(ExeFile2("::/NativeWeakProbe.HC");)");
      test.wait_text("Native weak FF DONE");
      test.cmd(R"(ExeFile2("::/NativeComdatProbe.HC");)");
      test.wait_text("Native COMDAT 3 DONE");
      test.cmd(R"("Native DVD %d DONE\n",NativeMultiBuildDVD;)");
      test.wait_text("Native DVD 1 DONE");
      test.cmd(R"("NATIVEISO %X %X %X\n",multi_dvd,&multi_dvd_size,multi_compiler;)");
      const auto dvd=test.addresses("NATIVEISO ",{1,8,1});
      test.cmd(R"("NATIVEMOD %X %X %X\n",&multi_compiler_size,multi_linker,&multi_linker_size;)");
      const auto mods=test.addresses("NATIVEMOD ",{8,1,8});
      const auto dvd_size=ReadPhysical<1>(vm,dvd[1])[0];
      const auto compiler_size=ReadPhysical<1>(vm,mods[0])[0];
      const auto linker_size=ReadPhysical<1>(vm,mods[2])[0];
      Check(test.in_memory(dvd[0],dvd_size) && test.in_memory(dvd[2],compiler_size) &&
            test.in_memory(mods[1],linker_size),"Invalid native build capture extent");
      vm.Command(R"({"execute":"stop"})");
      CaptureGuestFile(vm,image,dvd[0],dvd_size);
      const auto compiler=CaptureGuestFile(vm,dir/"Compiler.BIN",dvd[2],compiler_size);
      const auto linker=CaptureGuestFile(vm,dir/"NativeLink.BIN",mods[1],linker_size);
      const auto disc=FileRead(image);
      constexpr size_t redsea=88*512,dvd_block=2048;
      Check(disc.size()>redsea+512 && disc.size()%dvd_block==0 &&
            HasBytes(disc,16*dvd_block+1,"CD001") && disc[redsea+3]==0x88,
            "Invalid guest-built native DVD");
      const auto root=ReadLE(disc,redsea+24,8);
      VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN",compiler);
      VerifyOriginalProjectFile(disc,root,"Compiler/Native","NativeLink.BIN",linker);
      vm.Quit();
    }
    fs::create_directories(second);
    CMonitor vm(argv[2],image,second,"pc","512",false,{},false,true);
    vm.Connect();
    const auto boot=vm.Boot(second/"serial.log");
    auto test=OriginalKernelTerminal(vm,second,boot,false);
    test.WaitDesktop("T:/Home>");
    vm.ResetDeadline(180s);
    test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
    test.cmd(R"(ExeFile2("::/NativeLinkProbe.HC");)");
    test.wait_text("Native link FF DONE");
    test.cmd(R"(ExeFile2("::/NativeLinkMultiProbe.HC");)");
    test.wait_text("Native multi link FF DONE");
    test.cmd(R"(ExeFile2("::/NativeWeakProbe.HC");)");
    test.wait_text("Native weak FF DONE");
    test.cmd(R"(ExeFile2("::/NativeComdatProbe.HC");)");
    test.wait_text("Native COMDAT 3 DONE");
    vm.Quit();
    std::cout<<"Guest-linked compiler and separate-object linker installed on a guest-built DVD; "
                "cold boot and second-generation conversion passed\n";
    if (argc==4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}

static bool IsNativeBuildMode(int argc,std::string_view mode)
{
  return (argc==9 && mode=="--startup-exceptions") ||
         (argc==4 && IsPackedKernelMode(mode)) ||
         ((argc==4 || argc==5) && mode=="--native-link") ||
         (argc==5 && (mode=="--packed-kernel-sizes" || mode=="--startup-spawn" ||
                      mode=="--native-kernel-image" ||
                      mode=="--native-kernel-pack" || mode=="--native-raw-compiler" ||
                      mode=="--debug-distro" || mode=="--debug-embedded"));
}

static int TestNativeBuild(int argc,char **argv,std::string_view mode)
{
  if (mode=="--startup-exceptions")
    return TestStartupExceptions(argv);
  if (mode=="--startup-spawn")
    return TestStartupSpawn(argv);
  if (mode=="--debug-distro" || mode=="--debug-embedded")
    return TestDebugDistro(argv);
  if (mode=="--native-kernel-image" || mode=="--native-kernel-pack" || IsPackedKernelMode(mode))
    return TestNativeKernelImage(argc,argv);
  if (mode=="--native-raw-compiler")
    return TestNativeRawCompiler(argv);
  return TestNativeLink(argc,argv);
}

static int TestDocPrint(int argc,char **argv,bool reference)
{
  if (!reference)
    return TestTextProgram(argc,argv,false,doc_print_probes);
  const CModuleFile source{fs::absolute("Linux/Fixtures/DocDelimiters.HC"),
                           "DocDelimiters.HC","doc-delimiters-source"};
  return TestTextProgram(argc,argv,true,doc_print_probes,{&source,1});
}

static int TestClassReturns(int argc,char **argv,bool reference)
{
  const CModuleFile sources[]{
    {fs::absolute("Linux/Fixtures/ClassReturnProbe.HC"),
     "ClassReturnProbe.HC","class-return-source"},
    {fs::absolute("Linux/Fixtures/ClassReturnModuleProbe.HC"),
     "ClassReturnModuleProbe.HC","class-return-module-source"}};
  return TestTextProgram(argc,argv,reference,class_return_probes,
                         reference ? std::span<const CModuleFile>(sources) :
                                     std::span<const CModuleFile>{});
}

static int TestLexSavePoints(int argc,char **argv,bool reference)
{
  if (!reference)
    return TestTextProgram(argc,argv,false,lex_save_points_probe);
  const CModuleFile source{fs::absolute("Linux/Fixtures/LexSavePointProbe.HC"),
                           "LexSavePointProbe.HC","lex-save-points-source"};
  return TestTextProgram(argc,argv,true,{&lex_save_points_probe,1},{&source,1});
}

static int TestSizeOffset(int argc,char **argv,bool reference)
{
  constexpr CTextProbe probes[]{
      {"size-offset","/SizeOffsetProbe.HC","","Size offset ",
       "DONE","Size offset FF DONE\n",{},true,"B:/SizeOffsetProbe.HC"},
      {"recorded-size","/RecordedSize.HC","","Recorded sizes ",
       "DONE","Recorded sizes FF 28 0 DONE\n",{},true,"B:/RecordedSize.HC"},
      {"config-layout","/ConfigLayout.HC","","Config layout ",
       "DONE","Config layout 3F DONE\n",{},true,"B:/ConfigLayout.HC"},
      {"config-math","/ConfigMath.HC","","Config math ",
       "DONE","Config math 3F DONE\n",{},true,"B:/ConfigMath.HC"},
      {"config-bits","/ConfigBits.HC","","Config bits ",
       "DONE","Config bits FFF DONE\n",{},true,"B:/ConfigBits.HC"}};
  const CModuleFile sources[]{
      {fs::absolute("Linux/Fixtures/SizeOffsetProbe.HC"),
       "SizeOffsetProbe.HC","size-offset-source"},
      {fs::absolute("Linux/Fixtures/RecordedSize.HC"),
       "RecordedSize.HC","recorded-size-source"},
      {fs::absolute("Linux/Fixtures/ConfigLayout.HC"),
       "ConfigLayout.HC","config-layout-source"},
      {fs::absolute("Linux/Fixtures/ConfigMath.HC"),
       "ConfigMath.HC","config-math-source"},
      {fs::absolute("Linux/Fixtures/ConfigBits.HC"),
       "ConfigBits.HC","config-bits-source"}};
  return TestTextProgram(argc,argv,reference,probes,
                         reference ? std::span<const CModuleFile>{sources} :
                                     std::span<const CModuleFile>{});
}

static int TestAsmGrammar(int argc,char **argv,bool reference)
{
  constexpr CTextProbe probe{"asm-grammar","/AsmGrammarProbe.HC","","Asm grammar ",
      "DONE","Asm grammar FF DONE\n",{},true,"B:/AsmGrammarProbe.HC"};
  const CModuleFile source{fs::absolute("Linux/Fixtures/AsmGrammarProbe.HC"),
                           "AsmGrammarProbe.HC","asm-grammar-source"};
  return TestTextProgram(argc,argv,reference,{&probe,1},
                         reference ? std::span<const CModuleFile>{&source,1} :
                                     std::span<const CModuleFile>{});
}

static bool IsLexQueryProbe(std::string_view mode)
{
  return mode == "--parser-callers" || mode == "--parser-callers-reference" ||
         mode == "--assembler-callers" || mode == "--assembler-callers-reference" ||
         mode == "--label-callers" || mode == "--label-callers-reference" ||
         mode == "--member-list-reference" || mode == "--lex-stream-reference" ||
         mode == "--prs-lib-reference" || mode == "--aot-blocks-reference" ||
         mode == "--aot-blocks-module-reference" ||
         mode == "--call-registers-reference" ||
         mode == "--asm-resolve-reference" || mode == "--asm-resolve-module-reference" ||
         mode == "--asm-operand-reference" || mode == "--asm-operand-module-reference" ||
         mode == "--asm-inst-reference" || mode == "--asm-inst-module-reference" ||
         mode == "--compiler-init-reference" || mode == "--compiler-init" ||
         mode == "--asm-init-reference" || mode == "--asm-init-module-reference" ||
         mode == "--opt-lib-reference" || mode == "--opt-lib-module-reference" ||
         mode == "--opt-br-reference" || mode == "--opt-br-module-reference" ||
         mode == "--cmp-join-reference" || mode == "--cmp-join-module-reference" ||
         mode == "--back-lib-reference" || mode == "--back-lib-module-reference" ||
         mode == "--back-mov-reference" || mode == "--back-mov-module-reference" ||
         mode == "--trace-records-reference" || mode == "--trace-records-module-reference" ||
         mode == "--opt-stack-reference" || mode == "--opt-stack-module-reference" ||
         mode == "--opt-regs-reference" || mode == "--opt-regs-module-reference" ||
         mode == "--opt-addr-reference" || mode == "--opt-addr-module-reference" ||
         mode == "--opt-tree-reference" || mode == "--opt-tree-module-reference" ||
         mode == "--opt-flow-reference" || mode == "--opt-flow-module-reference" ||
         mode == "--back-mul-reference" || mode == "--back-mul-module-reference" ||
         mode == "--back-add-reference" || mode == "--back-add-module-reference" ||
         mode == "--back-tpl-reference" || mode == "--back-tpl-module-reference" ||
         mode == "--back-fp-reference" || mode == "--back-fp-module-reference" ||
         mode == "--back-equ-reference" || mode == "--back-equ-module-reference" ||
         mode == "--back-br-reference" || mode == "--back-br-module-reference" ||
         mode == "--back-logic-reference" || mode == "--back-logic-module-reference" ||
         mode == "--back-jump-reference" || mode == "--back-jump-module-reference" ||
         mode == "--back-que-reference" || mode == "--back-que-module-reference" ||
         mode == "--back-mask-reference" || mode == "--back-mask-module-reference" ||
         mode == "--back-case-reference" || mode == "--back-case-module-reference" ||
         mode == "--opt-emit-reference" || mode == "--opt-emit-module-reference" ||
         mode == "--opt-code-reference" || mode == "--opt-code-module-reference" ||
         mode == "--opt-patch-reference" || mode == "--opt-patch-module-reference" ||
         mode == "--prs-expr-reference" || mode == "--prs-expr-module-reference" ||
         mode == "--prs-decl-reference" || mode == "--prs-decl-module-reference" ||
         mode == "--prs-init-reference" || mode == "--prs-init-module-reference" ||
         mode == "--prs-call-reference" || mode == "--prs-call-module-reference" ||
         mode == "--prs-flow-reference" || mode == "--prs-flow-module-reference" ||
         mode == "--prs-cases-reference" || mode == "--prs-cases-module-reference" ||
         mode == "--prs-glbl-reference" || mode == "--prs-glbl-module-reference" ||
         mode == "--prs-guard-reference" || mode == "--prs-guard-module-reference" ||
         mode == "--prs-block-reference" || mode == "--prs-block-module-reference" ||
         mode == "--prs-inline-reference" || mode == "--prs-inline-module-reference" ||
         mode == "--prs-buf-reference" || mode == "--prs-buf-module-reference" ||
         mode == "--prs-link-reference" || mode == "--prs-link-module-reference" ||
         mode == "--prs-unit-reference" || mode == "--prs-unit-module-reference" ||
         mode == "--prs-recover-reference" || mode == "--prs-recover-module-reference" ||
         mode == "--prs-exec-reference" || mode == "--prs-exec-module-reference" ||
         mode == "--prs-eval-reference" || mode == "--prs-eval-module-reference" ||
         mode == "--asm-fix-reference" || mode == "--asm-fix-module-reference" ||
         mode == "--lex-save-points" || mode == "--lex-save-points-reference" ||
         mode == "--size-offset" || mode == "--size-offset-reference" ||
         mode == "--lex-literal" || mode == "--lex-literal-reference" ||
         mode == "--zero-width" || mode == "--zero-width-reference" ||
         mode == "--unary-types" || mode == "--unary-types-reference" ||
         mode == "--computed-scalar-deref" || mode == "--computed-scalar-deref-reference";
}

static int TestLexQueryProbe(int argc, char **argv, std::string_view mode)
{
  const bool reference = mode.ends_with("-reference");
  if (mode=="--parser-callers" || mode=="--parser-callers-reference") {
    static constexpr std::string_view errors[]{
        "Compiler","Compiler","Compiler","Compiler","Compiler",
        "Compiler","Compiler","Compiler","Compiler","Compiler","UndefExt"};
    constexpr CTextProbe probe{"parser-callers","/ParserCallerProbe.HC","","Parser callers ",
                               "DONE","Parser callers 7FFF DONE\n",errors,true};
    return TestTextProgram(argc,argv,reference,probe);
  }
  if (mode=="--assembler-callers" || mode=="--assembler-callers-reference") {
    static constexpr auto errors=[] {
      std::array<std::string_view,34> tags{};
      tags.fill("Compiler");
      return tags;
    }();
    constexpr CTextProbe probe{"assembler-callers","/AssemblerCallerProbe.HC","","Asm callers ",
                               "DONE","Asm callers 1FFFFFFF 1FF DONE\n",errors,true};
    return TestTextProgram(argc,argv,reference,probe);
  }
  if (mode=="--label-callers" || mode=="--label-callers-reference") {
    constexpr CTextProbe probe{"label-callers","/LabelCallerProbe.HC","","Label callers ",
                               "DONE","Label callers 3FF DONE\n",compiler_exception,true};
    return TestTextProgram(argc,argv,reference,probe);
  }
  if (mode=="--member-list-reference")
    return TestTextProgram(argc,argv,true,member_list_probe);
  if (mode=="--lex-stream-reference")
    return TestTextProgram(argc,argv,true,lex_stream_probe);
  if (mode=="--prs-lib-reference")
    return TestTextProgram(argc,argv,true,prs_lib_probe);
  if (mode=="--aot-blocks-reference")
    return TestTextProgram(argc,argv,true,aot_blocks_probe);
  if (mode=="--asm-resolve-reference")
    return TestTextProgram(argc,argv,true,asm_resolve_probe);
  if (mode=="--asm-operand-reference" || mode=="--asm-operand-module-reference") {
    constexpr CTextProbe source_probe{"asm-operand","/AsmOperandProbe.HC","","Asm operand ",
        "DONE","Asm operand FFFFFFFFFF DONE\n",compiler_exception,true,"B:/AsmOperandProbe.HC"};
    constexpr CTextProbe module_probe{"asm-operand-module","/AsmOperandModuleProbe.HC","",
        "Asm operand ","Operand AOT DONE",
        "Asm operand FFFFFFFFFF DONE\nOperand compile 0\nOperand load 1\nOperand AOT DONE\n",
        compiler_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/AsmOperandProbe.HC"),
                             "AsmOperandProbe.HC","asm-operand-source"};
    const auto &probe=mode=="--asm-operand-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--asm-inst-reference" || mode=="--asm-inst-module-reference") {
    constexpr CTextProbe source_probe{"asm-inst","/AsmInstProbe.HC","","Asm inst ",
        "DONE","Asm inst FFFFFFFFFFFF DONE\n",compiler_exception,true,"B:/AsmInstProbe.HC"};
    constexpr CTextProbe module_probe{"asm-inst-module","/AsmInstModuleProbe.HC","",
        "Asm inst ","Inst AOT DONE",
        "Asm inst FFFFFFFFFFFF DONE\nInst compile 0\nInst load 1\nInst AOT DONE\n",
        compiler_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/AsmInstProbe.HC"),
                             "AsmInstProbe.HC","asm-inst-source"};
    const auto &probe=mode=="--asm-inst-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--compiler-init-reference" || mode=="--compiler-init") {
    constexpr CTextProbe probes[]{
      {"compiler-init","/CompilerInitProbe.HC","","Compiler init ","DONE",
       "Compiler init 7F 8 DONE\n",{},true,"B:/CompilerInitProbe.HC"},
      {"compiler-init-module","/CompilerInitModuleProbe.HC","","Compiler init ","Reload AOT DONE",
       "Compiler init 7F 8 DONE\nReload compile 0\nReload load 1\nReload AOT DONE\n",{},true}
    };
    const CModuleFile source{fs::absolute("Linux/Fixtures/CompilerInitProbe.HC"),
                             "CompilerInitProbe.HC","compiler-init-source"};
    return TestTextProgram(argc,argv,reference,probes,
                           reference ? std::span<const CModuleFile>{&source,1} :
                                       std::span<const CModuleFile>{});
  }
  if (mode=="--asm-init-reference" || mode=="--asm-init-module-reference") {
    constexpr CTextProbe source_probe{"asm-init","/AsmInitProbe.HC","","Asm init ",
        "DONE","Asm init FFFFFFFFF DONE\n",compiler_exception,true,"B:/AsmInitProbe.HC"};
    constexpr CTextProbe module_probe{"asm-init-module","/AsmInitModuleProbe.HC","",
        "Asm init ","Init AOT DONE",
        "Asm init FFFFFFFFF DONE\nInit compile 0\nInit load 1\nInit AOT DONE\n",
        compiler_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/AsmInitProbe.HC"),
                             "AsmInitProbe.HC","asm-init-source"};
    const auto &probe=mode=="--asm-init-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-lib-reference" || mode=="--opt-lib-module-reference") {
    constexpr CTextProbe source_probe{"opt-lib","/OptLibProbe.HC","","Opt lib ",
        "DONE","Opt lib FFFFFFF DONE\n",{},true,"B:/OptLibProbe.HC"};
    constexpr CTextProbe module_probe{"opt-lib-module","/OptLibModuleProbe.HC","",
        "Opt lib ","Lib AOT DONE",
        "Opt lib FFFFFFF DONE\nLib compile 0\nLib load 1\nLib AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptLibProbe.HC"),
                             "OptLibProbe.HC","opt-lib-source"};
    const auto &probe=mode=="--opt-lib-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-br-reference" || mode=="--opt-br-module-reference") {
    constexpr CTextProbe source_probe{"opt-br","/OptBrProbe.HC","","Opt br ",
        "DONE","Opt br FFFFFFFFFFF DONE\n",{},true,"B:/OptBrProbe.HC"};
    constexpr CTextProbe module_probe{"opt-br-module","/OptBrModuleProbe.HC","",
        "Opt br ","Branch AOT DONE",
        "Opt br FFFFFFFFFFF DONE\nBranch compile 0\nBranch load 1\nBranch AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptBrProbe.HC"),
                             "OptBrProbe.HC","opt-br-source"};
    const auto &probe=mode=="--opt-br-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--cmp-join-reference" || mode=="--cmp-join-module-reference") {
    constexpr CTextProbe source_probe{"cmp-join","/CmpJoinProbe.HC","","Cmp join ",
        "DONE","Cmp join FFFFFFFFFFF DONE\n",four_compiler_exceptions,true,"B:/CmpJoinProbe.HC"};
    constexpr CTextProbe module_probe{"cmp-join-module","/CmpJoinModuleProbe.HC","",
        "Cmp join ","Join AOT DONE",
        "Cmp join FFFFFFFFFFF DONE\nJoin compile 0\nJoin load 1\nJoin AOT DONE\n",
        four_compiler_exceptions,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/CmpJoinProbe.HC"),
                             "CmpJoinProbe.HC","cmp-join-source"};
    const auto &probe=mode=="--cmp-join-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-lib-reference" || mode=="--back-lib-module-reference") {
    constexpr CTextProbe source_probe{"back-lib","/BackLibProbe.HC","","Back lib ",
        "DONE","Back lib FFFFFFFFF 32D85C43C6A40725 DONE\n",compiler_exception,true,"B:/BackLibProbe.HC"};
    constexpr CTextProbe module_probe{"back-lib-module","/BackLibModuleProbe.HC","",
        "Back lib ","BackLib AOT DONE",
        "Back lib FFFFFFFFF 32D85C43C6A40725 DONE\nBackLib compile 0\nBackLib load 1\nBackLib AOT DONE\n",
        compiler_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackLibProbe.HC"),
                             "BackLibProbe.HC","back-lib-source"};
    const auto &probe=mode=="--back-lib-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-mov-reference" || mode=="--back-mov-module-reference") {
    constexpr CTextProbe source_probe{"back-mov","/BackMovProbe.HC","","Back mov ",
        "DONE","Back mov FFFFFFFF 1E047B6935098B3D DONE\n",{},true,"B:/BackMovProbe.HC"};
    constexpr CTextProbe module_probe{"back-mov-module","/BackMovModuleProbe.HC","",
        "Back mov ","BackMov AOT DONE",
        "Back mov FFFFFFFF 1E047B6935098B3D DONE\nBackMov compile 0\nBackMov load 1\nBackMov AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackMovProbe.HC"),
                             "BackMovProbe.HC","back-mov-source"};
    const auto &probe=mode=="--back-mov-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--trace-records-reference" || mode=="--trace-records-module-reference") {
    constexpr CTextProbe source_probe{"trace-records","/TraceRecordsProbe.HC","","Trace records ",
        "DONE","Trace records FFFFFFFFF DONE\n",undefined_extern_exception,true,"B:/TraceRecordsProbe.HC"};
    constexpr CTextProbe module_probe{"trace-records-module","/TraceRecordsModuleProbe.HC","",
        "Trace records ","TraceRecords AOT DONE",
        "Trace records FFFFFFFFF DONE\nTraceRecords compile 0\nTraceRecords load 1\nTraceRecords AOT DONE\n",
        undefined_extern_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/TraceRecordsProbe.HC"),
                             "TraceRecordsProbe.HC","trace-records-source"};
    const auto &probe=mode=="--trace-records-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-stack-reference" || mode=="--opt-stack-module-reference") {
    constexpr CTextProbe source_probe{"opt-stack","/OptStackProbe.HC","","Opt stack ",
        "DONE","Opt stack FFFFFFFFF DONE\n",{},true,"B:/OptStackProbe.HC"};
    constexpr CTextProbe module_probe{"opt-stack-module","/OptStackModuleProbe.HC","",
        "Opt stack ","Stack AOT DONE",
        "Opt stack FFFFFFFFF DONE\nStack compile 0\nStack load 1\nStack AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptStackProbe.HC"),
                             "OptStackProbe.HC","opt-stack-source"};
    const auto &probe=mode=="--opt-stack-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-regs-reference" || mode=="--opt-regs-module-reference") {
    constexpr CTextProbe source_probe{"opt-regs","/OptRegsProbe.HC","","Opt regs ",
        "DONE","Opt regs FFFFFFFFF DONE\n",{},true,"B:/OptRegsProbe.HC"};
    constexpr CTextProbe module_probe{"opt-regs-module","/OptRegsModuleProbe.HC","",
        "Opt regs ","Regs AOT DONE",
        "Opt regs FFFFFFFFF DONE\nRegs compile 0\nRegs load 1\nRegs AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptRegsProbe.HC"),
                             "OptRegsProbe.HC","opt-regs-source"};
    const auto &probe=mode=="--opt-regs-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-addr-reference" || mode=="--opt-addr-module-reference") {
    constexpr CTextProbe source_probe{"opt-addr","/OptAddrProbe.HC","","Opt addr ",
        "DONE","Opt addr FFFFFFFFFF DONE\n",{},true,"B:/OptAddrProbe.HC"};
    constexpr CTextProbe module_probe{"opt-addr-module","/OptAddrModuleProbe.HC","",
        "Opt addr ","Addr AOT DONE",
        "Opt addr FFFFFFFFFF DONE\nAddr compile 0\nAddr load 1\nAddr AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptAddrProbe.HC"),
                             "OptAddrProbe.HC","opt-addr-source"};
    const auto &probe=mode=="--opt-addr-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-tree-reference" || mode=="--opt-tree-module-reference") {
    constexpr CTextProbe source_probe{"opt-tree","/OptTreeProbe.HC","","Opt tree ",
        "DONE","Opt tree FFFFF 8A741F31ED47B8C6 338708B10869D411 3253CE3903ED21F4 DONE\n",{},true,"B:/OptTreeProbe.HC"};
    constexpr CTextProbe module_probe{"opt-tree-module","/OptTreeModuleProbe.HC","",
        "Opt tree ","Tree AOT DONE",
        "Opt tree FFFFF 8A741F31ED47B8C6 338708B10869D411 3253CE3903ED21F4 DONE\nTree compile 0\nTree load 1\nTree AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptTreeProbe.HC"),
                             "OptTreeProbe.HC","opt-tree-source"};
    const auto &probe=mode=="--opt-tree-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-flow-reference" || mode=="--opt-flow-module-reference") {
    constexpr CTextProbe source_probe{"opt-flow","/OptFlowProbe.HC","","Opt flow ",
        "DONE","Opt flow FFFFFFFF DONE\n",{},true,"B:/OptFlowProbe.HC"};
    constexpr CTextProbe module_probe{"opt-flow-module","/OptFlowModuleProbe.HC","",
        "Opt flow ","Flow AOT DONE",
        "Opt flow FFFFFFFF DONE\nFlow compile 0\nFlow load 1\nFlow AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptFlowProbe.HC"),
                             "OptFlowProbe.HC","opt-flow-source"};
    const auto &probe=mode=="--opt-flow-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-mul-reference" || mode=="--back-mul-module-reference") {
    constexpr CTextProbe source_probe{"back-mul","/BackMulProbe.HC","","Back mul ",
        "DONE","Back mul FF 47553FB801E6523D 5A88B7ACE5C049C1 DONE\n",{},true,"B:/BackMulProbe.HC"};
    constexpr CTextProbe module_probe{"back-mul-module","/BackMulModuleProbe.HC","",
        "Back mul ","BackMul AOT DONE",
        "Back mul FF 47553FB801E6523D 5A88B7ACE5C049C1 DONE\nBackMul compile 0\nBackMul load 1\nBackMul AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackMulProbe.HC"),
                             "BackMulProbe.HC","back-mul-source"};
    const auto &probe=mode=="--back-mul-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-add-reference" || mode=="--back-add-module-reference") {
    constexpr CTextProbe source_probe{"back-add","/BackAddProbe.HC","","Back add ",
        "DONE","Back add FF 431A0EB42F1CAFBC 9E07AC09BCA886A2 1B12A66B51D7385B DONE\n",{},true,"B:/BackAddProbe.HC"};
    constexpr CTextProbe module_probe{"back-add-module","/BackAddModuleProbe.HC","",
        "Back add ","BackAdd AOT DONE",
        "Back add FF 431A0EB42F1CAFBC 9E07AC09BCA886A2 1B12A66B51D7385B DONE\nBackAdd compile 0\nBackAdd load 1\nBackAdd AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackAddProbe.HC"),
                             "BackAddProbe.HC","back-add-source"};
    const auto &probe=mode=="--back-add-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-tpl-reference" || mode=="--back-tpl-module-reference") {
    constexpr CTextProbe source_probe{"back-tpl","/BackTplProbe.HC","","Back tpl ",
        "DONE","Back tpl FFFF 9952CE423FCAB04D 8067C5FAC643949B 2C88BA96597E715A\nTpl modes 59FE03DF49039B56 B51533AB123B7685 DONE\n",{},true,"B:/BackTplProbe.HC"};
    constexpr CTextProbe module_probe{"back-tpl-module","/BackTplModuleProbe.HC","",
        "Back tpl ","BackTpl AOT DONE",
        "Back tpl FFFF 9952CE423FCAB04D 8067C5FAC643949B 2C88BA96597E715A\nTpl modes 59FE03DF49039B56 B51533AB123B7685 DONE\nBackTpl compile 0\nBackTpl load 1\nBackTpl AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackTplProbe.HC"),
                             "BackTplProbe.HC","back-tpl-source"};
    const auto &probe=mode=="--back-tpl-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-fp-reference" || mode=="--back-fp-module-reference") {
    constexpr CTextProbe source_probe{"back-fp","/BackFpProbe.HC","","Back fp ",
        "DONE","Back fp 3FFF F84142675B4AA515 75E941A39F01B52E 4021FFFFFFFFFFFF DONE\n",{},true,"B:/BackFpProbe.HC"};
    constexpr CTextProbe module_probe{"back-fp-module","/BackFpModuleProbe.HC","",
        "Back fp ","BackFp AOT DONE",
        "Back fp 3FFF F84142675B4AA515 75E941A39F01B52E 4021FFFFFFFFFFFF DONE\nBackFp compile 0\nBackFp load 1\nBackFp AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackFpProbe.HC"),
                             "BackFpProbe.HC","back-fp-source"};
    const auto &probe=mode=="--back-fp-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-equ-reference" || mode=="--back-equ-module-reference") {
    constexpr CTextProbe source_probe{"back-equ","/BackEquProbe.HC","","Back equ ",
        "DONE","Back equ 1FFF 4A6E2D3229EA6AC5 83E74B3AE6161BF5 DONE\n",{},true,"B:/BackEquProbe.HC"};
    constexpr CTextProbe module_probe{"back-equ-module","/BackEquModuleProbe.HC","",
        "Back equ ","BackEqu AOT DONE",
        "Back equ 1FFF 4A6E2D3229EA6AC5 83E74B3AE6161BF5 DONE\nBackEqu compile 0\nBackEqu load 1\nBackEqu AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackEquProbe.HC"),
                             "BackEquProbe.HC","back-equ-source"};
    const auto &probe=mode=="--back-equ-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-br-reference" || mode=="--back-br-module-reference") {
    constexpr CTextProbe source_probe{"back-br","/BackBrProbe.HC","","Back br ",
        "DONE","Back br FFFF 71FAC8CA92CCD584 C2F7B29E79D6AE19\nBr stack 2583B3849BA51C68 E7FF27FD98C78335 DONE\n",{},true,"B:/BackBrProbe.HC"};
    constexpr CTextProbe module_probe{"back-br-module","/BackBrModuleProbe.HC","",
        "Back br ","BackBr AOT DONE",
        "Back br FFFF 71FAC8CA92CCD584 C2F7B29E79D6AE19\nBr stack 2583B3849BA51C68 E7FF27FD98C78335 DONE\nBackBr compile 0\nBackBr load 1\nBackBr AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackBrProbe.HC"),
                             "BackBrProbe.HC","back-br-source"};
    const auto &probe=mode=="--back-br-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-logic-reference" || mode=="--back-logic-module-reference") {
    constexpr CTextProbe source_probe{"back-logic","/BackLogicProbe.HC","","Back logic ",
        "DONE","Back logic FFFF 8329FA8C8B76FD C201FC7B8A5DAD49 DONE\n",{},true,"B:/BackLogicProbe.HC"};
    constexpr CTextProbe module_probe{"back-logic-module","/BackLogicModuleProbe.HC","",
        "Back logic ","BackLogic AOT DONE",
        "Back logic FFFF 8329FA8C8B76FD C201FC7B8A5DAD49 DONE\nBackLogic compile 0\nBackLogic load 1\nBackLogic AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackLogicProbe.HC"),
                             "BackLogicProbe.HC","back-logic-source"};
    const auto &probe=mode=="--back-logic-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-jump-reference" || mode=="--back-jump-module-reference") {
    constexpr CTextProbe source_probe{"back-jump","/BackJumpProbe.HC","","Back jump ",
        "DONE","Back jump FFFF C3CBE6BD84EBF6B7 9B803ED91EC55829 DONE\n",{},true,"B:/BackJumpProbe.HC"};
    constexpr CTextProbe module_probe{"back-jump-module","/BackJumpModuleProbe.HC","",
        "Back jump ","BackJump AOT DONE",
        "Back jump FFFF C3CBE6BD84EBF6B7 9B803ED91EC55829 DONE\nBackJump compile 0\nBackJump load 1\nBackJump AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackJumpProbe.HC"),
                             "BackJumpProbe.HC","back-jump-source"};
    const auto &probe=mode=="--back-jump-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-que-reference" || mode=="--back-que-module-reference") {
    constexpr CTextProbe source_probe{"back-que","/BackQueProbe.HC","","Back que ",
        "DONE","Back que FFFF 92C075C806398617 87E7C4517D6F3339 DONE\n",{},true,"B:/BackQueProbe.HC"};
    constexpr CTextProbe module_probe{"back-que-module","/BackQueModuleProbe.HC","",
        "Back que ","BackQue AOT DONE",
        "Back que FFFF 92C075C806398617 87E7C4517D6F3339 DONE\nBackQue compile 0\nBackQue load 1\nBackQue AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackQueProbe.HC"),
                             "BackQueProbe.HC","back-que-source"};
    const auto &probe=mode=="--back-que-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-mask-reference" || mode=="--back-mask-module-reference") {
    constexpr CTextProbe source_probe{"back-mask","/BackMaskProbe.HC","","Back mask ",
        "DONE","Back mask 7FFF A5A9260A7ABF476B 6765C8F521AF94CA DONE\n",{},true,"B:/BackMaskProbe.HC"};
    constexpr CTextProbe module_probe{"back-mask-module","/BackMaskModuleProbe.HC","",
        "Back mask ","BackMask AOT DONE",
        "Back mask 7FFF A5A9260A7ABF476B 6765C8F521AF94CA DONE\nBackMask compile 0\nBackMask load 1\nBackMask AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackMaskProbe.HC"),
                             "BackMaskProbe.HC","back-mask-source"};
    const auto &probe=mode=="--back-mask-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--back-case-reference" || mode=="--back-case-module-reference") {
    constexpr CTextProbe source_probe{"back-case","/BackCaseProbe.HC","","Back case ",
        "DONE","Back case FFF F5984DFA43D8427D 6FA5E49BA4F0D80D DONE\n",{},true,"B:/BackCaseProbe.HC"};
    constexpr CTextProbe module_probe{"back-case-module","/BackCaseModuleProbe.HC","",
        "Back case ","BackCase AOT DONE",
        "Back case FFF F5984DFA43D8427D 6FA5E49BA4F0D80D DONE\nBackCase compile 0\nBackCase load 1\nBackCase AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/BackCaseProbe.HC"),
                             "BackCaseProbe.HC","back-case-source"};
    const auto &probe=mode=="--back-case-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-emit-reference" || mode=="--opt-emit-module-reference") {
    constexpr CTextProbe source_probe{"opt-emit","/OptEmitProbe.HC","","Opt emit ",
        "DONE","Opt emit FFFFFFFF DONE\n",{},true,"B:/OptEmitProbe.HC"};
    constexpr CTextProbe module_probe{"opt-emit-module","/OptEmitModuleProbe.HC","",
        "Opt emit ","OptEmit AOT DONE",
        "Opt emit FFFFFFFF DONE\nOptEmit compile 0\nOptEmit load 1\nOptEmit AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptEmitProbe.HC"),
                             "OptEmitProbe.HC","opt-emit-source"};
    const auto &probe=mode=="--opt-emit-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-code-reference" || mode=="--opt-code-module-reference") {
    constexpr CTextProbe source_probe{"opt-code","/OptCodeProbe.HC","","Opt code ",
        "DONE","Opt code FFFF 9890C66E147E423D DONE\n",{},true,"B:/OptCodeProbe.HC"};
    constexpr CTextProbe module_probe{"opt-code-module","/OptCodeModuleProbe.HC","",
        "Opt code ","OptCode AOT DONE",
        "Opt code FFFF 9890C66E147E423D DONE\nOptCode compile 0\nOptCode load 1\nOptCode AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptCodeProbe.HC"),
                             "OptCodeProbe.HC","opt-code-source"};
    const auto &probe=mode=="--opt-code-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--opt-patch-reference" || mode=="--opt-patch-module-reference") {
    constexpr CTextProbe source_probe{"opt-patch","/OptPatchProbe.HC","","Opt patch ",
        "DONE","Opt patch FFFF E6A9A7C2D9F28D53 DONE\n",{},true,"B:/OptPatchProbe.HC"};
    constexpr CTextProbe module_probe{"opt-patch-module","/OptPatchModuleProbe.HC","",
        "Opt patch ","OptPatch AOT DONE",
        "Opt patch FFFF E6A9A7C2D9F28D53 DONE\nOptPatch compile 0\nOptPatch load 1\nOptPatch AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/OptPatchProbe.HC"),
                             "OptPatchProbe.HC","opt-patch-source"};
    const auto &probe=mode=="--opt-patch-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-expr-reference" || mode=="--prs-expr-module-reference") {
    constexpr CTextProbe source_probe{"prs-expr","/PrsExprProbe.HC","","Prs expr ",
        "DONE","Prs expr FFFF F43DC406D260E218 DONE\n",{},true,"B:/PrsExprProbe.HC"};
    constexpr CTextProbe module_probe{"prs-expr-module","/PrsExprModuleProbe.HC","",
        "Prs expr ","PrsExpr AOT DONE",
        "Prs expr FFFF F43DC406D260E218 DONE\nPrsExpr compile 0\nPrsExpr load 1\nPrsExpr AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsExprProbe.HC"),
                             "PrsExprProbe.HC","prs-expr-source"};
    const auto &probe=mode=="--prs-expr-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-decl-reference" || mode=="--prs-decl-module-reference") {
    constexpr CTextProbe source_probe{"prs-decl","/PrsDeclProbe.HC","","Prs decl ",
        "DONE","Prs decl FFFFFFF DONE\n",{},true,"B:/PrsDeclProbe.HC"};
    constexpr CTextProbe module_probe{"prs-decl-module","/PrsDeclModuleProbe.HC","",
        "Prs decl ","PrsDecl AOT DONE",
        "Prs decl FFFFFFF DONE\nPrsDecl compile 0\nPrsDecl load 1\nPrsDecl AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsDeclProbe.HC"),
                             "PrsDeclProbe.HC","prs-decl-source"};
    const auto &probe=mode=="--prs-decl-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-init-reference" || mode=="--prs-init-module-reference") {
    constexpr CTextProbe source_probe{"prs-init","/PrsInitProbe.HC","","Prs init ",
        "DONE","Prs init FFFFF DONE\n",{},true,"B:/PrsInitProbe.HC"};
    constexpr CTextProbe module_probe{"prs-init-module","/PrsInitModuleProbe.HC","",
        "Prs init ","PrsInit AOT DONE",
        "Prs init FFFFF DONE\nPrsInit compile 0\nPrsInit load 1\nPrsInit AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsInitProbe.HC"),
                             "PrsInitProbe.HC","prs-init-source"};
    const auto &probe=mode=="--prs-init-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-call-reference" || mode=="--prs-call-module-reference") {
    constexpr CTextProbe source_probe{"prs-call","/PrsCallProbe.HC","","Prs call ",
        "DONE","Prs call FFFFFF DONE\n",{},true,"B:/PrsCallProbe.HC"};
    constexpr CTextProbe module_probe{"prs-call-module","/PrsCallModuleProbe.HC","",
        "Prs call ","PrsCall AOT DONE",
        "Prs call FFFFFF DONE\nPrsCall compile 0\nPrsCall load 1\nPrsCall AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsCallProbe.HC"),
                             "PrsCallProbe.HC","prs-call-source"};
    const auto &probe=mode=="--prs-call-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-flow-reference" || mode=="--prs-flow-module-reference") {
    constexpr CTextProbe source_probe{"prs-flow","/PrsFlowProbe.HC","","Prs flow ",
        "DONE","Prs flow FFFFFFFFFFFFFF CEB5B358CDBD8682 DONE\n",{},true,"B:/PrsFlowProbe.HC"};
    constexpr CTextProbe module_probe{"prs-flow-module","/PrsFlowModuleProbe.HC","",
        "Prs flow ","PrsFlow AOT DONE",
        "Prs flow FFFFFFFFFFFFFF CEB5B358CDBD8682 DONE\nPrsFlow compile 0\nPrsFlow load 1\nPrsFlow AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsFlowProbe.HC"),
                             "PrsFlowProbe.HC","prs-flow-source"};
    const auto &probe=mode=="--prs-flow-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-cases-reference" || mode=="--prs-cases-module-reference") {
    constexpr CTextProbe source_probe{"prs-cases","/PrsCasesProbe.HC","","Prs cases ",
        "DONE","Prs cases FFFFFFFFFFFF BA48D8CE0B321F03 DONE\n",{},true,"B:/PrsCasesProbe.HC"};
    constexpr CTextProbe module_probe{"prs-cases-module","/PrsCasesModuleProbe.HC","",
        "Prs cases ","PrsCases AOT DONE",
        "Prs cases FFFFFFFFFFFF BA48D8CE0B321F03 DONE\nPrsCases compile 0\nPrsCases load 1\nPrsCases AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsCasesProbe.HC"),
                             "PrsCasesProbe.HC","prs-cases-source"};
    const auto &probe=mode=="--prs-cases-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-glbl-reference" || mode=="--prs-glbl-module-reference") {
    constexpr CTextProbe source_probe{"prs-glbl","/PrsGlblProbe.HC","","Prs glbl ",
        "DONE","Prs glbl FFFFF DONE\n",{},true,"B:/PrsGlblProbe.HC"};
    constexpr CTextProbe module_probe{"prs-glbl-module","/PrsGlblModuleProbe.HC","",
        "Prs glbl ","PrsGlbl AOT DONE",
        "Prs glbl FFFFF DONE\nPrsGlbl compile 0\nPrsGlbl load 1\nPrsGlbl AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsGlblProbe.HC"),
                             "PrsGlblProbe.HC","prs-glbl-source"};
    const auto &probe=mode=="--prs-glbl-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-guard-reference" || mode=="--prs-guard-module-reference") {
    constexpr CTextProbe source_probe{"prs-guard","/PrsGuardProbe.HC","","Prs guard ",
        "DONE","Prs guard FFFFF DONE\n",{},true,"B:/PrsGuardProbe.HC"};
    constexpr CTextProbe module_probe{"prs-guard-module","/PrsGuardModuleProbe.HC","",
        "Prs guard ","PrsGuard AOT DONE",
        "Prs guard FFFFF DONE\nPrsGuard compile 0\nPrsGuard load 1\nPrsGuard AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsGuardProbe.HC"),
                             "PrsGuardProbe.HC","prs-guard-source"};
    const auto &probe=mode=="--prs-guard-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-block-reference" || mode=="--prs-block-module-reference") {
    constexpr CTextProbe source_probe{"prs-block","/PrsBlockProbe.HC","","Prs block ",
        "DONE","Prs block FFFF DONE\n",{},true,"B:/PrsBlockProbe.HC"};
    constexpr CTextProbe module_probe{"prs-block-module","/PrsBlockModuleProbe.HC","",
        "Prs block ","PrsBlock AOT DONE",
        "Prs block FFFF DONE\nPrsBlock compile 0\nPrsBlock load 1\nPrsBlock AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsBlockProbe.HC"),
                             "PrsBlockProbe.HC","prs-block-source"};
    const auto &probe=mode=="--prs-block-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-inline-reference" || mode=="--prs-inline-module-reference") {
    constexpr CTextProbe source_probe{"prs-inline","/PrsInlineProbe.HC","","Prs inline ",
        "DONE","Prs inline FFFF DONE\n",four_compiler_exceptions,true,"B:/PrsInlineProbe.HC"};
    constexpr CTextProbe module_probe{"prs-inline-module","/PrsInlineModuleProbe.HC","",
        "Prs inline ","PrsInline AOT DONE",
        "Prs inline FFFF DONE\nPrsInline compile 0\nPrsInline load 1\nPrsInline AOT DONE\n",
        four_compiler_exceptions,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsInlineProbe.HC"),
                             "PrsInlineProbe.HC","prs-inline-source"};
    const auto &probe=mode=="--prs-inline-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-buf-reference" || mode=="--prs-buf-module-reference") {
    constexpr CTextProbe source_probe{"prs-buf","/PrsBufProbe.HC","","Prs buf ",
        "DONE","Prs buf FFFF DONE\n",{},true,"B:/PrsBufProbe.HC"};
    constexpr CTextProbe module_probe{"prs-buf-module","/PrsBufModuleProbe.HC","",
        "Prs buf ","PrsBuf AOT DONE",
        "Prs buf FFFF DONE\nPrsBuf compile 0\nPrsBuf load 1\nPrsBuf AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsBufProbe.HC"),
                             "PrsBufProbe.HC","prs-buf-source"};
    const auto &probe=mode=="--prs-buf-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-link-reference" || mode=="--prs-link-module-reference") {
    constexpr CTextProbe source_probe{"prs-link","/PrsLinkProbe.HC","","Prs link ",
        "DONE","Prs link FFFFFF DONE\n",{},true,"B:/PrsLinkProbe.HC"};
    constexpr CTextProbe module_probe{"prs-link-module","/PrsLinkModuleProbe.HC","",
        "Prs link ","PrsLink AOT DONE",
        "Prs link FFFFFF DONE\nPrsLink compile 0\nPrsLink load 1\nPrsLink AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsLinkProbe.HC"),
                             "PrsLinkProbe.HC","prs-link-source"};
    const auto &probe=mode=="--prs-link-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-unit-reference" || mode=="--prs-unit-module-reference") {
    constexpr CTextProbe source_probe{"prs-unit","/PrsUnitProbe.HC","","Prs unit ",
        "DONE","Prs unit FFFF DONE\n",{},true,"B:/PrsUnitProbe.HC"};
    constexpr CTextProbe module_probe{"prs-unit-module","/PrsUnitModuleProbe.HC","",
        "Prs unit ","PrsUnit AOT DONE",
        "Prs unit FFFF DONE\nPrsUnit compile 0\nPrsUnit load 1\nPrsUnit AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsUnitProbe.HC"),
                             "PrsUnitProbe.HC","prs-unit-source"};
    const auto &probe=mode=="--prs-unit-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-recover-reference" || mode=="--prs-recover-module-reference") {
    constexpr CTextProbe source_probe{"prs-recover","/PrsRecoverProbe.HC","","Prs recover ",
        "DONE","Prs recover FFFF DONE\n",four_compiler_exceptions,true,"B:/PrsRecoverProbe.HC"};
    constexpr CTextProbe module_probe{"prs-recover-module","/PrsRecoverModuleProbe.HC","",
        "Prs recover ","PrsRecover AOT DONE",
        "Prs recover FFFF DONE\nPrsRecover compile 0\nPrsRecover load 1\nPrsRecover AOT DONE\n",
        four_compiler_exceptions,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsRecoverProbe.HC"),
                             "PrsRecoverProbe.HC","prs-recover-source"};
    const auto &probe=mode=="--prs-recover-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-exec-reference" || mode=="--prs-exec-module-reference") {
    constexpr CTextProbe source_probe{"prs-exec","/PrsExecProbe.HC","","Prs exec ",
        "DONE","Prs exec FFFF DONE\n",{},true,"B:/PrsExecProbe.HC"};
    constexpr CTextProbe module_probe{"prs-exec-module","/PrsExecModuleProbe.HC","",
        "Prs exec ","PrsExec AOT DONE",
        "Prs exec FFFF DONE\nPrsExec compile 0\nPrsExec load 1\nPrsExec AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsExecProbe.HC"),
                             "PrsExecProbe.HC","prs-exec-source"};
    const auto &probe=mode=="--prs-exec-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--prs-eval-reference" || mode=="--prs-eval-module-reference") {
    constexpr CTextProbe source_probe{"prs-eval","/PrsEvalProbe.HC","","Prs eval ",
        "DONE","Prs eval FFFF DONE\n",{},true,"B:/PrsEvalProbe.HC"};
    constexpr CTextProbe module_probe{"prs-eval-module","/PrsEvalModuleProbe.HC","",
        "Prs eval ","PrsEval AOT DONE",
        "Prs eval FFFF DONE\nPrsEval compile 0\nPrsEval load 1\nPrsEval AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/PrsEvalProbe.HC"),
                             "PrsEvalProbe.HC","prs-eval-source"};
    const auto &probe=mode=="--prs-eval-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--asm-fix-reference" || mode=="--asm-fix-module-reference") {
    constexpr CTextProbe source_probe{"asm-fix","/AsmFixProbe.HC","","Asm fix ",
        "DONE","Asm fix FFFFFFFFFFF DONE\n",compiler_exception,true,"B:/AsmFixProbe.HC"};
    constexpr CTextProbe module_probe{"asm-fix-module","/AsmFixModuleProbe.HC","",
        "Asm fix ","Fix AOT DONE",
        "Asm fix FFFFFFFFFFF DONE\nFix compile 0\nFix load 1\nFix AOT DONE\n",
        compiler_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/AsmFixProbe.HC"),
                             "AsmFixProbe.HC","asm-fix-source"};
    const auto &probe=mode=="--asm-fix-reference" ? source_probe : module_probe;
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--call-registers-reference") {
    constexpr CTextProbe probe{"call-registers","/CallRegisterModule.HC","",
        "Call compile ","Call module 1 DONE",
        "Call compile 0\nCall registers 7F DONE\nCall registers 7F DONE\nCall module 1 DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/CallRegisterProbe.HC"),
                             "CallRegisterProbe.HC","call-register-source"};
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--asm-resolve-module-reference") {
    constexpr CTextProbe probe{"asm-resolve-module","/AsmResolveModuleProbe.HC","",
        "Asm resolve ","Resolve AOT DONE",
        "Asm resolve FFFFFFF DONE\nResolve compile 0\nResolve load 1\nResolve AOT DONE\n",
        compiler_exception,true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/AsmResolveProbe.HC"),
                             "AsmResolveProbe.HC","asm-resolve-source"};
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode=="--aot-blocks-module-reference") {
    constexpr CTextProbe probe{"aot-blocks-module","/AOTBlocksModuleProbe.HC","",
        "Assembler blocks ","Blocks AOT DONE",
        "Assembler blocks FFFFF DONE\nBlocks compile 0\nBlocks load 1\nBlocks AOT DONE\n",
        {},true};
    const CModuleFile source{fs::absolute("Linux/Fixtures/AOTBlocksProbe.HC"),
                             "AOTBlocksProbe.HC","aot-blocks-source"};
    return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
  }
  if (mode.starts_with("--computed-scalar-deref")) {
    constexpr CTextProbe probe{"computed-scalar-deref","/ComputedScalarDerefProbe.HC","",
        "Scalar deref ","DONE","Scalar deref 3F DONE\n",{},true,"B:/ComputedScalarDerefProbe.HC"};
    const CModuleFile source{fs::absolute("Linux/Fixtures/ComputedScalarDerefProbe.HC"),
                             "ComputedScalarDerefProbe.HC","computed-scalar-deref-source"};
    return TestTextProgram(argc,argv,reference,{&probe,1},
                           reference ? std::span<const CModuleFile>{&source,1} :
                                       std::span<const CModuleFile>{});
  }
  if (mode.starts_with("--unary-types")) {
    constexpr CTextProbe probe{"unary-types","/UnaryTypesProbe.HC","","UT neg ",
        "DONE","UT neg 1 1 1 1\nUT not 1 0 1 0\n"
        "UT com FFFFFFFFFFFFFFFF FFFFFFFFFFFFFFFF FFFFFFFFFFFFFFFF DONE\n",
        {},true,"B:/UnaryTypesProbe.HC"};
    const CModuleFile source{fs::absolute("Linux/Fixtures/UnaryTypesProbe.HC"),
                             "UnaryTypesProbe.HC","unary-types-source"};
    return TestTextProgram(argc,argv,reference,{&probe,1},
                           reference ? std::span<const CModuleFile>{&source,1} :
                                       std::span<const CModuleFile>{});
  }
  if (mode.starts_with("--zero-width")) {
    constexpr CTextProbe probe{"zero-width","/ZeroWidthDeclProbe.HC","","Zero width ",
        "DONE","Zero width 1FFF DONE\n",{},true,"B:/ZeroWidthDeclProbe.HC"};
    const CModuleFile source{fs::absolute("Linux/Fixtures/ZeroWidthDeclProbe.HC"),
                             "ZeroWidthDeclProbe.HC","zero-width-source"};
    return TestTextProgram(argc,argv,reference,{&probe,1},
                           reference ? std::span<const CModuleFile>{&source,1} :
                                       std::span<const CModuleFile>{});
  }
  if (mode.starts_with("--lex-literal")) {
    constexpr CTextProbe probes[]{
        {"lex-literal","/LexLiteralProbe.HC","","Lex literal ",
         "DONE","Lex literal 3FFF DONE\n",{},true,"B:/LexLiteralProbe.HC"},
        {"lex-document","/LexDocumentProbe.HC","","Lex document ",
         "DONE","Lex document 7F DONE\n",{},true,"B:/LexDocumentProbe.HC"},
        {"lex-tail","/LexTailProbe.HC","","Lex tail ",
         "DONE","Lex tail 7F DONE\n",{},true,"B:/LexTailProbe.HC"},
        {"lex-index","/LexIndexProbe.HC","","Lex index ",
         "DONE","Lex index 3F DONE\n",{},true,"B:/LexIndexProbe.HC"},
        {"lex-paths","/LexPathProbe.HC","","Lex paths ",
         "DONE","Lex paths 7FF DONE\n",{},true,"B:/LexPathProbe.HC"},
        {"lex-tokens","/LexTokenProbe.HC","","Lex tokens ",
         "DONE","Lex tokens 1F FF 7 DONE\n",{},true,"B:/LexTokenProbe.HC"},
        {"char-maps","/CharMapProbe.HC","","Character bitmaps ",
         "DONE","Character bitmaps 17 F DONE\n",{},true,"B:/CharMapProbe.HC"}};
    const CModuleFile sources[]{
        {fs::absolute("Linux/Fixtures/LexLiteralProbe.HC"),
         "LexLiteralProbe.HC","lex-literal-source"},
        {fs::absolute("Linux/Fixtures/LexDocumentProbe.HC"),
         "LexDocumentProbe.HC","lex-document-source"},
        {fs::absolute("Linux/Fixtures/LexTailProbe.HC"),
         "LexTailProbe.HC","lex-tail-source"},
        {fs::absolute("Linux/Fixtures/LexIndexProbe.HC"),
         "LexIndexProbe.HC","lex-index-source"},
        {fs::absolute("Linux/Fixtures/LexPathProbe.HC"),
         "LexPathProbe.HC","lex-path-source"},
        {fs::absolute("Linux/Fixtures/LexTokenProbe.HC"),
         "LexTokenProbe.HC","lex-tokens-source"},
        {fs::absolute("Linux/Fixtures/CharMapProbe.HC"),
         "CharMapProbe.HC","char-maps-source"}};
    return TestTextProgram(argc,argv,reference,probes,
                           reference ? std::span<const CModuleFile>{sources} :
                                       std::span<const CModuleFile>{});
  }
  return mode.starts_with("--size-offset") ? TestSizeOffset(argc, argv, reference)
                                           : TestLexSavePoints(argc, argv, reference);
}

static const CTextProbe *SingleFileProbe(std::string_view mode)
{
  static constexpr CTextProbe probes[]{
      {"boot-make-all","/BootMakeAll.HC","","Boot builds ","DONE",
       "Boot builds F DONE\n",{},true,"B:/BootMakeAll.HC"},
      {"boot-labels","/BootLabels.HC","","Boot labels ","DONE",
       "Boot labels 7FF DONE\n",{},true,"B:/BootLabels.HC"},
      {"timer-callbacks","/TimerCallbacks.HC","","Timer callbacks ","DONE",
       "Timer callbacks 7F DONE\n",{},true,"B:/TimerCallbacks.HC"},
      {"song-tables","/SongTables.HC","","Song tables ","DONE",
       "Song tables FFF DONE\n",{},true,"B:/SongTables.HC"},
      {"pci-lookup","/PCILookupProbe.HC","","PCI lookup ","DONE",
       "PCI lookup 1FFF DONE\n",{},true,"B:/PCILookupProbe.HC"},
      {"desktop-hooks","/DesktopHooks.HC","","Desktop hooks ","DONE",
       "Desktop hooks 3FF DONE\n",{},true,"B:/DesktopHooks.HC"},
      {"code-helpers","/CodeHelpersProbe.HC","","Code helpers ","DONE",
       "Code helpers 7FFF 50 160 DONE\n",{},true,"B:/CodeHelpersProbe.HC"},
      {"doc-char","/DocCharProbe.HC","","Doc chars ","DONE",
       "Doc chars 3FFFFF DONE\n",{},true,"B:/DocCharProbe.HC"},
      {"ac-callbacks","/ACCallbacks.HC","","AC callbacks ","DONE",
       "AC callbacks 1FFF DONE\n",{},true,"B:/ACCallbacks.HC"},
      {"utility-commands","/UtilityCommands.HC","","Utility commands ","DONE",
       "Utility commands 3FFFF DONE\n",{},true,"B:/UtilityCommands.HC"},
      {"doc-bin-commands","/DocBinCommands.HC","","Doc bin commands ","DONE",
       "Doc bin commands 3FF DONE\n",{},true,"B:/DocBinCommands.HC"},
      {"menu-commands","/MenuCommands.HC","","Menu commands ","DONE",
       "Menu commands 1FF DONE\n",{},true,"B:/MenuCommands.HC"},
      {"menu-arguments","/MenuArgProbe.HC","","Menu arguments ","DONE",
       "Menu arguments 1FF DONE\n",{},true,"B:/MenuArgProbe.HC"},
      {"redsea-boot","/RedSeaBootProbe.HC","","RedSea boot ","DONE",
       "RedSea boot 3F DONE\n",{},true,"B:/RedSeaBootProbe.HC"}};
  if (!mode.starts_with("--"))
    return nullptr;
  mode.remove_prefix(2);
  if (mode.ends_with("-reference"))
    mode.remove_suffix(std::string_view("-reference").size());
  for (const auto &probe:probes)
    if (mode==probe.name)
      return &probe;
  return nullptr;
}

static int TestSingleFile(int argc,char **argv,bool reference,const CTextProbe &probe)
{
  if (!reference)
    return TestTextProgram(argc,argv,false,probe);
  const auto evidence=std::string(probe.name)+"-source";
  const CModuleFile source{fs::absolute(std::string("Linux/Fixtures")+probe.source),
                           probe.source+1,evidence.c_str()};
  return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
}

static int TestDocRecalcEntries(int argc,char **argv,bool reference)
{
  constexpr CTextProbe probes[]{
      {"doc-recalc-library","/DocRecalcLibrary.HC","","Recalc library ","DONE",
       "Recalc library 7FF DONE\n",{},true,"B:/DocRecalcLibrary.HC"},
      {"doc-recalc-commands","/DocRecalcCommands.HC","","Recalc commands ","DONE",
       "Recalc commands 3FF 905F3B00 905FC400 DONE\n",{},true,"B:/DocRecalcCommands.HC"},
      {"doc-macro-commands","/DocMacroCommands.HC","","Macro commands ","DONE",
       "Macro commands FF 19 DONE\n",{},true,"B:/DocMacroCommands.HC"},
      {"doc-recalc-entries","/DocRecalcEntriesProbe.HC","","Doc recalc entries ","DONE",
       "Doc recalc entries 3F DONE\n",{},true,"B:/DocRecalcEntriesProbe.HC"},
      {"doc-bin-tag","/DocBinTagProbe.HC","","Doc bin tag ","DONE",
       "Doc bin tag 1F DONE\n",{},true,"B:/DocBinTagProbe.HC"},
      {"doc-bin-order","/DocBinOrderProbe.HC","","Doc bin order ","DONE",
       "Doc bin order FF DONE\n",{},true,"B:/DocBinOrderProbe.HC"},
      {"doc-form-bind","/DocFormBindProbe.HC","","Form binding ","DONE",
       "Form binding 7F DONE\n",{},true,"B:/DocFormBindProbe.HC"}};
  const CModuleFile sources[]{
      {fs::absolute("Linux/Fixtures/DocRecalcLibrary.HC"),
       "DocRecalcLibrary.HC","doc-library-source"},
      {fs::absolute("Linux/Fixtures/DocRecalcCommands.HC"),
       "DocRecalcCommands.HC","doc-layout-source"},
      {fs::absolute("Linux/Fixtures/DocMacroCommands.HC"),
       "DocMacroCommands.HC","doc-macro-source"},
      {fs::absolute("Linux/Fixtures/DocRecalcEntriesProbe.HC"),
       "DocRecalcEntriesProbe.HC","doc-recalc-source"},
      {fs::absolute("Linux/Fixtures/DocBinTagProbe.HC"),
       "DocBinTagProbe.HC","doc-bin-tag-source"},
      {fs::absolute("Linux/Fixtures/DocBinOrderProbe.HC"),
       "DocBinOrderProbe.HC","doc-bin-order-source"},
      {fs::absolute("Linux/Fixtures/DocFormBindProbe.HC"),
       "DocFormBindProbe.HC","doc-form-bind-source"}};
  return TestTextProgram(argc,argv,reference,probes,
                         reference ? std::span<const CModuleFile>{sources} :
                                     std::span<const CModuleFile>{});
}

static int TestKernelC(int argc,char **argv,bool reference)
{
  if (argc!=4 && argc!=5)
    return 2;
  constexpr CTextProbe probes[]{
      {"kernel-c","/KernelCProbe.HC","","KernelC ABI ","DONE",
       "KernelC ABI F 0 F DONE\n",{},true,"B:/KernelCProbe.HC"},
      {"progress-reset","/ProgressResetProbe.HC","","Progress reset ","DONE",
       "Progress reset 3F DONE\n",{},true,"B:/ProgressResetProbe.HC"}};
  const CModuleFile sources[]{
      {fs::absolute("Linux/Fixtures/KernelCProbe.HC"),"KernelCProbe.HC","kernel-c-source"},
      {fs::absolute("Linux/Fixtures/ProgressResetProbe.HC"),"ProgressResetProbe.HC",
       "progress-reset-source"}};
  return TestTextProgram(argc,argv,reference,probes,
                         reference ? std::span<const CModuleFile>{sources} :
                                     std::span<const CModuleFile>{});
}

static int TestCPUWorkers(int argc,char **argv,bool reference)
{
  constexpr CTextProbe probes[]{
    {"cpu-workers","/CPUWorkersProbe.HC","","CPU workers ","DONE",
     "CPU workers 3F 4 DONE\n",{},true,"B:/CPUWorkersProbe.HC"}};
  const CModuleFile files[]{
    {fs::absolute("Linux/Fixtures/CPUWorkersProbe.HC"),"CPUWorkersProbe.HC","cpu-workers-source"}};
  return TestTextProgram(argc,argv,reference,probes,
                         reference?std::span(files):std::span<const CModuleFile>{},"4");
}

static int TestUpdateReference(int argc,char **argv,const CTextProbe &probe)
{
  const auto file=fs::path(probe.source).filename();
  const auto name=file.string(),label=std::string(probe.name)+"-source";
  const CModuleFile source{fs::absolute("Linux/Fixtures"/file),name.c_str(),label.c_str()};
  return TestTextProgram(argc,argv,true,{&probe,1},{&source,1});
}

static int TestInlineAsmRegisters(int argc,char **argv,bool reference)
{
  constexpr CTextProbe probes[]{
    {"inline-asm-registers","/InlineAsmRegisterProbe.HC","","Inline asm registers ","DONE",
     "Inline asm registers 3 DONE\n",{},true,"B:/InlineAsmRegisterProbe.HC"},
    {"inline-asm-register-module","/InlineAsmRegisterModuleProbe.HC","","Inline asm compile ","DONE",
     "Inline asm compile 0\nInline asm module 3 DONE\n",{},true,"B:/InlineAsmRegisterModuleProbe.HC"},
    {"scratch-asm","/ScratchAsmProbe.HC","","Scratch locals ","DONE",
     "Scratch locals 7F 7 DONE\n",{},true,"B:/ScratchAsmProbe.HC"},
    {"asm-frame","/AsmFrameProbe.HC","","Frame moves ","DONE",
     "Frame moves 7F 3F DONE\n",{},true,"B:/AsmFrameProbe.HC"},
    {"asm-math","/AsmMathProbe.HC","","Frame arithmetic ","DONE",
     "Frame arithmetic FFF FFF DONE\n",{},true,"B:/AsmMathProbe.HC"},
    {"asm-bits","/AsmBitsProbe.HC","","Bit flags ","DONE",
     "Bit flags 7FFF 7FFF DONE\n",{},true,"B:/AsmBitsProbe.HC"},
    {"product","/ProductProbe.HC","","Product halves ","DONE",
     "Product halves 3FF 3FF DONE\n",{},true,"B:/ProductProbe.HC"},
    {"divide-store","/DivideStoreProbe.HC","","Divide stores ","DONE",
     "Divide stores 3FFF 3FFF DONE\n",{},true,"B:/DivideStoreProbe.HC"},
    immediate_update_probe,
    operand_update_probe,
    indexed_update_probe,
    move_update_probe,
    {"locked-store","/LockedStoreProbe.HC","","Locked stores ","DONE",
     "Locked stores FFF FFF DONE\n",{},true,"B:/LockedStoreProbe.HC"},
    {"flag-local","/FlagLocalProbe.HC","","Flag locals ","DONE",
     "Flag locals FF FF F DONE\n",{},true,"B:/FlagLocalProbe.HC"}};
  const CModuleFile sources[]{
    {fs::absolute("Linux/Fixtures/InlineAsmRegisterProbe.HC"),
     "InlineAsmRegisterProbe.HC","inline-asm-register-source"},
    {fs::absolute("Linux/Fixtures/InlineAsmRegisterModuleProbe.HC"),
     "InlineAsmRegisterModuleProbe.HC","inline-asm-register-module-source"},
    {fs::absolute("Linux/Fixtures/ScratchAsmProbe.HC"),
     "ScratchAsmProbe.HC","scratch-asm-source"},
    {fs::absolute("Linux/Fixtures/AsmFrameProbe.HC"),
     "AsmFrameProbe.HC","asm-frame-source"},
    {fs::absolute("Linux/Fixtures/AsmMathProbe.HC"),
     "AsmMathProbe.HC","asm-math-source"},
    {fs::absolute("Linux/Fixtures/AsmBitsProbe.HC"),
     "AsmBitsProbe.HC","asm-bits-source"},
    {fs::absolute("Linux/Fixtures/ProductProbe.HC"),
     "ProductProbe.HC","product-source"},
    {fs::absolute("Linux/Fixtures/DivideStoreProbe.HC"),
     "DivideStoreProbe.HC","divide-store-source"},
    {fs::absolute("Linux/Fixtures/ImmediateUpdateProbe.HC"),
     "ImmediateUpdateProbe.HC","immediate-update-source"},
    {fs::absolute("Linux/Fixtures/OperandUpdateProbe.HC"),
     "OperandUpdateProbe.HC","operand-update-source"},
    {fs::absolute("Linux/Fixtures/IndexedUpdateProbe.HC"),
     "IndexedUpdateProbe.HC","indexed-update-source"},
    {fs::absolute("Linux/Fixtures/MovePairProbe.HC"),
     "MovePairProbe.HC","move-update-source"},
    {fs::absolute("Linux/Fixtures/LockedStoreProbe.HC"),
     "LockedStoreProbe.HC","locked-store-source"},
    {fs::absolute("Linux/Fixtures/FlagLocalProbe.HC"),
     "FlagLocalProbe.HC","flag-local-source"}};
  return TestTextProgram(argc,argv,reference,probes,
                         reference ? std::span<const CModuleFile>(sources) :
                                     std::span<const CModuleFile>{});
}
