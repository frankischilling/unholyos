BITS 64
SECTION .text
EXTERN compiler_imports,RaiseHolyC

; SysV passes the hidden result pointer in RDI. These fixed signatures
; leave EAX free for the byte offset. The HolyC entry uses stack arguments.
%macro COMPILER_IMPORT 2
GLOBAL %1:function (%1.import_end-%1)
%1:
		MOV	EAX,%2
		JMP	CompilerImport
.import_end:
%endmacro

COMPILER_IMPORT _Z11AsmHashLoadv,0
COMPILER_IMPORT _Z11LexStmt2BinR9CCmpStateRPhR8CRawType,8
COMPILER_IMPORT _Z7ExePutSPKcS0_lPK20CLexHashTableContext,16
COMPILER_IMPORT _Z17ClassMemberLstDelP10CHashClass,24
COMPILER_IMPORT _Z14CmpAsmHashLoadP10CHashTable,32
COMPILER_IMPORT _Z13LexSourceInitR8CCmpCtrlR8CLexFilePKclS4_P10CHashTable,40
COMPILER_IMPORT _Z12LexSourceDelR8CCmpCtrl,48
COMPILER_IMPORT _Z3LexR9CCmpState,56
COMPILER_IMPORT PrsDollarCmdLinked,64
COMPILER_IMPORT MemberMetaDataCpp,72
COMPILER_IMPORT _Z11AsmHashFindPKcj,80
COMPILER_IMPORT _Z13CmpAsmHashNewv,88
COMPILER_IMPORT _Z12LexAttachDocR8CCmpCtrlR4CDocP8CLexFileP13CDocEntryBasej,96
COMPILER_IMPORT _Z6LexRawR8CCmpCtrl,104
COMPILER_IMPORT _Z17LexExpression2BinR8CCmpCtrlR8CRawType,112
COMPILER_IMPORT _Z7ExeFilePKclPK13CExeGlblAlias,120
COMPILER_IMPORT _Z15LexExceptReportRK8CCmpCtrlPKc,128
COMPILER_IMPORT EdCodeToolsCpp,144
COMPILER_IMPORT DocSpriteResourceCpp,152
COMPILER_IMPORT DocKeyCommandCpp,160
COMPILER_IMPORT DocPlainToggleCpp,168
COMPILER_IMPORT DocPickNameCpp,176
COMPILER_IMPORT EdInsWidgetWizCpp,184
COMPILER_IMPORT MakeAdam,192
COMPILER_IMPORT _Z9DocRecalcR4CDocm,200
COMPILER_IMPORT DocEntryRunCpp,208
COMPILER_IMPORT EdHexInsCpp,216
COMPILER_IMPORT DocDump,224
COMPILER_IMPORT MakeHome,232
COMPILER_IMPORT _Z10CmpCtrlNewPKclPcP10CHashTable,240
COMPILER_IMPORT CmpCtrlDelCpp,248
COMPILER_IMPORT ExeCmdLineRun,256
COMPILER_IMPORT MenuParseCpp,264

; Forward the inline HolyC arguments without adding a caller.
COMPILER_IMPORT KExePrintHC,272
COMPILER_IMPORT KCopyHC,280
COMPILER_IMPORT KMoveHC,288
COMPILER_IMPORT KScrnCastCDateDelta,296

COMPILER_IMPORT KKeyMapCtrlAltFamilyHC,304
COMPILER_IMPORT KKeyMapFamilyHC,312

STATIC CompilerImport:function (CompilerImport.end-CompilerImport)
CompilerImport:
		MOV	R11,[REL compiler_imports]
		TEST	R11,R11
		JZ	CompilerImportMissing
		MOV	R11,[R11+RAX]
		TEST	R11,R11
		JZ	CompilerImportMissing
		JMP	R11
.end:

STATIC CompilerImportMissing:function (CompilerImportMissing.end-CompilerImportMissing)
CompilerImportMissing:
		MOV	RDI,0x7478456665646E55 ; UndefExt
		JMP	RaiseHolyC
.end:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
