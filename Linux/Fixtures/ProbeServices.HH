#include "::/Linux/ProbeBase.HH"

// Terry A. Davis, Adam/DolDoc/MakeDoc.HC
class CDolDocGlbls
{
  CHashTable *hash;
  I64	dft_de_flags		[DOCT_TYPES_NUM],
	type_flags_nontag_invis [(DOCT_TYPES_NUM+63)/64],
	type_flags_form		[(DOCT_TYPES_NUM+63)/64],
	type_flags_data		[(DOCT_TYPES_NUM+63)/64],
	type_flags_chk_dup	[(DOCT_TYPES_NUM+63)/64],
	clean_scan_codes	[4];
  I32	dft_type_flags		[DOCT_TYPES_NUM];
};
import CDolDocGlbls doldoc;
import I64 DrvUnused(U8 drv_let=0);
import CDoc *DocBorder(CTask *task=NULL);
import I64 DocSize(CDoc *doc);
import I64 DCSize(CDC *dc);
import I64 TaskMemAlloced(CTask *task=NULL,Bool override_validate=FALSE);
import I64 TaskMemUsed(CTask *task=NULL,Bool override_validate=FALSE);
import F64 LowPass1(F64 a,F64 y0,F64 y,F64 dt=1.0);
import CMathODE *ODENew(I64 n,F64 max_tolerance=1e-6,I64 flags=0);
import Bool ODEPause(CMathODE *ode,Bool val=ON);
import U0 ODEDel(CMathODE *ode);
import I64 ODESize(CMathODE *ode);
import CMass *MassFind(CMathODE *ode,F64 x,F64 y,F64 z=0);
import U0 MassOrSpringFind(
	CMathODE *ode,CMass **res_mass,CSpring **res_spring,
	F64 x,F64 y,F64 z=0);
