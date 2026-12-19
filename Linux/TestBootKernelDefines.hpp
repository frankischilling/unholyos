#pragma once

namespace KernelDefines {
inline constexpr struct {
  const char *name,*value;
  unsigned line;
} block_pool[]{
  {"MEM_PAG_BITS","9",2832},
  {"MEM_PAG_SIZE","(1<<MEM_PAG_BITS)",2833},
  {"MEM_HEAP_HASH_SIZE","1024",2834},
  {"MEM_FREE_PAG_HASH_SIZE","0x100",2835},
  {"MEM_EXTRA_HASH2_PAGS","2",2838},
  {"MEM_ADAM_STK","(MEM_PAG_SIZE*512) ",2840},
  {"MEM_SETH_STK","(MEM_PAG_SIZE*512)",2841},
  {"MEM_INTERRUPT_STK","(MEM_PAG_SIZE*512)",2842},
  {"MEM_DFT_STK","(MEM_PAG_SIZE*512)",2843},
  {"TASK_HASH_TABLE_SIZE","(1<<10)",2845},
  {"BPlf_LOCKED","0",2848},
};

inline void CheckCharacter(const auto &lines,const std::string &link,
                           const std::string &name,const std::string &help,
                           const std::string &data)
{
  const auto number=std::stoul(link.substr(link.rfind(',')+1));
  const auto &[line,index]=lines.at(number-1);
  std::istringstream source(line);
  std::string directive,key,value;
  source>>directive>>key>>value;
  Check(directive=="#define" && key==name && value==data && index=="Char" && index==help,
        ("Invalid character or keyboard definition "+name).c_str());
}
}
