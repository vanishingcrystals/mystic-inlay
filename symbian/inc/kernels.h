// KERNELS.H
//
// C linkage to the kernels written in C, Rust and Fortran.
//

#ifndef __KERNELS_H__
#define __KERNELS_H__

#include "e32std.h"
#include "../../src/c/lattice.h"
#include "../../src/c/mixer.h"

// What the Architect hands back. Mirrors `Design` in src/rust/architect.rs.
struct TDesign
	{
	TInt32 iKind;
	TInt32 iLattice;
	TInt32 iSectors;
	TInt32 iCells;
	TReal32 iInterval;
	TReal32 iMercy;
	TReal32 iSwirl;
	TReal32 iWeights[9];
	TInt32 iGrows;
	TInt32 iWarden;
	TInt32 iRemark;
	TInt32 iRemarkArg;
	TReal32 iPredTime;
	TReal32 iPredFill;
	TReal32 iTension;
	TInt32 iConsidered;
	};

// One placement, as the Architect sees it. Mirrors `Moment` in src/rust/architect.rs.
struct TMoment
	{
	TInt32 iLattice;
	TInt32 iShape;
	TReal32 iLeft;
	TReal32 iFill;
	TReal32 iContact;
	TInt32 iTurns;
	TReal32 iDread;
	TReal32 iChain;
	TReal32 iSeconds;
	};

extern "C"
	{
	// Rust: procgen.rs
	TInt32 rs_deal(TUint64* aState, TInt32 aLattice, TInt32 aSectors, const LatCell* aEmpties, TInt32 aCount, const TReal32* aWeights, TReal32 aMercy, TInt32* aRot, TInt32* aMirror);
	TReal32 rs_rand(TUint64* aState);
	void rs_skyline(TUint64* aState, TInt32 aLanes, TInt32 aHeight, TReal32 aRough, TInt32* aOut);
	// Rust: architect.rs
	TInt32 arch_size();
	void arch_init(TAny* aArchitect);
	TInt32 arch_design(TAny* aArchitect, TUint64 aSeed, TInt32 aDepth, TInt32 aKind, TDesign* aDesign, TInt16* aOut, TInt32 aMax);
	void arch_observe(TAny* aArchitect, const TMoment* aMoment, TInt32 aOnBeat);
	void arch_habit(TAny* aArchitect, TInt32 aWhat);
	void arch_finish(TAny* aArchitect, TInt32 aWon, TReal32 aSeconds, TReal32 aPeak, TReal32 aChain, TInt32 aKind);
	void arch_answer(TAny* aArchitect, TInt32 aKind);
	TReal32 arch_nudge(const TAny* aArchitect, TReal32 aFill, TReal32 aTension, TReal32* aMercy);
	TReal32 arch_skill(const TAny* aArchitect);
	// Fortran: membrane.f90
	void mb_step(TInt32 aNx, TInt32 aNy, TReal32* aU, TReal32* aV, TReal32 aC2, TReal32 aDamp);
	void mb_strike(TInt32 aNx, TInt32 aNy, TReal32* aV, TReal32 aX, TReal32 aY, TReal32 aR, TReal32 aP);
	void mb_pack(TInt32 aNx, TInt32 aNy, const TReal32* aU, TUint8* aPixels);
	void wb_rim(TInt32 aShape, TInt32 aNext, TReal32 aMorph, TInt32 aLanes, TReal32 aTime, TReal32 aBreath, TReal32* aXy);
	// C: image.c
	TUint8* img_load(const char* aPath, TInt32* aW, TInt32* aH, TInt32 aChannels);
	void img_free(TUint8* aPixels);
	}

#endif	// __KERNELS_H__

// End of File
