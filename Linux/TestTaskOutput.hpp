#pragma once

constexpr std::string_view job_frame_exceptions[]{
    "LogTry","Break","Break","StrPrint","Scan","UndefDef","StrPrint"};
constexpr std::string_view task_output_exceptions[]{"LogTag","Hidden"};
constexpr std::string_view diag_output_exceptions[]{"UndefDef","Compiler","UndefExt","UndefExt"};
constexpr std::string_view point_exceptions[]{
    "Compiler","Compiler","Compiler","Compiler","Compiler","Compiler",
    "Compiler","Compiler","Compiler","Compiler","Compiler","Compiler",
    "Compiler","Compiler","Compiler","Compiler","Compiler"};
constexpr auto expression_exceptions=[] {
  // The inner parse and PrsExpression both throw. ALIGN adds one more.
  std::array<std::string_view,32*2+1> exceptions;
  exceptions.fill("Compiler");
  return exceptions;
}();
constexpr auto optimizer_exceptions=[] {
  std::array<std::string_view,14+24> exceptions;
  exceptions.fill("Compiler");
  return exceptions;
}();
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
    {"job-frames","/JobFrames.HC","","Job frames ","DONE",
     "Job frames FFFFFFFFFFFFFFF DONE\n",job_frame_exceptions,true},
    {"stack-jobs","/TaskStackFrames.HC","","Stack jobs ","DONE",
     "Stack jobs 7FF DONE\n",{},true},
    {"home-frames","/HomeFrames.HC","","Home frames ","DONE",
     "Home frames 33F 3FF DONE\n",{},true},
    {"registry-frames","/RegistryFrames.HC","","Registry frames ","DONE",
     "Registry frames 1FFFFF DONE\n",{},true},
    {"macro-input-frames","/MacroInputFrames.HC","","Macro input frames ","DONE",
     "Macro input frames 1F DONE\n",{},true},
    {"help-frames","/HelpFrames.HC","","Help frames ","DONE",
     "Help frames 7F DONE\n",{},true},
    {"job-heap","/JobHeapProbe.HC","","Job heap ","DONE",
     "Job heap 7FFF DONE\n",job_heap_exceptions,true},
    {"task-output", "/TaskOutputProbe.HC", "", "Task output ", "DONE",
     "Task output 6CF DONE\n",task_output_exceptions,true},
    {"char-echo", "/CharEchoProbe.HC", "", "Character echo ", "DONE",
     "Character echo 3F 2 2 DONE\n", {}, true},
    {"diag-output", "/DiagOutputProbe.HC", "", "Diagnostic output ", "DONE",
     "Diagnostic output 1FFFF DONE\n",diag_output_exceptions,true},
    {"point-callers","/SpriteSyntaxProbe.HC","","Point callers ","DONE",
     "Point callers 1FFFF DONE\n",point_exceptions,true},
    {"expression-callers","/ExpressionCallerProbe.HC","","Expression callers ","DONE",
     "Expression callers FFFFFFFF DONE\n",expression_exceptions,true},
    {"optimizer-callers","/OptimizerCallerProbe.HC","","Optimizer callers ","DONE",
     "Optimizer callers 1FFFFF FFFFFFFFFFFFFF DONE\n",optimizer_exceptions,true},
    {"keydev-list", "/KeyDevListProbe.HC", "", "Hook list ", "DONE",
     "Hook list 7FF DONE\n", {}, true},
    {"task-frames", "/TaskFrameProbe.HC", "", "Task frames ", "DONE",
     "Task frames 7F DONE\n", {}, true}};

constexpr CTextProbe task_wait_probes[]{
    {"job-clock","/JobClockProbe.HC","","Job clock ","DONE",
     "Job clock 7F DONE\n",{},true},
    {"job-input","/JobInputProbe.HC","","Job input ","DONE",
     "Job input 7F DONE\n",{},true},
    {"zero-tag","/ZeroTagProbe.HC","","Zero tag ","DONE",
     "Zero tag 1FFF DONE\n",{},true},
    {"lex-throw","/LexThrowProbe.HC","","Lex throw ","DONE",
     "Lex throw 1FFF 7 DONE\n",{},true},
    {"popup-scan","/PopupScanProbe.HC","","Popup scan ","DONE",
     "Popup scan 1FF DONE\n",{},true},
    {"job-outcome","/JobOutcomeProbe.HC","","Job outcome ","DONE",
     "Job outcome 7F DONE\n",{},true},
    {"task-wait", "/TaskWaitProbe.HC", "", "Task waits ", "DONE",
     "Task waits FF DONE\n", {}, true},
    {"key-queue", "/TaskKeyQueueProbe.HC", "", "Key queue ", "DONE",
     "Key queue 1F 0/1 DONE\n", {}, true}};
constexpr CTextProbe task_queue_smp[]{
    {"stack-jobs-smp","/TaskStackFrames.HC","","Stack jobs ","DONE",
     "Stack jobs 7FF DONE\n",{},true},
    {"spawn-dispatch","/SpawnDispatchProbe.HC","","Spawn dispatch ","DONE",
     "Spawn dispatch FFF DONE\n",{},true},
    {"key-queue-smp", "/TaskKeyQueueProbe.HC", "", "Key queue ", "DONE",
     "Key queue 3F 1/4 DONE\n", {}, true}};
