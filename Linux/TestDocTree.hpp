constexpr CTextProbe doc_tree_probes[]{
    {"doc-tree","/DocTreeProbe.HC","","Tree disk ","Doc tree ",
     "Tree disk 0 1 61 1 73\nDoc tree 3FF\n",{},true},
    {"doc-tree-state","/DocTreeStateProbe.HC","","Tree state "," DONE",
     "Tree state FF DONE\n",{},true},
    {"doc-tree-lock","/DocTreeLockProbe.HC","","Tree lock "," DONE",
     "Tree lock 7F DONE\n",{},true}};

constexpr CTextProbe doc_tree_aot_probes[]{
    {"doc-tree-aot","/DocTreeAOTProbe.HC","","Tree disk ","Tree AOT done",
     "Tree disk 0 1 61 1 73\nDoc tree 3FF\nTree AOT done\n",{},true},
    {"doc-tree-state-aot","/DocTreeStateAOT.HC","","Tree state ","Tree state module DONE",
     "Tree state FF DONE\nTree state module DONE\n",{},true},
    {"doc-tree-lock-aot","/DocTreeLockAOT.HC","","Tree lock ","Tree lock module DONE",
     "Tree lock 7F DONE\nTree lock module DONE\n",{},true}};
