#include "CompilerA.hpp"

const void *RipSymbol(const CIntermediateCode *code,uint32_t index,bool aot)
{
  // Address-taking wraps the symbol in a pointer-class cast.
  while (code[index].code==IC_HOLYC_TYPECAST &&
         IsInt(code[index].type) && TypeSize(code[index].type)==8)
    index=code[index].left;
  const auto &address=code[index];
  if (address.code==IC_DATA_ADDR)
    return reinterpret_cast<const void *>(address.data);
  if (address.code!=IC_GLBL_ADDR)
    return nullptr;
  const auto *var=reinterpret_cast<const CHashGlblVar *>(address.data);
  if (var->flags&GVF_EXTERN)
    return nullptr;
  if (!aot)
    return var->data_addr;
  if ((var->flags&GVF_DATA_HEAP) || var->sym.import_name)
    return nullptr;
  return var->flags&GVF_ALIAS?static_cast<const void *>(var->data_addr):var;
}

bool DirectAddress(const CIntermediateCode *code,const CIntermediateCode &node,
                    CDirectAddress &direct)
{
  if (node.code!=IC_DEREF || node.local_reg)
    return false;
  const auto &addr=node.address;
  const auto base=addr.valid?addr.base:node.left;
  const auto index=addr.valid?addr.index:NO_IC;
  auto address_reg=[&](uint32_t i) {
    return TypeSize(code[i].type)==8?ICLocalReg(code[i]):0;
  };
  if (!addr.valid && code[base].code==IC_RBP) {
    direct={5,16,0,int32_t(code[base].data)};
    return true;
  }
  const uint8_t base_reg=base==NO_IC?5:address_reg(base);
  const uint8_t index_reg=index==NO_IC?16:address_reg(index);
  if (!base_reg || !index_reg)
    return false;
  direct={base_reg,index_reg,addr.shift,addr.disp};
  return true;
}

uint16_t ICBuiltInFloatConst(uint64_t bits,bool no_builtin_const)
{
  if (!bits) return 0xEED9; // FLDZ
  if (bits==0x3FF0000000000000) return 0xE8D9; // FLD1
  if (no_builtin_const) return 0;
  switch (bits) {
    case 0x400A934F0979A371: return 0xE9D9; // FLDL2T
    case 0x3FF71547652B82FE: return 0xEAD9; // FLDL2E
    case 0x400921FB54442D18: return 0xEBD9; // FLDPI
    case 0x3FD34413509F79FF: return 0xECD9; // FLDLG2
    case 0x3FE62E42FEFA39EF: return 0xEDD9; // FLDLN2
    default: return 0;
  }
}

// The reference splits ModR/M selection from the SIB/displacement tail.
// Here the indexed-IR back end emits fixed-size instruction byte records.
struct CModr
{
  uint8_t rex,modr,sib,disp_size;
  bool has_sib,valid;
};

static CModr ICModr1(uint8_t base,uint8_t index,uint8_t shift,int32_t disp,
                    uint8_t reg,bool wide)
{
  constexpr uint8_t no_index=16;
  if (base>CMEM_RIP || reg>=16 || index>no_index || index==4 || shift>3 ||
      (index==no_index && shift))
    return {};
  if (base==CMEM_RIP) {
    if (index!=no_index)
      return {};
    uint8_t rex=0x40 | (wide?8:0) | (reg>=8?4:0);
    return {uint8_t(rex==0x40?0:rex),uint8_t(((reg&7)<<3)|5),0,4,false,true};
  }

  const bool has_index=index!=no_index;
  // RSP and R12 require SIB even without an index. RBP and R13 require a
  // displacement even at offset zero (mod=00 would encode RIP-relative).
  const bool sib=has_index || (base&7)==4;
  uint8_t mode=!disp && (base&7)!=5?0:disp>=INT8_MIN && disp<=INT8_MAX?1:2;
  uint8_t rex=0x40 | (wide?8:0) | (reg>=8?4:0) |
              (has_index && index>=8?2:0) | (base>=8?1:0);
  if (rex==0x40)
    rex=0;
  return {rex,uint8_t((mode<<6)|((reg&7)<<3)|(sib?4:base&7)),
          uint8_t((shift<<6)|((has_index?index&7:4)<<3)|(base&7)),
          uint8_t(mode==1?1:mode==2?4:0),sib,true};
}

static void ICU8(CCodeBytes &code,uint8_t byte)
{
  code.bytes[code.count++]=byte;
}

static void ICImm(CCodeBytes &code,uint32_t bits,unsigned size)
{
  for (unsigned i=0;i<size;i++)
    ICU8(code,bits>>(8*i));
}

static void ICModr2(CCodeBytes &code,const CModr &modr,int32_t disp)
{
  ICU8(code,modr.modr);
  if (modr.has_sib)
    ICU8(code,modr.sib);
  ICImm(code,static_cast<uint32_t>(disp),modr.disp_size);
}

CCodeBytes ICBitMemory(CICode op,uint8_t base,uint8_t index,bool immediate,int64_t bit)
{
  if (base>=16)
    return {};
  return ICBitMemory(op,{base,16,0,0},index,immediate,bit,true);
}

CCodeBytes ICBitMemory(CICode op,const CDirectAddress &addr,uint8_t index,
                       bool immediate,int64_t bit,bool branch)
{
  if (op<IC_BT || op>IC_LBTC || (immediate && bit>=64))
    return {};
  const bool locked=op>=IC_LBTS;
  const uint8_t kind=locked?op-IC_LBTS+1:op-IC_BT;
  const bool test=branch && immediate && op==IC_BT && bit<8;
  const auto reg=immediate?(test?0:4+kind):index;
  const auto modr=ICModr1(addr.base,addr.index,addr.shift,addr.disp,reg,
                          !immediate || bit>=32);
  if (!modr.valid)
    return {};
  CCodeBytes code{};
  if (locked)
    ICU8(code,0xF0);
  if (modr.rex)
    ICU8(code,modr.rex);
  if (test)
    ICU8(code,0xF6);
  else {
    ICU8(code,0x0F);
    ICU8(code,immediate?0xBA:0xA3+(kind<<3));
  }
  ICModr2(code,modr,addr.disp);
  // ICBrBitOps tests signed literals below eight, including negatives.
  // The HolyC shift uses the low six bits, then ICU8 takes the low byte.
  if (immediate)
    ICU8(code,test?uint64_t{1}<<(bit&63):bit);
  return code;
}

CCodeBytes ICBitTestReg(CRawType type,uint8_t reg,unsigned bit)
{
  if (!IsInt(type) || reg>=16 || bit>=64)
    return {};
  CCodeBytes code{};
  const auto test_type=ICBitTestType(type,bit);
  if (test_type==RT_U8) {
    if (reg>=4)
      ICU8(code,reg>=8?0x41:0x40);
    ICU8(code,0xF6);
    ICU8(code,0xC0|(reg&7));
    ICU8(code,1U<<bit);
  } else {
    if (test_type==RT_U64 || reg>=8)
      ICU8(code,0x40|(test_type==RT_U64?8:0)|(reg>=8));
    ICU8(code,0x0F);
    ICU8(code,0xBA);
    ICU8(code,0xE0|(reg&7));
    ICU8(code,bit);
  }
  return code;
}

static uint8_t ICUpdateOpcode(uint8_t op)
{
  switch (op) {
  case IC_AND:
    return 0x21;
  case IC_OR:
    return 0x09;
  case IC_XOR:
    return 0x31;
  case IC_ADD:
    return 0x01;
  case IC_SUB:
    return 0x29;
  default:
    return 0;
  }
}

CCodeBytes ICUpdateReg(CICode op, uint8_t dst, uint8_t src)
{
  const auto opcode = ICUpdateOpcode(op);
  if (!opcode || dst >= 16 || src >= 16)
    return {};
  CCodeBytes code{};
  ICU8(code, 0x48 | (src >= 8 ? 4 : 0) | (dst >= 8));
  ICU8(code, opcode);
  ICU8(code, 0xC0 | ((src & 7) << 3) | (dst & 7));
  return code;
}

CCodeBytes ICTestReg(CRawType type,uint8_t r1,uint8_t r2)
{
  if (!IsInt(type) || r1>=16 || r2>=16)
    return {};
  CCodeBytes code{};
  auto width=TypeSize(type);
  if (width==2)
    ICU8(code,0x66);
  uint8_t rex=0x40 | (width==8?8:0) | (r1>=8?4:0) | (r2>=8);
  if (rex!=0x40 || (width==1 && (r1>=4 || r2>=4)))
    ICU8(code,rex);
  ICU8(code,width==1?0x84:0x85);
  ICU8(code,0xC0 | (r1&7)<<3 | (r2&7));
  return code;
}

CCodeBytes ICModr1(CMemOp op,CRawType type,uint8_t base,uint8_t index,
                    uint8_t shift,int32_t disp,uint8_t group,uint8_t update_reg)
{
  size_t width=TypeSize(type);
  bool wide=width==8;
  uint8_t update_opcode=0;
  switch (op) {
    case CMemOp::Lea:
      if (!wide || !IsInt(type))
        return {};
      break;
    case CMemOp::Load:
      if (!width)
        return {};
      // MOVZX/MOVSX to a register, or MOVSXD for signed 32-bit memory.
      wide=type!=RT_U32;
      break;
    case CMemOp::Store:
      if (!width)
        return {};
      break;
    case CMemOp::StoreImm:
      if (!IsInt(type) || group)
        return {};
      break;
    case CMemOp::Push:
    case CMemOp::Pop:
      if (!wide || group)
        return {};
      break;
    case CMemOp::CmpRegMem:
    case CMemOp::CmpMemReg:
      if (!wide || !IsInt(type))
        return {};
      break;
    case CMemOp::CmpImm8:
    case CMemOp::CmpImmFull:
    case CMemOp::TestReg:
      if (!IsInt(type))
        return {};
      break;
    case CMemOp::UpdateImm8:
    case CMemOp::UpdateImmFull:
      if (!IsInt(type) || (group!=0 && group!=1 && group!=4 && group!=6))
        return {};
      break;
    case CMemOp::UpdateBit:
      if (!IsInt(type) || width<4 || group<5 || group>7)
        return {};
      break;
    case CMemOp::TestBit:
      if (!IsInt(type) || width==2)
        return {};
      break;
    case CMemOp::IncDec:
      if (!IsInt(type) || group>1)
        return {};
      break;
    case CMemOp::Update:
      update_opcode=ICUpdateOpcode(group);
      if (!wide || !IsInt(type) || !update_opcode)
        return {};
      break;
    case CMemOp::FltLoad:
    case CMemOp::FltStore:
    case CMemOp::FltArith:
      if (type!=RT_F64 || group>7)
        return {};
      wide=false; // x87 instructions take the memory width from the opcode.
      break;
    default:
      return {};
  }
  const uint8_t slash=op==CMemOp::Lea || op==CMemOp::Load || op==CMemOp::Store ||
                      op==CMemOp::CmpRegMem || op==CMemOp::CmpMemReg || op==CMemOp::TestReg ||
                      op==CMemOp::FltArith || op==CMemOp::IncDec || op==CMemOp::UpdateBit ||
                      op==CMemOp::UpdateImm8 || op==CMemOp::UpdateImmFull?group:
                      op==CMemOp::FltStore?3:op==CMemOp::Push?6:
                      op==CMemOp::CmpImm8 || op==CMemOp::CmpImmFull?7:
                      op==CMemOp::Update?update_reg:
                      op==CMemOp::TestBit && width!=1?4:0;
  auto modr=ICModr1(base,index,shift,disp,slash,wide);
  if (!modr.valid)
    return {};

  CCodeBytes code{};
  if (width==2 && (op==CMemOp::Store || op==CMemOp::StoreImm || op==CMemOp::IncDec ||
                   op==CMemOp::UpdateImm8 || op==CMemOp::UpdateImmFull ||
                   op==CMemOp::CmpImm8 || op==CMemOp::CmpImmFull || op==CMemOp::TestReg))
    ICU8(code,0x66);
  if (modr.rex)
    ICU8(code,modr.rex);
  else if ((op==CMemOp::Store || op==CMemOp::TestReg) && width==1 && 4<=slash && slash<8)
    ICU8(code,0x40); // Select SPL/BPL/SIL/DIL instead of AH/CH/DH/BH.
  switch (op) {
    case CMemOp::Lea:
      ICU8(code,0x8D);
      break;
    case CMemOp::Load:
      switch (type) {
        case RT_I8: case RT_U8:
        case RT_I16: case RT_U16:
          ICU8(code,0x0F);
          ICU8(code,width==1?(IsUnsigned(type)?0xB6:0xBE):
                             (IsUnsigned(type)?0xB7:0xBF));
          break;
        case RT_I32:
          ICU8(code,0x63);
          break;
        default:
          ICU8(code,0x8B);
          break;
      }
      break;
    case CMemOp::Store:
      ICU8(code,width==1?0x88:0x89);
      break;
    case CMemOp::StoreImm:
      ICU8(code,width==1?0xC6:0xC7);
      break;
    case CMemOp::Update:
      ICU8(code,update_opcode);
      break;
    case CMemOp::Push:
      ICU8(code,0xFF);
      break;
    case CMemOp::Pop:
      ICU8(code,0x8F);
      break;
    case CMemOp::FltLoad:
    case CMemOp::FltStore:
      ICU8(code,0xDD);
      break;
    case CMemOp::FltArith:
      ICU8(code,0xDC);
      break;
    case CMemOp::CmpImm8:
    case CMemOp::CmpImmFull:
    case CMemOp::UpdateImm8:
    case CMemOp::UpdateImmFull:
      ICU8(code,width==1?0x80:op==CMemOp::CmpImm8 || op==CMemOp::UpdateImm8?0x83:0x81);
      break;
    case CMemOp::CmpRegMem:
    case CMemOp::CmpMemReg:
      ICU8(code,op==CMemOp::CmpRegMem?0x3B:0x39);
      break;
    case CMemOp::TestReg:
      ICU8(code,width==1?0x84:0x85);
      break;
    case CMemOp::UpdateBit:
    case CMemOp::TestBit:
      if (width==1)
        ICU8(code,0xF6); // TEST r/m8,imm8
      else {
        ICU8(code,0x0F); // BT, BTS, BTR or BTC r/m32 or r/m64,imm8
        ICU8(code,0xBA);
      }
      break;
    case CMemOp::IncDec:
      ICU8(code,width==1?0xFE:0xFF);
      break;
  }
  ICModr2(code,modr,disp);
  return code;
}

// The second operand is immediate, register or direct memory.
// The back end selects the condition that consumes CMP's flags.
CCodeBytes ICBinaryRhs(CICode op,const COptRhs &rhs,uint8_t left_reg)
{
  if (left_reg>=16)
    return {};
  uint8_t opcode,slash;
  switch (op) {
    case IC_ADD: opcode=0x03; slash=0; break;
    case IC_OR:  opcode=0x0B; slash=1; break;
    case IC_AND: opcode=0x23; slash=4; break;
    case IC_SUB: opcode=0x2B; slash=5; break;
    case IC_XOR: opcode=0x33; slash=6; break;
    case IC_MUL: opcode=0xAF; slash=0; break;
    default:
      if (!ICIsComparison(op))
        return {};
      opcode=0x3B;
      slash=7;
      break;
  }

  CCodeBytes code{};
  const auto reg=left_reg&7;
  const bool extended=left_reg>=8;
  switch (rhs.kind) {
    case COptRhsKind::Imm32: {
      bool short_imm=rhs.disp>=INT8_MIN && rhs.disp<=INT8_MAX;
      ICU8(code,0x48|(extended?(op==IC_MUL?5:1):0));
      if (op==IC_MUL) {
        ICU8(code,short_imm?0x6B:0x69);
        ICU8(code,0xC0|(reg<<3)|reg);
      } else {
        ICU8(code,short_imm?0x83:0x81);
        ICU8(code,0xC0|(slash<<3)|reg);
      }
      ICImm(code,static_cast<uint32_t>(rhs.disp),short_imm?1:4);
      break;
    }
    case COptRhsKind::Reg:
      if (rhs.reg>=16)
        return {};
      ICU8(code,0x48|(extended?4:0)|(rhs.reg>=8?1:0));
      if (op==IC_MUL)
        ICU8(code,0x0F);
      ICU8(code,opcode);
      ICU8(code,0xC0|(reg<<3)|(rhs.reg&7));
      break;
    case COptRhsKind::Memory: {
      auto modr=ICModr1(rhs.reg,rhs.index,rhs.shift,rhs.disp,left_reg,true);
      if (!modr.valid)
        return {};
      ICU8(code,modr.rex);
      if (op==IC_MUL)
        ICU8(code,0x0F);
      ICU8(code,opcode);
      ICModr2(code,modr,rhs.disp);
      break;
    }
    default:
      return {};
  }
  return code;
}
