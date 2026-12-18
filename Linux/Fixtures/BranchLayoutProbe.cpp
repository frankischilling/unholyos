#include "../../Compiler/CompilerA.UHPP"

#include <iostream>
#include <cstring>
#include <stdexcept>
#include <vector>

static std::vector<size_t> absolute_sites;
static bool refuse_site;

bool AOTRelAdd(CAOT &,size_t rip,const void *symbol,const char *name,
               uint8_t type,int32_t addend,unsigned width)
{
  if (symbol || name || type!=IET_ABS_ADDR || addend || width!=4 || refuse_site)
    return false;
  absolute_sites.push_back(rip);
  return true;
}

namespace {
unsigned checks;

void Check(bool result,const char *name)
{
  if (!result)
    throw std::runtime_error(name);
  ++checks;
}

struct CProbe
{
  std::vector<CIntermediateCode> code;

  uint32_t Add(CICode op,uint64_t data=0,uint32_t right=NO_IC,
               uint32_t end=0)
  {
    code.push_back({data,NO_IC,right,op,RT_U0,false,false,false});
    code.back().branch_end=end;
    return code.size()-1;
  }

  bool Run()
  {
    return OptPass789A(code.data(),code.size());
  }
};

void BoundaryProbe()
{
  constexpr CICode ops[]{IC_JMP,IC_RETURN_VAL,IC_BR_ZERO,IC_BR_NOT_ZERO};
  for (auto op:ops) {
    const uint32_t near_size=
        op==IC_BR_ZERO || op==IC_BR_NOT_ZERO ? 6 : 5;
    const int64_t shrink=near_size-2;
    // Use actual recorded byte offsets, not the indices of the labels.
    // The parser may allocate a forward label before its branch.
    constexpr uint32_t end=512;
    for (int64_t disp:{0,1,126,127,128,129}) {
      CProbe p;
      auto label=p.Add(IC_LABEL,end+disp);
      auto branch=p.Add(op,0,label,end);
      const bool expected=disp<=INT8_MAX;
      const bool elided=disp==0 && near_size==5;
      Check(p.Run()==expected && p.code[branch].short_branch==(expected && !elided) &&
            p.code[branch].elide_branch==elided,
            "forward rel8 boundary");
      Check(!p.Run(),"forward selection is idempotent");
    }
    for (int64_t disp:{-130,-129,-128,-127,-3,-2}) {
      CProbe p;
      // Convert the desired final rel8 distance to the old near layout.
      auto label=p.Add(IC_LABEL,end+disp-shrink);
      auto branch=p.Add(op,0,label,end);
      const bool expected=disp>=INT8_MIN;
      Check(p.Run()==expected && p.code[branch].short_branch==expected,
            "backward rel8 boundary with own shrink");
      Check(!p.Run(),"backward selection is idempotent");
    }
  }
}

void LayoutProbe()
{
  {
    CProbe p;
    auto label=p.Add(IC_LABEL,10);
    auto first=p.Add(IC_JMP,0,label,5);
    auto second=p.Add(IC_RETURN_VAL,0,label,10);
    Check(p.Run() && p.code[first].short_branch &&
          p.code[second].elide_branch,"remove the jump to the next instruction");
    p.code[label].data=2;
    p.code[first].branch_end=2;
    Check(p.Run() && p.code[first].elide_branch,
          "remove a short jump exposed by a previous relaxation");
    Check(!p.Run(),"jump removal reaches a fixed point");
  }
  {
    CProbe p;
    auto label=p.Add(IC_LABEL,133);
    auto first=p.Add(IC_JMP,0,label,5);
    auto second=p.Add(IC_JMP,0,label,10);
    Check(p.Run() && !p.code[first].short_branch &&
          p.code[second].short_branch,"first layout selects inner branch");
    // The caller's next complete layout accounts for the second shrink.
    p.code[label].data-=3;
    p.code[second].branch_end-=3;
    Check(p.Run() && p.code[first].short_branch &&
          p.code[second].short_branch,"second layout enables outer branch");
    p.code[label].data-=3;
    p.code[first].branch_end-=3;
    p.code[second].branch_end-=3;
    Check(!p.Run(),"fixed point retains both selected branches");
  }
  {
    CProbe p;
    auto label=p.Add(IC_LABEL,0);
    auto branch=p.Add(IC_BR_ZERO,0,label,132);
    Check(p.Run() && p.code[branch].short_branch,
          "offset zero is a valid backward label");
  }
  {
    CProbe p;
    auto label=p.Add(IC_LABEL,INT32_MAX);
    auto branch=p.Add(IC_RETURN_VAL,0,label,INT32_MAX-127);
    Check(p.Run() && p.code[branch].short_branch,
          "large valid offsets use signed displacement arithmetic");
  }
}

void InvalidProbe()
{
  {
    CProbe p;
    auto label=p.Add(IC_LABEL,0);
    auto absent=p.Add(IC_JMP,0,label,0);
    auto tiny=p.Add(IC_BR_ZERO,0,label,5);
    auto bad=p.Add(IC_JMP,0,NO_IC,5);
    auto self=p.Add(IC_RETURN_VAL,0,p.code.size(),5);
    auto huge=p.Add(IC_JMP,0,label,UINT32_MAX);
    Check(!p.Run() && !p.code[absent].short_branch &&
          !p.code[tiny].short_branch && !p.code[bad].short_branch &&
          !p.code[self].short_branch && !p.code[huge].short_branch,
          "missing or malformed recorded branch offsets and targets");
  }
  {
    CProbe p;
    auto invalid=p.Add(IC_IMM_I64,10);
    auto branch=p.Add(IC_JMP,0,invalid,10);
    auto unknown=p.Add(IC_LABEL,UINT64_MAX);
    auto unresolved=p.Add(IC_BR_ZERO,0,unknown,10);
    auto mid=p.Add(IC_LABEL,8);
    auto overlap=p.Add(IC_BR_NOT_ZERO,0,mid,10);
    Check(!p.Run() && !p.code[branch].short_branch &&
          !p.code[unresolved].short_branch && !p.code[overlap].short_branch,
          "nonlabel, unresolved label, and interior target rejected");
  }
  {
    CProbe p;
    auto label=p.Add(IC_LABEL,128);
    for (auto op:{IC_SUB_CALL,IC_CALL,IC_CALL_INDIRECT,IC_SWITCH,
                 IC_NOBOUND_SWITCH,IC_RET,IC_END_EXP})
      p.Add(op,0,label,127);
    Check(!p.Run(),"unsupported instructions and missing switch tables never shorten");
    for (const auto &node:p.code)
      Check(!node.short_branch,"unsupported flag unchanged");
  }
}

void SwitchProbe()
{
  struct Table {
    CSwitchTable sw;
    uint32_t targets[2];
  };
  static_assert(offsetof(Table,targets)==sizeof(CSwitchTable));
  struct Range {
    int lo,hi;
    uint32_t flags;
  };
  constexpr Range ranges[]{
    {-128,127,CMF_I8_JMP_TABLE}, {0,128,CMF_U8_JMP_TABLE},
    {0,255,CMF_U8_JMP_TABLE}, {0,256,CMF_I16_JMP_TABLE},
    {-129,128,CMF_I16_JMP_TABLE}, {-32768,32767,CMF_I16_JMP_TABLE},
    {0,32768,CMF_U16_JMP_TABLE}, {0,65535,CMF_U16_JMP_TABLE},
    {-32769,0,0}, {0,65536,0}
  };
  for (const auto &r:ranges) {
    CProbe p;
    constexpr int base=65536;
    auto begin=p.Add(IC_LABEL,base);
    auto a=p.Add(IC_LABEL,base+r.lo),b=p.Add(IC_LABEL,base+r.hi);
    Table t{{0,2,b,begin},{a,b}};
    auto branch=p.Add(IC_SWITCH,reinterpret_cast<uintptr_t>(&t.sw),NO_IC,base);
    Check(p.Run()==(r.hi<=127) && p.code[branch].short_branch==(r.hi<=127),
          "switch default uses the JAE displacement");
    constexpr size_t start=3;
    size_t end=start;
    auto *code=p.code.data();
    const auto count=p.code.size();
    Check(COCMiscLayout(code,count,end,true) && end==start+8 && !t.sw.flags,
          "wide table reservation before JIT relayout");
    end=start;
    Check(COCMiscLayout(code,count,end,false) && t.sw.addr==start &&
          t.sw.flags==r.flags && end==start+2*t.sw.Width(),"switch table width");
    CAOT aot{};
    aot.ctrl.rip=128;
    uint8_t buf[12]{};
    absolute_sites.clear();
    Check(COCMiscEmit(code,count,buf,&aot),"emit switch table");
    auto width=t.sw.Width();
    for (unsigned j=0;j<2;j++) {
      uint32_t want=(j?r.hi:r.lo)+(r.flags?0:base+aot.ctrl.rip);
      Check(!std::memcmp(buf+start+j*width,&want,width),"switch entry value");
    }
    if (r.flags)
      Check(absolute_sites.empty(),"relative table has no entry relocations");
    else {
      Check(absolute_sites==std::vector<size_t>{start+aot.ctrl.rip,start+aot.ctrl.rip+4},
            "absolute table relocation sites");
      refuse_site=true;
      Check(!COCMiscEmit(code,count,buf,&aot),"reject failed absolute relocation");
      refuse_site=false;
    }
    end=INT32_MAX-1;
    Check(!COCMiscLayout(code,count,end,false),"reject overflowing table extent");
  }
}

void FixedLayoutProbe()
{
  for (auto op:{IC_ASM,IC_ASM_ADDR,IC_GET_LABEL}) {
    CProbe p;
    auto begin=p.Add(IC_LABEL,0);
    auto label=p.Add(IC_LABEL,132);
    auto branch=p.Add(IC_JMP,0,label,5);
    auto location=p.Add(op,0,label);
    auto back=p.Add(IC_BR_ZERO,0,begin,131);
    auto next=p.Add(IC_LABEL,137);
    auto skip=p.Add(IC_JMP,0,next,137);
    auto far=p.Add(IC_BR_NOT_ZERO,0,begin,144);
    Check(p.Run() && p.code[branch].short_branch && p.code[back].short_branch,
          "shorten jumps across fixed assembly and label addresses");
    Check(p.code[skip].elide_branch && !p.code[far].short_branch,
          "drop a jump to the next instruction and keep the long branch");
    Check(!p.code[location].short_branch && !p.code[location].elide_branch &&
          p.code[location].right==label,"keep the location fixup intact");
  }
}
} // namespace

int main()
{
  try {
    BoundaryProbe();
    LayoutProbe();
    InvalidProbe();
    SwitchProbe();
    FixedLayoutProbe();
    std::cout<<"Branch layout: "<<checks<<" checks passed\n";
  } catch (const std::exception &e) {
    std::cerr<<"Branch layout: "<<e.what()<<'\n';
    return 1;
  }
  return 0;
}
