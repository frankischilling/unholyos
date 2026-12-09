#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

// Based on Terry A. Davis's public-domain Compiler/UAsm.HC.
// Keep the disassembler's views of the assembler dictionary immutable.
struct CInstSearchRange
{
  size_t first,last;
};

struct CUAsmGlbls
{
  const CInst **table_16_32,**table_64;
  size_t table_16_32_entries,table_64_entries;
  uint64_t ins64_arg_mask,signed_arg_mask,mem_arg_mask;
};
static CUAsmGlbls uasm;
static CInstSearchRange ranges_16_32[256],ranges_64[256];
constexpr uint64_t INS64_ARG_MASK =
    0x0880888880ULL | (1ULL << ARGT_ST0) | (1ULL << ARGT_STI);

static const CHashOpcode &InstOwner(const CInst &ins)
{
  return *reinterpret_cast<const CHashOpcode *>(
      reinterpret_cast<const uint8_t *>(&ins)-
      ins.ins_entry_num*sizeof(CInst)-offsetof(CHashOpcode,ins));
}

static unsigned InstOpcodeCount(const CInst &ins)
{
  return ins.opcode_cnt - bool(ins.flags & IEF_STI_LIKE);
}

static int InstOpcodeCompare(const CInst &ins,unsigned index,unsigned op)
{
  if (index+1 == ins.opcode_cnt && (ins.flags & IEF_PLUS_OPCODE))
    op &= 0xF8;
  return int(op)-ins.opcode[index];
}

static bool InstHasArg(const CInst &ins, uint64_t mask)
{
  return (mask >> ins.arg1 & 1) || (mask >> ins.arg2 & 1);
}

static bool InstImm64(const CInst &ins)
{
  return ins.arg2 == ARGT_IMM64 || ins.arg2 == ARGT_UIMM64;
}

static int64_t InstEntriesCompare(const void *a, const void *b)
{
  const auto &one = **static_cast<const CInst *const *>(a);
  const auto &two = **static_cast<const CInst *const *>(b);
  const auto count1 = InstOpcodeCount(one), count2 = InstOpcodeCount(two);
  unsigned i = 0;
  for (; i < count1 && i < count2; i++)
    if (int diff = one.opcode[i] - two.opcode[i])
      return diff;
  if (count1 != count2)
    return int(count1) - int(count2);
  if ((one.flags & IEF_STI_LIKE) && (two.flags & IEF_STI_LIKE))
    return one.opcode[i] - two.opcode[i];
  if (int diff = (one.flags & IEF_STI_LIKE) - (two.flags & IEF_STI_LIKE))
    return diff;
  if (int diff = one.slash_val - two.slash_val)
    return diff;
  if (int diff = (one.flags & IEF_OP_SIZE32) - (two.flags & IEF_OP_SIZE32))
    return diff;
  if (int diff =
          InstHasArg(one, INS64_ARG_MASK) - InstHasArg(two, INS64_ARG_MASK))
    return diff;
  if (int diff = (one.flags & IEF_48_REX) - (two.flags & IEF_48_REX))
    return diff;
  return InstImm64(one) - InstImm64(two);
}

static void InstSearchRanges(CInstSearchRange *ranges,
                             const CInst *const *table,size_t count)
{
  for (unsigned op=0;op<256;op++) {
    size_t first=0,last=count-1;
    while (first<last) {
      const size_t mid=(first+last)>>1;
      const auto &ins=*table[mid];
      if (!InstOpcodeCount(ins))
        break;
      // Follow the original search until it needs more than the first byte.
      const int order=InstOpcodeCompare(ins,0,op);
      if (!order)
        break;
      if (order>0) {
        if (mid==first)
          first=last;
        else
          first=mid;
      } else {
        if (mid-first<=1)
          last=first;
        else
          last=mid;
      }
    }
    ranges[op]={first,last};
  }
}

bool UAsmHashLoad(const CHashTable &hash,CHeapCtrl *heap)
{
  if (uasm.table_64)
    return true;
  CUAsmGlbls next;
  MemSet(&next,0,sizeof(next));
  next.ins64_arg_mask=INS64_ARG_MASK;
  next.signed_arg_mask=0xFE;
  next.mem_arg_mask=0xFULL<<ARGT_M8;
  for (int64_t i=0;i<=hash.mask;++i)
    for (auto *h=hash.body[i];h;h=h->next)
      if (h->type==HTT_OPCODE) {
        auto &op=*reinterpret_cast<const CHashOpcode *>(h);
        if (op.oc_flags&OCF_ALIAS) continue;
        auto *ins=AsmInstEntries(op);
        for (unsigned j=0;j<op.inst_entry_cnt;++j) {
          ++next.table_16_32_entries;
          if (!(ins[j].flags&IEF_NOT_IN_64_BIT))
            ++next.table_64_entries;
        }
      }
  if (!next.table_16_32_entries || !next.table_64_entries)
    return false;
  next.table_16_32=reinterpret_cast<const CInst **>(
      MAlloc(next.table_16_32_entries*sizeof(CInst *),heap));
  next.table_64=reinterpret_cast<const CInst **>(
      MAlloc(next.table_64_entries*sizeof(CInst *),heap));
  if (!next.table_16_32 || !next.table_64) {
    Free(next.table_16_32);
    Free(next.table_64);
    return false;
  }
  size_t a=0,b=0;
  for (int64_t i=0;i<=hash.mask;++i)
    for (auto *h=hash.body[i];h;h=h->next)
      if (h->type==HTT_OPCODE) {
        auto &op=*reinterpret_cast<const CHashOpcode *>(h);
        if (op.oc_flags&OCF_ALIAS) continue;
        auto *ins=AsmInstEntries(op);
        for (unsigned j=0;j<op.inst_entry_cnt;++j) {
          next.table_16_32[a++]=&ins[j];
          if (!(ins[j].flags&IEF_NOT_IN_64_BIT))
            next.table_64[b++]=&ins[j];
        }
      }
  QSortNative(next.table_16_32,a,sizeof(CInst *),InstEntriesCompare);
  QSortNative(next.table_64,b,sizeof(CInst *),InstEntriesCompare);
  InstSearchRanges(ranges_16_32,next.table_16_32,a);
  InstSearchRanges(ranges_64,next.table_64,b);
  uasm=next;
  return true;
}

struct CUiOut
{
  char *buf;
  size_t cap,len=0;
  void Ch(char c)
  {
    if (len+1<cap) buf[len++]=c;
  }
  void Text(const char *s)
  {
    while (*s) Ch(*s++);
  }
  void Hex(uint64_t n,unsigned digits=0)
  {
    if (!digits) {
      digits=1;
      for (auto v=n;v>>=4;) ++digits;
    }
    while (digits) Ch("0123456789ABCDEF"[(n>>(4*--digits))&15]);
  }
  void Finish() { if (cap) buf[len]=0; }
};

static void UiAddress(CUiOut &out, uint64_t addr, const char *fmt)
{
  if (auto *text = StrPrintJoin(nullptr, fmt, 1, &addr)) {
    out.Text(text);
    Free(text);
  }
}

static bool UiPutSrcLink(CUiOut &out, uint64_t addr, int64_t count)
{
  auto *src = SrcEdLink(addr, count);
  if (!src)
    return false;
  const uint64_t args[]{addr, reinterpret_cast<uintptr_t>(src)};
  auto *link = StrPrintJoin(nullptr, "$LK,\"%p\",A=\"%s\"$", 2, args);
  Free(src);
  if (!link)
    return false;
  out.Text(link);
  Free(link);
  return true;
}

struct CUiReader
{
  const uint8_t *start;
  size_t cap,pos=0;
  bool okay=true;
  uint64_t Read(unsigned n=1)
  {
    if (!okay || n>8 || n>cap-pos) {
      okay=false;
      return 0;
    }
    uint64_t v=0;
    for (unsigned i=0;i<n;++i)
      v|=uint64_t(start[pos++])<<(i*8);
    return v;
  }
  uint8_t Peek()
  {
    if (pos>=cap) { okay=false; return 0; }
    return start[pos];
  }
};

struct CUiPrefix
{
  unsigned seg_size, op_size, addr_size;
  uint8_t rex = 0;
  char segment[25]{};
};

static CUiPrefix UiPrefixes(CUiReader &r, unsigned size)
{
  CUiPrefix p{size, size == 16 ? 16u : 32u, size};
  unsigned segment_len = 0;
  while (r.okay && r.pos < r.cap) {
    auto byte = r.Peek();
    const char *segment = nullptr;
    switch (byte) {
    case 0x2E:
      segment = "CS:";
      break;
    case 0x36:
      segment = "SS:";
      break;
    case 0x3E:
      segment = "DS:";
      break;
    case 0x26:
      segment = "ES:";
      break;
    case 0x64:
      segment = "FS:";
      break;
    case 0x65:
      segment = "GS:";
      break;
    case 0x66:
      p.op_size = p.op_size == 16 ? 32 : 16;
      break;
    case 0x67:
      p.addr_size = p.addr_size == 16 ? 32 : 16;
      break;
    default:
      if (size != 64 || byte < 0x40 || byte > 0x4F)
        return p;
      p.rex = byte;
      if (byte & 8)
        p.op_size = 64;
      break;
    }
    if (segment && segment_len < sizeof(p.segment) - 1) {
      MemCpy(p.segment + segment_len, segment, 3);
      segment_len += 3;
    }
    r.Read();
  }
  return p;
}

static bool UiMem(unsigned a)
{
  return a>=ARGT_RM8 && a<=ARGT_M64;
}

static bool UiReg(unsigned a)
{
  return a>=ARGT_R8 && a<=ARGT_R64;
}

static unsigned UiImmSize(unsigned a)
{
  if (a>=ARGT_REL8 && a<=ARGT_REL32) return 1u<<(a-ARGT_REL8);
  if (a>=ARGT_IMM8 && a<=ARGT_IMM64) return 1u<<(a-ARGT_IMM8);
  if (a>=ARGT_UIMM8 && a<=ARGT_UIMM64) return 1u<<(a-ARGT_UIMM8);
  return 0;
}


static int InstSearchCompare(const CInst &ins, const CUiReader &r,
                             unsigned opsize)
{
  const unsigned count = InstOpcodeCount(ins);
  const uint8_t *code = r.start + r.pos;
  const auto available = r.cap - r.pos;
  for (unsigned i = 0; i < count; i++) {
    if (i >= available)
      return -1;
    if (int diff = InstOpcodeCompare(ins,i,code[i]))
      return diff;
  }

  const unsigned arg1 = ins.arg1, arg2 = ins.arg2;
  const auto slash = ins.uasm_slash_val;
  const bool wide =
      InstHasArg(ins, uasm.ins64_arg_mask) || (ins.flags & IEF_48_REX);
  const bool want_wide = opsize == 64 || arg1 == ARGT_M64 || arg2 == ARGT_M64;
  if (slash <= 7 || slash == SV_I_REG || slash == SV_STI_LIKE) {
    if (count >= available)
      return -1;
    const auto modrm = code[count];
    if (slash >= SV_I_REG) {
      const auto last = ins.opcode[ins.opcode_cnt - 1];
      const int diff = (modrm >> 3) - (last >> 3);
      return diff || slash == SV_I_REG ? diff : modrm - last;
    }
    if (InstHasArg(ins, uasm.mem_arg_mask) && (modrm >> 6) == 3)
      return 1;
    if (const int diff = (modrm >> 3 & 7) - ins.slash_val)
      return diff;
  }
  if (opsize == 16 && (ins.flags & IEF_OP_SIZE32))
    return -1;
  if (opsize != 16 && (ins.flags & IEF_OP_SIZE16))
    return 1;
  if (!want_wide)
    return wide ? -1 : 0;
  if (wide)
    return 0;
  if (slash >= SV_R_REG && arg2 == ARGT_NONE && arg1 >= ARGT_IMM8 &&
      arg1 <= ARGT_UIMM64)
    return 0;
  return 1;
}

static const CInst *InstTableFind(const CInst *const *table,CInstSearchRange range,
                                  const CUiReader &r, unsigned opsize)
{
  size_t i=range.first,j=range.last;
  if (i==j)
    return table[i];
  for (;;) {
    const auto k = (i + j) >> 1;
    const auto *entry = table[k];
    const int order = InstSearchCompare(*entry, r, opsize);
    if (order > 0) {
      if (k == i)
        return table[j];
      i = k;
    } else if (order < 0) {
      if (k - i <= 1)
        return table[i];
      j = k;
    } else
      return entry;
  }
}

static const CInst *InstEntryFind(const CUiReader &r, const CUiPrefix &p)
{
  if (!r.okay || r.pos >= r.cap)
    return nullptr;
  const bool mode64=p.seg_size==64;
  auto **table=mode64?uasm.table_64:uasm.table_16_32;
  if (!table)
    return nullptr;
  const auto *ranges=mode64?ranges_64:ranges_16_32;
  const auto range=ranges[r.start[r.pos]];
  auto *entry=InstTableFind(table,range,r,p.op_size);
  if (p.op_size==32 && mode64) {
    const auto *wide=InstTableFind(table,range,r,64);
    const bool xor_like =
        (wide->flags & IEF_REX_XOR_LIKE) && r.pos + 1 < r.cap &&
        ((r.start[r.pos + 1] >> 3) & 7) == (r.start[r.pos + 1] & 7);
    if ((wide != entry && (wide->flags & IEF_REX_ONLY_R8_R15)) || xor_like)
      entry = wide;
  }
  if (!entry->opcode_cnt || entry->opcode_cnt > r.cap - r.pos)
    return nullptr;
  return entry;
}

static void UiRegName(CUiOut &out, unsigned reg, unsigned size, bool rex)
{
  const char *list;
  switch (size) {
  case 8:
    list = rex ? "ST_U8_REX_REGS" : "ST_U8_REGS";
    break;
  case 16:
    list = "ST_U16_REGS";
    break;
  case 32:
    list = "ST_U32_REGS";
    break;
  case 64:
    list = "ST_U64_REGS";
    break;
  default:
    return;
  }
  if (const auto *name = DefineSubCpp(reg, list))
    out.Text(name);
}

static void UiSize(CUiOut &out, unsigned size, bool sign)
{
  if (!size)
    return;
  out.Ch(sign ? 'I' : 'U');
  out.Text(size==8?"8 ":size==16?"16 ":size==32?"32 ":"64 ");
}

static int64_t UiSigned(uint64_t value,unsigned bytes)
{
  if (bytes==1) return int8_t(value);
  if (bytes==2) return int16_t(value);
  if (bytes==4) return int32_t(value);
  return int64_t(value);
}

static void UiMemory(CUiOut &out, CUiReader &r, const CUiPrefix &p,
                     unsigned mod, unsigned rm, unsigned size, unsigned tail)
{
  out.Text(p.segment);
  if (mod == 3) {
    UiRegName(out, rm, size, p.rex != 0);
    return;
  }

  unsigned base = rm, index = 4, scale = 1;
  const bool sib = (rm & 7) == 4;
  if (sib) {
    auto s = r.Read();
    base = (s & 7) + ((p.rex & 1) ? 8 : 0);
    index = (s >> 3 & 7) + ((p.rex & 2) ? 8 : 0);
    scale = 1u << (s >> 6);
  }
  if (mod)
    out.Hex(r.Read(mod == 1 ? 1 : 4), mod == 1 ? 2 : 8);

  if (!mod && (rm & 7) == 5) {
    uint64_t disp = int64_t(int32_t(r.Read(4)));
    if (p.seg_size == 64)
      disp += reinterpret_cast<uintptr_t>(r.start) + r.pos + tail;
    out.Ch('[');
    out.Hex(disp);
    out.Ch(']');
  } else if (sib) {
    const unsigned addr = p.seg_size == 64 ? 64 : 32;
    if (!mod && base == 5) {
      out.Hex(r.Read(4), 8);
      out.Ch('[');
      UiRegName(out, index, addr, p.rex != 0);
      out.Ch('*');
      out.Ch('0' + scale);
      out.Ch(']');
    } else {
      out.Ch('[');
      UiRegName(out, base, addr, p.rex != 0);
      if (index != 4) {
        out.Ch('+');
        UiRegName(out, index, addr, p.rex != 0);
        out.Ch('*');
        out.Ch('0' + scale);
      }
      out.Ch(']');
    }
  } else {
    out.Ch('[');
    UiRegName(out, rm, p.addr_size, p.rex != 0);
    out.Ch(']');
  }
}

static size_t UiDecode(char *buf, size_t cap, const uint8_t *rip,
                       size_t available, unsigned seg_size, int64_t &jump)
{
  CUiReader r{rip, available < 15 ? available : 15};
  CUiOut out{buf, cap};
  jump = -1;
  auto p = UiPrefixes(r, seg_size);
  const auto *ins = InstEntryFind(r, p);
  if (ins) {
    const auto &op = InstOwner(*ins);
    r.pos += ins->opcode_cnt;
    const auto opcode_end = r.pos;
    unsigned plus = REG_NONE, reg = REG_NONE, rm = 0, mod = 0;
    if (ins->flags & IEF_PLUS_OPCODE)
      plus = rip[r.pos - 1] - ins->opcode[ins->opcode_cnt - 1] +
             ((p.rex & 1) ? 8 : 0);
    bool mem = UiMem(ins->arg1) || UiMem(ins->arg2);
    if (mem) {
      auto b = r.Read();
      mod = b >> 6;
      rm = (b & 7) + ((p.rex & 1) ? 8 : 0);
      if (ins->slash_val >= 8)
        reg = (b >> 3 & 7) + ((p.rex & 4) ? 8 : 0);
    }
    unsigned args[]{ins->arg1, ins->arg2}, sizes[]{ins->size1, ins->size2};
    char operands[2][512];
    operands[0][0] = operands[1][0] = 0;
    unsigned tail = UiImmSize(args[0]) + UiImmSize(args[1]) +
                    bool(ins->flags & IEF_ENDING_ZERO);
    // Decode the encoded memory operand before any immediate, irrespective
    // of which display operand owns the ModR/M r/m field.
    int mem_arg = UiMem(args[1]) ? 1 : UiMem(args[0]) ? 0 : -1;
    if (mem_arg >= 0) {
      CUiOut a{operands[mem_arg], sizeof(operands[mem_arg])};
      UiSize(a, sizes[mem_arg], false);
      UiMemory(a, r, p, mod, rm, sizes[mem_arg], tail);
      a.Finish();
    }
    for (unsigned i = 0; i < 2 && r.okay; ++i) {
      unsigned arg = args[i], size = sizes[i];
      if (!arg || int(i) == mem_arg)
        continue;
      CUiOut a{operands[i], sizeof(operands[i])};
      UiSize(a, size, (uasm.signed_arg_mask >> arg) & 1);
      if (auto n = UiImmSize(arg)) {
        auto bits = r.Read(n);
        if (arg >= ARGT_REL8 && arg <= ARGT_REL32) {
          if (reg != REG_NONE)
            UiRegName(a, reg, size, p.rex != 0);
          jump = uint64_t(reinterpret_cast<uintptr_t>(rip)) + r.pos +
                 UiSigned(bits, n);
          const bool debug = IsDbgModeCpp();
          if (debug || !UiPutSrcLink(a, jump, 512))
            UiAddress(a, jump, debug ? "%p" : "%P");
          a.Ch(' ');
        } else {
          a.Hex(bits, n * 2);
          if (!i && n == 1 && ins->opcode[0] == 0xCD)
            if (const auto *name = DefineSubCpp(bits, "ST_INT_NAMES")) {
              a.Ch(' ');
              a.Text(name);
            }
        }
      } else if (UiReg(arg))
        UiRegName(a, mem ? reg : plus, size, p.rex != 0);
      else if (arg == ARGT_SREG) {
        if (reg < 6)
          if (const auto *name = DefineSubCpp(reg, "ST_SEG_REGS"))
            a.Text(name);
      } else {
        // The /R register precedes a fixed operand name such as the DX in INS.
        if (reg != REG_NONE)
          UiRegName(a, reg, size, p.rex != 0);
        if (arg >= ARGT_AL && arg <= ARGT_DX) {
          static constexpr const char *fixed[]{"AL",  "AX", "EAX",
                                               "RAX", "CL", "DX"};
          a.Text(fixed[arg - ARGT_AL]);
        } else if (arg >= ARGT_SS && arg <= ARGT_ST0) {
          static constexpr const char *fixed[]{"SS", "DS", "ES", "FS",
                                               "GS", "CS", "ST0"};
          a.Text(fixed[arg - ARGT_SS]);
        } else if (arg == ARGT_STI) {
          const int st = rip[opcode_end - 1] - ins->opcode[ins->opcode_cnt - 1];
          if (const auto *name = DefineSubCpp(st, "ST_FSTK_REGS"))
            a.Text(name);
        } else if (arg >= ARGT_MOFFS8 && arg <= ARGT_MOFFS64) {
          a.Text(p.segment);
          a.Ch('[');
          a.Hex(r.Read(size == 8 ? 1 : p.addr_size == 16 ? 2 : 4));
          a.Ch(']');
        }
      }
      a.Finish();
    }
    if (ins->flags & IEF_ENDING_ZERO)
      r.Read();
    if (r.okay) {
      out.Text(op.hash.str);
      if (*operands[0]) {
        out.Ch('\t');
        out.Text(operands[0]);
      }
      if (*operands[1]) {
        out.Ch(',');
        out.Text(operands[1]);
      }
      out.Ch('\n');
      out.Finish();
      return r.pos;
    }
  }
  // Keep the byte walk moving when the selected form cannot be decoded.
  jump = -1;
  if (!available) {
    out.Finish();
    return 0;
  }
  out.Text("DU8\t");
  out.Hex(*rip, 2);
  out.Ch('\n');
  out.Finish();
  return 1;
}

static size_t Ui(char *buf, const uint8_t *rip, size_t available,
                 unsigned seg_size, int64_t &jump, bool just_ins)
{
  char instruction[1024];
  auto n = UiDecode(instruction, sizeof(instruction), rip, available, seg_size,
                    jump);
  CUiOut out{buf, 1024};
  if (!just_ins && n && !IsRawCpp() &&
      UiPutSrcLink(out, reinterpret_cast<uintptr_t>(rip), 1))
    out.Ch('\n');
  if (just_ins)
    out.Text(instruction);
  else
    for (size_t i = 0; i < n && i < 12; i += 6) {
      UiAddress(out, reinterpret_cast<uintptr_t>(rip + i), "%24tp ");
      for (unsigned j = 0; j < 6; ++j)
        if (i + j < n)
          out.Hex(rip[i + j], 2);
        else
          out.Text("  ");
      if (!i) {
        out.Ch(' ');
        out.Text(instruction);
      } else
        out.Ch('\n');
    }
  out.Finish();
  return n;
}

extern "C" void UiCpp(char *buf,const uint8_t **rip,int64_t seg_size,
                      int64_t *jump_dst,int64_t just_ins)
{
  if (!buf || !rip || !*rip) return;
  int64_t jump=-1;
  if (seg_size!=16 && seg_size!=32 && seg_size!=64) seg_size=64;
  auto n=Ui(buf,*rip,15,seg_size,jump,just_ins);
  *rip+=n;
  if (jump_dst) *jump_dst=jump;
}

extern "C" const uint8_t *UCpp(const uint8_t *rip,int64_t cnt,int64_t seg_size)
{
  char buf[1024];
  if (!rip) return rip;
  if (seg_size==16)
    PrintWarnCpp("16-bit unassembly is not well supported.\n",0,nullptr,nullptr);
  PutS("$HL,1$");
  while (cnt>0) {
    --cnt;
    UiCpp(buf,&rip,seg_size,nullptr,false);
    PutS(buf);
  }
  PutS("$HL,0$");
  return rip;
}

static int64_t Un(const uint8_t *rip,int64_t cnt,int64_t seg_size,bool bounded)
{
  if (!rip) return 0;
  if (seg_size==16)
    PrintWarnCpp("16-bit unassembly is not well supported.\n",0,nullptr,nullptr);
  if (seg_size!=16 && seg_size!=32 && seg_size!=64)
    seg_size=64;
  int64_t i = 0;
  char buf[1024];
  PutS("$HL,1$");
  for (; cnt > 0; ++i) {
    int64_t jump=-1;
    auto size=Ui(buf,rip,bounded && cnt<15 ? cnt : 15,seg_size,jump,false);
    PutS(buf);
    rip+=size;
    cnt-=size;
  }
  PutS("$HL,0$");
  return i;
}

extern "C" int64_t UnCpp(const uint8_t *rip,int64_t cnt,int64_t seg_size)
{
  return Un(rip,cnt,seg_size,false);
}

void TraceCode(const uint8_t *code,size_t bytes)
{
  if (bytes)
    Un(code,bytes,64,true);
}
