#pragma once

constexpr std::string_view host_module_output =
    "HM results 00000000000001FF 00000000000001FF\n"
    "HM local 000000000000003F 000000000000003F\n"
    "HM pair 000000000000001F\n"
    "HM DONE\n";
constexpr CTextProbe host_module_probes[]{
    {"host-module", "/HostModuleLoadProbe.HC", "/HostModuleProbe.BIN",
     "HM results ", "HM DONE", host_module_output}};

constexpr std::string_view native_import_output =
    "NI START\n"
    "NI native direct\n"
    "NI native indirect\n"
    "NI HolyC public\n"
    "NI result 000000000000001F\n"
    "NI bindings 0000000000000007\n"
    "NI DONE\n";
constexpr CTextProbe native_import_probes[]{
    {"native-import", "/NativeImportLoadProbe.HC", "/NativeImportProbe.BIN",
     "NI START", "NI DONE", native_import_output}};

constexpr std::string_view late_import_output = "LI default 1 1\n"
                                                "LI repeat 2 1\n"
                                                "LI resolved 2 0\n"
                                                "LI call 42\n"
                                                "LI again 3\n"
                                                "LI just 0\n"
                                                "LI passes 1 2\n"
                                                "LI checks FFFF\n"
                                                "LI DONE\n";
constexpr CTextProbe late_import_probes[]{
    {"late-import", "/LateImportLoadProbe.HC", "/LateImportConsumer.BIN",
     "LI default ", "LI DONE", late_import_output}};

constexpr std::string_view load_api_output = "LA paths 3F counts 1 33 17 33\n"
                                             "LA flags F\n"
                                             "LA override F F\n"
                                             "LA failures F\n"
                                             "LA small 7\n"
                                             "LA retained 3\n"
                                             "LA DONE\n";
constexpr CTextProbe load_api_probes[]{{"load-api", "/LoadApiProbe.HC",
                                        "/LoadApiConsumer.BIN", "LA paths ",
                                        "LA DONE", load_api_output}};

constexpr std::string_view load_pass2_output =
    "LP table 12 1212 121212 6\n"
    "LP unsigned 1 2\n"
    "LP empty 1 1\n"
    "LP throw 6761543273736150 19 2 1\n"
    "LP module 0 1 2 2 42 3\n"
    "LP checks FFFF\n"
    "LP DONE\n";
constexpr CTextProbe load_pass2_probes[]{
    {"load-pass2", "/LoadPass2Probe.HC", "/LateImportConsumer.BIN", "LP table ",
     "LP DONE", load_pass2_output}};

constexpr std::string_view compiler_defines_output = "CD lists 3FFF 3FFF\n"
                                                     "CD entries 207 207\n"
                                                     "CD bytes 3FFF 3FFF\n"
                                                     "CD stable 3FFF\n"
                                                     "CD selected FF\n"
                                                     "CD compile 42\n"
                                                     "CD DONE\n";
constexpr CTextProbe compiler_defines_probes[]{
    {"compiler-defines", "/CompilerDefinesProbe.HC", "", "CD lists ", "CD DONE",
     compiler_defines_output}};

constexpr std::string_view string_defines_exceptions[]{"UndefDef", "UndefDef",
                                                       "StrPrint", "StrPrint"};
constexpr std::string_view string_defines_output =
    "SD copy 1F\n"
    "SD values F\n"
    "SD duplicate F\n"
    "SD print F\n"
    "SD caller F\n"
    "ERROR: Undefined Define: 'ST_SD_MISSING_VALUE'.\n"
    "ERROR: Undefined Define: 'ST_SD_MISSING_COUNT'.\n"
    "SD errors F\n"
    "SD cleanup 7\n"
    "SD DONE\n";
constexpr CTextProbe string_defines_probes[]{
    {"string-defines", "/StringDefinesProbe.HC", "", "SD copy ", "SD DONE",
     string_defines_output, string_defines_exceptions}};

constexpr std::string_view system_defines_output =
    "SY lists 3FF entries 170 bytes 980\n"
    "SY storage 3FF 3FF\n"
    "SY consumers FF\n"
    "SY flags 2003 1A00000\n"
    "SY date Sat|Feb\n"
    "SY wide 8000000000000001 21 4000000000000001 3 A5A5A5A5A5A5A5A5 1\n"
    "SY DONE\n";
constexpr std::string_view system_defines_exceptions[]{"ScanFlag"};
constexpr std::string_view kernel_header_output =
    "KH frame 42 0x00 0x48\n"
    "KH tokens 10A 122 126 9066\n"
    "KH masks FEE00370 C0000101 800 1\n"
    "KH file 140C00 3F 16 4\n"
    "KH record 32 20 28 32 14 28\n"
    "KH bytes 58 ABCD 1234 5678 9ABC\n"
    "KH flags 10001040000000 80000 40\n"
    "KH answer 42 1\n"
    "KH DONE\n";
constexpr CTextProbe system_defines_probes[]{
    {"system-defines", "/SystemDefinesProbe.HC", "", "SY lists ", "SY DONE",
     system_defines_output, system_defines_exceptions},
    {"kernel-header", "/KernelHeaderProbe.HC", "", "KH frame ", "KH DONE",
     kernel_header_output},
    {"doc-plain-names", "/DocPlainNamesProbe.HC", "", "Plain names ", "DONE",
     "Plain names 3F DONE\n"}};

constexpr std::string_view color_conversions_exceptions[]{"StrPrint"};
constexpr std::string_view color_conversions_output = "CC abi 3F\n"
                                                      "CC names 16\n"
                                                      "CC numeric 256\n"
                                                      "CC u16 40\n"
                                                      "CC u32 32\n"
                                                      "CC format 18\n"
                                                      "CC delimiters F\n"
                                                      "CC shadow F\n"
                                                      "CC heap 24 0 7\n"
                                                      "CC DONE\n";
constexpr CTextProbe color_conversions_probes[]{
    {"color-conversions", "/ColorConversionsProbe.HC", "", "CC abi ", "CC DONE",
     color_conversions_output, color_conversions_exceptions}};

constexpr std::string_view format_missing_args_exceptions[]{
    "StrPrint", "StrPrint", "StrPrint", "StrPrint",
    "StrPrint", "StrPrint", "StrPrint", "StrPrint"};
constexpr std::string_view format_missing_args_output = "FM errors FF\n"
                                                        "FM bytes FF\n"
                                                        "FM stack FF\n"
                                                        "FM queue FF\n"
                                                        "FM DONE\n";
constexpr CTextProbe format_missing_args_probes[]{
    {"format-missing-args", "/FormatMissingArgsProbe.HC", "", "FM errors ",
     "FM DONE", format_missing_args_output, format_missing_args_exceptions}};

constexpr std::string_view internal_types_output =
    "IT table 1FFFF size 170 writable 1\n"
    "IT metadata 1FFFF pointers 68\n"
    "IT views 3F members 24\n"
    "IT layout 3F\n"
    "IT void FF stack FF\n"
    "IT float 1\n"
    "IT runtime F\n"
    "IT DONE\n";
// The serial log retains the compiler warning that DocClear erases on screen.
const std::string internal_types_serial =
    std::string("OptPass3 COCCompile PrsFun PrsGlblVarLst WARNING: Using 64-bit reg var.\n"
                " $LK,\"FL:T:/InternalTypesProbe.HC,102\"$ 'saved' in 'InternalTypesTable'\n") +
    std::string(internal_types_output);
const CTextProbe internal_types_probes[]{
    {"internal-types", "/InternalTypesProbe.HC", "/InternalTypesProbe.BIN.Z",
     "IT table ", "IT DONE", internal_types_serial, {}, false, nullptr, false,
     internal_types_output}};
const std::string internal_types_aot_output =
    std::string(internal_types_output) +
    "IT AOT compile 0\nIT AOT load 1\nIT AOT DONE\n";
const CTextProbe internal_types_reference_probes[]{
    {"internal-types", "/InternalTypesProbe.HC", "", "IT table ", "IT DONE",
     internal_types_output},
    {"internal-types-aot", "/InternalTypesAOTProbe.HC", "", "IT table ",
     "IT AOT DONE", internal_types_aot_output}};

constexpr std::string_view class_records_output = "CR heaps 1\n"
                                                  "CR forward FF pointers F\n"
                                                  "CR complete FF members 3\n"
                                                  "CR cleanup 7\n"
                                                  "CR heap 3\n"
                                                  "CR DONE\n";
constexpr CTextProbe class_records_probes[]{
    {"class-records", "/ClassRecordsProbe.HC", "", "CR heaps ", "CR DONE",
     class_records_output},
    {"class-offset", "/ClassOffsetProbe.HC", "", "Class offsets ", "Class offsets done",
     "Class offsets 18 2 5 9 9 15 144\nClass offsets done\n"},
    {"zero-size-member", "/ZeroSizeMemberProbe.HC", "", "Zero-size members ", "DONE",
     "Zero-size members F DONE\n"},
    {"class-location", "/ClassLocationProbe.HC", "", "Class location ", "DONE",
     "Class location 1F DONE\n", {}, true},
    {"class-declaration", "/ClassDeclProbe.HC", "", "Class declaration widths ",
     "Class declaration values ",
     "Class declaration widths 8 1 2\nClass declaration records 1\n"
     "Class declaration values 17 1234 42\n",
     {}, false, "B:/ClassDeclProbe.HC"},
    {"class-declaration-module", "/ClassDeclModuleProbe.HC", "",
     "Class declaration compile ", "Class declaration module ",
     "Class declaration compile 0\nClass declaration module 17123442 link 1\n",
     {}, true},
    {"class-scalar-widths", "/ClassScalarWidthsProbe.HC", "", "Class scalar widths ",
     "DONE", "Class scalar widths 3F DONE\n", {}, false, "B:/ClassScalarWidthsProbe.HC"},
    {"class-scalar-module", "/ClassScalarModuleProbe.HC", "", "Class scalar compile ",
     "Class scalar module ", "Class scalar compile 0\nClass scalar module 3F DONE\n",
     {}, true},
    {"wallpaper-stats", "/WallPaperStatsProbe.HC", "", "Wallpaper stats ",
     "Wallpaper stats done", "Wallpaper stats 1F\nWallpaper stats done\n"},
    {"heap-helpers", "/HeapHelpersProbe.HC", "", "Heap helpers ",
     "Heap helpers done", "Heap helpers 7F\nHeap helpers done\n"},
    {"button-controls", "/ButtonControlsProbe.HC", "", "Button controls ",
     "Button controls done", "Button controls FF\nButton controls done\n"}};

constexpr CTextProbe class_return_probes[]{
    {"class-returns", "/ClassReturnProbe.HC", "", "Class returns ", "DONE",
     "Class returns 3F DONE\n", {}, true, "B:/ClassReturnProbe.HC"},
    {"class-return-module", "/ClassReturnModuleProbe.HC", "", "Class return compile ", "DONE",
     "Class return compile 0\nClass return module 3F DONE\n", {}, true,
     "B:/ClassReturnModuleProbe.HC"}};

constexpr CTextProbe memory_dump_probes[]{
    {"memory-dump", "/MemoryDumpProbe.HC", "", "Memory dump probe ",
     "Memory dump probe ", "Memory dump probe F\n", {}, true}};

constexpr CTextProbe bit_field_probes[]{
    {"bit-field", "/BitFieldProbe.HC", "", "Bit field checks ", "Bit field checks 3F",
     "Bit field checks 3F\n", {}, true}};

constexpr std::string_view function_records_common_output =
    "FR heaps 1\n"
    "FR named F pointers FFFF\n"
    "FR args 7\n"
    "FR callbacks F pointers FFFF\n"
    "FR behavior FF stack F\n"
    "FR cleanup 1F heap 3\n";
const std::string function_records_source_output =
    std::string(function_records_common_output) +
    "FR image F phase 0\nFR DONE\n";
const std::string function_records_module_output =
    std::string(function_records_common_output) +
    "FR image F phase 1\nFR DONE\n";
constexpr std::string_view var_init_runtime_output =
    "Runtime initializers 3F DONE\n";
constexpr std::string_view function_ptr_cast_output =
    "Function pointer casts 7F DONE\n";
constexpr std::string_view compiler_exception[]{"Compiler"};
constexpr std::string_view direct_cast_exceptions[]{"Compiler","Compiler"};
constexpr std::string_view four_compiler_exceptions[]{"Compiler","Compiler","Compiler","Compiler"};
constexpr std::string_view eight_compiler_exceptions[]{"Compiler","Compiler","Compiler","Compiler",
                                                 "Compiler","Compiler","Compiler","Compiler"};
constexpr std::string_view undefined_extern_exception[]{"UndefExt"};
constexpr CTextProbe direct_cast_reject_probe{
    "direct-cast-reject", "/FunctionPtrCastRejectProbe.HC", "", "Direct cast rejected ",
    "DONE", "Direct cast rejected 1 DONE\n", direct_cast_exceptions, true};
constexpr CTextProbe member_list_probe{
    "member-list", "/MemberListProbe.HC", "", "Member list ", "DONE",
    "Member list 1FFFF DONE\n", {}, true};
constexpr CTextProbe lex_stream_probe{
    "lex-stream", "/LexStreamProbe.HC", "", "Lex stream ", "DONE",
    "Lex stream 1FFFFF DONE\n", {}, true};
constexpr CTextProbe prs_lib_probe{
    "prs-lib", "/PrsLibProbe.HC", "", "Parser library ", "DONE",
    "Parser library FFFFFFF DONE\n", compiler_exception, true};
constexpr CTextProbe aot_blocks_probe{
    "aot-blocks", "/AOTBlocksProbe.HC", "", "Assembler blocks ", "DONE",
    "Assembler blocks FFFFF DONE\n", {}, true};
constexpr CTextProbe asm_resolve_probe{
    "asm-resolve", "/AsmResolveProbe.HC", "", "Asm resolve ", "DONE",
    "Asm resolve FFFFFFF DONE\n", compiler_exception, true};
constexpr CTextProbe asm_operand_probe{
    "asm-operand", "/AsmOperandProbe.HC", "", "Asm operand ", "DONE",
    "Asm operand FFFFFFFFFF DONE\n", compiler_exception, true};
constexpr std::string_view compiler_heap_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr std::string_view asm_heap_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem"};
const CTextProbe function_records_probes[]{
    {"function-records", "/FunctionRecordsProbe.HC", "", "FR heaps ", "FR DONE",
     function_records_source_output},
    {"function-records-aot", "/FunctionRecordsProbe.BIN.Z", "", "FR heaps ",
     "FR DONE", function_records_module_output},
    {"parameter-separators", "/ParameterSeparatorProbe.HC", "", "Parameter separators ",
     "DONE", "Parameter separators 7F DONE\n", {}, true},
    {"parameter-separators-aot", "/ParameterSeparatorProbe.BIN.Z", "",
     "Parameter separators ", "DONE", "Parameter separators 7F DONE\n", {}, true},
    {"string-initializers", "/VarInitStringProbe.HC", "", "String initializers ",
     "DONE", "String initializers 1F DONE\n", {}, true},
    {"string-initializers-aot", "/VarInitStringProbe.BIN.Z", "",
     "String initializers ", "DONE", "String initializers 1F DONE\n", {}, true},
    {"runtime-initializers", "/VarInitRuntimeProbe.HC", "",
     "Runtime initializers ", "DONE", var_init_runtime_output, {}, true},
    {"runtime-initializers-aot", "/VarInitRuntimeProbe.BIN.Z", "",
     "Runtime initializers ", "DONE", var_init_runtime_output, {}, true},
    {"function-pointer-casts", "/FunctionPtrCastProbe.HC", "", "Function pointer casts ",
     "DONE", function_ptr_cast_output},
    {"function-pointer-casts-aot", "/FunctionPtrCastProbe.BIN.Z", "",
     "Function pointer casts ", "DONE", function_ptr_cast_output},
    direct_cast_reject_probe,
    member_list_probe,
    {"member-list-aot", "/MemberListProbe.BIN.Z", "", "Member list ", "DONE",
     "Member list 1FFFF DONE\n", {}, true},
    lex_stream_probe,
    {"lex-stream-aot", "/LexStreamProbe.BIN.Z", "", "Lex stream ", "DONE",
     "Lex stream 1FFFFF DONE\n", {}, true},
    prs_lib_probe,
    {"prs-lib-aot", "/PrsLibProbe.BIN.Z", "", "Parser library ", "DONE",
     "Parser library FFFFFFF DONE\n", compiler_exception, true},
    aot_blocks_probe,
    {"aot-blocks-aot", "/AOTBlocksProbe.BIN.Z", "", "Assembler blocks ", "DONE",
     "Assembler blocks FFFFF DONE\n", {}, true},
    asm_resolve_probe,
    {"asm-resolve-aot", "/AsmResolveProbe.BIN.Z", "", "Asm resolve ", "DONE",
     "Asm resolve FFFFFFF DONE\n", compiler_exception, true},
    asm_operand_probe,
    {"asm-operand-aot", "/AsmOperandProbe.BIN.Z", "", "Asm operand ", "DONE",
     "Asm operand FFFFFFFFFF DONE\n", compiler_exception, true},
    {"asm-inst", "/AsmInstProbe.HC", "", "Asm inst ", "DONE",
     "Asm inst FFFFFFFFFFFF DONE\n", compiler_exception, true},
    {"asm-inst-aot", "/AsmInstProbe.BIN.Z", "", "Asm inst ", "DONE",
     "Asm inst FFFFFFFFFFFF DONE\n", compiler_exception, true},
    {"asm-init", "/AsmInitProbe.HC", "", "Asm init ", "DONE",
     "Asm init FFFFFFFFF DONE\n", compiler_exception, true},
    {"asm-init-aot", "/AsmInitProbe.BIN.Z", "", "Asm init ", "DONE",
     "Asm init FFFFFFFFF DONE\n", compiler_exception, true},
    {"compiler-heap","/CompilerHeapProbe.HC","","Compiler heap ","DONE",
     "Compiler heap 3FF DONE\n",compiler_heap_exceptions,true},
    {"compiler-heap-aot","/CompilerHeapProbe.BIN.Z","","Compiler heap ","DONE",
     "Compiler heap 3FF DONE\n",compiler_heap_exceptions,true},
    {"asm-heap","/AsmHeapProbe.HC","","Asm heap ","DONE",
     "Asm heap 1FFFFF DONE\n",asm_heap_exceptions,true},
    {"asm-heap-aot","/AsmHeapProbe.BIN.Z","","Asm heap ","DONE",
     "Asm heap 1FFFFF DONE\n",asm_heap_exceptions,true},
    {"opt-lib", "/OptLibProbe.HC", "", "Opt lib ", "DONE",
     "Opt lib FFFFFFF DONE\n", {}, true},
    {"opt-lib-aot", "/OptLibProbe.BIN.Z", "", "Opt lib ", "DONE",
     "Opt lib FFFFFFF DONE\n", {}, true},
    {"opt-br", "/OptBrProbe.HC", "", "Opt br ", "DONE",
     "Opt br FFFFFFFFFFF DONE\n", {}, true},
    {"opt-br-aot", "/OptBrProbe.BIN.Z", "", "Opt br ", "DONE",
     "Opt br FFFFFFFFFFF DONE\n", {}, true},
    {"cmp-join", "/CmpJoinProbe.HC", "", "Cmp join ", "DONE",
     "Cmp join FFFFFFFFFFF DONE\n", four_compiler_exceptions, true},
    {"cmp-join-aot", "/CmpJoinProbe.BIN.Z", "", "Cmp join ", "DONE",
     "Cmp join FFFFFFFFFFF DONE\n", four_compiler_exceptions, true},
    {"back-lib", "/BackLibProbe.HC", "", "Back lib ", "DONE",
     "Back lib FFFFFFFFF 32D85C43C6A40725 DONE\n", compiler_exception, true},
    {"back-lib-aot", "/BackLibProbe.BIN.Z", "", "Back lib ", "DONE",
     "Back lib FFFFFFFFF 32D85C43C6A40725 DONE\n", compiler_exception, true},
    {"back-mov", "/BackMovProbe.HC", "", "Back mov ", "DONE",
     "Back mov FFFFFFFF 1E047B6935098B3D DONE\n", {}, true},
    {"back-mov-aot", "/BackMovProbe.BIN.Z", "", "Back mov ", "DONE",
     "Back mov FFFFFFFF 1E047B6935098B3D DONE\n", {}, true},
    {"trace-records", "/TraceRecordsProbe.HC", "", "Trace records ", "DONE",
     "Trace records FFFFFFFFF DONE\n", undefined_extern_exception, true},
    {"trace-records-aot", "/TraceRecordsProbe.BIN.Z", "", "Trace records ", "DONE",
     "Trace records FFFFFFFFF DONE\n", undefined_extern_exception, true},
    {"opt-stack", "/OptStackProbe.HC", "", "Opt stack ", "DONE",
     "Opt stack FFFFFFFFF DONE\n", {}, true},
    {"opt-stack-aot", "/OptStackProbe.BIN.Z", "", "Opt stack ", "DONE",
     "Opt stack FFFFFFFFF DONE\n", {}, true},
    {"opt-regs", "/OptRegsProbe.HC", "", "Opt regs ", "DONE",
     "Opt regs FFFFFFFFF DONE\n", {}, true},
    {"opt-regs-aot", "/OptRegsProbe.BIN.Z", "", "Opt regs ", "DONE",
     "Opt regs FFFFFFFFF DONE\n", {}, true},
    {"opt-addr", "/OptAddrProbe.HC", "", "Opt addr ", "DONE",
     "Opt addr FFFFFFFFFF DONE\n", {}, true},
    {"opt-addr-aot", "/OptAddrProbe.BIN.Z", "", "Opt addr ", "DONE",
     "Opt addr FFFFFFFFFF DONE\n", {}, true},
    {"opt-tree", "/OptTreeProbe.HC", "", "Opt tree ", "DONE",
     "Opt tree FFFFF 8A741F31ED47B8C6 338708B10869D411 3253CE3903ED21F4 DONE\n", {}, true},
    {"opt-tree-aot", "/OptTreeProbe.BIN.Z", "", "Opt tree ", "DONE",
     "Opt tree FFFFF 8A741F31ED47B8C6 338708B10869D411 3253CE3903ED21F4 DONE\n", {}, true},
    {"opt-flow", "/OptFlowProbe.HC", "", "Opt flow ", "DONE",
     "Opt flow FFFFFFFF DONE\n", {}, true},
    {"opt-flow-aot", "/OptFlowProbe.BIN.Z", "", "Opt flow ", "DONE",
     "Opt flow FFFFFFFF DONE\n", {}, true},
    {"back-mul", "/BackMulProbe.HC", "", "Back mul ", "DONE",
     "Back mul FF 47553FB801E6523D 5A88B7ACE5C049C1 DONE\n", {}, true},
    {"back-mul-aot", "/BackMulProbe.BIN.Z", "", "Back mul ", "DONE",
     "Back mul FF 47553FB801E6523D 5A88B7ACE5C049C1 DONE\n", {}, true},
    {"back-add", "/BackAddProbe.HC", "", "Back add ", "DONE",
     "Back add FF 431A0EB42F1CAFBC 9E07AC09BCA886A2 1B12A66B51D7385B DONE\n", {}, true},
    {"back-add-aot", "/BackAddProbe.BIN.Z", "", "Back add ", "DONE",
     "Back add FF 431A0EB42F1CAFBC 9E07AC09BCA886A2 1B12A66B51D7385B DONE\n", {}, true},
    {"back-tpl", "/BackTplProbe.HC", "", "Back tpl ", "DONE",
     "Back tpl FFFF 9952CE423FCAB04D 8067C5FAC643949B 2C88BA96597E715A\nTpl modes 59FE03DF49039B56 B51533AB123B7685 DONE\n", {}, true},
    {"back-tpl-aot", "/BackTplProbe.BIN.Z", "", "Back tpl ", "DONE",
     "Back tpl FFFF 9952CE423FCAB04D 8067C5FAC643949B 2C88BA96597E715A\nTpl modes 59FE03DF49039B56 B51533AB123B7685 DONE\n", {}, true},
    {"back-fp", "/BackFpProbe.HC", "", "Back fp ", "DONE",
     "Back fp 3FFF F84142675B4AA515 75E941A39F01B52E 4021FFFFFFFFFFFF DONE\n", {}, true},
    {"back-fp-aot", "/BackFpProbe.BIN.Z", "", "Back fp ", "DONE",
     "Back fp 3FFF F84142675B4AA515 75E941A39F01B52E 4021FFFFFFFFFFFF DONE\n", {}, true},
    {"back-equ", "/BackEquProbe.HC", "", "Back equ ", "DONE",
     "Back equ 1FFF 4A6E2D3229EA6AC5 83E74B3AE6161BF5 DONE\n", {}, true},
    {"back-equ-aot", "/BackEquProbe.BIN.Z", "", "Back equ ", "DONE",
     "Back equ 1FFF 4A6E2D3229EA6AC5 83E74B3AE6161BF5 DONE\n", {}, true},
    {"back-br", "/BackBrProbe.HC", "", "Back br ", "DONE",
     "Back br FFFF 71FAC8CA92CCD584 C2F7B29E79D6AE19\nBr stack 2583B3849BA51C68 E7FF27FD98C78335 DONE\n", {}, true},
    {"back-br-aot", "/BackBrProbe.BIN.Z", "", "Back br ", "DONE",
     "Back br FFFF 71FAC8CA92CCD584 C2F7B29E79D6AE19\nBr stack 2583B3849BA51C68 E7FF27FD98C78335 DONE\n", {}, true},
    {"back-logic", "/BackLogicProbe.HC", "", "Back logic ", "DONE",
     "Back logic FFFF 8329FA8C8B76FD C201FC7B8A5DAD49 DONE\n", {}, true},
    {"back-logic-aot", "/BackLogicProbe.BIN.Z", "", "Back logic ", "DONE",
     "Back logic FFFF 8329FA8C8B76FD C201FC7B8A5DAD49 DONE\n", {}, true},
    {"back-jump", "/BackJumpProbe.HC", "", "Back jump ", "DONE",
     "Back jump FFFF C3CBE6BD84EBF6B7 9B803ED91EC55829 DONE\n", {}, true},
    {"back-jump-aot", "/BackJumpProbe.BIN.Z", "", "Back jump ", "DONE",
     "Back jump FFFF C3CBE6BD84EBF6B7 9B803ED91EC55829 DONE\n", {}, true},
    {"back-que", "/BackQueProbe.HC", "", "Back que ", "DONE",
     "Back que FFFF 92C075C806398617 87E7C4517D6F3339 DONE\n", {}, true},
    {"back-que-aot", "/BackQueProbe.BIN.Z", "", "Back que ", "DONE",
     "Back que FFFF 92C075C806398617 87E7C4517D6F3339 DONE\n", {}, true},
    {"back-mask", "/BackMaskProbe.HC", "", "Back mask ", "DONE",
     "Back mask 7FFF A5A9260A7ABF476B 6765C8F521AF94CA DONE\n", {}, true},
    {"back-mask-aot", "/BackMaskProbe.BIN.Z", "", "Back mask ", "DONE",
     "Back mask 7FFF A5A9260A7ABF476B 6765C8F521AF94CA DONE\n", {}, true},
    {"back-case", "/BackCaseProbe.HC", "", "Back case ", "DONE",
     "Back case FFF F5984DFA43D8427D 6FA5E49BA4F0D80D DONE\n", {}, true},
    {"back-case-aot", "/BackCaseProbe.BIN.Z", "", "Back case ", "DONE",
     "Back case FFF F5984DFA43D8427D 6FA5E49BA4F0D80D DONE\n", {}, true},
    {"opt-emit", "/OptEmitProbe.HC", "", "Opt emit ", "DONE",
     "Opt emit FFFFFFFF DONE\n", {}, true},
    {"opt-emit-aot", "/OptEmitProbe.BIN.Z", "", "Opt emit ", "DONE",
     "Opt emit FFFFFFFF DONE\n", {}, true},
    {"opt-code", "/OptCodeProbe.HC", "", "Opt code ", "DONE",
     "Opt code FFFF 9890C66E147E423D DONE\n", {}, true},
    {"opt-code-aot", "/OptCodeProbe.BIN.Z", "", "Opt code ", "DONE",
     "Opt code FFFF 9890C66E147E423D DONE\n", {}, true},
    {"opt-patch", "/OptPatchProbe.HC", "", "Opt patch ", "DONE",
     "Opt patch FFFF E6A9A7C2D9F28D53 DONE\n", {}, true},
    {"opt-patch-aot", "/OptPatchProbe.BIN.Z", "", "Opt patch ", "DONE",
     "Opt patch FFFF E6A9A7C2D9F28D53 DONE\n", {}, true},
    {"prs-expr", "/PrsExprProbe.HC", "", "Prs expr ", "DONE",
     "Prs expr FFFF F43DC406D260E218 DONE\n", {}, true},
    {"prs-expr-aot", "/PrsExprProbe.BIN.Z", "", "Prs expr ", "DONE",
     "Prs expr FFFF F43DC406D260E218 DONE\n", {}, true},
    {"prs-decl", "/PrsDeclProbe.HC", "", "Prs decl ", "DONE",
     "Prs decl FFFFFFF DONE\n", {}, true},
    {"prs-decl-aot", "/PrsDeclProbe.BIN.Z", "", "Prs decl ", "DONE",
     "Prs decl FFFFFFF DONE\n", {}, true},
    {"prs-init", "/PrsInitProbe.HC", "", "Prs init ", "DONE",
     "Prs init FFFFF DONE\n", {}, true},
    {"prs-init-aot", "/PrsInitProbe.BIN.Z", "", "Prs init ", "DONE",
     "Prs init FFFFF DONE\n", {}, true},
    {"prs-call", "/PrsCallProbe.HC", "", "Prs call ", "DONE",
     "Prs call FFFFFF DONE\n", {}, true},
    {"prs-call-aot", "/PrsCallProbe.BIN.Z", "", "Prs call ", "DONE",
     "Prs call FFFFFF DONE\n", {}, true},
    {"prs-flow", "/PrsFlowProbe.HC", "", "Prs flow ", "DONE",
     "Prs flow FFFFFFFFFFFFFF CEB5B358CDBD8682 DONE\n", {}, true},
    {"prs-flow-aot", "/PrsFlowProbe.BIN.Z", "", "Prs flow ", "DONE",
     "Prs flow FFFFFFFFFFFFFF CEB5B358CDBD8682 DONE\n", {}, true},
    {"prs-cases", "/PrsCasesProbe.HC", "", "Prs cases ", "DONE",
     "Prs cases FFFFFFFFFFFF BA48D8CE0B321F03 DONE\n", {}, true},
    {"prs-cases-aot", "/PrsCasesProbe.BIN.Z", "", "Prs cases ", "DONE",
     "Prs cases FFFFFFFFFFFF BA48D8CE0B321F03 DONE\n", {}, true},
    {"switch-ranges", "/SwitchRangeProbe.HC", "", "Switch ranges ", "DONE",
     "Switch ranges 1FF DONE\n", {}, true},
    {"switch-ranges-aot", "/SwitchRangeProbe.BIN.Z", "", "Switch ranges ", "DONE",
     "Switch ranges 1FF DONE\n", {}, true},
    {"switch-abort", "/SwitchAbortProbe.HC", "", "Switch abort ", "DONE",
     "Switch abort FFFFFFFF DONE\n", eight_compiler_exceptions, true},
    {"switch-abort-aot", "/SwitchAbortProbe.BIN.Z", "", "Switch abort ", "DONE",
     "Switch abort FFFFFFFF DONE\n", eight_compiler_exceptions, true},
    {"prs-glbl", "/PrsGlblProbe.HC", "", "Prs glbl ", "DONE",
     "Prs glbl FFFFF DONE\n", {}, true},
    {"prs-glbl-aot", "/PrsGlblProbe.BIN.Z", "", "Prs glbl ", "DONE",
     "Prs glbl FFFFF DONE\n", {}, true},
    {"prs-guard", "/PrsGuardProbe.HC", "", "Prs guard ", "DONE",
     "Prs guard FFFFF DONE\n", {}, true},
    {"prs-guard-aot", "/PrsGuardProbe.BIN.Z", "", "Prs guard ", "DONE",
     "Prs guard FFFFF DONE\n", {}, true},
    {"prs-block", "/PrsBlockProbe.HC", "", "Prs block ", "DONE",
     "Prs block FFFF DONE\n", {}, true},
    {"prs-block-aot", "/PrsBlockProbe.BIN.Z", "", "Prs block ", "DONE",
     "Prs block FFFF DONE\n", {}, true},
    {"prs-inline", "/PrsInlineProbe.HC", "", "Prs inline ", "DONE",
     "Prs inline FFFF DONE\n", four_compiler_exceptions, true},
    {"prs-inline-aot", "/PrsInlineProbe.BIN.Z", "", "Prs inline ", "DONE",
     "Prs inline FFFF DONE\n", four_compiler_exceptions, true},
    {"prs-buf", "/PrsBufProbe.HC", "", "Prs buf ", "DONE",
     "Prs buf FFFF DONE\n", {}, true},
    {"prs-buf-aot", "/PrsBufProbe.BIN.Z", "", "Prs buf ", "DONE",
     "Prs buf FFFF DONE\n", {}, true},
    {"prs-link", "/PrsLinkProbe.HC", "", "Prs link ", "DONE",
     "Prs link FFFFFF DONE\n", {}, true},
    {"prs-link-aot", "/PrsLinkProbe.BIN.Z", "", "Prs link ", "DONE",
     "Prs link FFFFFF DONE\n", {}, true},
    {"prs-unit", "/PrsUnitProbe.HC", "", "Prs unit ", "DONE",
     "Prs unit FFFF DONE\n", {}, true},
    {"prs-unit-aot", "/PrsUnitProbe.BIN.Z", "", "Prs unit ", "DONE",
     "Prs unit FFFF DONE\n", {}, true},
    {"prs-recover", "/PrsRecoverProbe.HC", "", "Prs recover ", "DONE",
     "Prs recover FFFF DONE\n", four_compiler_exceptions, true},
    {"prs-recover-aot", "/PrsRecoverProbe.BIN.Z", "", "Prs recover ", "DONE",
     "Prs recover FFFF DONE\n", four_compiler_exceptions, true},
    {"asm-abort", "/AsmAbortProbe.HC", "", "Asm abort ", "DONE",
     "Asm abort 1FFFFFFFF DONE\n", eight_compiler_exceptions, true},
    {"asm-abort-aot", "/AsmAbortProbe.BIN.Z", "", "Asm abort ", "DONE",
     "Asm abort 1FFFFFFFF DONE\n", eight_compiler_exceptions, true},
    {"prs-exec", "/PrsExecProbe.HC", "", "Prs exec ", "DONE",
     "Prs exec FFFF DONE\n", {}, true},
    {"prs-exec-aot", "/PrsExecProbe.BIN.Z", "", "Prs exec ", "DONE",
     "Prs exec FFFF DONE\n", {}, true},
    {"prs-eval", "/PrsEvalProbe.HC", "", "Prs eval ", "DONE",
     "Prs eval FFFF DONE\n", {}, true},
    {"prs-eval-aot", "/PrsEvalProbe.BIN.Z", "", "Prs eval ", "DONE",
     "Prs eval FFFF DONE\n", {}, true},
    {"asm-fix", "/AsmFixProbe.HC", "", "Asm fix ", "DONE",
     "Asm fix FFFFFFFFFFF DONE\n", compiler_exception, true},
    {"asm-fix-aot", "/AsmFixProbe.BIN.Z", "", "Asm fix ", "DONE",
     "Asm fix FFFFFFFFFFF DONE\n", compiler_exception, true}};
const std::string function_records_aot_output =
    function_records_module_output +
    "FR AOT compile 0\nFR AOT load 1\nFR AOT DONE\n";
const CTextProbe function_records_reference_probes[]{
    {"function-records", "/FunctionRecordsProbe.HC", "", "FR heaps ", "FR DONE",
     function_records_source_output, {}, false, "B:/FunctionRecordsProbe.HC"},
    {"function-records-aot", "/FunctionRecordsAOTProbe.HC", "", "FR heaps ",
     "FR AOT DONE", function_records_aot_output}};
constexpr CTextProbe var_init_runtime_reference_probes[]{
    {"runtime-initializers", "/VarInitRuntimeProbe.HC", "",
     "Runtime initializers ", "DONE", var_init_runtime_output, {}, false,
     "B:/VarInitRuntimeProbe.HC"},
    {"runtime-initializers-aot", "/VarInitRuntimeAOTProbe.HC", "",
     "Runtime initializers ", "VI AOT DONE",
     "Runtime initializers 3F DONE\nVI AOT compile 0\nVI AOT load 1\nVI AOT DONE\n",
     {}, true}};
constexpr CTextProbe function_records_layout_probes[]{
    {"function-records-layout", "/FunctionRecordLayoutProbe.HC", "",
     "FR layout 840", "FR layout DONE",
     "FR layout 840 856 1 F\nFR layout 840 856 1 F\nFR layout DONE\n", {}, true}};

constexpr CTextProbe hash_lookup_probes[]{
    {"hash-lookup", "/HashLookupProbe.HC", "/HashLookupProbe.BIN.Z", "Hash lookup ", "DONE",
     "Hash lookup FF DONE\n"}};

constexpr std::string_view cmp_control_exceptions[]{"Compiler", "CProbe", "Compiler"};
constexpr std::string_view stack_growth_exceptions[]{"SGTest", "SGCross"};
constexpr char integer_branch_output[]=
    "CB 1 2 1\nCB 1 2 3\nCB C B 5\nCB 81 1040 800\n"
    "CB 0 1080 81\nCB 1881 81 1881\nCB 1881 81 800\n"
    "CB mask 80 80 1 1040 53 1 80\n"
    "CB memory FFFFFFFF80000000 8 1357 1358 40\n"
    "CB rip 1357 0 1357 0 7 7 1 0\nCB DONE\n";
constexpr char unit_inc_dec_output[]=
    "Unit inc-dec 41080 881800 5A\nUnit inc-dec 881800 7F807F 37F807F\n"
    "Unit inc-dec 50507 801 7F\nUnit prefix 1F DONE\n";
constexpr char call_encoding_output[]=
    "Calls 123456789ABCDEF0 23456789ABCDEF01 78 379 DONE\n";
constexpr char compound_call_output[]=
    "Compound call 3 3 3 3 3 3\nCompound result E 1C\n"
    "Compound memory 5315 5 14 2 11 9 DONE\n";
constexpr char argument_push_output[]=
    "Arg reg 78 4\nArg frame 78 6\nArg narrow 78 FFFFFFFFFFFFFFEF\n"
    "Arg index 78 8D\nArg small 78 FFFFFFFFFFFFFF80\n"
    "Arg dword 78 FFFFFFFF80000000\nArg unsigned 78 80000000\n"
    "Arg large 78 123456789\n"
    "Arg float 78 3FF8000000000000 DONE\n";
constexpr char argument_value_output[]=
    "Arg literal 1 58\nArg x87 78 400C000000000000 400C000000000000 DONE\n";
constexpr char global_operand_output[]=
    "GB word 1 4D\nGB small 1 FFFFFFFFFFFFFFED\nGB unsigned 1 F1234567\n"
    "GB float 1 3FF8000000000000\nGB zero 1 15\nGB element 1 9B\n"
    "GB static 1 83\nGB address 1 1 DONE\n";
constexpr char global_operand_module_output[]=
    "GB word 1 4D\nGB small 1 FFFFFFFFFFFFFFED\nGB unsigned 1 F1234567\n"
    "GB float 1 3FF8000000000000\nGB zero 1 15\nGB element 1 9B\n"
    "GB static 1 83\nGB address 2 1 DONE\n";
constexpr char stack_operand_output[]=
    "PI imm 78 7\nPI reg 78 8\nPI global 78 2A\nPI flags 78 201 DONE\n";
constexpr char frame_layout_output[]=
    "Frame layout 8 120 128 32776\nFrame flags 0 13\n"
    "Frame code EC8B4855 C35D 80EC8148\nFrame metadata -8 -1\nFrame DONE\n";
constexpr char frame_layout_module_output[]=
    "Frame layout 8 120 128 32776\nFrame flags 0 13\n"
    "Frame code EC8B4855 C35D 80EC8148\nFrame DONE\n";
constexpr char rax_pointer_output[]=
    "RP store FF\nRP update 3FF\nRP math FF\nRP indirect 3FFF DONE\n";
constexpr CTextProbe rax_pointer_probe{
    "rax-pointer","/RaxPointerProbe.HC","","RP store ","DONE",rax_pointer_output,{},true};
constexpr char rax_store_output[]=
    "RW global 1 1\nRW static 1 0\nRW frame 1 0\nRW pointer 0 0\n"
    "RW array 1 0\nRW narrow 1 1\nRW used 1 1\nRW float 1 1 DONE\n";
constexpr char frame_rax_store_output[]=
    "FS word 305463277\nFS narrow 20018841386989\nFS consumed 4045620583\n"
    "FS array 20018841321709\nFS float 4619567317775286272 DONE\n";
constexpr char frame_immediate_output[]=
    "FI narrow 83002\nFI wide 81985529216486978\nFI pos32 2147483731\n"
    "FI neg32 -2147483565\nFI consumed 2 DONE\n";
constexpr char rax_update_output[]=
    "RU add 1 1\nRU sub 1 1\nRU xor 1 1\nRU and 1\nRU or 1 1\n"
    "RU used 1 1\nRU small 1 1\nRU small used 32770 -32766 DONE\n";
constexpr char rax_math_output[]=
    "RM mul -51 -51\nRM div -13\nRM mod -13 -1\nRM rem -1 -1\n"
    "RM shl 136 136\nRM sar -8\nRM shr 1000000000000000\n"
    "RM udiv 4000000000000000\nRM narrow 60000 -5536 DONE\n";
constexpr char rax_frame_output[]=
    "RF add 3\nRF mod -13\nRF mul 60000\nRF reg 3\nRF array 1\n"
    "RF shl 262136 DONE\n";
constexpr char rax_register_output[]=
    "RL auto 3\nRL reg 3\nRL frame 136\nRL right 3\nRL signed 32770\n"
    "RL unsigned 65538\nRL param 32770\nRL plain 32770\nRL used 262136\n"
    "RL mul -51\nRL mod -13\nRL largeadd -2147483642\n"
    "RL largesub 2147483652 DONE\n";
constexpr char register_entry_output[]=
    "RE named 4660\nRE narrow 391\nRE auto 9029\nRE param 103 DONE\n";
constexpr char register_copy_output[]=
    "RC discard 83008\nRC self 71\nRC narrow 8365538\nRC used 47\n"
    "RC memory 1 1 DONE\n";
constexpr char recursive_call_output[]="RR self 15\nRR forward 21 DONE\n";
constexpr char register_immediate_output[]=
    "IR small 83007\nIR zero 83000\nIR neg 82872\nIR narrow 8365538\n"
    "IR wide 81985529216486895\nIR u32 360777252863\n"
    "IR neg32 354334801920\nIR flags 107 DONE\n";
// Keyboard.HC uses a bare throw when the controller times out.
constexpr std::string_view keyboard_command_exceptions[]{""};
constexpr std::string_view define_entry_exceptions[]{"UndefDef"};
constexpr std::string_view lex_compiler_exception[]{"Compiler"};
constexpr std::string_view heap_exhaust_exceptions[]{"OutMem","OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr std::string_view print_heap_exceptions[]{
    "OutMem","OutMem","StrPrint","StrPrint","StrPrint","OutMem"};
constexpr std::string_view hash_heap_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr std::string_view collection_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr CTextProbe processor_services_probes[]{
    {"config-globals", "/ConfigGlobalsProbe.HC", "/ConfigGlobalsProbe.BIN.Z",
     "Config globals ", "DONE", "Config globals 7F DONE\n"},
    {"boot-globals", "/BootGlobalsProbe.HC", "/BootGlobalsProbe.BIN.Z",
     "Boot globals ", "DONE", "Boot globals FF DONE\n"},
    {"timer-profiler", "/TimerProfilerProbe.HC", "/TimerProfilerProbe.BIN.Z",
     "Timer profiler ", "DONE", "Timer profiler FF DONE\n"},
    {"kernel-misc", "/KernelMiscProbe.HC", "/KernelMiscProbe.BIN.Z",
     "Kernel misc ", "DONE", "OptPass3 COCCompile PrsFun PrsGlblVarLst WARNING: Using 64-bit reg var.\n"
     " $LK,\"FL:T:/KernelMiscProbe.HC,52\"$ 'count' in 'KernelMiscProbe'\n"
     "Kernel misc 1FF DONE\n",{},false,nullptr,false,"Kernel misc 1FF DONE\n"},
    {"memory-init", "/MemInitProbe.HC", "/MemInitProbe.BIN.Z",
     "Memory init ", "DONE", "Memory init 7F DONE\n"},
    {"physical-memory", "/MemPhysicalProbe.HC", "/MemPhysicalProbe.BIN.Z",
     "Physical memory ", "DONE", "Physical memory FF 3F 3F DONE\n"},
    {"page-pool", "/PagePoolProbe.HC", "/PagePoolProbe.BIN.Z",
     "Page pool ", "DONE", "Page pool FF 3F F DONE\n"},
    {"task-page", "/TaskPageProbe.HC", "/TaskPageProbe.BIN.Z",
     "Task pages ", "DONE", "Task pages FF DONE\n"},
    {"task-link", "/TaskLinkProbe.HC", "/TaskLinkProbe.BIN.Z",
     "Task links ", "DONE", "Task links 1F DONE\n"},
    {"keydev-init", "/KeyDevInitProbe.HC", "/KeyDevInitProbe.BIN.Z",
     "Key devices ", "DONE", "Key devices FF DONE\n"},
    {"ctrl-alt", "/CtrlAltProbe.HC", "/CtrlAltProbe.BIN.Z",
     "Control keys ", "DONE", "Control keys FF DONE\n"},
    {"indexed-callback", "/IndexedCallbackProbe.HC", "/IndexedCallbackProbe.BIN.Z",
     "Indexed calls ", "DONE", "Indexed calls 3F DONE\n"},
    {"scan-build", "/ScanBuildProbe.HC", "/ScanBuildProbe.BIN.Z",
     "Scan build ", "DONE", "Scan build FF DONE\n"},
    {"mouse-ports", "/MousePortProbe.HC", "/MousePortProbe.BIN.Z",
     "Mouse ports ", "DONE", "Mouse ports 7F DONE\n"},
    {"keyboard-commands", "/KeyboardCommandProbe.HC", "/KeyboardCommandProbe.BIN.Z",
     "Port commands ", "DONE", "Port commands 7F DONE\n", keyboard_command_exceptions},
    {"job-dispatch", "/JobDispatchProbe.HC", "/JobDispatchProbe.BIN.Z",
     "Job dispatch ", "DONE", "Job dispatch 1FF DONE\n"},
    {"define-entries", "/DefineEntryProbe.HC", "/DefineEntryProbe.BIN.Z",
     "Define entries ", "DONE", "ERROR: Undefined Define: 'ProbeMissing'.\n"
     "Define entries 1F DONE\n", define_entry_exceptions},
    {"interrupt-entries", "/InterruptEntryProbe.HC", "/InterruptEntryProbe.BIN.Z",
     "Interrupt entries ", "DONE", "Interrupt entries 7F DONE\n"},
    {"cpu-init", "/CPUInitProbe.HC", "/CPUInitProbe.BIN.Z",
     "CPU init ", "DONE", "CPU init 7F DONE\n"},
    {"main-init", "/MainInitProbe.HC", "/MainInitProbe.BIN.Z",
     "Main init ", "DONE", "Main init 7F DONE\n"},
    {"load-entries", "/LoadEntryProbe.HC", "/LoadEntryProbe.BIN.Z",
     "Load entries ", "DONE", "Load entries FF DONE\n"},
    {"kernel-labels", "/KernelLabelProbe.HC", "/KernelLabelProbe.BIN.Z",
     "Kernel labels ", "DONE", "Kernel labels FF DONE\n"},
    {"compiler-data", "/CompilerDataProbe.HC", "/CompilerDataProbe.BIN.Z",
     "Compiler data ", "DONE", "Compiler data FF DONE\n"},
    {"lex-document", "/LexDocumentProbe.HC", "/LexDocumentProbe.BIN.Z",
     "Lex document ", "DONE", "&FileRead LexDocRead &LexAttachDoc &LexDocumentProbe "
     "ERROR: File not found: \"B:/MissingLexDocument.HC\".\nLex document 7F DONE\n",
     {},false,nullptr,false,"&FileRead LexDocRead &LexAttachDoc LexDocumentProbe "
     "ERROR: File not found: \"B:/MissingLexDocument.HC\".\nLex document 7F DONE\n"},
    {"lex-tail", "/LexTailProbe.HC", "/LexTailProbe.BIN.Z",
     "Lex tail ", "DONE", "Lex tail 7F DONE\n"},
    {"lex-index", "/LexIndexProbe.HC", "/LexIndexProbe.BIN.Z",
     "Lex index ", "DONE", "Lex index 3F DONE\n",lex_compiler_exception},
    {"lex-tokens", "/LexTokenProbe.HC", "/LexTokenProbe.BIN.Z",
     "Lex tokens ", "DONE", "Lex tokens 1F FF 7 DONE\n",lex_compiler_exception},
    {"char-maps", "/CharMapProbe.HC", "/CharMapProbe.BIN.Z",
     "Character bitmaps ", "DONE", "Character bitmaps 17 F DONE\n"},
    {"print-callers", "/PrintCallerProbe.HC", "/PrintCallerProbe.BIN.Z",
     "Print callers", "DONE", "Print callers\n&PCD &PCC &PCB &PCA ERROR: Err 2A\n"
     "&PCD &PCC &PCB &PCA WARNING: Warn ok\nPrint callers DONE\n",
     {},false,nullptr,false,"Print callers\nPCD PCC PCB PCA ERROR: Err 2A\n"
     "PCD PCC PCB PCA WARNING: Warn ok\nPrint callers DONE\n"},
    {"default-heap-pool", "/DefaultHeapPoolProbe.HC", "/DefaultHeapPoolProbe.BIN.Z",
     "Default heap pool ", "DONE", "Default heap pool 7 DONE\n"},
    {"heap-log", "/HeapLogProbe.HC", "/HeapLogProbe.BIN.Z",
     "Heap log ", "DONE", "Heap log 7F DONE\n"},
    {"heap-exhaust", "/HeapExhaustProbe.HC", "/HeapExhaustProbe.BIN.Z",
     "Heap exhaustion ", "DONE", "Heap exhaustion FF DONE\n",heap_exhaust_exceptions},
    {"collection-exhaust","/CollectionExhaustProbe.HC","/CollectionExhaustProbe.BIN.Z",
     "Collection exhaustion ","Partial collections 7F DONE",
     "Collection exhaustion FFF DONE\nPartial collections 7F DONE\n",collection_exceptions},
    {"hash-heap","/HashHeapProbe.HC","/HashHeapProbe.BIN.Z",
     "Hash heap ","DONE","Hash heap 3FFF DONE\n",hash_heap_exceptions},
    {"print-heap","/PrintHeapProbe.HC","/PrintHeapProbe.BIN.Z",
     "Print heap ","DONE","Print heap 3FF DONE\n",print_heap_exceptions},
    {"memory-report", "/MemoryReportProbe.HC", "/MemoryReportProbe.BIN.Z",
     "Memory report ", "DONE", "Memory report FF DONE\n"},
    {"ode-imports", "/ODEImportProbe.HC", "/ODEImportProbe.BIN.Z",
     "ODE imports ", "DONE", "ODE imports 7F DONE\n"},
    {"prompt-compiler", "/PromptCompilerProbe.HC", "/PromptCompilerProbe.BIN.Z",
     "Prompt compiler ", "DONE", "Prompt compiler 7F DONE\n"},
    {"cmp-control", "/CmpControlProbe.HC", "/CmpControlProbe.BIN.Z",
     "Compiler control ", "DONE", "Compiler control FFFFF DONE\n",
     cmp_control_exceptions, true},
    {"stack-growth", "/StackGrowthProbe.HC", "/StackGrowthProbe.BIN.Z",
     "Stack growth ", "DONE", "Stack growth 7FF DONE\n", stack_growth_exceptions},
    {"comparison-branch", "/ComparisonBranchProbe.HC", "/ComparisonBranchProbe.BIN.Z",
     "Comparison branches ", "DONE", "Comparison branches 1FFF DONE\n"},
    {"integer-branch", "/IntegerBranchProbe.HC", "/IntegerBranchProbe.BIN.Z",
     "CB ", "CB DONE", integer_branch_output, {}, true},
    {"unit-inc-dec", "/UnitIncDecProbe.HC", "/UnitIncDecProbe.BIN.Z",
     "Unit inc-dec ", "DONE", unit_inc_dec_output, {}, true},
    {"global-inc-dec", "/GlobalIncDecProbe.HC", "/GlobalIncDecProbe.BIN.Z",
     "Global inc-dec ", "DONE", "Global inc-dec FF DONE\n", {}, true},
    {"call-encoding", "/CallEncodingProbe.HC", "/CallEncodingProbe.BIN.Z",
     "Calls ", "DONE", call_encoding_output, {}, true},
    {"compound-call", "/CompoundCallProbe.HC", "/CompoundCallProbe.BIN.Z",
     "Compound call ", "DONE", compound_call_output, {}, true},
    {"argument-push", "/ArgumentPushProbe.HC", "/ArgumentPushProbe.BIN.Z",
     "Arg reg ", "DONE", argument_push_output, {}, true},
    {"argument-value", "/ArgumentValueProbe.HC", "/ArgumentValueProbe.BIN.Z",
     "Arg literal ", "DONE", argument_value_output, {}, true},
    {"argument-literal", "/ArgumentLiteralProbe.HC", "/ArgumentLiteralProbe.BIN.Z",
     "Literal push ", "DONE", "Literal push 3F DONE\n", {}, true},
    {"global-operand", "/GlobalOperandProbe.HC", "/GlobalOperandProbe.BIN.Z",
     "GB word ", "DONE", global_operand_output, {}, true, nullptr, false,
     global_operand_module_output},
    {"stack-operand", "/StackOperandProbe.HC", "/StackOperandProbe.BIN.Z",
     "PI imm ", "DONE", stack_operand_output, {}, true},
    {"frame-layout", "/FrameLayoutProbe.HC", "/FrameLayoutProbe.BIN.Z",
     "Frame layout ", "Frame DONE", frame_layout_output, {}, true, nullptr,
     false, frame_layout_module_output},
    {"local-init", "/LocalInitProbe.HC", "",
     "Local init ", "DONE", "Local init 3F DONE\n", {}, true},
    {"local-init-aot", "/LocalInitAOTProbe.HC", "",
     "AOT local init ", "DONE", "AOT local init 3 DONE\n", {}, true},
    {"rax-update", "/RaxUpdateProbe.HC", "/RaxUpdateProbe.BIN.Z",
     "RU add ", "DONE", rax_update_output, {}, true},
    {"rax-math", "/RaxMathProbe.HC", "/RaxMathProbe.BIN.Z",
     "RM mul ", "DONE", rax_math_output, {}, true},
    {"rax-frame", "/RaxFrameProbe.HC", "/RaxFrameProbe.BIN.Z",
     "RF add ", "DONE", rax_frame_output, {}, true},
    {"rax-register", "/RaxRegisterProbe.HC", "/RaxRegisterProbe.BIN.Z",
     "RL auto ", "DONE", rax_register_output, {}, true},
    {"register-entry", "/RegisterEntryProbe.HC", "/RegisterEntryProbe.BIN.Z",
     "RE named ", "DONE", register_entry_output, {}, true},
    {"register-copy", "/RegisterCopyProbe.HC", "/RegisterCopyProbe.BIN.Z",
     "RC discard ", "DONE", register_copy_output, {}, true},
    {"recursive-call", "/RecursiveCallProbe.HC", "/RecursiveCallProbe.BIN.Z",
     "RR self ", "DONE", recursive_call_output, {}, true},
    {"register-immediate", "/RegisterImmediateProbe.HC", "/RegisterImmediateProbe.BIN.Z",
     "IR small ", "DONE", register_immediate_output, {}, true},
    {"rax-pointer", "/RaxPointerProbe.HC", "/RaxPointerProbe.BIN.Z",
     "RP store ", "DONE", rax_pointer_output, {}, true},
    {"rax-store", "/RaxStoreProbe.HC", "/RaxStoreProbe.BIN.Z",
     "RW global ", "DONE", rax_store_output, {}, true},
    {"frame-rax-store", "/FrameRaxStoreProbe.HC", "/FrameRaxStoreProbe.BIN.Z",
     "FS word ", "DONE", frame_rax_store_output, {}, true},
    {"frame-immediate", "/FrameImmediateProbe.HC", "/FrameImmediateProbe.BIN.Z",
     "FI narrow ", "DONE", frame_immediate_output, {}, true},
    {"global-immediate", "/GlobalImmediateProbe.HC", "/GlobalImmediateProbe.BIN.Z",
     "Global literals ", "DONE", "Global literals FF DONE\n", {}, true},
    {"public-calls", "/PublicCallProbe.HC", "/PublicCallProbe.BIN.Z",
     "Public calls ", "DONE", "Public calls 3FF\nCall record visibility 1 0 0 DONE\n"},
    {"call-registers", "/CallRegisterProbe.HC", "/CallRegisterProbe.BIN.Z",
     "Call registers ", "DONE", "Call registers 7F DONE\n"},
    {"processor-services", "/ProcessorServices.HC", "/ProcessorServices.BIN.Z",
     "Processor services ", "DONE", "Processor services 1FFF\nByte output entry F3 6E DONE\n"},
    {"rep-out-byte", "/RepOutByte.HC", "/RepOutByte.BIN.Z",
     "RepOutU8 ", "DONE", "RepOutU8 51 82 DONE\n"},
    {"debug-extension", "/DebugExtensionProbe.HC", "/DebugExtensionProbe.BIN.Z",
     "Debug extension ", "DONE", "Debug extension 1F DONE\n"}};

constexpr CTextProbe processor_services_reference_probes[]{
    {"print-callers", "/PrintCallerProbe.HC", "",
     "Print callers", "DONE", "Print callers\n&PCD &PCC &PCB &PCA ERROR: Err 2A\n"
     "&PCD &PCC &PCB &PCA WARNING: Warn ok\nPrint callers DONE\n"},
    {"config-globals", "/ConfigGlobalsProbe.HC", "",
     "Config globals ", "DONE", "Config globals 7F DONE\n"},
    {"boot-globals", "/BootGlobalsProbe.HC", "",
     "Boot globals ", "DONE", "Boot globals FF DONE\n"},
    {"timer-profiler", "/TimerProfilerProbe.HC", "",
     "Timer profiler ", "DONE", "Timer profiler FF DONE\n"},
    {"kernel-misc", "/KernelMiscProbe.HC", "",
     "Kernel misc ", "DONE", "Kernel misc 1FF DONE\n"},
    {"memory-init", "/MemInitProbe.HC", "",
     "Memory init ", "DONE", "Memory init 7F DONE\n"},
    {"physical-memory", "/MemPhysicalProbe.HC", "",
     "Physical memory ", "DONE", "Physical memory FF 3F 3F DONE\n"},
    {"page-pool", "/PagePoolProbe.HC", "",
     "Page pool ", "DONE", "Page pool FF 3F F DONE\n"},
    {"task-page", "/TaskPageProbe.HC", "",
     "Task pages ", "DONE", "Task pages FF DONE\n"},
    {"task-link", "/TaskLinkProbe.HC", "",
     "Task links ", "DONE", "Task links 1F DONE\n"},
    {"keydev-init", "/KeyDevInitProbe.HC", "",
     "Key devices ", "DONE", "Key devices FF DONE\n"},
    {"ctrl-alt", "/CtrlAltProbe.HC", "",
     "Control keys ", "DONE", "Control keys FF DONE\n"},
    {"indexed-callback", "/IndexedCallbackProbe.HC", "",
     "Indexed calls ", "DONE", "Indexed calls 3F DONE\n"},
    {"scan-build", "/ScanBuildProbe.HC", "",
     "Scan build ", "DONE", "Scan build FF DONE\n"},
    {"mouse-ports", "/MousePortProbe.HC", "",
     "Mouse ports ", "DONE", "Mouse ports 7F DONE\n"},
    {"keyboard-commands", "/KeyboardCommandProbe.HC", "",
     "Port commands ", "DONE", "Port commands 7F DONE\n"},
    {"job-dispatch", "/JobDispatchProbe.HC", "",
     "Job dispatch ", "DONE", "Job dispatch 1FF DONE\n"},
    {"define-entries", "/DefineEntryProbe.HC", "",
     "ERROR: Undefined Define:", "DONE", "ERROR: Undefined Define: 'ProbeMissing'.\n"
     "Define entries 1F DONE\n"},
    {"interrupt-entries", "/InterruptEntryProbe.HC", "",
     "Interrupt entries ", "DONE", "Interrupt entries 7F DONE\n"},
    {"cpu-init", "/CPUInitProbe.HC", "",
     "CPU init ", "DONE", "CPU init 7F DONE\n"},
    {"main-init", "/MainInitProbe.HC", "",
     "Main init ", "DONE", "Main init 7F DONE\n"},
    {"load-entries", "/LoadEntryProbe.HC", "",
     "Load entries ", "DONE", "Load entries FF DONE\n"},
    {"kernel-labels", "/KernelLabelProbe.HC", "",
     "Kernel labels ", "DONE", "Kernel labels FF DONE\n"},
    {"compiler-data", "/CompilerDataProbe.HC", "",
     "Compiler data ", "DONE", "Compiler data FF DONE\n"},
    {"default-heap-pool", "/DefaultHeapPoolProbe.HC", "",
     "Default heap pool ", "DONE", "Default heap pool 7 DONE\n"},
    {"heap-log", "/HeapLogProbe.HC", "", "Heap log ", "DONE", "Heap log 7F DONE\n"},
    {"heap-exhaust", "/HeapExhaustProbe.HC", "",
     "Heap exhaustion ", "DONE", "Heap exhaustion FF DONE\n",heap_exhaust_exceptions},
    {"collection-exhaust","/CollectionExhaustProbe.HC","",
     "Collection exhaustion ","Partial collections 7F DONE",
     "Collection exhaustion FFF DONE\nPartial collections 7F DONE\n",collection_exceptions},
    {"hash-heap","/HashHeapProbe.HC","",
     "Hash heap ","DONE","Hash heap 3FFF DONE\n",hash_heap_exceptions},
    {"print-heap","/PrintHeapProbe.HC","",
     "Print heap ","DONE","Print heap 3FF DONE\n",print_heap_exceptions},
    {"memory-report", "/MemoryReportProbe.HC", "", "Memory report ", "DONE",
     "Memory report FF DONE\n"},
    {"prompt-compiler", "/PromptCompilerProbe.HC", "",
     "Prompt compiler ", "DONE", "Prompt compiler 7F DONE\n"},
    {"cmp-control", "/CmpControlProbe.HC", "",
     "Compiler control ", "DONE", "Compiler control FFFFF DONE\n", {}, true},
    {"stack-growth", "/StackGrowthProbe.HC", "",
     "Stack growth ", "DONE", "Stack growth 7FF DONE\n"},
    {"comparison-branch", "/ComparisonBranchProbe.HC", "",
     "Comparison branches ", "DONE", "Comparison branches 1FFF DONE\n"},
    {"integer-branch", "/IntegerBranchProbe.HC", "",
     "CB ", "CB DONE", integer_branch_output, {}, true},
    {"unit-inc-dec", "/UnitIncDecProbe.HC", "",
     "Unit inc-dec ", "DONE", unit_inc_dec_output, {}, true},
    {"global-inc-dec", "/GlobalIncDecProbe.HC", "",
     "Global inc-dec ", "DONE", "Global inc-dec FF DONE\n", {}, true},
    {"call-encoding", "/CallEncodingProbe.HC", "",
     "Calls ", "DONE", call_encoding_output, {}, true},
    {"compound-call", "/CompoundCallProbe.HC", "",
     "Compound call ", "DONE", compound_call_output, {}, true},
    {"argument-push", "/ArgumentPushProbe.HC", "",
     "Arg reg ", "DONE", argument_push_output, {}, true},
    {"argument-value", "/ArgumentValueProbe.HC", "",
     "Arg literal ", "DONE", argument_value_output, {}, true},
    {"argument-literal", "/ArgumentLiteralProbe.HC", "",
     "Literal push ", "DONE", "Literal push 3F DONE\n", {}, true},
    {"global-operand", "/GlobalOperandProbe.HC", "",
     "GB word ", "DONE", global_operand_output, {}, true},
    {"stack-operand", "/StackOperandProbe.HC", "",
     "PI imm ", "DONE", stack_operand_output, {}, true},
    {"frame-layout", "/FrameLayoutProbe.HC", "",
     "Frame layout ", "Frame DONE", frame_layout_output, {}, true},
    {"local-init", "/LocalInitProbe.HC", "",
     "Local init ", "DONE", "Local init 3F DONE\n", {}, true},
    {"local-init-aot", "/LocalInitAOTProbe.HC", "",
     "AOT local init ", "DONE", "AOT local init 3 DONE\n", {}, true},
    {"rax-update", "/RaxUpdateProbe.HC", "",
     "RU add ", "DONE", rax_update_output, {}, true},
    {"rax-math", "/RaxMathProbe.HC", "",
     "RM mul ", "DONE", rax_math_output, {}, true},
    {"rax-frame", "/RaxFrameProbe.HC", "",
     "RF add ", "DONE", rax_frame_output, {}, true},
    {"rax-register", "/RaxRegisterProbe.HC", "",
     "RL auto ", "DONE", rax_register_output, {}, true},
    {"register-entry", "/RegisterEntryProbe.HC", "",
     "RE named ", "DONE", register_entry_output, {}, true},
    {"register-copy", "/RegisterCopyProbe.HC", "",
     "RC discard ", "DONE", register_copy_output, {}, true},
    {"recursive-call", "/RecursiveCallProbe.HC", "",
     "RR self ", "DONE", recursive_call_output, {}, true},
    {"register-immediate", "/RegisterImmediateProbe.HC", "",
     "IR small ", "DONE", register_immediate_output, {}, true},
    rax_pointer_probe,
    {"rax-store", "/RaxStoreProbe.HC", "",
     "RW global ", "DONE", rax_store_output, {}, true},
    {"frame-rax-store", "/FrameRaxStoreProbe.HC", "",
     "FS word ", "DONE", frame_rax_store_output, {}, true},
    {"frame-immediate", "/FrameImmediateProbe.HC", "",
     "FI narrow ", "DONE", frame_immediate_output, {}, true},
    {"global-immediate", "/GlobalImmediateProbe.HC", "",
     "Global literals ", "DONE", "Global literals FF DONE\n", {}, true},
    {"public-calls", "/PublicCallProbe.HC", "", "Public calls ", "DONE",
     "Public calls 3FF\nCall record visibility 1 0 0 DONE\n"},
    {"call-registers", "/CallRegisterProbe.HC", "",
     "Call registers ", "DONE", "Call registers 7F DONE\n"},
    {"processor-services", "/ProcessorServices.HC", "", "Processor services ", "DONE",
     "Processor services 1FFF\nByte output entry 00 5E DONE\n"},
    {"debug-extension", "/DebugExtensionProbe.HC", "",
     "Debug extension ", "DONE", "Debug extension 1F DONE\n"}};

constexpr CTextProbe frame_ptr_probes[]{
    {"frame-ptr", "/FramePtrProbe.HC", "/FramePtrProbe.BIN.Z",
     "Frame pointers ", "Frame pointers 3FF", "Frame pointers 3FF\n"},
    {"processor-intrinsics", "/ProcessorIntrinsicProbe.HC", "/ProcessorIntrinsicProbe.BIN.Z",
     "Processor intrinsics ", "DONE", "Processor intrinsics 7FF DONE\n"},
    {"restore-regs", "/RestoreRegsProbe.HC", "/RestoreRegsProbe.BIN.Z",
     "RF frame ", "DONE", "RF frame 101\nRF stack 102\nRF frame reg 103\nRF stack reg 104 DONE\n"},
    {"scalar-deref", "/ScalarDerefProbe.HC", "/ScalarDerefProbe.BIN.Z",
     "Scalar dereference ", "DONE", "Scalar dereference 3F DONE\n"},
    {"aggregate-scalar", "/AggregateScalarProbe.HC", "/AggregateScalarProbe.BIN.Z",
     "Aggregate scalar ", "DONE", "Aggregate scalar 7F DONE\n"}};

constexpr CTextProbe list_utilities_probes[]{
    {"list-utilities", "/ListUtilitiesProbe.HC", "", "LU linked ", "LU DONE",
     "LU linked 7F\nLU queue 7F\nLU DONE\n"}};

constexpr CTextProbe optimizer_probes[]{
    {"optimizer", "/OptimizerProbe.HC", "", "Optimizer probe ",
     "Optimizer probe ", "Optimizer probe 7FFF\n", {}, true}};
constexpr CTextProbe optimizer_aot_probes[]{
    {"optimizer-aot", "/OptimizerAOTProbe.HC", "", "Optimizer AOT compile ",
     "Optimizer AOT load ",
     "Optimizer AOT compile 0\nOptimizer probe 7FFF\nOptimizer AOT load 1\n",
     {}, true}};

constexpr CTextProbe register_allocation_probes[]{
    {"register-allocation", "/RegisterAllocationProbe.HC", "",
     "Register allocation ", "Register allocation ",
     "Register allocation 1FF\n", {}, true},
    {"narrow-registers", "/NarrowRegisterProbe.HC", "", "Narrow registers ",
     "Narrow registers ", "Narrow registers FF\n", {}, true},
    {"register-callers", "/RegCallerProbe.HC", "", "Reg requests ", "DONE",
     "Reg requests FFF DONE\n", {}, true},
    {"register-allocation-native", "/RegisterAllocationNativeProbe.HC", "",
     "Register allocation native ", "Register allocation native ",
     "Register allocation native 1FF\n", {}, true}};
constexpr CTextProbe register_allocation_aot_probes[]{
    {"register-allocation-aot", "/RegisterAllocationAOTProbe.HC", "",
     "Register AOT compile ", "Register AOT load ",
     "Register AOT compile 0\nRegister allocation 1FF\nRegister AOT load 1\n",
     {}, true},
    {"narrow-registers-aot", "/NarrowRegisterAOTProbe.HC", "",
     "Narrow AOT compile ", "Narrow AOT load ",
     "Narrow AOT compile 0\nNarrow registers FF\nNarrow AOT load 1\n", {}, true}};

constexpr CTextProbe address_fold_probes[]{
    {"address-fold", "/AddressFoldProbe.HC", "",
     "Address fold ", "Address fold ", "Address fold 3FFFFF\n", {}, true},
    {"pointer-order", "/PointerOrderProbe.HC", "",
     "Pointer order ", "Pointer order ", "Pointer order 1FFFF DONE\n", {}, true},
    {"float-pointer-order", "/FloatPointerOrderProbe.HC", "",
     "Float pointer order ", "Float pointer order ", "Float pointer order 1FFFF DONE\n", {}, true},
    {"mixed-pointer", "/MixedPointerProbe.HC", "",
     "Mixed pointer ", "Mixed pointer ", "Mixed pointer 3FFFF DONE\n", {}, true},
    {"integer-pointer", "/IntegerPointerProbe.HC", "",
     "Integer pointer ", "Integer pointer ", "Integer pointer FFFFFFFF DONE\n", {}, true},
    {"address-fold-native", "/AddressFoldNativeProbe.HC", "",
     "Address fold native ", "Address fold native ",
     "Address fold native 7FFF\n", {}, true},
    {"stack-temp-live", "/StackTempLiveProbe.HC", "",
     "Stack temp live ", "Stack temp live ", "Stack temp live F\n", {}, true}};
constexpr CTextProbe address_fold_aot_probes[]{
    {"address-fold-aot", "/AddressFoldAOTProbe.HC", "",
     "Address fold AOT compile ", "Address fold AOT load ",
     "Address fold AOT compile 0\nAddress fold 3FFFFF\nAddress fold AOT load 1\n",
     {}, true},
    {"pointer-order-aot", "/PointerOrderAOTProbe.HC", "",
     "Pointer order compile ", "Pointer order load ",
     "Pointer order compile 0\nPointer order 1FFFF DONE\nPointer order load 1\n", {}, true},
    {"float-pointer-order-aot", "/FloatPointerOrderAOTProbe.HC", "",
     "FP order compile ", "FP order load ",
     "FP order compile 0\nFloat pointer order 1FFFF DONE\nFP order load 1\n", {}, true},
    {"mixed-pointer-aot", "/MixedPointerAOTProbe.HC", "",
     "Mixed compile ", "Mixed load ",
     "Mixed compile 0\nMixed pointer 3FFFF DONE\nMixed load 1\n", {}, true},
    {"integer-pointer-aot", "/IntegerPointerAOTProbe.HC", "",
     "IP compile ", "IP load ",
     "IP compile 0\nInteger pointer FFFFFFFF DONE\nIP load 1\n", {}, true}};

constexpr std::string_view div_fault_exceptions[]{
    "DivZero", "DivZero", "DivZero", "DivZero", "DivZero", "DivZero"};
constexpr CTextProbe div_fault_probe{
    "divide-fault", "/DivFaultProbe.HC", "", "Divide fault ", "Divide fault ",
    "Divide fault FF\n", div_fault_exceptions, true};
constexpr CTextProbe div_fault_aot_probe{
    "divide-fault-aot", "/DivFaultAOTProbe.HC", "", "Divide fault AOT compile ",
    "Divide fault AOT load ",
    "Divide fault AOT compile 0\nDivide fault FF\nDivide fault AOT load 1\n",
    div_fault_exceptions, true};

constexpr CTextProbe backend_probes[]{
    {"backend","/BackendProbe.HC","","Backend updates ","Backend probe ",
     "Backend updates FFF\nBackend probe 7FFFFFF\n",{},true},
    {"float-convert","/FloatConvertProbe.HC","","FP exact ","FP sub ",
     "FP exact 1 1 1 1 1\nFP bias 0 0 1 1 0\nFP implicit 0 0\nFP sub 1 1 DONE\n",{},true},
    {"float-pool","/FloatPoolProbe.HC","","FP pool string","FP pool 1 ",
     "FP pool string\nFP pool 1 1 1 1 DONE\n",{},true},
    {"float-fold","/FloatFoldProbe.HC","","FP fold 0 ","FP fold call ",
     "FP fold 0 7FF\nFP fold 1 7FF\nFP fold mul 7FF0000000000023 7FF8000000000023 7FF8000000000023\n"
     "FP fold convert 1 2\nFP fold branch 1 1\nFP fold memory 1 1 1 3FD45F306DC9C883\n"
     "FP fold call 1 3FEFFFFFFFFFFFFF DONE\n",{},true},
    {"float-promote","/FloatPromoteProbe.HC","","FP promote contexts ","FP promote addresses ",
     "FP promote contexts 7F\nFP promote producers FF\nFP promote consumers FF\n"
     "FP promote addresses 7F DONE\n",{},true},
    {"intrinsic","/IntrinsicProbe.HC","","Intrinsic ","Intrinsic ",
     "Intrinsic FFF 4433221122 DONE\n",{},true},
    {"operand-pairs","/OperandPairProbe.HC","","Pairs ","DONE",
     "Pairs 7F nested 3 7 DONE\n",{},true},
    {"folded-pairs","/FoldedPairProbe.HC","","Folded pairs ","DONE",
     "Folded pairs FFFF DONE\n",{},true},
    {"delta-flags","/DeltaFlagProbe.HC","","Delta flags ","DONE",
     "Delta flags 7FF DONE\n",{},true},
    {"bit-arguments","/BitArgumentProbe.HC","","Bit arguments ","DONE",
     "Bit arguments 3FF nested 3 DONE\n",{},true},
    {"unary-inputs","/UnaryInputProbe.HC","","Unary inputs ","DONE",
     "Unary inputs 7F DONE\n",{},true},
    {"literal-intrinsics","/LiteralIntrinsicProbe.HC","","Literal intrinsics ","DONE",
     "Literal intrinsics FFF DONE\n",{},true},
    {"float-stack","/FloatStackProbe.HC","","Float slots ","DONE",
     "Float slots 1FFFF DONE\n",{},true},
    {"logical-values","/LogicalValueProbe.HC","","Logical values ","DONE",
     "Logical values 1FF DONE\n",{},true},
    {"compare-values","/CompareValueProbe.HC","","Compare values ","DONE",
     "Compare values 1FF DONE\n",{},true},
    {"divide-values","/DivideValueProbe.HC","","Divide values ","DONE",
     "Divide values FF DONE\n",{},true},
    {"pointer-store","/PointerStoreProbe.HC","","Pointer stores ","Post stores ",
     "Pointer stores 7FFF DONE\nExpression stores 7FFF DONE\n"
     "Redirect stores 1FFF DONE\nPost stores FF DONE\n",{},true},
    {"backend-native","/BackendNativeProbe.HC","","Backend native ","Backend native ",
     "Backend native 7FF\n",{},true},
    div_fault_probe};
constexpr CTextProbe backend_aot_probes[]{
    {"backend-aot","/BackendAOTProbe.HC","","Backend AOT compile ","Backend AOT load ",
     "Backend AOT compile 0\nBackend updates FFF\nBackend probe 7FFFFFF\nBackend AOT load 1\n",{},true},
    {"intrinsic-aot","/IntrinsicAOTProbe.HC","","Intrinsic AOT compile ","Intrinsic AOT load ",
     "Intrinsic AOT compile 0\nIntrinsic FFF 4433221122 DONE\nIntrinsic AOT load 1\n",{},true},
    {"pairs-aot","/OperandPairAOTProbe.HC","","Pairs compile ","Pairs load ",
     "Pairs compile 0\nPairs 7F nested 3 7 DONE\nPairs load 1\n",{},true},
    {"folded-aot","/FoldedPairAOTProbe.HC","","Folded compile ","Folded load ",
     "Folded compile 0\nFolded pairs FFFF DONE\nFolded load 1\n",{},true},
    {"delta-aot","/DeltaFlagAOTProbe.HC","","Delta compile ","Delta load ",
     "Delta compile 0\nDelta flags 7FF DONE\nDelta load 1\n",{},true},
    {"bit-args-aot","/BitArgumentAOTProbe.HC","","Bit args compile ","Bit args load ",
     "Bit args compile 0\nBit arguments 3FF nested 3 DONE\nBit args load 1\n",{},true},
    {"unary-aot","/UnaryInputAOTProbe.HC","","Unary compile ","Unary load ",
     "Unary compile 0\nUnary inputs 7F DONE\nUnary load 1\n",{},true},
    {"literal-aot","/LiteralIntrinsicAOTProbe.HC","","Literal compile ","Literal load ",
     "Literal compile 0\nLiteral intrinsics FFF DONE\nLiteral load 1\n",{},true},
    {"float-stack-aot","/FloatStackAOTProbe.HC","","Slots compile ","Slots load ",
     "Slots compile 0\nFloat slots 1FFFF DONE\nSlots load 1\n",{},true},
    {"logical-aot","/LogicalValueAOTProbe.HC","","Logical compile ","Logical load ",
     "Logical compile 0\nLogical values 1FF DONE\nLogical load 1\n",{},true},
    {"compare-aot","/CompareValueAOTProbe.HC","","Compare compile ","Compare load ",
     "Compare compile 0\nCompare values 1FF DONE\nCompare load 1\n",{},true},
    {"divide-values-aot","/DivideValueAOTProbe.HC","","Divide compile ","Divide load ",
     "Divide compile 0\nDivide values FF DONE\nDivide load 1\n",{},true},
    {"pointer-store-aot","/PointerStoreAOTProbe.HC","","Pointer compile ","Pointer load ",
     "Pointer compile 0\nPointer stores 7FFF DONE\nExpression stores 7FFF DONE\n"
     "Redirect stores 1FFF DONE\nPost stores FF DONE\nPointer load 1\n",{},true},
    {"float-convert-aot","/FloatConvertAOTProbe.HC","","FP AOT compile ","FP AOT load ",
     "FP AOT compile 0\nFP exact 1 1 1 1 1\nFP bias 0 0 1 1 0\nFP implicit 0 0\n"
     "FP sub 1 1 DONE\nFP AOT load 1\n",{},true},
    {"float-pool-aot","/FloatPoolAOTProbe.HC","","FP pool AOT compile ","FP pool AOT load ",
     "FP pool AOT compile 0\nFP pool string\nFP pool 1 1 1 1 DONE\nFP pool AOT load 1\n",{},true},
    {"float-fold-aot","/FloatFoldAOTProbe.HC","","FP fold AOT compile ","FP fold AOT load ",
     "FP fold AOT compile 0\nFP fold 0 7FF\nFP fold 1 7FF\n"
     "FP fold mul 7FF0000000000023 7FF8000000000023 7FF8000000000023\n"
     "FP fold convert 1 2\nFP fold branch 1 1\nFP fold memory 1 1 1 3FD45F306DC9C883\n"
     "FP fold call 1 3FEFFFFFFFFFFFFF DONE\nFP fold AOT load 1\n",{},true},
    {"float-promote-aot","/FloatPromoteAOTProbe.HC","","FP promote AOT compile ","FP promote AOT load ",
     "FP promote AOT compile 0\nFP promote contexts 7F\nFP promote producers FF\n"
     "FP promote consumers FF\nFP promote addresses 7F DONE\n"
     "FP promote AOT load 1\n",{},true},
    div_fault_aot_probe};

constexpr CTextProbe adam_math_probes[]{
    {"adam-math","/AdamMathProbe.HC","","Adam math ","Adam math ",
     "Adam math 1FFF\n",{},true},
    {"math-entry","/MathEntryProbe.HC","","Math entries ","DONE",
     "Math entries FF DONE\n",{},true}};
constexpr CTextProbe adam_math_aot_probes[]{
    {"adam-math-aot","/AdamMathAOTProbe.HC","","Adam math AOT compile ","Adam math AOT load ",
     "Adam math AOT compile 0\nAdam math 1FFF\nAdam math AOT load 1\n",{},true}};

constexpr std::string_view adam_mem_exceptions[]{"OutMem", "OutMem", "OutMem", "OutMem"};
constexpr CTextProbe adam_mem_probes[]{
    {"adam-mem","/AdamMemProbe.HC","","Adam memory ","Adam memory ",
     "Adam memory 1FFF\n",adam_mem_exceptions,true},
    {"heap-entry","/HeapEntryProbe.HC","","Heap entries ","DONE",
     "Heap entries 3F DONE\n",{},true}};
constexpr CTextProbe adam_mem_aot_probes[]{
    {"adam-mem-aot","/AdamMemAOTProbe.HC","","Adam memory AOT compile ","Adam memory AOT load ",
     "Adam memory AOT compile 0\nTask can't HeapRep on self.\nTask can't HeapRep on self.\nAdam memory 1FFF\nAdam memory AOT load 1\n",adam_mem_exceptions,true}};

constexpr CTextProbe adam_task_probes[]{
    {"adam-task","/AdamTaskProbe.HC","","Adam tasks ","Adam tasks ",
     "Adam tasks FF\n",{},true}};
constexpr CTextProbe adam_task_aot_probes[]{
    {"adam-task-aot","/AdamTaskAOTProbe.HC","","Adam tasks AOT compile ","Adam tasks AOT load ",
     "Adam tasks AOT compile 0\nAdam tasks FF\nAdam tasks AOT load 1\n",{},true}};

constexpr CTextProbe endian_probes[]{
    {"endian", "/EndianProbe.HC", "", "Endian ", " DONE", "Endian F DONE\n", {}, true}};

constexpr CTextProbe gr_math_default_probes[]{
    {"gr-math-defaults","/GrMathDefaultProbe.HC","","GrMath defaults "," DONE",
     "GrMath defaults 80 401921FB60000000 401921FB54442D18 DONE\n",{},true},
    {"gr-math-aot","/GrMathAOTProbe.HC","","GrMath module "," DONE",
     "GrMath module 1 DONE\n",{},true,nullptr,true}};

constexpr CTextProbe gr_text_composition_probes[]{
    {"gr-text-composition","/GrTextCompositionProbe.HC","","Gr text composition ","Gr tile callbacks ",
     "Gr text composition 1F DONE\nGr tile callbacks F DONE\n",{},true},
    {"gr-layout","/GrLayoutProbe.HC","","Layout text "," DONE",
     "Layout text 4F601E2BD9098385 E28A2741A13B68F5\n"
     "Layout pan 1DEBE63AD54F378E 206EF33A5E523F\n"
     "Layout zoom 3AD174853FD39018 3B18B04AD5378731\n"
     "Layout map 8E489928DF5AEDE1 DB451EFCEBF54876 DONE\n",{},true}};

constexpr std::string_view completion_exceptions[]{"StrPrint","StrPrint"};
constexpr CTextProbe adam_startup_probes[]{
    {"adam-source-records","/AdamSourceRecords.HC","","Adam records "," DONE",
     "Adam records 1 344 11 1 DONE\n",{},true},
    {"adam-startup","/AdamStartupProbe.HC","","Adam startup ","Adam startup ",
     "Adam startup 3FF\n",{},true},
    {"adam-task-startup","/AdamTaskStartProbe.HC","","Adam task startup ",
     "Adam task startup ","Adam task startup 7F\n",{},true},
    {"adam-windows","/AdamWindowProbe.HC","","Adam windows "," DONE",
     "Adam windows 1F F F DONE\n",{},true},
    {"control-handlers","/ControlHandlersProbe.HC","","Control handlers "," DONE",
     "Control handlers FFF B755A0C63FA3274F DONE\n",{},true},
    {"derived-controls","/DerivedControlProbe.HC","","Derived controls "," DONE",
     "Derived controls FF F DONE\n",{},true},
    {"adam-autocomplete","/AdamAutoCompleteProbe.HC","","Adam autocomplete "," DONE",
     "Adam autocomplete 3F DONE\n",{},true},
    {"ac-completion","/ACCompletionProbe.HC","","Completion inputs "," DONE",
     "Completion inputs FF DONE\n",completion_exceptions,true},
    {"adam-doc-hex","/AdamDocHexProbe.HC","","Adam hex "," DONE",
     "Adam hex 7F 3 3 3 DONE\n",{},true},
    {"adam-ed-sprite","/AdamEdSpriteProbe.HC","","Adam sprite "," DONE",
     "Adam sprite 3 DONE\n",{},true},
    {"adam-training","/AdamTrainingProbe.HC","","Adam training "," DONE",
     "Adam training 1 1 1 DONE\n",{},true},
    {"adam-ode","/AdamODEStartupProbe.HC","","Adam ODE "," DONE",
     "Adam ODE 1 1 1 DONE\n",{},true},
    {"adam-graphics","/AdamGraphicsStartupProbe.HC","","Adam graphics "," DONE",
     "Adam graphics 1 1 1 1 1 DONE\n",{},true},
    {"adam-graphics-aot","/AdamGraphicsAOTProbe.HC","","Adam graphics module "," DONE",
     "Adam graphics module 1 DONE\n",{},true,nullptr,true},
    {"adam-text-base","/AdamTextBaseProbe.HC","","Adam text base "," DONE",
     "Adam text base 7F DONE\n",{},true},
    {"adam-gr-asm","/AdamGrAsmProbe.HC","","Adam graphics assembly "," DONE",
     "Adam graphics assembly 3F DONE\n",{},true},
    {"adam-palette","/AdamPaletteProbe.HC","","Adam palette "," DONE",
     "Adam palette 3F DONE\n",{},true},
    {"adam-palette-aot","/AdamPaletteAOTProbe.HC","","Adam palette module "," DONE",
     "Adam palette module 1 DONE\n",{},true,nullptr,true},
    {"adam-dc","/AdamDCProbe.HC","","Adam device context "," DONE",
     "Adam device context 3F DONE\n",{},true},
    {"adam-dc-aot","/AdamDCAOTProbe.HC","","Adam device context module "," DONE",
     "Adam device context module 1 DONE\n",{},true,nullptr,true},
    {"adam-gr-init","/AdamGrInitProbe.HC","","Adam graphics init "," DONE",
     "Adam graphics init 3F DONE\n",{},true},
    gr_math_default_probes[0],
    gr_math_default_probes[1],
    {"gr-screen-blot","/GrScrnBlotProbe.HC","","GrScrn blot "," DONE",
     "GrScrn blot 7 DONE\n",{},true},
    gr_text_composition_probes[0],
    gr_text_composition_probes[1],
    {"gr-screen-aot","/GrScreenAOTProbe.HC","","GrScreen module "," DONE",
     "GrScreen module 1 DONE\n",{},true,nullptr,true}};

constexpr CTextProbe doc_tree_probes[]{
    {"doc-tree","/DocTreeProbe.HC","","Tree disk ","Doc tree ",
     "Tree disk 0 1 61 1 73\nDoc tree 3FF\n",{},true}};
constexpr CTextProbe doc_tree_aot_probes[]{
    {"doc-tree-aot","/DocTreeAOTProbe.HC","","Tree disk ","Tree AOT done",
     "Tree disk 0 1 61 1 73\nDoc tree 3FF\nTree AOT done\n",{},true}};

constexpr CTextProbe registry_probes[]{
    {"registry","/RegistryProbe.HC","","High Score:","Registry probe ",
     "High Score:1.23000\nVal:1234\nRegistry reload 3FF DONE\nRegistry probe 7F flags 123\n",{},true}};
constexpr CTextProbe registry_reference_probes[]{
    {"registry","/RegistryProbe.HC","","High Score:","Registry probe ",
     "High Score:1.23000\nVal:1234\nRegistry reload 3FF DONE\nRegistry probe 7F flags 0\n",{},true}};

constexpr CTextProbe once_probes[]{
    {"once", "/OnceProbe.HC", "", "Once probe ", "Once probe ",
     "Once probe FF\n", {}, true}};

constexpr CTextProbe popup_probes[]{
    {"popup-menus", "/PopupProbe.HC", "", "Popup probe ", "Popup probe ",
     "Popup probe 1FF\n", {}, true},
    {"popup-ranges", "/PopUpRangeProbe.HC", "", "Range probe ", "Range probe ",
     "Range probe 3F 3FF4000000000000 3FF0000000000000 3FFFFFFFFFFFFFFF DONE\n", {}, true}};

constexpr CTextProbe ins_reg_probes[]{
    {"ins-reg", "/InsRegProbe.HC", "", "InsReg probe ", "InsReg probe ",
     "InsReg probe 7F\n", {}, true}};
constexpr CTextProbe startup_exec_probes[]{
    {"startup-exec", "/StartupExecProbe.HC", "", "Startup exec ", "Startup exec ",
     "Startup exec 3F input F\n", {}, true}};

constexpr CTextProbe dev_info_probes[]{
    {"dev-info", "/DevInfoProbe.HC", "", "Device reports ", "Device reports ",
     "Device reports 3FF\n", {}, true}};

constexpr CTextProbe dev_info_source_probes[]{
    {"dev-info-source", "/DevInfoSource.HC", "", "Compiled reports ", "Device reports ",
     "Compiled reports 1\nDevice reports 3FF\n", {}, true}};

constexpr CTextProbe pci_bios_probes[]{
    {"pci-bios","/PCIBIOSProbe.HC","","PCI BIOS ","DONE",
     "PCI BIOS 3FF DONE\n",{},true},
    {"pci-bios-aot","/PCIBIOSBuild.HC","","PCI compile ","DONE",
     "PCI compile 0\nPCI BIOS 3FF DONE\n",{},true,nullptr,true}};

constexpr CTextProbe cpu_rep_probes[]{
    {"cpu-rep", "/CPURepProbe.HC", "", "CPU reports ", "CPU reports ",
     "CPU reports 1FF\n", {}, true},
    {"profiler", "/ProfilerProbe.HC", "", "Profiler checks ", "DONE",
     "Profiler checks 1FF DONE\n", {}, true},
    {"profiler-report", "/ProfilerReportProbe.HC", "", "Profile totals ", "DONE",
     "Profile totals FF DONE\n", {}, true}};

constexpr CTextProbe uasm_order_probe{
    "uasm-order", "/UAsmOrderProbe.HC", "", "ORDER 00 ", "UAsm order done",
    "ORDER 00 1 [XCHG|U32 EAX,U32 EAX]\n"
    "ORDER 01 1 [XCHG|U16 AX,U16 AX]\n"
    "ORDER 02 1 [XCHG|U32 EAX,U32 EAX]\n"
    "ORDER 03 2 [XCHG|U16 AX,U16 AX]\n"
    "ORDER 04 2 [XCHG|U16 AX,U16 AX]\n"
    "ORDER 05 2 [XCHG|U64 RAX,U64 RAX]\n"
    "ORDER 06 2 [XCHG|U32 R8u32,U32 EAX]\n"
    "ORDER 07 2 [XCHG|U64 R8,U64 RAX]\n"
    "ORDER 08 1 [XCHG|U32 ECX,U32 EAX]\n"
    "ORDER 09 2 [XCHG|U16 AX,U16 CX]\n"
    "ORDER 0A 2 [XCHG|U64 RCX,U64 RAX]\n"
    "ORDER 0B 2 [XCHG|U64 R9,U64 RAX]\n"
    "ORDER 0C 2 [XCHG|U64 R15,U64 RAX]\n"
    "ORDER 0D 1 [CWDE]\n"
    "ORDER 0E 2 [CBW]\n"
    "ORDER 0F 2 [CDQE]\n"
    "ORDER 10 1 [CDQ]\n"
    "ORDER 11 2 [CWD]\n"
    "ORDER 12 2 [CQO]\n"
    "ORDER 13 1 [FWAIT]\n"
    "ORDER 14 2 [FCHS]\n"
    "ORDER 15 2 [PAUSE]\n"
    "ORDER 16 2 [PAUSE]\n"
    "ORDER 17 2 [SHL1|U32 EAX]\n"
    "ORDER 18 3 [MOV|U64 RAX,U64 RBX]\n"
    "ORDER 19 1 [RET]\n"
    "ORDER 1A 2 [BSWAP|U64 ]\n"
    "ORDER 1B 4 [MOV|U16 AX,U16 1234]\n"
    "ORDER 1C 10 [MOV|U64 RAX,I64 0000000012345678]\n"
    "ORDER 1D 2 [REP_MOVSB]\n"
    "ORDER 1E 3 [REP_MOVSB]\n"
    "ORDER 1F 3 [XCHG|U32 EAX,U32 EAX]\n"
    "ORDER 20 3 [XCHG|U16 AX,U16 AX]\n"
    "ORDER 21 3 [MOV|U32 EAX,U32 [AX]]\n"
    "UAsm order done\n", {}, true};

constexpr CTextProbe uasm_listing_probe{
    "uasm-listing", "/UAsmListingProbe.HC", "", "UAsm listing ", "UAsm listing ",
    "UAsm listing 7F\n", {}, true};

constexpr CTextProbe uasm_operand_probe{
    "uasm-operand", "/UAsmOperandProbe.HC", "", "OPERAND 00 ", "UAsm operands done",
    "OPERAND 00 2 [FLD|ST3]\n"
    "OPERAND 01 2 [FSTP|ST3]\n"
    "OPERAND 02 2 [FADD|ST0,ST5]\n"
    "OPERAND 03 2 [FADDP|ST3,ST0]\n"
    "OPERAND 04 2 [FXCH|ST3]\n"
    "OPERAND 05 2 [FSUBRP,ST0]\n"
    "OPERAND 06 5 [MOV|U64 RAX,U64 FS:GS:[RAX]]\n"
    "OPERAND 07 12 [MOV|U64 RAX,U64 FS:FS:FS:FS:FS:FS:FS:FS:[RAX]]\n"
    "OPERAND 08 5 [MOV|U64 RAX,U64 FS:GS:RCX]\n"
    "OPERAND 09 6 [MOV|U16 AX,U16 [12345678]]\n"
    "OPERAND 0A 5 [MOV|U32 EAX,U32 [12345678]]\n"
    "OPERAND 0B 6 [MOV|U16 [12345678],U16 AX]\n"
    "OPERAND 0C 3 [MOV|U16 AX,U16 [1234]]\n"
    "OPERAND 0D 6 [MOV|U32 GS:[12345678],U32 EAX]\n"
    "OPERAND 0E 4 [MOV|U32 [1234],U32 EAX]\n"
    "OPERAND 0F 2 [INT|U8 00 Divide Error]\n"
    "OPERAND 10 2 [INT|U8 03 Breakpoint]\n"
    "OPERAND 11 2 [INT|U8 0E Page Fault]\n"
    "OPERAND 12 2 [INT|U8 80]\n"
    "OPERAND 13 2 [INT|U8 FF]\n"
    "OPERAND 14 1 [INT3]\n"
    "OPERAND 15 2 [MOV|U16 AX]\n"
    "OPERAND 16 2 [MOV|DS,U16 [RAX]]\n"
    "OPERAND 17 4 [JO|I16 rel 192]\n"
    "OPERAND 18 4 [JO|I16 rel 192]\n"
    "OPERAND 19 5 [JO|I16 rel 192]\n"
    "OPERAND 1A 2 [JMP|U16 [RAX]]\n"
    "OPERAND 1B 3 [RET1|I16 0020]\n"
    "OPERAND 1C 2 [FABS]\n"
    "OPERAND 1D 2 [FSTSW]\n"
    "OPERAND 1E 4 [ENTER|I16 0010]\n"
    "OPERAND 1F 4 [ENTER|I16 0010]\n"
    "OPERAND 20 2 [INS|U8 AL,U16 CXDX]\n"
    "OPERAND 21 2 [INS|U8 [RAX],U16 AXDX]\n"
    "OPERAND 22 2 [INS|U8 AL,U16 DIDX]\n"
    "UAsm operands done\n", {}, true};

constexpr CTextProbe uasm_funrep_probes[]{
    {"uasm-funrep", "/FunRepProbe.HC", "", "Function report ", "Function report ",
     "Function report 3F\n", {}, true},
    {"register-image", "/RegVarImgProbe.HC", "", "Register image ", "DONE",
     "Register image 3F DONE\n", {}, true}};

constexpr CTextProbe asm_directive_probe{
    "asm-directives", "/AsmDirectiveProbe.HC", "", "Asm directives ", "DONE",
    "Asm directives FF DONE\n", {}, true};

constexpr CTextProbe asm_float_probe{
    "asm-float", "/AsmFloatProbe.HC", "", "Asm float ", "DONE",
    "Asm float 1F DONE\n", {}, true};

constexpr CTextProbe asm_call_probe{
    "asm-calls", "/AsmCallProbe.HC", "", "Asm calls ", "DONE",
    "Asm calls F frames F F DONE\n", {}, true};

constexpr CTextProbe rip_address_probe{
    "rip-address", "/RipAddressProbe.HC", "", "RIP address ", "DONE",
    "RIP address 7 DONE\n", {}, true};

constexpr CTextProbe uasm_rows_probe{
    "uasm-rows","/UAsmRowsProbe.HC","","Ui rows ","DONE",
    "Ui rows 5EC903AED923774A 2354DA2A9765CCA4\n"
    "Ui wide 19DD37E5F56DAEF5 E4BE20D00CB36A97\n"
    "Ui live FD6 DONE\n",{},true};

constexpr CTextProbe uasm_probes[]{
    {"uasm","/UAsmProbe.HC","","UAsm integer expressions ","UAsm probe ",
     "UAsm integer expressions 1F\nUAsm probe FFF\n",{},true},
    {"compiler-tables","/CompilerTablesProbe.HC","","Compiler tables ","DONE",
     "Compiler tables FF DONE\n",{},true},
    {"uasm-search","/UAsmSearchProbe.HC","","Search order ","DONE",
     "Search order D3B3CB465CF7516D 2B780EBD8218A341\n"
     "Search narrow C7071B713B75114E 21F4391C6D0AC5F9\n"
     "Search wide 5ECF8C2A69EE7591 D8ED4AF1C0CF3760\n"
     "Search reload 7F DONE\n",{},true},
    {"uasm-masks","/UAsmMaskProbe.HC","","UAsm masks ","DONE",
     "UAsm masks 3F DONE\n",{},true},
    {"uasm-modes","/UAsmModesProbe.HC","","UAsm modes ","DONE",
     "UAsm modes FF DONE\n",{},true},
    uasm_rows_probe,
    {"uasm-native","/UAsmNativeProbe.HC","","UAsm native ","UAsm native ",
     "UAsm native 3F\n",{},true},
    {"asm-data-list","/AsmDataListProbe.HC","","Asm data list ","DONE",
     "Asm data list 3F DONE\n",{},true},
    {"asm-member-offset","/AsmMemberOffsetProbe.HC","","Asm member offsets ","DONE",
     "Asm member offsets 7F DONE\n",{},true},
    uasm_order_probe,uasm_listing_probe,uasm_operand_probe,
    uasm_funrep_probes[0],uasm_funrep_probes[1]};
constexpr CTextProbe uasm_aot_probes[]{
    {"compiler-tables-aot","/CompilerTablesAOT.HC","","Tables compile ","Tables load ",
     "Tables compile 0\nCompiler tables FF DONE\nTables load 1\n",{},true},
    {"uasm-aot","/UAsmAOTProbe.HC","","UAsm AOT compile ","RIP address AOT load ",
     "UAsm AOT compile 0\nUAsm integer expressions 1F\nUAsm probe FFF\nUAsm AOT load 1\n"
     "Asm data AOT compile 0\nAsm data list 3F DONE\nAsm data AOT load 1\n"
     "Asm members AOT compile 0\nAsm member offsets 7F DONE\nAsm members AOT load 1\n"
     "Asm directives AOT compile 0\nAsm directives FF DONE\nAsm directives AOT load 1\n"
     "Asm16 absolute AOT compile 0\nAsm16 absolute 7 DONE\n"
     "Asm forward AOT compile 0\nAsm forward 1F DONE\n"
     "Asm float AOT compile 0\nAsm float 1F DONE\nAsm float AOT load 1\n"
     "Asm calls AOT compile 0\nAsm calls F frames F F DONE\nAsm calls AOT load 1\n"
     "RIP address AOT compile 0\nRIP address 7 DONE\nRIP address AOT load 1\n",{},true}};

constexpr std::string_view link_check_exceptions[]{"BadLink"};
constexpr std::string_view file_find_exceptions[]{"FUF"};
constexpr std::string_view touch_exceptions[]{"ScanFlag"};
constexpr CTextProbe tree_error_probe{
    "tree-errors", "/TreeErrorProbe.HC", "", "Tree errors ", "DONE",
    "Tree errors F DONE\n", {}, true};
constexpr std::string_view link_heap_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr CTextProbe storage_services_probes[]{
    {"drive-services", "/DriveServicesProbe.HC", "", "Drive services ",
     "Drive services ", "Drive services 7FF\n", {}, true},
    {"path-names", "/PathNamesProbe.HC", "", "Path names ",
     "Path names ", "Path names 1FFF\n", {}, true},
    {"directory-services", "/DirectoryServicesProbe.HC", "", "Directory services ",
     "Directory services ", "Directory services FFF\n", {}, true},
    {"file-utilities", "/FileUtilitiesProbe.HC", "", "File utilities ",
     "File utilities done", "File utilities 1FF\nFile utilities done\n", {}, true},
    {"file-reports", "/FileReportsProbe.HC", "", "File reports ",
     "File reports done", "File reports 3FF 5 3 2\nFile reports done\n", {}, true},
    {"archive-stream", "/ArchiveStreamProbe.HC", "", "Archive layout ",
     "Archive stream done", "Archive layout 98456 16 152 65688 11 8\n"
     "Archive stream 2 14418 574AC5CB 3FF\n"
     "Archive stream 3 16158 2A90155A 3FF\n"
     "Archive stream done\n", {}, true},
    {"link-check", "/LinkChkProbe.HC", "", "Link check ", "Link check done",
     "Link check 7F 3 0 0\nLink check done\n", link_check_exceptions, true},
    {"link-heap","/LinkHeapProbe.HC","","Link heap ","DONE",
     "Link heap FFF DONE\n",link_heap_exceptions,true},
    {"ed-lite", "/EdLiteProbe.HC", "", "EdLite checks ", "EdLite checks ",
     "EdLite checks 3F\n", {}, true},
    {"to-doldoc", "/ToDolDocProbe.HC", "", "ToDolDoc checks ", "ToDolDoc checks ",
     "ToDolDoc checks 3F\n", {}, true},
    {"doc-conversion-aot", "/DocConversionAOTProbe.HC", "", "Doc conversion compile ",
     "Doc conversion load ",
     "Doc conversion compile 0\nDTX done FF\nDoc conversion load 1\n",
     {}, true, nullptr, true},
    {"ode", "/ODEProbe.HC", "", "ODE checks ", "ODE checks ",
     "ODE checks 1FFF\n", {}, true},
    {"file-find", "/FindProbe.HC", "", "File find checks ", "File find checks ",
     "File find checks 7F\n", file_find_exceptions, true},
    {"doc-utils", "/DocUtilsProbe.HC", "", "Doc utilities ", "Doc utilities ",
     "Doc utilities 7F\n", {}, true},
    {"str-utils", "/StrUtilsProbe.HC", "", "String utilities ", "String utilities ",
     "String utilities 7F\n", {}, true},
    {"touch", "/TouchProbe.HC", "", "B:/TouchProbe/A.TXT", "DONE",
     "B:/TouchProbe/A.TXT                              +R+H+C\nTouch checks FF DONE\n", touch_exceptions, true},
    {"scale-indent-allocation", "/ScaleIndentAllocationProbe.HC", "",
     "ScaleIndent allocation ", "ScaleIndent allocation ",
     "ScaleIndent allocation 1\n", {}, true, nullptr, true},
    tree_error_probe};

constexpr std::string_view cluster_lock_exceptions[]{"Drv","Drv","Drv"};
constexpr std::string_view cluster_protect_exceptions[]{"BlkDev","BlkDev","BlkDev","Drv"};
constexpr std::string_view stream_protect_exceptions[]{"BlkDev","BlkDev"};
constexpr std::string_view stream_cluster_exceptions[]{"BlkDev"};
constexpr std::string_view file_close_exceptions[]{"Drv","File","BlkDev"};
constexpr std::string_view dir_write_exceptions[]{"BlkDev","BlkDev","BlkDev"};
constexpr std::string_view drive_slot_exceptions[]{"BlkDev"};
constexpr std::string_view path_format_exceptions[]{
    "Drv","Drv","Drv","StrPrint","StrPrint","StrPrint","FUF",
    "StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint"};
constexpr std::string_view adsk_tree_exceptions[]{
    "Drv","Drv","Drv","StrPrint","StrPrint","Drv","Drv","Drv","Drv",
    "Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv"};
constexpr std::string_view check_drive_exceptions[]{
    "Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv"};
constexpr std::string_view partition_exceptions[]{"Drv","Drv","StrPrint","StrPrint"};
constexpr std::string_view copy_failure_exceptions[]{"File","BlkDev"};
constexpr std::string_view fat_read_recovery_exceptions[]{"Drv","Drv","Drv","Drv","Drv"};
constexpr CTextProbe cluster_entry_probes[]{
    {"partition-decl", "/PartitionDeclProbe.HC", "", "Partition declarations ",
     "DONE", "Partition declarations 1FFF DONE\n", partition_exceptions, true},
    {"disk-decl", "/DskChkDeclProbe.HC", "", "Disk declarations ",
     "DONE", "Disk declarations 7FFF 3FF DONE\n", check_drive_exceptions, true},
    {"adsk-decl", "/ADskDeclProbe.HC", "", "Adam declarations ",
     "DONE", "Adam declarations 3FFFFFFF DONE\n", {}, true},
    {"adsk-tree", "/ADskTreeProbe.HC", "", "Adam tree ",
     "DONE", "Adam tree 3FFFFF 7FF DONE\n", adsk_tree_exceptions, true},
    {"path-format", "/PathFormatProbe.HC", "", "Path format ",
     "DONE", "Path format 3FFFFFF DONE\n", path_format_exceptions, true},
    {"path-decl", "/PathDeclProbe.HC", "", "Path declarations ",
     "DONE", "Path declarations 1FFFFFFF DONE\n", {}, true},
    {"drive-slot", "/DriveSlotProbe.HC", "", "Drive slot ",
     "DONE", "Drive slot FFF DONE\n", drive_slot_exceptions, true},
    {"low-level", "/LowLevelProbe.HC", "", "Low level ",
     "DONE", "Low level 3FFFFFFFFF 7FF DONE\n", {}, true},
    {"dir-write", "/DirWriteProbe.HC", "", "Directory write ",
     "DONE", "Directory write 1FFFF DONE\n", dir_write_exceptions, true},
    {"file-close", "/FileCloseProbe.HC", "", "File close ",
     "DONE", "File close FFFF DONE\n", file_close_exceptions, true},
    {"copy-failure", "/CopyFailureProbe.HC", "", "Copy failure ",
     "DONE", "Copy failure 1FF DONE\n", copy_failure_exceptions, true, nullptr, true},
    {"fat-read-recovery", "/FatReadRecoveryProbe.HC", "", "FAT read recovery ",
     "DONE", "FAT read recovery FFF DONE\n", fat_read_recovery_exceptions, true, nullptr, true},
    {"cluster-entry", "/ClusterEntryProbe.HC", "", "Cluster entry ",
     "Cluster entry ", "Cluster entry FFF\n", {}, true},
    {"cluster-protect", "/ClusterProtectProbe.HC", "", "Cluster protection ",
     "DONE", "Cluster protection 3F DONE\n", cluster_protect_exceptions, true},
    {"stream-protect", "/StreamProtectProbe.HC", "", "Stream protection ",
     "DONE", "Stream protection 3F DONE\n", stream_protect_exceptions, true},
    {"stream-cluster", "/StreamClusterProbe.HC", "", "Stream cluster ",
     "DONE", "Stream cluster FF DONE\n", stream_cluster_exceptions, true},
    {"cluster-lock", "/ClusterLockProbe.HC", "", "Cluster lock ",
     "Cluster lock ", "Cluster lock 7\n", cluster_lock_exceptions, true}};

constexpr std::string_view bmp_write_exceptions[]{"BlkDev","BlkDev","BlkDev"};
constexpr std::string_view media_exceptions[]{"ScanFlag","ScanFlag","FUF"};
constexpr std::string_view photo_exceptions[]{"ScanFlag"};
constexpr CTextProbe file_bmp_probes[]{
    {"bmp", "/FileBMPProbe.HC", "", "BMP bytes ", "DONE",
     "BMP bytes 6CB671F2 BA18A194 B90246C7\nBMP checks 3FFFF DONE\n",
     bmp_write_exceptions,true},
    {"media-defaults","/MediaDefaults.HC","","Invalid BMP File","DONE",
     "Invalid BMP File\nMedia defaults 1F DONE\n",media_exceptions,true},
    {"photo-defaults","/PhotoDefaults.HC","","Photo defaults ","DONE",
     "Photo defaults 3 DONE\n",photo_exceptions,true,nullptr,true}};

constexpr CTextProbe doc_callbacks_probes[]{
    {"widget-records", "/WidgetRecords.HC", "", "Widget records ", "DONE",
     "Widget records 28 DONE\n", {}, true},
    {"doc-answer", "/DocAnswerProbe.HC", "", "Doc answer ", "DONE",
     "Doc answer 1F titles 3F editor 7 DONE\n", {}, true},
    {"doc-link-types", "/DocLinkTypesProbe.HC", "", "Doc link types ", "DONE",
     "Doc link types 3F DONE\n", {}, true},
    {"doc-wrap-runs", "/DocWrapRunsProbe.HC", "", "Doc wrap runs ", "DONE",
     "Doc wrap runs F DONE\n", {}, true},
    {"doc-prune", "/DocPruneProbe.HC", "", "Doc prune ", "DONE",
     "Doc prune 7F DONE\n", {}, true},
    {"doc-callbacks", "/DocCallbacksProbe.HC", "", "Document callbacks ", "DONE",
     "Document callbacks 3FFF DONE\n", {}, true},
    {"doc-form-cursor", "/DocFormCursorProbe.HC", "", "Form cursor ", "DONE",
     "Form cursor 7FF DONE\n", {}, true},
    {"doc-form-tags", "/DocFormTagProbe.HC", "", "Form tags ", "DONE",
     "Form tags 7FF DONE\n", {}, true},
    {"doc-plain-calls", "/DocPlainCallProbe.HC", "", "Plain calls ", "DONE",
     "Plain calls 3FF DONE\n", {}, true},
    {"doc-new-entry", "/DocNewEntryProbe.HC", "", "New entries ", "DONE",
     "New entries FFFF DONE\n", {}, true},
    {"doc-insert", "/DocInsertProbe.HC", "", "Doc insert ", "DONE",
     "Doc insert F DONE\n", {}, true},
    {"doc-scan-codes", "/DocScanCodeProbe.HC", "", "Scan codes ", "DONE",
     "Scan codes 1F DONE\n", {}, true},
    {"doc-layout", "/DocLayoutProbe.HC", "", "Doc layout ", "DONE",
     "Doc layout 7F DONE\n", {}, true},
    {"doc-tag-length", "/DocTagLengthProbe.HC", "", "Doc tag length ", "DONE",
     "Doc tag length 264 DONE\n", {}, true},
    {"doc-column-refresh", "/DocColumnRefreshProbe.HC", "", "Doc column refresh ",
     "DONE", "Doc column refresh 1FF DONE\n", {}, true},
    {"doc-tag-settings", "/DocTagSettingsProbe.HC", "", "Doc tag settings ",
     "DONE", "Doc tag settings FF DONE\n", {}, true},
    {"doc-refresh-wait", "/DocRefreshWaitProbe.HC", "", "Doc refresh wait ",
     "DONE", "Doc refresh wait FF DONE\n", {}, true},
    {"doc-ordinary-layout", "/DocOrdinaryLayoutProbe.HC", "", "Doc ordinary layout ",
     "DONE", "Doc ordinary layout F DONE\n", {}, true},
    {"doc-page-rollover", "/DocPageRolloverProbe.HC", "", "Doc page rollover ",
     "DONE", "Doc page rollover F DONE\n", {}, true},
    {"doc-offscreen-refresh", "/DocOffscreenRefreshProbe.HC", "", "Doc offscreen refresh ",
     "DONE", "Doc offscreen refresh F DONE\n", {}, true},
    {"doc-full-screen", "/DocFullScreenRefreshProbe.HC", "", "Doc full screen ",
     "DONE", "Doc full screen F DONE\n", {}, true},
    {"doc-style-flags", "/DocStyleFlagsProbe.HC", "", "Doc style flags ",
     "DONE", "Doc style flags F DONE\n", {}, true},
    {"doc-page-relative", "/DocPageRelativeProbe.HC", "", "Doc page relative ",
     "DONE", "Doc page relative F DONE\n", {}, true},
    {"doc-link-calls", "/DocLinkCallProbe.HC", "", "Doc link calls ",
     "DONE", "Doc link calls 7 DONE\n", {}, true},
    {"doc-file-lines", "/DocFileLinesProbe.HC", "", "Doc file lines ", "DONE",
     "Doc file lines 3FFF DONE\n", {}, true},
    {"doc-code-lex", "/DocCodeLexProbe.HC", "", "Doc code lex ", "DONE",
     "Doc code lex 3FF DONE\n", {}, true},
    {"doc-compiler-queue", "/DocCompilerQueueProbe.HC", "", "Doc compiler queue ",
     "DONE", "Doc compiler queue 1FF DONE\n", {}, true},
    {"doc-defines", "/DocDefinesProbe.HC", "", "Doc defines ", "DONE",
     "Doc defines FF DONE\n", {}, true}};

constexpr CTextProbe lex_expression_probe{
    "lex-expression", "/LexExpressionProbe.HC", "", "Lex expression ",
    "DONE", "Lex expression FF DONE\n", {}, true};
constexpr CTextProbe source_directives_probe{
    "source-directives", "/SourceDirectivesProbe.HC", "", "Source directives ",
    "DONE", "Source directives FF DONE\n", {}, true};
constexpr CTextProbe lex_save_points_probe{
    "lex-save-points", "/LexSavePointProbe.HC", "", "Lex save points ",
    "DONE", "Lex save points FFFF DONE\n", {}, true, "B:/LexSavePointProbe.HC"};

constexpr CTextProbe fixed_array_init_probe{
    "fixed-array-init", "/FixedArrayInitProbe.HC", "", "Fixed array init ",
    "DONE", "Fixed array init 7F DONE\n", {}, true};

constexpr CTextProbe doc_callbacks_aot_probe{
    "doc-callbacks-aot", "/DocCallbacksBuild.HC", "", "Doc print compile ",
    "Document callbacks 3FFF DONE",
    "Doc print compile 0\nDoc print variants 7F DONE\n"
    "Callback compile 0\n$\nDocument callbacks 3FFF DONE\n", {}, true};

constexpr CTextProbe doc_print_probe{
    "doc-print", "/DocPrintProbe.HC", "", "Doc print variants ", "DONE",
    "Doc print variants 7F DONE\n", {}, true};

constexpr CTextProbe compiler_trace_probe{
    "compiler-trace", "/CompilerTraceProbe.HC", "", "Compiler trace ", "DONE",
    "Compiler trace 3F 3F 1 DONE\n", {}, true};

constexpr CTextProbe compiler_pass_trace_probe{
    "compiler-pass-trace", "/CompilerPassTraceProbe.HC", "", "Compiler pass trace ", "DONE",
    "Compiler pass trace 7F 7F 1 3 DONE\n", {}, true};

constexpr std::string_view task_output_exceptions[]{"LogTag","Hidden"};
constexpr std::string_view diag_output_exceptions[]{"UndefDef","Compiler"};
constexpr std::string_view job_heap_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr std::string_view spawn_heap_exceptions[]{
    "MultCore","OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr std::string_view servant_job_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr CTextProbe task_output_probes[]{
    {"servant-jobs","/ServantJobProbe.HC","","Servant jobs ","DONE",
     "Servant jobs 3FF DONE\n",servant_job_exceptions,true},
    {"spawn-heap","/SpawnHeapProbe.HC","","Spawn heap ","DONE",
     "Spawn heap 7FF DONE\n",spawn_heap_exceptions,true},
    {"input-jobs","/InputJobProbe.HC","","Input jobs ","DONE",
     "Input jobs 3F DONE\n",{},true},
    {"job-heap","/JobHeapProbe.HC","","Job heap ","DONE",
     "Job heap 7FFF DONE\n",job_heap_exceptions,true},
    {"task-output", "/TaskOutputProbe.HC", "", "Task output ", "DONE",
     "Task output 6CF DONE\n",task_output_exceptions,true},
    {"char-echo", "/CharEchoProbe.HC", "", "Character echo ", "DONE",
     "Character echo 3F 2 2 DONE\n", {}, true},
    {"diag-output", "/DiagOutputProbe.HC", "", "Diagnostic output ", "DONE",
     "Diagnostic output FFF DONE\n",diag_output_exceptions,true},
    {"keydev-list", "/KeyDevListProbe.HC", "", "Hook list ", "DONE",
     "Hook list 7FF DONE\n", {}, true},
    {"task-frames", "/TaskFrameProbe.HC", "", "Task frames ", "DONE",
     "Task frames 7F DONE\n", {}, true}};

constexpr CTextProbe task_wait_probes[]{
    {"zero-tag","/ZeroTagProbe.HC","","Zero tag ","DONE",
     "Zero tag 1FFF DONE\n",{},true},
    {"lex-throw","/LexThrowProbe.HC","","Lex throw ","DONE",
     "Lex throw 1FFF DONE\n",{},true},
    {"popup-scan","/PopupScanProbe.HC","","Popup scan ","DONE",
     "Popup scan 1FF DONE\n",{},true},
    {"job-outcome","/JobOutcomeProbe.HC","","Job outcome ","DONE",
     "Job outcome 7F DONE\n",{},true},
    {"task-wait", "/TaskWaitProbe.HC", "", "Task waits ", "DONE",
     "Task waits FF DONE\n", {}, true},
    {"key-queue", "/TaskKeyQueueProbe.HC", "", "Key queue ", "DONE",
     "Key queue 1F 0/1 DONE\n", {}, true}};
constexpr CTextProbe task_queue_smp[]{
    {"spawn-dispatch","/SpawnDispatchProbe.HC","","Spawn dispatch ","DONE",
     "Spawn dispatch FFF DONE\n",{},true},
    {"key-queue-smp", "/TaskKeyQueueProbe.HC", "", "Key queue ", "DONE",
     "Key queue 1F 1/4 DONE\n", {}, true}};

constexpr std::string_view fat_reject_exceptions[]{"BlkDev"};
constexpr std::string_view fat_reject_writes[]{"BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr CTextProbe fat_reject_probe{
    "fat32-reject","/Fat32RejectProbe.HC","","FAT32 reject probe ","1F",
    "Del FRAG.BIN\nMake Directory:C:/NEW\nFAT32 reject probe 1F\n",fat_reject_writes};
constexpr std::string_view fat_whole_exceptions[]{"FUF","FUF"};
constexpr std::string_view fat_walk_exceptions[]{"BlkDev","Drv","Drv"};
constexpr std::string_view fat_chain_exceptions[]{"BlkDev","BlkDev","BlkDev"};
constexpr std::string_view fat_open_exceptions[]{"File","File","Drv","Drv"};
constexpr std::string_view fat_cluster_protect_exceptions[]{
    "BlkDev","BlkDev","BlkDev","Drv","BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr std::string_view fat_dir_write_exceptions[]{"BlkDev"};
constexpr CTextProbe fat_cluster_protect_probes[]{
    {"fat32-cluster-protect", "/Fat32ClusterProtectProbe.HC", "", "FAT32 cluster protection ",
     "DONE", "FAT32 cluster protection FFFFF DONE\n", fat_cluster_protect_exceptions, true},
    {"fat32-dir-write", "/Fat32DirWriteProbe.HC", "", "FAT32 directory write ",
     "DONE", "FAT32 directory write 7 DONE\n", fat_dir_write_exceptions, true}};
constexpr std::string_view iso_init_exceptions[]{"Drv","Drv"};
constexpr CTextProbe drive_init_probes[]{
    {"drive-init", "/DriveInitProbe.HC", "", "Drive init ", "DONE", "Drive init F F DONE\n", {}, true},
    {"iso-init", "/ISOInitProbe.HC", "", "ISO init ", "DONE", "ISO init 3F DONE\n", iso_init_exceptions, true},
    {"format-entry", "/FormatEntryProbe.HC", "", "Format entry ", "DONE", "Format entry F DONE\n", {}, true},
    {"dvd-reader", "/DVDReaderProbe.HC", "", "DVD reader ", "DONE", "DVD reader F F 3 DONE\n", {}, true},
    {"drive-table", "/DriveTableProbe.HC", "", "Drive table ", "DONE", "Drive table 1F DONE\n", {}, true}};

constexpr CTextProbe fat_cluster_probes[]{
    {"fat-entries", "/FATEntryProbe.HC", "", "FAT entries ",
     "DONE", "FAT entries 3FF DONE\n", {}, true},
    {"fat-records", "/FATRecordProbe.HC", "", "FAT records ",
     "DONE", "FAT records 3FF DONE\n", {}, true},
    {"fat32-whole", "/Fat32WholeProbe.HC", "", "FAT32 whole reads ",
     "DONE", "FAT32 whole reads FFFFF DONE\n", fat_whole_exceptions},
    {"dir-lookup", "/DirLookupProbe.HC", "", "Directory lookups ",
     "DONE", "Directory lookups FF DONE\n", {}, true},
    {"directory-chain", "/DirChainProbe.HC", "", "Directory chain ",
     "DONE", "Directory chain F DONE\n", {}, true},
    {"fat32-names", "/Fat32NamesProbe.HC", "", "FAT32 names ",
     "DONE", "FAT32 names 3FF DONE\n", {}, true},
    {"fat32-walk", "/Fat32WalkProbe.HC", "", "FAT32 stream walk ",
     "DONE", "FAT32 stream walk FFFFF DONE\n", fat_walk_exceptions, true},
    {"fat32-buffer", "/Fat32BufferProbe.HC", "", "FAT32 stream buffer ",
     "DONE", "FAT32 stream buffer 7FFF 56 56 F F DONE\n", {}, true},
    {"fat32-chain-cache", "/Fat32ChainCacheProbe.HC", "", "FAT32 chain cache ",
     "DONE", "FAT32 chain cache 7FF DONE\n", fat_chain_exceptions, true},
    {"fat32-cluster", "/Fat32ClusterProbe.HC", "", "FAT32 cluster entry ",
     "FAT32 cluster entry ", "FAT32 cluster entry FFFFF\n", fat_open_exceptions, true},
    fat_cluster_protect_probes[0], fat_cluster_protect_probes[1],
    {"fat32-touch", "/Fat32TouchProbe.HC", "", "C:/SUB/Touch Mixed Name.TXT", "DONE",
     "C:/SUB/Touch Mixed Name.TXT                      +R+H\nFAT32 Touch checks F DONE\n", {}, true},
    {"fat32-info", "/Fat32InfoProbe.HC", "", "FAT32 FSInfo ", "DONE",
     "FAT32 FSInfo 7 DONE\n"},
    {"fat32-flush", "/Fat32FlushProbe.HC", "", "FAT32 flush ", "DONE",
     "FAT32 flush 7F DONE\n", stream_cluster_exceptions, true},
    {"raw-directories", "/DirRawProbe.HC", "", "Raw directories ",
     "DONE", "Raw directories 1FF 1FF DONE\n", fat_whole_exceptions, true},
    {"directory-copies", "/DirCopyProbe.HC", "", "Directory copies ",
     "DONE", "Directory copies FF FF DONE\n", {}, true}};

constexpr std::string_view disk_list_exceptions[]{"Drv"};
constexpr CTextProbe disk_check_probes[]{
    {"disk-check", "/DskChkProbe.HC", "", "Disk checks ", "Disk checks ",
     "Disk checks 1F 1F maps 3\n", {}, true},
    {"disk-lists", "/DskChkListProbe.HC", "", "Disk lists ", "DONE",
     "Disk lists 7 FF 1F DONE\n", disk_list_exceptions, true},
    {"disk-cycle", "/DskChkCycleProbe.HC", "", "Disk cycle ", "DONE",
     "Disk cycle 3 DONE\n", {}, true, nullptr, true}};

constexpr std::string_view disk_cache_exceptions[]{"BlkDev", "BlkDev"};
constexpr std::string_view disk_unlock_exceptions[]{"Drv"};
constexpr CTextProbe disk_cache_probes[]{
    {"disk-symbols", "/DiskSymbolsProbe.HC", "", "Disk symbols ", "DONE",
     "Disk symbols FFF DONE\n", {}, true},
    {"disk-cache", "/DiskCacheProbe.HC", "", "Disk cache ",
     "Disk cache ", "Disk cache FFFFF\n", disk_cache_exceptions, true},
    {"disk-cache-wrap", "/DiskCacheWrap.HC", "", "Cache wrap ",
     "Cache wrap ", "Cache wrap 3F\n", {}, true},
    {"disk-cache-wait", "/DiskCacheWait.HC", "", "Cache wait ", "DONE",
     "Cache wait 7F DONE\n", {}, true},
    {"cache-change", "/CacheChangeProbe.HC", "", "Cache change ", "DONE",
     "Cache change 1FFFF DONE\n", {}, true},
    {"dvd-read-ahead", "/DVDReadAheadProbe.HC", "", "DVD read ahead ", "DONE",
     "DVD read ahead 7FF DONE\n", {}, true},
    {"redsea-cache", "/RedSeaCacheProbe.HC", "", "RedSea cache ", "DONE",
     "RedSea cache FFF DONE\n", {}, true},
    {"disk-unlock", "/DiskUnlockProbe.HC", "", "Disk unlock ", "DONE",
     "Disk unlock 3F 0/1 blocks FFF mirror 1F reset 7 DONE\n",disk_unlock_exceptions,true}};
constexpr CTextProbe disk_cache_smp_probes[]{
    disk_cache_probes[0],disk_cache_probes[1],disk_cache_probes[2],disk_cache_probes[3],
    disk_cache_probes[4],disk_cache_probes[5],disk_cache_probes[6],
    {"disk-unlock", "/DiskUnlockProbe.HC", "", "Disk unlock ", "DONE",
     "Disk unlock 3F 1/4 blocks FFF mirror 1F reset 7 DONE\n",disk_unlock_exceptions,true}};
constexpr std::string_view storage_lifecycle_exceptions[]{"BlkDev", "Drv", "Drv"};
constexpr std::string_view drive_pair_exceptions[]{"Drv","Drv"};
constexpr CTextProbe file_write_path_probe{
    "file-write-path", "/FileWritePathProbe.HC", "", "File write path ",
    "File write path ", "File write path 7FF\n", {}, true};
constexpr std::string_view drive_path_exceptions[]{
    "Drv", "Drv", "Drv", "Drv", "Drv", "Drv", "Drv", "Drv", "Drv", "Drv"};
constexpr CTextProbe drive_path_exception_probe{
    "drive-path-exception", "/DrivePathExceptionProbe.HC", "", "Drive path exceptions ",
    "Drive path exceptions ", "Drive path exceptions 3FFF\n", drive_path_exceptions, true};
constexpr CTextProbe storage_lifecycle_probes[]{
    {"storage-lifecycle", "/StorageLifecycleProbe.HC", "", "Storage lifecycle ",
     "Storage lifecycle ", "Storage lifecycle 1FFF\n", {}, true},
    {"directory-lock", "/DirectoryLockProbe.HC", "", "Directory lock ",
     "Directory lock ", "Directory lock 3F\n", {}, true},
    {"whole-file-read", "/WholeFileReadProbe.HC", "", "Whole file read ",
     "Whole file read ", "Whole file read 7\n", {}, true},
    {"whole-file-extent", "/WholeFileExtentProbe.HC", "", "Whole file extent ",
     "Whole file extent ", "Whole file extent 3F\n", {}, true},
    {"file-find-order", "/FileFindOrderProbe.HC", "", "File find order ",
     "File find order ", "File find order F\n", {}, true},
    {"file-name-diagnostic", "/FileNameDiagnosticProbe.HC", "", "File name diagnostic ",
     "File name diagnostic ", "File name diagnostic 1F\n", {}, true},
    {"directory-path", "/DirectoryPathProbe.HC", "", "Directory path ",
     "Directory path ", "Directory path FFF\n", {}, true},
    file_write_path_probe,
    {"kernel-helpers", "/KernelHelpersProbe.HC", "", "Kernel helpers ",
     "Kernel helpers ", "Kernel helpers FF\n", {}, true},
    drive_path_exception_probe,
    {"dir-restore", "/DirRestoreProbe.HC", "", "Dir restore ",
     "Dir restore ", "Dir restore 1FFF\n", drive_pair_exceptions, true},
    {"mapped-file", "/MappedFileProbe.HC", "", "Mapped file ",
     "Mapped file ", "Mapped file 7FF\n", drive_pair_exceptions, true},
    {"storage-lifecycle-native", "/StorageLifecycleNativeProbe.HC", "", "Storage lifecycle native ",
     "Storage lifecycle native ", "Storage lifecycle native 1F\n", storage_lifecycle_exceptions, true},
    {"resident-file-native", "/ResidentFileNativeProbe.HC", "", "Resident file native ",
     "Resident file native ", "Resident file native F\n", {}, true}};

constexpr std::string_view whole_extent_exceptions[]{"Compress","Compress","Compress","Compress"};
constexpr std::string_view stream_open_exceptions[]{
    "BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","Drv","BlkDev",
    "BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr std::string_view fat_cursor_exceptions[]{"Drv"};
constexpr std::string_view copy_protect_exceptions[]{
    "BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev",
    "BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr std::string_view make_dir_protect_exceptions[]{
    "BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev",
    "BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr CTextProbe fat_sector_cache_probes[]{
    {"fat-pending", "/FatPendingProbe.HC", "", "FAT pending ", "DONE",
     "FAT pending FF DONE\n", fat_reject_exceptions, true},
    {"fat-extent", "/FatExtentProbe.HC", "", "FAT extent ", "DONE",
     "FAT extent 7F DONE\n", fat_reject_exceptions, true},
    {"fat-sector-cache", "/FatSectorCacheProbe.HC", "", "FAT sector cache ",
     "FAT sector cache ", "FAT sector cache FF 3FF\n", {}, true},
    {"directory-scan-lock", "/DirectoryScanLockProbe.HC", "", "Directory scan lock ",
     "Directory scan lock ", "Directory scan lock 7\n", {}, true},
    {"fat-whole-file-extent", "/Fat32WholeExtentProbe.HC", "", "FAT whole file extent ",
     "FAT whole file extent ", "FAT whole file extent 7FFF\n", whole_extent_exceptions, true},
    {"stream-open", "/StreamOpenProbe.HC", "", "Stream open ", "DONE",
     "Stream open 7FFFF 7FFFF DONE\n",stream_open_exceptions,true},
    {"fat-cursor", "/FatCursorProbe.HC", "", "FAT cursor ", "Cursor DONE",
     "FAT cursor 3FFFF Cursor DONE\n",fat_cursor_exceptions,true},
    {"copy-protect", "/CopyProtectProbe.HC", "", "Make Directory:B:/CTODIR", "Copy protect ",
     "Make Directory:B:/CTODIR\nMake Directory:B:/CFROM\n"
     "Copying B:/CEMPTY.BIN to B:/CTODIR/NEW.BIN\n"
     "Copying B:/CFROM/A.BIN to B:/CTODIR/A.BIN\n"
     "Make Directory:C:/CTODIR\nMake Directory:C:/CFROM\n"
     "Copying C:/CEMPTY.BIN to C:/CTODIR/NEW.BIN\n"
     "Copying C:/CFROM/A.BIN to C:/CTODIR/A.BIN\n"
     "Copy protect 1FFFF 1FFFF DONE\n",copy_protect_exceptions},
    {"make-dir-protect", "/MakeDirProtectProbe.HC", "", "MakeDir protect ", "DONE",
     "MakeDir protect 3FFFFFF 3FFFFFF DONE\n",make_dir_protect_exceptions,true},
    {"fat-sector-native", "/FatSectorCacheNativeProbe.HC", "",
     "FAT sector native ", "FAT sector native ", "FAT sector native 7F\n", {}, true}};

static void CheckBootProbeOrder(const std::string &serial,
                                std::span<const char *const> paths)
{
  const auto module = serial.find("UnholyOS: compiler module ");
  const auto boot = serial.find(BOOT_MARKER);
  std::smatch initialized;
  Check(
      std::regex_search(
          serial, initialized,
          std::regex(
              R"(UnholyOS: text base 0x[0-9a-f]+, compiler run level (0x[0-9a-f]+)\r\n)")) &&
          std::stoull(initialized[1].str(), nullptr, 16) == 0x7FFF &&
          module != std::string::npos &&
          module < size_t(initialized.position()) && boot != std::string::npos,
      "Missing text probe initialization or startup report");
  size_t previous = initialized.position() + initialized.length();
  for (const auto *path : paths) {
    const auto start = std::string("UnholyOS: executing ") + path + "\r\n";
    const auto finish = std::string("UnholyOS: finished ") + path +
                        ", checks 0x0000000000000001\r\n";
    const auto begin = serial.find(start), end = serial.find(finish, begin);
    Check(begin != std::string::npos && end != std::string::npos &&
              previous <= begin && begin < end && end + finish.size() <= boot &&
              serial.find(start, begin + start.size()) == std::string::npos &&
              serial.find(finish, end + finish.size()) == std::string::npos,
          "Text probe did not run once in order between initialization and "
          "startup");
    previous = end + finish.size();
  }
}

static void CheckBootSourceProbe(const std::string &serial,
                                 const CTextProbe &probe, const fs::path &dir)
{
  const auto output = TextProbeOutput(serial, probe, probe.source);
  const char *paths[]{probe.source};
  CheckBootProbeOrder(serial, paths);
  std::ofstream file(dir / (std::string(probe.name) + "-native.txt"));
  file << output;
  file.close();
  Check(bool(file), "Could not record source probe output");
  std::cout << output;
  Check(output == probe.expected, "Source probe output differs from TempleOS");
}

static void CheckClassRecordRecovery(std::string_view serial)
{
  constexpr std::string_view prefix = "UnholyOS: class record recovery checks ";
  constexpr std::string_view expected =
      "UnholyOS: class record recovery checks 0x00000000000000ff\r\n";
  constexpr std::string_view source_finished =
      "UnholyOS: finished /ClassRecordsProbe.HC, checks 0x0000000000000001\r\n";
  const auto source = serial.find(source_finished);
  const auto recovery = serial.find(prefix), boot = serial.find(BOOT_MARKER);
  Check(source != std::string_view::npos &&
            recovery != std::string_view::npos &&
            boot != std::string_view::npos &&
            source + source_finished.size() <= recovery &&
            serial[recovery - 1] == '\n' &&
            serial.substr(recovery, expected.size()) == expected &&
            recovery + expected.size() <= boot &&
            serial.find(prefix, recovery + prefix.size()) ==
                std::string_view::npos,
        "Class record recovery did not complete once between the source probe "
        "and startup");
}

constexpr std::string_view assert_warning_output = "AW result 42\nAW DONE\n";
constexpr CTextProbe assert_warning_probes[]{
    {"assert-warning", "/AssertWarningProbe.HC", "/AssertWarningProbe.BIN.Z",
     "AW result ", "AW DONE", assert_warning_output}};

static void CheckAssertWarning(std::string_view serial)
{
  constexpr std::string_view warning =
      ". . . . WARNING: Assert Failed \"I64\" T:/AssertWarningProbe.HC,4 "
      "I64 AssertWarningValue(I64 value)\n";
  CheckProgramOutput(serial, "/AssertWarningProbe.HC",
                     std::string(warning) + std::string(assert_warning_output),
                     '1');
  CheckProgramOutput(serial, "/AssertWarningProbe.BIN.Z", assert_warning_output,
                     '1');
  constexpr std::string_view source_end =
      "UnholyOS: finished /AssertWarningProbe.HC, checks "
      "0x0000000000000001\r\n";
  constexpr std::string_view module_start =
      "UnholyOS: executing /AssertWarningProbe.BIN.Z\r\n";
  auto begin = serial.find(source_end);
  Check(begin != std::string_view::npos,
        "Missing assert warning source completion");
  begin += source_end.size();
  const auto end = serial.find(module_start, begin);
  Check(end != std::string_view::npos,
        "Missing assert warning module execution");
  const auto compiled=DiagnosticText(serial.substr(begin,end-begin));
  const std::regex expected(
      R"(\. \. \. \. WARNING: Assert Failed "I64" T:/AssertWarningProbe\.HC,4 )"
      R"(I64 AssertWarningValue\(I64 value\)\nErrs:0 Warns:1 Code:[0-9A-F]+ Size:[0-9A-F]+\n)");
  Check(std::regex_match(compiled.begin(), compiled.end(), expected),
        "Assert warning AOT diagnostic or warning count differs");
}

static int TestCompilerDiagnostics(int argc, char **argv, std::string_view mode)
{
  const bool reference = mode.ends_with("-reference");
  auto diagnostic = CDesktopTest::CompilerDiagnostic;
  if (mode.starts_with("--menu-diagnostic"))
    diagnostic = CDesktopTest::MenuDiagnostic;
  else if (mode.starts_with("--extern-import-option"))
    diagnostic = CDesktopTest::ExternImportOption;
  else if (mode.starts_with("--aot-data-heap"))
    diagnostic = CDesktopTest::AOTDataHeap;
  else if (mode.starts_with("--aot-heap-static-init"))
    diagnostic = CDesktopTest::AOTHeapStaticInit;
  else if (mode.starts_with("--array-cast"))
    diagnostic = CDesktopTest::ArrayCast;
  else if (mode.starts_with("--top-statements"))
    diagnostic = CDesktopTest::TopStatements;
  else if (mode.starts_with("--mixed-chain"))
    diagnostic = CDesktopTest::MixedChain;
  else if (mode.starts_with("--compiler-warning"))
    diagnostic = CDesktopTest::CompilerWarning;
  else if (mode.starts_with("--compiler-parser-warning"))
    diagnostic = CDesktopTest::CompilerParserWarning;
  char path[] = "/tmp/unholyos-diagnostic-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (diagnostic == CDesktopTest::MenuDiagnostic && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/DocTermProbe.HC", "DocTermProbe.HC");
    if (diagnostic == CDesktopTest::ExternImportOption && !reference)
      for (const auto *source : {"ExternImportOption.PRJ", "ExternImportOptionInvalid.HC"})
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / source, source);
    if (diagnostic == CDesktopTest::AOTDataHeap && !reference)
      for (const auto *source : {"HeapGlobals.PRJ", "HeapGlobalsInvalid.PRJ"})
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / source, source);
    if (diagnostic == CDesktopTest::AOTHeapStaticInit && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/HeapStaticInit.PRJ",
                            "HeapStaticInit.PRJ");
    if (diagnostic == CDesktopTest::ArrayCast && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ArrayCastProbe.HC",
                            "ArrayCastProbe.HC");
    if (diagnostic == CDesktopTest::TopStatements && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/TopStmt.HC", "TopStmt.HC");
    if (diagnostic == CDesktopTest::MixedChain && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/MixedChainProbe.HC",
                            "MixedChainProbe.HC");
    if (diagnostic == CDesktopTest::CompilerWarning && !reference)
      for (const auto *source : {"CompilerWarningProbe.HC", "ForwardTypeWarningProbe.HC",
                                 "HeaderWarningProbe.HC", "LocalWarningProbe.HC"})
        VerifyHostModuleMedia(argv[3], fs::path("Linux/Fixtures") / source, source);
    if (diagnostic == CDesktopTest::CompilerParserWarning && !reference)
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/ParserWarningProbe.HC",
                            "ParserWarningProbe.HC");
    auto run = [&](const fs::path &capture, CDesktopTest test) {
      fs::create_directories(capture);
      CMonitor vm(argv[2], argv[3], capture, "pc", "512", false, {}, false,
                  reference);
      vm.Connect();
      DriveCharacterGraphics(vm, capture,
                             reference ? "" : vm.Boot(capture / "serial.log"),
                             reference, false, false, false, false, false,
                             false, false, false, {}, {}, 0x20000000, {},
                             CStockStartup::None, test);
      vm.Quit();
    };
    run(dir, diagnostic);
    if (diagnostic == CDesktopTest::CompilerDiagnostic)
      run(dir / "partial-cmp", CDesktopTest::CompilerCmpDiagnostic);
    else if (diagnostic == CDesktopTest::ExternImportOption)
      run(dir / "jit", CDesktopTest::ExternImportOptionJIT);
    else if (diagnostic == CDesktopTest::AOTDataHeap)
      run(dir / "invalid", CDesktopTest::AOTDataHeapInvalid);
    else if (diagnostic == CDesktopTest::CompilerWarning) {
      run(dir / "forward-types", CDesktopTest::CompilerForwardWarning);
      run(dir / "function-headers", CDesktopTest::CompilerHeaderWarning);
      run(dir / "local-variables", CDesktopTest::CompilerLocalWarning);
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
