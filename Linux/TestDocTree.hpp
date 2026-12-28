constexpr std::string_view doc_tree_errors[]{
    "Drv","Drv","Drv","Drv","Drv","Drv",
    "StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint",
    "Drv","Drv","Drv","Drv","Drv",
    "Compress","Compress","Compress","Compress","Compress","Compress","Compress",
    "StrPrint","StrPrint"};

constexpr CTextProbe doc_tree_probes[]{
    {"doc-tree","/DocTreeProbe.HC","","Tree disk ","Doc tree ",
     "Tree disk 0 1 61 1 73\nDoc tree 3FF\n",{},true},
    {"doc-tree-state","/DocTreeStateProbe.HC","","Tree state "," DONE",
     "Tree state FF DONE\n",{},true},
    {"doc-tree-lock","/DocTreeLockProbe.HC","","Tree lock "," DONE",
     "Tree lock 7F DONE\n",{},true},
    {"task-types","/TaskTypes.HC","","Task types "," DONE",
     "Task types 1FF FF 10 18 1F DONE\n",{},true},
    {"doc-execution","/DocExecContext.HC","","Doc execution "," DONE",
     "Doc execution 7FFFF DONE\n",{},true},
    {"command-frames","/CommandFrames.HC","","Command frames "," DONE",
     "Command frames 1FFF DONE\n",{},true},
    {"stream-callers","/StreamCallers.HC","","Stream callers "," DONE",
     "Stream callers 7FFFFF DONE\n",{},true},
    {"init-callers","/InitCallers.HC","","Initializer callers "," DONE",
     "Initializer callers 7FFFFFFFFF DONE\n",{},true},
    {"embedded-callers","/EmbeddedCallers.HC","","Embedded callers "," DONE",
     "Embedded callers 3FFFFFFFF DONE\n",{},true},
    {"asm-frames","/AsmFrames.HC","","Assembler frames "," DONE",
     "Assembler frames 7FFFFFFF DONE\n",{},true},
    {"stream-context","/StreamFrames.HC","","Stream context "," DONE",
     "Stream context 3FFFFFFFFFF DONE\n",{},true},
    {"print-frames","/PrintFrames.HC","","Print frames "," DONE",
     "Print frames 88 88 88 DONE\n",{},true},
    {"doc-tree-errors","/DocTreeErrors.HC","","Tree file errors "," DONE",
     "Tree file errors FFFFFFFF DONE\n",doc_tree_errors,true}};

constexpr CTextProbe doc_tree_aot_probes[]{
    {"doc-tree-aot","/DocTreeAOTProbe.HC","","Tree disk ","Tree AOT done",
     "Tree disk 0 1 61 1 73\nDoc tree 3FF\nTree AOT done\n",{},true},
    {"doc-tree-state-aot","/DocTreeStateAOT.HC","","Tree state ","Tree state module DONE",
     "Tree state FF DONE\nTree state module DONE\n",{},true},
    {"doc-tree-lock-aot","/DocTreeLockAOT.HC","","Tree lock ","Tree lock module DONE",
     "Tree lock 7F DONE\nTree lock module DONE\n",{},true},
    {"doc-tree-errors-aot","/DocTreeErrorsAOT.HC","","Tree file errors ","Tree file module DONE",
     "Tree file errors FFFFFFFF DONE\nTree file module DONE\n",doc_tree_errors,true}};
