#include "../../Compiler/CompilerA.UHPP"

#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
unsigned checks;

void Check(bool result,const char *name)
{
  if (!result)
    throw std::runtime_error(name);
  ++checks;
}

void Bytes(CCodeBytes code,std::initializer_list<uint8_t> expected,
           const char *name)
{
  bool okay=code.count==expected.size();
  unsigned i=0;
  for (auto byte:expected)
    okay=okay && code.bytes[i++]==byte;
  Check(okay,name);
}

void AddressBytes()
{
  Bytes(ICBitMemory(IC_BT,1,0,true,7),{0xF6,0x01,0x80},"TEST bit 7 in [RCX]");
  Bytes(ICBitMemory(IC_BT,1,0,true,-1),{0xF6,0x01,0},"Signed immediate TEST mask");
  Bytes(ICBitMemory(IC_BT,10,0,true,8),{0x41,0x0F,0xBA,0x22,8},"BT bit 8 in [R10]");
  Bytes(ICBitMemory(IC_BTS,2,0,true,31),{0x0F,0xBA,0x2A,31},"BTS bit 31");
  Bytes(ICBitMemory(IC_LBTR,13,0,true,32),
        {0xF0,0x49,0x0F,0xBA,0x75,0,32},"LOCK BTR bit 32 in [R13]");
  Bytes(ICBitMemory(IC_BTC,12,0,true,63),
        {0x49,0x0F,0xBA,0x3C,0x24,63},"BTC bit 63 in [R12]");
  Bytes(ICBitMemory(IC_LBTS,6,14,false,0),{0xF0,0x4C,0x0F,0xAB,0x36},"LOCK BTS [RSI],R14");
  Bytes(ICBitMemory(IC_LBTC,15,2,false,0),{0xF0,0x49,0x0F,0xBB,0x17},"LOCK BTC [R15],RDX");
  Bytes(ICBitMemory(IC_BT,0,0,true,64),{},"Bit 64 needs an index register");
  Bytes(ICBitMemory(IC_BT,{6,16,0,8},0,true,1,false),
        {0x0F,0xBA,0x66,8,1},"Value BT reads carry even below bit eight");
  Bytes(ICBitMemory(IC_BT,{6,16,0,8},0,true,1,true),
        {0xF6,0x46,8,2},"Branch TEST reads ZF");
  Bytes(ICBitMemory(IC_LBTC,{12,16,0,0},13,false,0,false),
        {0xF0,0x4D,0x0F,0xBB,0x2C,0x24},"LOCK BTC [R12],R13");
  Bytes(ICBitMemory(IC_BTS,{5,16,0,-8},0,true,31,false),
        {0x0F,0xBA,0x6D,0xF8,31},"BTS dword frame slot");
  Bytes(ICBitMemory(IC_LBTR,{13,12,3,128},14,false,0,false),
        {0xF0,0x4F,0x0F,0xB3,0xB4,0xE5,128,0,0,0},"LOCK BTR [R13+R12*8+128],R14");
  Bytes(ICBitMemory(IC_LBTS,{CMEM_RIP,16,0,8},0,true,50,false),
        {0xF0,0x48,0x0F,0xBA,0x2D,8,0,0,0,50},"LOCK BTS with trailing immediate");
  Bytes(ICBitMemory(IC_BT,{CMEM_RIP,16,0,-4},11,false,0,false),
        {0x4C,0x0F,0xA3,0x1D,0xFC,0xFF,0xFF,0xFF},"BT [RIP-4],R11");
  Bytes(ICBitMemory(IC_BT,{CMEM_RIP,2,0,0},1,false,0,false),{},"Invalid RIP index");
  Bytes(ICBitMemory(IC_BT,{6,16,0,0},16,false,0,false),{},"Invalid bit register");
  Bytes(ICBitMemory(IC_BT,{6,16,0,0},0,true,-1,false),
        {0x0F,0xBA,0x26,0xFF},"Negative immediate BT");
  Bytes(ICBitTestReg(RT_U16,1,0),{0xF6,0xC1,1},"TEST CL,1");
  Bytes(ICBitTestReg(RT_U8,6,7),{0x40,0xF6,0xC6,0x80},"TEST SIL,128");
  Bytes(ICBitTestReg(RT_I32,15,7),{0x41,0xF6,0xC7,0x80},"TEST R15B,128");
  Bytes(ICBitTestReg(RT_U16,6,8),{0x0F,0xBA,0xE6,8},"BT ESI,8");
  Bytes(ICBitTestReg(RT_I16,12,15),{0x41,0x0F,0xBA,0xE4,15},"BT R12D,15");
  Bytes(ICBitTestReg(RT_U64,7,31),{0x0F,0xBA,0xE7,31},"BT EDI,31");
  Bytes(ICBitTestReg(RT_U16,6,32),{0x0F,0xBA,0xE6,32},"BT ESI,32");
  Bytes(ICBitTestReg(RT_U64,6,32),{0x48,0x0F,0xBA,0xE6,32},"BT RSI,32");
  Bytes(ICBitTestReg(RT_I32,13,63),{0x41,0x0F,0xBA,0xE5,63},"BT R13D,63");
  Bytes(ICBitTestReg(RT_I64,13,63),{0x49,0x0F,0xBA,0xE5,63},"BT R13,63");
  Bytes(ICBitTestReg(RT_I64,16,0),{},"Invalid bit test register");
  Bytes(ICBitTestReg(RT_I64,1,64),{},"Invalid bit test index");
  Bytes(ICBitTestReg(RT_F64,1,0),{},"Invalid bit test type");
  constexpr auto bit=CMemOp::TestBit;
  Bytes(ICModr1(bit,ICBitTestType(RT_U16,9),5,16,0,16),
        {0x0F,0xBA,0x65,0x10},"BT dword [RBP+16] before the immediate");
  Bytes(ICModr1(bit,ICBitTestType(RT_U16,11),13,12,1,0),
        {0x43,0x0F,0xBA,0x64,0x65,0},"BT dword [R13+R12*2]");
  Bytes(ICModr1(bit,ICBitTestType(RT_U8,8),CMEM_RIP,16,0,-1),
        {0x0F,0xBA,0x25,0xFF,0xFF,0xFF,0xFF},"BT dword [RIP-1]");
  Bytes(ICModr1(bit,ICBitTestType(RT_U32,32),6),
        {0x0F,0xBA,0x26},"A narrow field keeps its dword BT");
  Bytes(ICModr1(bit,ICBitTestType(RT_U64,32),6),
        {0x48,0x0F,0xBA,0x26},"A full word uses a qword BT");
  constexpr auto lea=CMemOp::Lea,load=CMemOp::Load,store=CMemOp::Store;
  Bytes(ICModr1(lea,RT_I64,0,16,0,0),{0x48,0x8D,0x00},"LEA RAX base");
  Bytes(ICModr1(lea,RT_I64,5,16,0,0),{0x48,0x8D,0x45,0},"LEA RBP zero disp");
  Bytes(ICModr1(lea,RT_I64,13,16,0,0),{0x49,0x8D,0x45,0},"LEA R13 zero disp");
  Bytes(ICModr1(lea,RT_I64,4,16,0,0),{0x48,0x8D,0x04,0x24},"LEA RSP SIB");
  Bytes(ICModr1(lea,RT_I64,12,16,0,0),{0x49,0x8D,0x04,0x24},"LEA R12 SIB");
  Bytes(ICModr1(lea,RT_U64,13,12,3,-128),
        {0x4B,0x8D,0x44,0xE5,0x80},"LEA extended base/index scale 8");
  Bytes(ICModr1(lea,RT_I64,0,1,0,0),{0x48,0x8D,0x04,0x08},
        "LEA scale 1");
  Bytes(ICModr1(lea,RT_I64,0,1,1,0),{0x48,0x8D,0x04,0x48},
        "LEA scale 2");
  Bytes(ICModr1(lea,RT_I64,0,1,2,0),{0x48,0x8D,0x04,0x88},
        "LEA scale 4");
  Bytes(ICModr1(lea,RT_I64,0,1,3,0),{0x48,0x8D,0x04,0xC8},
        "LEA scale 8");
  Bytes(ICModr1(lea,RT_I64,3,16,0,INT32_MIN),
        {0x48,0x8D,0x83,0,0,0,0x80},"LEA minimum disp32");
  Bytes(ICModr1(lea,RT_I64,3,16,0,INT32_MAX),
        {0x48,0x8D,0x83,0xFF,0xFF,0xFF,0x7F},"LEA maximum disp32");

  Bytes(ICModr1(load,RT_I8,9,10,1,127),
        {0x4B,0x0F,0xBE,0x44,0x51,0x7F},"MOVSX byte extended SIB");
  Bytes(ICModr1(load,RT_U8,4,16,0,0),
        {0x48,0x0F,0xB6,0x04,0x24},"MOVZX byte RSP");
  Bytes(ICModr1(load,RT_I16,5,16,0,-129),
        {0x48,0x0F,0xBF,0x85,0x7F,0xFF,0xFF,0xFF},"MOVSX word disp32");
  Bytes(ICModr1(load,RT_U16,12,12,2,128),
        {0x4B,0x0F,0xB7,0x84,0xA4,0x80,0,0,0},"MOVZX word R12 index");
  Bytes(ICModr1(load,RT_I32,13,16,0,0),
        {0x49,0x63,0x45,0},"MOVSXD dword R13");
  Bytes(ICModr1(load,RT_U32,13,16,0,0),
        {0x41,0x8B,0x45,0},"MOV zero extends dword R13");
  Bytes(ICModr1(load,RT_U32,0,1,3,0),
        {0x8B,0x04,0xC8},"MOV dword SIB without REX");
  Bytes(ICModr1(load,RT_I64,0,16,0,0),{0x48,0x8B,0},"MOV qword");
  Bytes(ICModr1(load,RT_U64,8,16,0,-1),{0x49,0x8B,0x40,0xFF},
        "MOV unsigned qword extended base");
  Bytes(ICModr1(load,RT_F64,0,16,0,0),{0x48,0x8B,0},"MOV raw F64 bits");
  Bytes(ICModr1(CMemOp::Div,RT_U64,5,16,0,24),{0x48,0xF7,0x75,24},"DIV qword [RBP+24]");
  Bytes(ICModr1(CMemOp::Div,RT_I64,13,12,3,0),{0x4B,0xF7,0x74,0xE5,0},
        "DIV qword [R13+R12*8]");
  Check(!ICModr1(CMemOp::Div,RT_U32,5).count && !ICModr1(CMemOp::Div,RT_F64,5).count,
        "ModU64 needs an extended integer divisor");
  const auto cmp_reg_mem=CMemOp::CmpRegMem,cmp_mem_reg=CMemOp::CmpMemReg;
  Bytes(ICModr1(cmp_reg_mem,RT_I64,13,12,3,0,15),
        {0x4F,0x3B,0x7C,0xE5,0},"CMP R15,[R13+R12*8]");
  Bytes(ICModr1(cmp_mem_reg,RT_U64,13,12,3,0,15),
        {0x4F,0x39,0x7C,0xE5,0},"CMP [R13+R12*8],R15");
  Check(!ICModr1(cmp_mem_reg,RT_I32,13,12,2,0,15).count,
        "Narrow memory requires extension before a register comparison");
  Bytes(ICTestReg(RT_U8,1,2),{0x84,0xCA},"TEST DL,CL");
  Bytes(ICTestReg(RT_I8,6,7),{0x40,0x84,0xF7},"TEST DIL,SIL");
  Bytes(ICTestReg(RT_U16,14,3),{0x66,0x44,0x85,0xF3},"TEST BX,R14W");
  Bytes(ICTestReg(RT_I32,3,14),{0x41,0x85,0xDE},"TEST R14D,EBX");
  Bytes(ICTestReg(RT_I64,14,15),{0x4D,0x85,0xF7},"TEST R15,R14");
  Check(!ICTestReg(RT_F64,6,7).count,"TEST rejects floating point");
  Check(!ICTestReg(RT_U64,16,1).count && !ICTestReg(RT_U8,1,16).count,
        "TEST rejects invalid registers");
  const auto test=CMemOp::TestReg;
  Bytes(ICModr1(test,RT_U8,5,16,0,16,6),{0x40,0x84,0x75,0x10},
        "TEST byte [RBP+16],SIL");
  Bytes(ICModr1(test,RT_U16,13,12,2,0,15),{0x66,0x47,0x85,0x7C,0xA5,0},
        "TEST word [R13+R12*4],R15W");
  Bytes(ICModr1(test,RT_I32,CMEM_RIP,16,0,-4,6),{0x85,0x35,0xFC,0xFF,0xFF,0xFF},
        "TEST dword [RIP-4],ESI");
  Bytes(ICModr1(test,RT_U64,5,16,0,-8,2),{0x48,0x85,0x55,0xF8},
        "TEST qword [RBP-8],RDX");
  Check(!ICModr1(test,RT_F64,5,16,0,-8,1).count &&
        !ICModr1(test,RT_U32,5,16,0,-8,16).count,"Invalid TEST memory operands");
  const auto push=CMemOp::Push;
  const auto pop=CMemOp::Pop;
  Bytes(ICModr1(pop,RT_F64,5,16,0,-8),{0x48,0x8F,0x45,0xF8},"POP qword [RBP-8]");
  Bytes(ICModr1(pop,RT_F64,10,15,3,16),{0x4B,0x8F,0x44,0xFA,0x10},
        "POP qword [R10+R15*8+16]");
  Bytes(ICModr1(pop,RT_I64,CMEM_RIP,16,0,64),{0x48,0x8F,0x05,64,0,0,0},
        "POP qword [RIP+64]");
  Bytes(ICModr1(pop,RT_I32,5),{},"Reject narrow POP");
  Bytes(ICModr1(pop,RT_F64,5,16,0,0,1),{},"Reject invalid POP group");
  Bytes(ICModr1(store,RT_I64,CMEM_RIP,16,0,128),
        {0x48,0x89,0x05,0x80,0,0,0},"MOV qword [RIP+128],RAX");
  Bytes(ICModr1(store,RT_I16,CMEM_RIP,16,0,-8),
        {0x66,0x89,0x05,0xF8,0xFF,0xFF,0xFF},"MOV word [RIP-8],AX");
  Bytes(ICModr1(store,RT_I16,CMEM_RIP,16,0,-8,1),
        {0x66,0x89,0x0D,0xF8,0xFF,0xFF,0xFF},"MOV word [RIP-8],CX");
  Bytes(ICModr1(store,RT_U8,CMEM_RIP,16,0,128,4),
        {0x40,0x88,0x25,0x80,0,0,0},"MOV byte [RIP+128],SPL");
  const auto store_imm=CMemOp::StoreImm;
  Bytes(ICModr1(store_imm,RT_I64,CMEM_RIP,16,0,-4),
        {0x48,0xC7,0x05,0xFC,0xFF,0xFF,0xFF},"MOV qword [RIP-4],imm32");
  Bytes(ICModr1(store_imm,RT_U16,CMEM_RIP,16,0,8),
        {0x66,0xC7,0x05,8,0,0,0},"MOV word [RIP+8],imm16");
  Bytes(ICModr1(store_imm,RT_I8,CMEM_RIP,16,0,1),
        {0xC6,0x05,1,0,0,0},"MOV byte [RIP+1],imm8");
  Bytes(ICModr1(store_imm,RT_I8,5,16,0,-1),{0xC6,0x45,0xFF},
        "MOV byte [RBP-1],imm8");
  Bytes(ICModr1(store_imm,RT_I16,5,16,0,-2),{0x66,0xC7,0x45,0xFE},
        "MOV word [RBP-2],imm16");
  Bytes(ICModr1(store_imm,RT_U32,5,16,0,-4),{0xC7,0x45,0xFC},
        "MOV dword [RBP-4],imm32");
  Bytes(ICModr1(store_imm,RT_I64,5,16,0,-256),
        {0x48,0xC7,0x85,0,0xFF,0xFF,0xFF},"MOV qword [RBP-256],imm32");
  Check(!ICModr1(store_imm,RT_F64,5,16,0,-8).count,
        "Reject floating immediate store");
  const auto add8 = CMemOp::UpdateImm8, add_full = CMemOp::UpdateImmFull;
  Bytes(ICModr1(add8, RT_U8, 7, 16, 0, 1), {0x80, 0x47, 0x01},
        "ADD byte [RDI+1],imm8");
  Bytes(ICModr1(add_full, RT_U16, 7, 12, 1, 0), {0x66, 0x42, 0x81, 0x04, 0x67},
        "ADD word [RDI+R12*2],imm16");
  Bytes(ICModr1(add8, RT_I32, 13, 16, 0, 0), {0x41, 0x83, 0x45, 0x00},
        "ADD dword [R13],imm8");
  Bytes(ICModr1(add_full, RT_U32, 7, 16, 0, 4), {0x81, 0x47, 0x04},
        "ADD dword [RDI+4],imm32");
  Check(!ICModr1(add_full, RT_F64, 7, 16, 0, 0).count,
        "Reject floating immediate add");
  Bytes(ICModr1(add8,RT_I64,6,16,0,16,6),{0x48,0x83,0x76,0x10},
        "XOR qword [RSI+16],imm8");
  Bytes(ICModr1(add_full,RT_U16,7,16,0,2,4),{0x66,0x81,0x67,2},
        "AND word [RDI+2],imm16");
  Bytes(ICModr1(add8,RT_U8,13,16,0,0,1),{0x41,0x80,0x4D,0},
        "OR byte [R13],imm8");
  const auto bit_update=CMemOp::UpdateBit;
  Bytes(ICModr1(bit_update,RT_U32,6,16,0,16,5),{0x0F,0xBA,0x6E,16},
        "BTS dword [RSI+16],imm8");
  Bytes(ICModr1(bit_update,RT_I64,13,12,3,8,6),{0x4B,0x0F,0xBA,0x74,0xE5,8},
        "BTR qword [R13+R12*8+8],imm8");
  Bytes(ICModr1(bit_update,RT_U32,CMEM_RIP,16,0,4,7),{0x0F,0xBA,0x3D,4,0,0,0},
        "BTC dword [RIP+4],imm8");
  Check(!ICModr1(bit_update,RT_U8,6,16,0,0,5).count &&
        !ICModr1(bit_update,RT_U32,6,16,0,0,4).count &&
        !ICModr1(add8,RT_U32,6,16,0,0,7).count,"Invalid update modes");
  const auto update = CMemOp::Update;
  Bytes(ICUpdateReg(IC_ADD, 11, 0), {0x49, 0x01, 0xC3}, "ADD R11,RAX");
  Bytes(ICUpdateReg(IC_SUB, 6, 15), {0x4C, 0x29, 0xFE}, "SUB RSI,R15");
  Bytes(ICUpdateReg(IC_AND, 14, 10), {0x4D, 0x21, 0xD6}, "AND R14,R10");
  Check(!ICUpdateReg(IC_MUL, 6, 7).count && !ICUpdateReg(IC_ADD, 6, 16).count &&
            !ICUpdateReg(IC_SUB, 16, 7).count,
        "Reject invalid register updates");
  Bytes(ICModr1(update,RT_I64,CMEM_RIP,16,0,-8,IC_ADD),
        {0x48,0x01,0x05,0xF8,0xFF,0xFF,0xFF},"ADD qword [RIP-8],RAX");
  Bytes(ICModr1(update,RT_U64,CMEM_RIP,16,0,128,IC_XOR),
        {0x48,0x31,0x05,0x80,0,0,0},"XOR qword [RIP+128],RAX");
  Check(!ICModr1(update,RT_I16,CMEM_RIP,16,0,0,IC_ADD).count,
        "Reject narrow update");
  Check(!ICModr1(update,RT_I64,CMEM_RIP,16,0,0,IC_MUL).count,
        "Reject multiply update");
  Bytes(ICModr1(push,RT_I64,5,16,0,-8),{0x48,0xFF,0x75,0xF8},
        "PUSH qword [RBP-8]");
  Bytes(ICModr1(push,RT_F64,13,12,3,128),
        {0x4B,0xFF,0xB4,0xE5,0x80,0,0,0},"PUSH qword [R13+R12*8+128]");
  Bytes(ICModr1(push,RT_I64,CMEM_RIP,16,0,-8),{0x48,0xFF,0x35,0xF8,0xFF,0xFF,0xFF},
        "PUSH qword [RIP-8]");
  Bytes(ICModr1(load,RT_I16,CMEM_RIP,16,0,128,3),
        {0x48,0x0F,0xBF,0x1D,0x80,0,0,0},"MOVSX RBX,word [RIP+128]");
  Bytes(ICModr1(load,RT_U32,CMEM_RIP,16,0,128,3),
        {0x8B,0x1D,0x80,0,0,0},"MOV EBX,dword [RIP+128]");
  Check(!ICModr1(push,RT_I16,5,16,0,0).count,"Reject narrow memory PUSH");
  const auto flt_load=CMemOp::FltLoad;
  Bytes(ICModr1(flt_load,RT_F64,5,16,0,-8),{0xDD,0x45,0xF8},"FLD qword [RBP-8]");
  Bytes(ICModr1(flt_load,RT_F64,13,12,3,128),
        {0x43,0xDD,0x84,0xE5,0x80,0,0,0},"FLD qword [R13+R12*8+128]");
  const auto flt_arith=CMemOp::FltArith;
  Bytes(ICModr1(flt_arith,RT_F64,5,16,0,-8,4),{0xDC,0x65,0xF8},"FSUB qword [RBP-8]");
  Bytes(ICModr1(flt_arith,RT_F64,0,16,0,8,6),{0xDC,0x70,8},"FDIV qword [RAX+8]");
  const auto flt_store=CMemOp::FltStore;
  Bytes(ICModr1(flt_store,RT_F64,2,16,0,0),{0xDD,0x1A},"FSTP qword [RDX]");
  Bytes(ICModr1(flt_store,RT_F64,5,16,0,-8),{0xDD,0x5D,0xF8},"FSTP qword [RBP-8]");

  Bytes(ICModr1(store,RT_I8,0,1,1,0),{0x88,0x04,0x48},"Store byte");
  Bytes(ICModr1(store,RT_U8,12,16,0,0),{0x41,0x88,0x04,0x24},
        "Store byte R12");
  Bytes(ICModr1(store,RT_I16,9,10,2,0x12345678),
        {0x66,0x43,0x89,0x84,0x91,0x78,0x56,0x34,0x12},
        "Store word prefix precedes REX");
  Bytes(ICModr1(store,RT_U16,5,16,0,0),{0x66,0x89,0x45,0},
        "Store word RBP");
  Bytes(ICModr1(store,RT_I32,13,16,0,128),
        {0x41,0x89,0x85,0x80,0,0,0},"Store dword extended disp32");
  Bytes(ICModr1(store,RT_U32,6,16,0,-128),{0x89,0x46,0x80},
        "Store dword negative disp8");
  Bytes(ICModr1(store,RT_I64,4,12,3,0),{0x4A,0x89,0x04,0xE4},
        "Store qword RSP plus R12 index");
  Bytes(ICModr1(store,RT_U64,7,16,0,0),{0x48,0x89,0x07},"Store U64");
  Bytes(ICModr1(store,RT_F64,12,13,3,-4),{0x4B,0x89,0x44,0xEC,0xFC},
        "Store raw F64");

  Check(!ICModr1(lea,RT_I64,17,16,0,0).count,"Reject invalid base");
  Check(!ICModr1(lea,RT_I64,CMEM_RIP,0,0,0).count,"Reject indexed RIP operand");
  Check(!ICModr1(lea,RT_I64,0,17,0,0).count,"Reject invalid index");
  Check(!ICModr1(lea,RT_I64,0,4,0,0).count,"Reject RSP index");
  Check(!ICModr1(lea,RT_I64,0,1,4,0).count,"Reject invalid scale");
  Check(!ICModr1(lea,RT_I64,0,16,1,0).count,"Reject scale without index");
  Check(!ICModr1(lea,RT_I32,0,16,0,0).count,"Reject narrow LEA result");
  Check(!ICModr1(lea,RT_F64,0,16,0,0).count,"Reject float LEA result");
  Check(!ICModr1(load,RT_U0,0,16,0,0).count,"Reject void load");
  Check(!ICModr1(store,RT_AGGREGATE,0,16,0,0).count,"Reject aggregate store");
  Bytes(ICModr1(load,RT_I64,5,16,0,-128,1),{0x48,0x8B,0x4D,0x80},
        "MOV RCX from frame disp8");
  Bytes(ICModr1(load,RT_I64,5,16,0,128,1),{0x48,0x8B,0x8D,0x80,0,0,0},
        "MOV RCX from frame disp32");
  Check(!ICModr1(static_cast<CMemOp>(255),RT_I64,0,16,0,0).count,
        "Reject invalid memory operation");
}

void BinaryBytes()
{
  constexpr auto imm=COptRhsKind::Imm32,reg=COptRhsKind::Reg,
                 memory=COptRhsKind::Memory;
  Bytes(ICBinaryRhs(IC_ADD,{imm,127,0}),{0x48,0x83,0xC0,0x7F},"ADD imm8");
  Bytes(ICBinaryRhs(IC_SUB,{imm,-128,0}),{0x48,0x83,0xE8,0x80},"SUB imm8");
  Bytes(ICBinaryRhs(IC_OR,{imm,128,0}),{0x48,0x81,0xC8,0x80,0,0,0},
        "OR imm32");
  Bytes(ICBinaryRhs(IC_AND,{imm,-129,0}),
        {0x48,0x81,0xE0,0x7F,0xFF,0xFF,0xFF},"AND negative imm32");
  Bytes(ICBinaryRhs(IC_XOR,{imm,INT32_MIN,0}),{0x48,0x81,0xF0,0,0,0,0x80},
        "XOR signed imm32 minimum");
  Bytes(ICBinaryRhs(IC_LESS,{imm,INT32_MAX,0}),
        {0x48,0x81,0xF8,0xFF,0xFF,0xFF,0x7F},"CMP signed imm32 maximum");
  Bytes(ICBinaryRhs(IC_MUL,{imm,-8,0}),{0x48,0x6B,0xC0,0xF8},"IMUL imm8");
  Bytes(ICBinaryRhs(IC_MUL,{imm,256,0}),{0x48,0x69,0xC0,0,1,0,0},
        "IMUL imm32");
  Bytes(ICBinaryRhs(IC_ADD,{reg,0,15}),{0x49,0x03,0xC7},"ADD R15");
  Bytes(ICBinaryRhs(IC_SUB,{reg,0,1}),{0x48,0x2B,0xC1},"SUB RCX");
  Bytes(ICMulReg(false,12),{0x49,0xF7,0xEC},"IMUL R12");
  Bytes(ICMulReg(true,9),{0x49,0xF7,0xE1},"MUL R9");
  Bytes(ICMulReg(false,1),{0x48,0xF7,0xE9},"IMUL RCX");
  Bytes(ICMulReg(true,3),{0x48,0xF7,0xE3},"MUL RBX");
  Check(!ICMulReg(false,16).count && !ICBinaryRhs(IC_MUL,{reg,0,12}).count,
        "Invalid or low-half-only register product");
  Bytes(ICBinaryRhs(IC_EQU_EQU,{reg,0,13}),{0x49,0x3B,0xC5},"CMP R13");
  Bytes(ICBinaryRhs(IC_AND,{reg,0,14}),{0x49,0x23,0xC6},"AND R14");
  Bytes(ICBinaryRhs(IC_OR,{reg,0,14}),{0x49,0x0B,0xC6},"OR R14");
  Bytes(ICBinaryRhs(IC_XOR,{reg,0,14}),{0x49,0x33,0xC6},"XOR R14");
  Bytes(ICBinaryRhs(IC_ADD,{memory,-128,5}),{0x48,0x03,0x45,0x80},
        "ADD frame disp8");
  Bytes(ICBinaryRhs(IC_ADD,{memory,0,6}),{0x48,0x03,0x06},"ADD RAX,[RSI]");
  Bytes(ICBinaryRhs(IC_SUB,{memory,0,13}),{0x49,0x2B,0x45,0},"SUB RAX,[R13]");
  Bytes(ICBinaryRhs(IC_AND,{memory,0,CMEM_RIP}),{0x48,0x23,0x05,0,0,0,0},
        "AND RAX,[RIP] leaves four bytes for the relocation");
  Bytes(ICBinaryRhs(IC_XOR,{memory,-16,CMEM_RIP}),{0x48,0x33,0x05,0xF0,0xFF,0xFF,0xFF},
        "XOR RAX,[RIP-16]");
  Bytes(ICBinaryRhs(IC_SUB,{memory,-129,5}),
        {0x48,0x2B,0x85,0x7F,0xFF,0xFF,0xFF},"SUB frame disp32");
  Check(!ICBinaryRhs(IC_MUL,{memory,128,5}).count,
        "A memory product needs the full RDX:RAX result");
  Bytes(ICBinaryRhs(IC_GREATER,{memory,0,5}),{0x48,0x3B,0x45,0},
        "CMP frame zero displacement");
  Bytes(ICBinaryRhs(IC_ADD,{memory,-8,12,13,3}),{0x4B,0x03,0x44,0xEC,0xF8},
        "ADD from indexed memory using extended registers");
  Bytes(ICBinaryRhs(IC_GREATER,{memory,-8,12,13,3},13),
        {0x4F,0x3B,0x6C,0xEC,0xF8},"CMP register against indexed memory");
  for (auto op:{IC_EQU_EQU,IC_NOT_EQU,IC_LESS,IC_GREATER_EQU,IC_GREATER,
               IC_LESS_EQU})
    Bytes(ICBinaryRhs(op,{reg,0,12}),{0x49,0x3B,0xC4},
          "All comparison forms emit CMP, not SETcc");
  Check(!ICBinaryRhs(IC_ADD,{reg,0,16}).count,"Reject invalid RHS register");
  Check(!ICBinaryRhs(IC_ADD,{}).count,"Reject generic stack operand");
  Check(!ICBinaryRhs(IC_DIV,{imm,3,0}).count,"Reject division");
  Check(!ICBinaryRhs(IC_SHL,{reg,0,12}).count,"Reject variable shift");
  Check(!ICBinaryRhs(IC_AND_AND,{memory,8,5}).count,"Reject logical operator");
}

struct CProbe
{
  std::vector<CIntermediateCode> code;

  uint32_t Add(CICode op,CRawType type,uint32_t left=NO_IC,
               uint32_t right=NO_IC,uint64_t data=0)
  {
    code.push_back({data,left,right,op,type,false,false,true});
    return code.size()-1;
  }

  uint32_t Int(uint64_t value,CRawType type=RT_I64)
  {
    return Add(IC_IMM_I64,type,NO_IC,NO_IC,value);
  }

  uint32_t Frame(CRawType type,int32_t disp,uint8_t reg=0)
  {
    auto address=Add(IC_RBP,RT_I64,NO_IC,NO_IC,uint64_t(int64_t(disp)));
    auto value=Add(IC_DEREF,type,address);
    code[value].local_reg=reg;
    if (!reg)
      code[value].address={NO_IC,NO_IC,disp,0,true};
    return value;
  }

  void Run()
  {
    OptPass5(code.data(),code.size());
  }

  void Choice(uint32_t i,COptRhsKind kind,int32_t disp,uint8_t reg,
              const char *name)
  {
    const auto &r=code[i].rhs;
    Check(r.kind==kind && r.disp==disp && r.reg==reg,name);
  }
};

void RemainderMasks()
{
  CProbe p;
  auto x=p.Frame(RT_U64,16);
  auto op=p.Add(IC_AND,RT_U64,x,NO_IC);
  auto &node=p.code[op];
  uint32_t operand;
  uint64_t mask;
  for (uint64_t bits:{0ULL,1ULL,3ULL,0xFFFFFFFFULL}) {
    node.data=bits;
    Check(OptAndBranchImm(p.code.data(),node,operand,mask) &&
          operand==x && mask==bits,"Unsigned remainder mask on the AND node");
  }
  node.data=0x1FFFFFFFFULL;
  Check(!OptAndBranchImm(p.code.data(),node,operand,mask),"Keep all 33 mask bits");
}

void FoldedLoads()
{
  CProbe p;
  auto call=p.Add(IC_CALL,RT_I64,NO_IC,0);
  auto wide=p.Int(0x123456789);
  auto byte=p.Frame(RT_I8,-1);
  auto cast=p.Add(IC_HOLYC_TYPECAST,RT_U8,p.Frame(RT_I64,-16));
  auto global=p.Add(IC_DEREF,RT_I64,p.Add(IC_GLBL_ADDR,RT_I64));
  auto indirect=p.Add(IC_DEREF,RT_U16,call);
  auto bits=p.Add(IC_XOR,RT_I64,wide,call);
  auto product=p.Add(IC_MUL,RT_I64,call,wide);
  auto sum=p.Add(IC_ADD,RT_I64,call,byte);
  auto diff=p.Add(IC_SUB,RT_I64,cast,call);
  auto cmp=p.Add(IC_LESS,RT_I64,call,global);
  auto nested=p.Add(IC_ADD,RT_I64,bits,product);
  auto ptr=p.Add(IC_DIV,RT_I64,call,indirect);
  p.Run();
  Check(p.code[bits].folded_arg==1 && p.code[product].folded_arg==2,
        "A wide literal on either side needs no stack slot");
  Check(p.code[sum].folded_arg==2 && p.code[diff].folded_arg==1 &&
        p.code[cmp].folded_arg==2,"Fold byte, cast and global loads");
  Check(!p.code[nested].folded_arg && !p.code[ptr].folded_arg,
        "Keep computed operands and indirect addresses live");
  p.Add(IC_ASM,RT_U0);
  p.Run();
  Check(!p.code[bits].folded_arg && !p.code[sum].folded_arg,
        "Clear both load choices when register optimization is disabled");
}

void OperandSelection()
{
  constexpr auto imm=COptRhsKind::Imm32,reg=COptRhsKind::Reg,
                 memory=COptRhsKind::Memory,stack=COptRhsKind::Stack;
  CProbe p;
  auto left=p.Add(IC_CALL,RT_I64,NO_IC,0);
  auto small=p.Int(uint64_t(-129)),large=p.Int(0x100000000ULL);
  auto zero_extended=p.Int(0xFFFFFFFFULL,RT_U64);
  auto sign_extended=p.Int(UINT64_MAX,RT_U64);
  auto frame64=p.Frame(RT_I64,-8),frameu=p.Frame(RT_U64,24);
  auto narrow=p.Frame(RT_U16,-10),floating=p.Frame(RT_F64,-24);
  auto allocated=p.Frame(RT_U64,-32,15);
  auto narrow_reg=p.Frame(RT_I32,-36,10);
  auto badreg=p.Frame(RT_I64,-40,9);
  auto invalid=p.Frame(RT_I64,-48);
  p.code[invalid].address.valid=false;
  auto computed=p.Frame(RT_I64,-56);
  p.code[computed].address.index=left;
  auto nonframe=p.Frame(RT_I64,-64);
  p.code[nonframe].address.base=left;
  auto wide_offset=p.Frame(RT_I64,-72);
  p.code[wide_offset].address.disp=-80;
  auto converted=p.Add(IC_TO_I64,RT_I64,floating);
  auto call_rhs=p.Add(IC_CALL,RT_I64,NO_IC,0);
  auto add=p.Add(IC_ADD,RT_I64,left,frame64);
  auto sub=p.Add(IC_SUB,RT_I64,left,allocated);
  auto mul=p.Add(IC_MUL,RT_I64,left,small);
  auto cmp=p.Add(IC_GREATER,RT_I64,left,frameu);
  auto bit=p.Add(IC_XOR,RT_U64,left,sign_extended);
  auto divide=p.Add(IC_DIV,RT_I64,left,small);
  auto remainder=p.Add(IC_MOD,RT_U64,left,frameu);
  auto shift=p.Add(IC_SHR,RT_U64,left,allocated);
  auto narrow_add=p.Add(IC_ADD,RT_I64,left,narrow_reg);
  auto indexed=p.Frame(RT_I64,-88),base=p.Frame(RT_I64,-96,12);
  auto index=p.Frame(RT_I64,-104,13);
  p.code[indexed].address={base,index,-8,3,true};
  auto indexed_op=p.Add(IC_ADD,RT_I64,left,indexed);
  auto left_frame=p.Add(IC_SUB,RT_I64,frame64,call_rhs);
  auto left_reg=p.Add(IC_SHR,RT_U64,allocated,call_rhs);
  auto left_index=p.Add(IC_DIV,RT_I64,indexed,call_rhs);
  auto left_narrow=p.Add(IC_LESS,RT_I64,narrow,call_rhs);
  auto mask=p.Add(IC_AND,RT_U64,frameu,large);
  auto ptr=p.Add(IC_DEREF,RT_I64,base);
  auto byte=p.Add(IC_DEREF,RT_U8,index);
  auto indirect=p.Add(IC_DEREF,RT_I64,frame64);
  auto address=p.Add(IC_GLBL_ADDR,RT_I64);
  auto global=p.Add(IC_DEREF,RT_I64,address);
  auto field=p.Add(IC_DEREF,RT_U32,address);
  p.code[field].address={address,NO_IC,12,0,true};
  auto read=p.Add(IC_ADD,RT_I64,ptr,call_rhs);
  auto subptr=p.Add(IC_SUB,RT_I64,call_rhs,ptr);
  auto read_byte=p.Add(IC_DIV,RT_I64,byte,call_rhs);
  auto read_global=p.Add(IC_AND,RT_I64,global,call_rhs);
  auto read_field=p.Add(IC_GREATER,RT_I64,field,call_rhs);
  p.Run();
  p.Choice(add,memory,-8,5,"Direct I64 frame RHS");
  p.Choice(sub,reg,0,15,"Promoted register RHS");
  p.Choice(mul,imm,-129,0,"Signed32 immediate RHS");
  p.Choice(cmp,memory,24,5,"Direct U64 argument RHS");
  p.Choice(bit,imm,-1,0,"Unsigned sign-extended immediate bits");
  p.Choice(divide,imm,-129,0,"Signed immediate divisor");
  p.Choice(remainder,memory,24,5,"Frame remainder divisor");
  p.Choice(shift,reg,0,15,"Promoted shift count");
  p.Choice(narrow_add,reg,0,10,"Promoted narrow RHS retains all register bits");
  p.Choice(indexed_op,memory,-8,12,"Direct indexed I64 RHS");
  p.Choice(left_frame,memory,-8,5,"Fold a frame value after a call");
  p.Choice(left_reg,reg,0,15,"Fold a promoted left shift operand");
  p.Choice(left_index,memory,-8,12,"Use a direct indexed dividend");
  p.Choice(left_narrow,memory,-10,5,"Extend a narrow left comparison operand");
  p.Choice(mask,memory,24,5,"Load the wide mask before reading memory");
  p.Choice(read,memory,0,12,"Bare register base on the left");
  p.Choice(subptr,memory,0,12,"Bare register base on the right");
  p.Choice(read_byte,memory,0,13,"Narrow load from a zero displacement");
  p.Choice(read_global,memory,0,CMEM_RIP,"Global operand needs RIP validation");
  p.Choice(read_field,memory,12,CMEM_RIP,"Preserve field offset until relocation");
  Check(p.code[read].rhs.from_left && !p.code[subptr].rhs.from_left &&
        p.code[read_global].rhs.from_left && p.code[read_field].rhs.from_left,
        "Keep operand order for direct pointers and globals");
  for (auto i:{left_frame,left_reg,left_index,left_narrow,mask})
    Check(p.code[i].rhs.from_left,"Mark the selected operand as ARG1");
  Check(!p.code[indexed_op].rhs.from_left && p.code[left_index].rhs.index==13 &&
        p.code[left_index].rhs.shift==3,"Keep the same index on either side");
  Check(p.code[indexed_op].rhs.index==13 && p.code[indexed_op].rhs.shift==3 &&
        p.code[indexed_op].right==indexed,"Indices use the allocated register and original scale");
  Check(p.code[add].left==left && p.code[add].right==frame64 &&
        p.code[left].code==IC_CALL && p.code[frame64].code==IC_DEREF,
        "Operand selection does not alter evaluation tree");

  std::vector<uint32_t> rejected;
  rejected.push_back(p.Add(IC_ADD,RT_I64,indirect,call_rhs));
  rejected.push_back(p.Add(IC_SUB,RT_I64,call_rhs,byte));
  for (auto r:{large,zero_extended,narrow,floating,badreg,invalid,computed,
               nonframe,wide_offset,converted,call_rhs})
    rejected.push_back(p.Add(IC_ADD,RT_I64,left,r));
  for (auto op:{IC_POWER,IC_AND_AND,IC_OR_OR,
               IC_XOR_XOR,IC_ASSIGN,IC_ADD_EQU,IC_MIN_I64})
    rejected.push_back(p.Add(op,RT_I64,left,small));
  rejected.push_back(p.Add(IC_ADD,RT_F64,left,small));
  rejected.push_back(p.Add(IC_ADD,RT_I64,floating,small));
  auto chain=p.Add(IC_LESS,RT_I64,left,small);
  p.code[chain].chain=true;
  auto link=p.Add(IC_LESS,RT_I64,left,small);
  p.code[link].cmp_link=true;
  rejected.push_back(chain);
  rejected.push_back(link);
  rejected.push_back(p.Add(IC_ADD,RT_I64,chain,small));
  rejected.push_back(p.Add(IC_ADD,RT_I64,left,link));
  rejected.push_back(p.Add(IC_ADD,RT_I64,NO_IC,small));
  rejected.push_back(p.Add(IC_ADD,RT_I64,left,NO_IC));
  for (auto l:{badreg,invalid,computed,nonframe,wide_offset,converted,chain,link})
    rejected.push_back(p.Add(IC_ADD,RT_I64,l,call_rhs));
  rejected.push_back(p.Add(IC_AND,RT_U64,frameu,NO_IC));
  rejected.push_back(p.Add(IC_OR,RT_I64,frame64,call_rhs));
  p.code.back().locked=true;
  rejected.push_back(p.Add(IC_SUB,RT_I64,frame64,call_rhs));
  p.code.back().asm_distance=true;
  p.Run();
  for (auto i:rejected)
    p.Choice(i,stack,0,0,"Operand cannot share the arithmetic instruction");

  // Re-running the pass clears stale annotations around stack changes.
  for (auto op:{IC_ASM,IC_SET_RSP}) {
    CProbe q;
    auto a=q.Frame(RT_I64,-8),b=q.Int(5);
    auto node=q.Add(IC_XOR,RT_I64,a,b);
    auto call=q.Add(IC_CALL,RT_I64,NO_IC,0);
    auto delayed=q.Add(IC_XOR,RT_I64,a,call);
    q.Run();
    q.Choice(node,imm,5,0,"Initial eligible annotation");
    Check(q.code[delayed].rhs.from_left,"Initial folded left operand");
    q.Add(op,RT_U0);
    q.Run();
    q.Choice(node,stack,0,0,"Opaque stack operation disables selection");
    Check(!q.code[delayed].rhs.from_left && q.code[delayed].rhs.kind==stack,
          "Reset the left operand after an opaque operation");
  }
}

void AddressSelection()
{
  for (auto op:{IC_CARRY,IC_GET_RFLAGS,IC_SET_RFLAGS}) {
    CProbe p;
    auto a=p.Frame(RT_I64,-8),b=p.Int(5);
    auto expr=p.Add(IC_XOR,RT_I64,a,b);
    p.Add(op,op==IC_SET_RFLAGS?RT_U0:RT_I64,op==IC_SET_RFLAGS?expr:NO_IC);
    OptPass4(p.code.data(),p.code.size());
    p.Run();
    Check(p.code[a].address.valid,"Flag intrinsics allow frame operands");
    p.Choice(expr,COptRhsKind::Imm32,5,0,"Flag intrinsics allow immediates");
  }
  {
    CProbe p;
    auto field=p.Frame(RT_I64,-8);
    auto expr=p.Add(IC_XOR,RT_I64,field,p.Int(17));
    auto wait=p.Add(IC_ASM,RT_U0);
    p.code[wait].asm_reg_safe=true;
    OptPass4(p.code.data(),p.code.size());
    p.Run();
    Check(p.code[field].address.valid && p.code[field].address.disp==-8,
          "PAUSE leaves frame operands available");
    p.Choice(expr,COptRhsKind::Imm32,17,0,"PAUSE allows an immediate operand");
  }
  CProbe p;
  auto frame=p.Add(IC_RBP,RT_I64,NO_IC,NO_IC,uint64_t(-160));
  auto index=p.Add(IC_CALL,RT_I64,NO_IC,0);
  auto scaled=p.Add(IC_SHL_CONST,RT_I64,index,p.Int(3),3);
  auto cast=p.Add(IC_HOLYC_TYPECAST,RT_I64,frame);
  auto sum=p.Add(IC_ADD,RT_I64,cast,scaled);
  auto member=p.Add(IC_ADD_CONST,RT_I64,sum,p.Int(4),4);
  auto load=p.Add(IC_DEREF,RT_I32,member);
  auto direct=p.Add(IC_DEREF,RT_U8,frame);
  auto base=p.Add(IC_CALL,RT_I64,NO_IC,0);
  auto dynsum=p.Add(IC_ADD,RT_I64,base,scaled);
  auto negative=p.Add(IC_SUB_CONST,RT_I64,dynsum,p.Int(9),9);
  auto dyn=p.Add(IC_DEREF,RT_U16,negative);
  auto extra=p.Add(IC_ADD,RT_I64,dynsum,index);
  auto nested=p.Add(IC_DEREF,RT_I64,extra);
  auto huge=p.Add(IC_ADD_CONST,RT_I64,frame,p.Int(INT32_MIN),
                  uint64_t(int64_t(INT32_MIN)));
  auto overflow=p.Add(IC_DEREF,RT_I64,huge);
  auto floatbase=p.Add(IC_IMM_F64,RT_F64);
  auto wrong=p.Add(IC_DEREF,RT_I64,floatbase);
  auto promoted=p.Add(IC_DEREF,RT_I64,frame);
  p.code[promoted].local_reg=12;
  auto chain=p.Add(IC_ADD,RT_I64,base,index);
  p.code[chain].cmp_link=true;
  auto linked=p.Add(IC_DEREF,RT_I64,chain);
  OptPass4(p.code.data(),p.code.size());
  auto addr=p.code[load].address;
  Check(addr.valid && addr.base==NO_IC && addr.index==index &&
        addr.shift==3 && addr.disp==-156,"Frame SIB member displacement");
  addr=p.code[direct].address;
  Check(addr.valid && addr.base==NO_IC && addr.index==NO_IC &&
        addr.disp==-160,"Direct frame address");
  addr=p.code[dyn].address;
  Check(addr.valid && addr.base==base && addr.index==index &&
        addr.shift==3 && addr.disp==-9,"Dynamic scaled address with subtraction");
  addr=p.code[nested].address;
  Check(addr.valid && addr.base==dynsum && addr.index==index &&
        !addr.shift,"Second index retains left subtree");
  Check(p.code[base].code==IC_CALL && p.code[index].code==IC_CALL &&
        p.code[member].left==sum,"Address analysis retains evaluation tree");
  for (auto node:{overflow,wrong,promoted,linked})
    Check(!p.code[node].address.valid,"Unsafe address remains unmodified");
  for (auto op:{IC_ASM,IC_SET_RSP}) {
    CProbe q;
    auto a=q.Frame(RT_I64,-8);
    q.Add(op,RT_U0);
    auto base=q.Add(IC_GLBL_ADDR,RT_I64);
    auto field=q.Add(IC_ADD_CONST,RT_I64,base,q.Int(17),17);
    auto byte=q.Add(IC_DEREF,RT_U8,field);
    auto word=q.Add(IC_DEREF,RT_I64,field);
    auto flags=q.Add(IC_AND,RT_I64,word,q.Int(4));
    auto other=q.Add(IC_DEREF,RT_I64,field);
    auto indexed=q.Add(IC_ADD,RT_I64,field,a);
    auto array=q.Add(IC_DEREF,RT_U8,indexed);
    auto inc=q.Add(IC_DEREF,RT_I8,field);
    auto dec=q.Add(IC_DEREF,RT_U16,field);
    auto scaled=q.Add(IC_DEREF,RT_I64,field);
    q.Add(IC__PP,RT_I8,inc,NO_IC,1);
    q.Add(IC_MM_,RT_U16,dec,NO_IC,1);
    q.Add(IC_PP_,RT_I64,scaled,NO_IC,8);
    q.Add(IC_BR_ZERO,RT_U0,byte);
    q.Add(IC_BR_NOT_ZERO,RT_U0,flags);
    q.Add(IC_BR_NOT_ZERO,RT_U0,array);
    OptPass4(q.code.data(),q.code.size());
    Check(!q.code[a].address.valid,"Opaque stack operation disables address folding");
    for (auto i:{byte,word,inc,dec}) {
      const auto &addr=q.code[i].address;
      Check(addr.valid && addr.base==base && addr.disp==17 && addr.index==NO_IC,
            "Fold a fixed field into a branch or unit update around a flag observer");
    }
    Check(!q.code[scaled].address.valid,"Keep scaled pointer arithmetic explicit");
    Check(!q.code[other].address.valid && !q.code[array].address.valid,
          "Keep other loads and computed indices explicit");
  }
}
}

int main()
{
  try {
    AddressBytes();
    BinaryBytes();
    OperandSelection();
    FoldedLoads();
    RemainderMasks();
    AddressSelection();
    std::cout<<"Operand lowering: "<<checks<<" checks passed\n";
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
