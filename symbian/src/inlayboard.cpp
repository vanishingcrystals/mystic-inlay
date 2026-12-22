// INLAYBOARD.CPP
//
// See INLAYBOARD.H
//

#include "inlayboard.h"
#include <math.h>

const TReal32 KBeatWindow = 0.115f;		// seconds either side of the beat
const TReal32 KBeltSpeed = 330.f;
const TReal32 KBeltGap = 9.f;
const TInt KMaxParticles = 700;

// ---- CInlayFx --------------------------------------------------------------

CInlayFx* CInlayFx::NewL(CInlayEnv& aEnv)
	{ return new (ELeave) CInlayFx(aEnv); }
CInlayFx::CInlayFx(CInlayEnv& aEnv) : iEnv(aEnv)
	{
	}
CInlayFx::~CInlayFx()
	{
	iParticles.Close();
	iPopups.Close();
	}
void CInlayFx::BurstL(TReal32 aX, TReal32 aY, const TRgba& aColour, TInt aCount, TReal32 aSpeed, TInt aKind)
	{
	for (TInt i = 0; i < aCount && iParticles.Count() < KMaxParticles; i++)
		{
		TParticle p;
		const TReal32 a = iEnv.Rand(0.f, 2.f * KPi);
		const TReal32 v = aSpeed * iEnv.Rand(0.25f, 1.f);
		p.iX = aX;
		p.iY = aY;
		p.iVx = cosf(a) * v;
		p.iVy = sinf(a) * v - aSpeed * 0.25f;
		p.iMax = p.iLife = iEnv.Rand(0.35f, 1.0f);
		p.iSize = iEnv.Rand(4.f, 13.f);
		p.iSpin = iEnv.Rand(-9.f, 9.f);
		p.iColour = aColour;
		p.iKind = aKind;
		iParticles.AppendL(p);
		}
	}
void CInlayFx::PopupL(TReal32 aX, TReal32 aY, const TDesC& aText, const TRgba& aColour, TReal32 aSize)
	{
	TPopup p;
	p.iX = aX;
	p.iY = aY;
	p.iAge = 0;
	p.iSize = aSize;
	p.iColour = aColour;
	p.iText.Copy(aText.Left(48));
	iPopups.AppendL(p);
	}
void CInlayFx::Tick(TReal32 aDelta)
	{
	for (TInt i = iParticles.Count() - 1; i >= 0; i--)
		{
		TParticle& p = iParticles[i];
		p.iLife -= aDelta;
		p.iX += p.iVx * aDelta;
		p.iY += p.iVy * aDelta;
		p.iVy += (p.iKind == 1 ? 700.f : 40.f) * aDelta;
		p.iVx *= 1.f - 1.4f * aDelta;
		if (p.iLife <= 0)
			{
			iParticles[i] = iParticles[iParticles.Count() - 1];
			iParticles.Remove(iParticles.Count() - 1);
			}
		}
	for (TInt i = iPopups.Count() - 1; i >= 0; i--)
		{
		iPopups[i].iAge += aDelta;
		iPopups[i].iY -= 42.f * aDelta;
		if (iPopups[i].iAge > 1.3f)
			{
			iPopups.Remove(i);
			}
		}
	}
void CInlayFx::Draw(CInlayGc& aGc)
	{
	for (TInt i = 0; i < iParticles.Count(); i++)
		{
		const TParticle& p = iParticles[i];
		const TReal32 k = p.iLife / p.iMax;
		if (p.iKind == 1)
			{
			const TReal32 a = p.iSpin * p.iLife;
			TReal32 t[6];
			for (TInt j = 0; j < 3; j++)
				{
				t[2 * j] = p.iX + cosf(a + j * 2.094f) * p.iSize * 0.8f;
				t[2 * j + 1] = p.iY + sinf(a + j * 2.094f) * p.iSize * 0.8f;
				}
			aGc.DrawTri(t, p.iColour.Alpha(k));
			}
		else
			{
			aGc.DrawGlow(p.iX, p.iY, p.iSize * (0.6f + k), p.iColour.Alpha(k));
			}
		}
	for (TInt i = 0; i < iPopups.Count(); i++)
		{
		const TPopup& p = iPopups[i];
		const TReal32 k = Min(1.f, (1.3f - p.iAge) * 2.f);
		const TReal32 s = p.iSize * (p.iAge < 0.12f ? 0.6f + p.iAge * 3.4f : 1.f);
		aGc.DrawText(EFontHud, p.iX + 2, p.iY + 2, s, p.iText, KRgbBlack.Alpha(k * 0.8f), EAlignCentre);
		aGc.DrawText(EFontHud, p.iX, p.iY, s, p.iText, p.iColour.Alpha(k), EAlignCentre);
		}
	}

// ---- Construction ----------------------------------------------------------

CInlayBoard* CInlayBoard::NewL(CInlayEnv& aEnv, const TLevel& aLevel)
	{
	CInlayBoard* self = new (ELeave) CInlayBoard(aEnv);
	CleanupStack::PushL(self);
	self->ConstructL(aLevel);
	CleanupStack::Pop(self);
	return self;
	}
CInlayBoard::CInlayBoard(CInlayEnv& aEnv) : CInlayControl(aEnv), iTool(EToolNone), iLastBeat(-1)
	{
	}
CInlayBoard::~CInlayBoard()
	{
	User::Free(iLevel);
	User::Free(iBoard);
	delete iFx;
	iSet.Close();
	iBelt.Close();
	iRelics.Close();
	}
void CInlayBoard::ConstructL(const TLevel& aLevel)
	{
	iLevel = static_cast<TLevel*>(User::AllocL(sizeof(TLevel)));
	Mem::Copy(iLevel, &aLevel, sizeof(TLevel));
	iBoard = static_cast<LatBoard*>(User::AllocL(sizeof(LatBoard)));
	lat_board_init(iBoard, aLevel.iLattice, aLevel.iSectors);
	lat_board_add(iBoard, iLevel->iCells, iLevel->iCount);
	iTotalCells = TReal32(iBoard->cells + aLevel.iThenCount);
	iFx = CInlayFx::NewL(iEnv);
	iDread = Max(aLevel.iDreadFloor, iEnv.iSession.iDread * 0.6f);
	iWardenTimer = 16.f;
	iSpawnIn = 0.7f;
	LayOut();
	// pin the relics to cells well apart from one another
	LatCell* empties = static_cast<LatCell*>(User::AllocL(sizeof(LatCell) * KMaxPanelCells));
	CleanupStack::PushL(static_cast<TAny*>(empties));
	const TInt n = lat_empties(iBoard, empties, KMaxPanelCells);
	for (TInt r = 0; r < aLevel.iRelics && n > 0; r++)
		{
		TRelicPin best;
		TReal32 bestScore = -1.f;
		for (TInt t = 0; t < 24; t++)
			{
			TRelicPin pin;
			Mem::FillZ(&pin, sizeof(pin));
			pin.iCell = empties[iEnv.RandInt(n)];
			TReal32 a;
			TReal32 b;
			lat_center(aLevel.iLattice, &pin.iCell, 1, &a, &b);
			lat_unit(aLevel.iLattice, aLevel.iSectors, a, b, &pin.iX, &pin.iY);
			TReal32 nearest = 30.f;
			for (TInt q = 0; q < iRelics.Count(); q++)
				{
				nearest = Min(nearest, fabsf(iRelics[q].iX - pin.iX) + fabsf(iRelics[q].iY - pin.iY));
				}
			LatCell around[4];
			const TInt k = lat_neighbours(aLevel.iLattice, aLevel.iSectors, pin.iCell, around);
			for (TInt q = 0; q < k; q++)
				{
				TInt16* p = lat_at(iBoard, around[q].a, around[q].b, around[q].k);
				nearest += (p && *p == 1) ? 0.8f : 0.f;
				}
			if (nearest > bestScore)
				{
				bestScore = nearest;
				best = pin;
				}
			}
		const TInt roll = iEnv.RandInt(100);
		best.iKind = roll < 20 ? ERelicTackTin : roll < 38 ? ERelicPincushion : roll < 50 ? ERelicMoth : roll < 62 ? ERelicMincer : roll < 74 ? ERelicMatchbox : roll < 88 ? ERelicTooth1 : roll < 96 ? ERelicTooth2 : ERelicTooth3;
		iRelics.AppendL(best);
		}
	CleanupStack::PopAndDestroy();	// empties
	iResult.iWicks = iEnv.iSession.iWicks;
	}

// Fit the panel, including the part of it that has not appeared yet, into the frame.
void CInlayBoard::LayOut()
	{
	TReal32 x0 = 1e9f;
	TReal32 y0 = 1e9f;
	TReal32 x1 = -1e9f;
	TReal32 y1 = -1e9f;
	for (TInt set = 0; set < 2; set++)
		{
		const TInt16* cells = set ? iLevel->iThen : iLevel->iCells;
		const TInt n = set ? iLevel->iThenCount : iLevel->iCount;
		for (TInt i = 0; i < n; i++)
			{
			LatCell c;
			c.a = cells[3 * i];
			c.b = cells[3 * i + 1];
			c.k = cells[3 * i + 2];
			TReal32 xy[8];
			const TInt k = lat_poly(iLevel->iLattice, iLevel->iSectors, c, xy);
			for (TInt j = 0; j < k; j++)
				{
				x0 = Min(x0, xy[2 * j]);
				x1 = Max(x1, xy[2 * j]);
				y0 = Min(y0, xy[2 * j + 1]);
				y1 = Max(y1, xy[2 * j + 1]);
				}
			}
		}
	const TReal32 space = iLevel->iWarden ? KBoardW - 400.f : KBoardW - 90.f;
	const TReal32 most = iLevel->iLattice == LAT_TRI ? 66.f : 52.f;
	iScale = Min(most, Min(space / (x1 - x0), (KBoardH - 62.f) / (y1 - y0)));
	iOx = KBoardX + (iLevel->iWarden ? 36.f + space * 0.5f : KBoardW * 0.5f) - iScale * (x0 + x1) * 0.5f;
	iOy = KBoardY + KBoardH * 0.5f - iScale * (y0 + y1) * 0.5f;
	iBeltScale = Min(iLevel->iLattice == LAT_TRI ? 47.f : 37.f, iScale);
	}
void CInlayBoard::Reorient(TStone& aStone) const
	{
	if (aStone.iShape != KShardShape)
		{
		aStone.iCount = lat_orient(iLevel->iLattice, aStone.iShape, aStone.iRot, aStone.iMirror, aStone.iCells);
		}
	TReal32 x0 = 1e9f;
	TReal32 x1 = -1e9f;
	const TInt flat = iLevel->iLattice == LAT_RND ? TInt(LAT_SQR) : iLevel->iLattice;
	for (TInt i = 0; i < aStone.iCount; i++)
		{
		TReal32 xy[8];
		const TInt k = lat_poly(flat, 24, aStone.iCells[i], xy);
		for (TInt j = 0; j < k; j++)
			{
			x0 = Min(x0, xy[2 * j]);
			x1 = Max(x1, xy[2 * j]);
			}
		}
	aStone.iWidth = (x1 - x0) * iBeltScale + KBeltGap;
	}
void CInlayBoard::MakeStone(TStone& aStone, TInt aShape, TInt aRot, TInt aMirror) const
	{
	Mem::FillZ(&aStone, sizeof(aStone));
	aStone.iShape = aShape;
	aStone.iRot = aRot;
	aStone.iMirror = aMirror;
	aStone.iMaterial = lat_shape(iLevel->iLattice, aShape)->mat;
	Reorient(aStone);
	}

// ---- The belt --------------------------------------------------------------

TReal32 CInlayBoard::BeltFill() const
	{
	TReal32 w = 0;
	for (TInt i = 0; i < iBelt.Count(); i++)
		{
		w += iBelt[i].iWidth;
		}
	return w / (KBeltW - 24.f);
	}
void CInlayBoard::SpawnL()
	{
	LatCell* empties = static_cast<LatCell*>(User::AllocL(sizeof(LatCell) * KMaxPanelCells));
	CleanupStack::PushL(static_cast<TAny*>(empties));
	const TInt n = lat_empties(iBoard, empties, KMaxPanelCells);
	TInt rot = 0;
	TInt mirror = 0;
	TReal32 extra = 0.f;
	arch_nudge(iEnv.iStore->Architect(), Min(1.f, BeltFill()), iLevel->iTension, &extra);
	TInt shape = rs_deal(&iEnv.iRandom, iLevel->iLattice, iLevel->iSectors, empties, n, iLevel->iWeights, Clamp(iLevel->iMercy + extra, 0.05f, 0.95f), &rot, &mirror);
	CleanupStack::PopAndDestroy();	// empties
	TStone stone;
	if (iFinalStone)
		{
		shape = 3;				// the Gable: four cells, one heart
		iFinalDealt = ETrue;
		}
	MakeStone(stone, shape, rot, mirror);
	const TReal32 luck = iLevel->iSwirl * (iEnv.iSession.iKeepsake == EKeepWishbone ? 1.9f : 1.f);
	stone.iSwirl = !iFinalStone && iEnv.Rand() < luck;
	stone.iHollow = !iFinalStone && !stone.iSwirl && iDread > 62.f && iEnv.Rand() < 0.05f;
	stone.iX = KBeltW + 10.f;
	if (BeltFill() * (KBeltW - 24.f) + stone.iWidth > KBeltW - 24.f)
		{
		OverflowL();
		}
	iBelt.AppendL(stone);
	}
void CInlayBoard::SettleBelt(TReal32 aDelta)
	{
	TReal32 x = 12.f;
	const TReal32 speed = KBeltSpeed * (iJar > 0 ? 0.5f : 1.f);
	for (TInt i = 0; i < iBelt.Count(); i++)
		{
		TStone& s = iBelt[i];
		const TReal32 before = s.iX;
		s.iX = Max(x, s.iX - speed * aDelta);
		if (before > x && s.iX <= x && before - s.iX > 0.5f)
			{
			iEnv.iAudio->Play(ESfxSet, 0.12f, -0.6f + 1.2f * x / KBeltW, 5.f);
			}
		s.iAge += aDelta;
		s.iShake = Max(0.f, s.iShake - aDelta);
		x = s.iX + s.iWidth;
		}
	}
void CInlayBoard::OverflowL()
	{
	if (iJar > 0)
		{
		return;
		}
	iResult.iPeak = Max(iResult.iPeak, 1.f);
	iEnv.iAudio->Play(ESfxOverflow, 1.f);
	for (TInt i = 0; i < iBelt.Count(); i++)
		{
		iFx->BurstL(KBeltX + iBelt[i].iX + iBelt[i].iWidth * 0.5f, KBeltY + KBeltH * 0.6f, MaterialColour(iBelt[i].iMaterial), 6, 260.f, 1);
		}
	iBelt.Reset();
	iShake = iEnv.iStore->Settings().iCalmLight ? 3.f : 12.f;
	iChain = 0;
	AddDread(14.f);
	arch_habit(iEnv.iStore->Architect(), 2);
	if (iEnv.iSession.iDifficulty == EApprentice)
		{
		Say(_L("The belt has been cleared for you. This once."), 4.f);
		return;
		}
	if (iEnv.iSession.iKeepsake == EKeepCandle)
		{
		iEnv.iSession.iKeepsake = EKeepNone;
		Say(_L("The candle stub went out instead of a wick."), 4.f);
		return;
		}
	iResult.iWicks = --iEnv.iSession.iWicks;
	Say(_L("The belt is full. One wick has been put out."), 4.f);
	if (iEnv.iSession.iWicks <= 0)
		{
		iState = ELosing;
		iStateAge = 0;
		}
	}
void CInlayBoard::PickL(TInt aIndex)
	{
	TStone stone = iBelt[aIndex];
	iBelt.Remove(aIndex);
	if (stone.iHollow)
		{
		iEnv.iAudio->Play(ESfxBreath, 0.8f, 0.f, -3.f);
		Say(_L("That one was not yours."), 2.6f);
		AddDread(4.f);
		return;
		}
	iHeld = stone;
	iHeld.iAge = 0;
	iHolding = ETrue;
	iEnv.iAudio->Play(ESfxPick, 0.55f, (iEnv.iPointer.iX - 800.f) / 1000.f, TReal32(4 - stone.iCount));
	}

// ---- Geometry helpers ------------------------------------------------------

void CInlayBoard::ToUnit(TReal32 aX, TReal32 aY, TReal32& aUx, TReal32& aUy) const
	{
	const TReal32 x = (aX - iOx) / iScale;
	const TReal32 y = (aY - iOy) / iScale;
	const TReal32 c = cosf(-iSpin);
	const TReal32 s = sinf(-iSpin);
	aUx = x * c - y * s;
	aUy = x * s + y * c;
	}
TBool CInlayBoard::Snap(const TStone& aStone, TReal32 aX, TReal32 aY, TInt& aA, TInt& aB)
	{
	TReal32 ux;
	TReal32 uy;
	ToUnit(aX, aY, ux, uy);
	return lat_snap(iBoard, aStone.iCells, aStone.iCount, ux, uy, iLevel->iLattice == LAT_TRI ? 0.80f : 0.85f, &aA, &aB);
	}
void CInlayBoard::StoneCentre(const TStone& aStone, TReal32& aX, TReal32& aY) const
	{
	TReal32 a;
	TReal32 b;
	TReal32 ux;
	TReal32 uy;
	lat_center(iLevel->iLattice, aStone.iCells, aStone.iCount, &a, &b);
	lat_unit(iLevel->iLattice, iLevel->iSectors, a + aStone.iA, b + aStone.iB, &ux, &uy);
	aX = iOx + iScale * (ux * cosf(iSpin) - uy * sinf(iSpin));
	aY = iOy + iScale * (ux * sinf(iSpin) + uy * cosf(iSpin));
	}
TInt CInlayBoard::StoneAt(const TPoint& aPoint) const
	{
	TReal32 ux;
	TReal32 uy;
	TReal32 a;
	TReal32 b;
	ToUnit(TReal32(aPoint.iX), TReal32(aPoint.iY), ux, uy);
	lat_axes(iLevel->iLattice, iLevel->iSectors, ux, uy, &a, &b);
	const TInt ia = TInt(floorf(a));
	const TInt ib = TInt(floorf(b));
	const TInt k = iLevel->iLattice == LAT_TRI && (a - ia) + (b - ib) > 1.f;
	TInt16* cell = lat_at(iBoard, ia, ib, k);
	return cell ? *cell : 0;
	}

// ---- Setting stones --------------------------------------------------------

TBool CInlayBoard::TryPlaceL(TReal32 aX, TReal32 aY)
	{
	TInt a;
	TInt b;
	if (!Snap(iHeld, aX, aY, a, b))
		{
		return EFalse;
		}
	iHolding = EFalse;
	PlaceL(iHeld, a, b);
	return ETrue;
	}
void CInlayBoard::PlaceL(TStone& aStone, TInt aA, TInt aB)
	{
	aStone.iA = aA;
	aStone.iB = aB;
	aStone.iAge = 0;
	aStone.iGlow = 1.f;
	aStone.iVein = 0;
	iSet.AppendL(aStone);
	const TInt id = iSet.Count() + 1;		// board values start at 2
	lat_put(iBoard, aStone.iCells, aStone.iCount, aA, aB, id);
	TReal32 x;
	TReal32 y;
	StoneCentre(iSet[iSet.Count() - 1], x, y);

	// on the beat?
	const TReal32 window = KBeatWindow * (iEnv.iSession.iKeepsake == EKeepFork ? 1.7f : 1.f);
	const TBool inTime = fabsf(iEnv.iAudio->BeatError()) < window;
	if (inTime)
		{
		iChain++;
		iChainDecay = 9.f;
		iResult.iOnBeat++;
		iResult.iBestChain = Max(iResult.iBestChain, iChain);
		AddDread(-0.7f);
		if (iWardenWarn > 0)
			{
			iWardenResist++;
			}
		}
	iResult.iPlaced++;
	const TInt mult = 4 + Min(16, iChain);
	TInt gain = 10 * aStone.iCount * mult / 4;
	if (iEnv.iSession.iDifficulty == EMaster)
		{
		gain = gain * 13 / 10;
		}
	iResult.iScore += gain;
	TBuf<48> text;
	if (inTime && iChain > 1)
		{
		text.Format(_L("+%d  in time \xc3\x97%d"), gain, iChain);
		}
	else
		{
		text.Format(_L("+%d"), gain);
		}
	iFx->PopupL(x, y - 14.f, text, inTime ? KRgbArsenic : KRgbBone, inTime ? 27.f : 22.f);
	const TReal32 pan = (x - 640.f) / 800.f;
	iEnv.iAudio->Play(ESfxSet, 0.75f, pan, TReal32(3 - aStone.iCount));
	iEnv.iAudio->PlayTuned(2 + Min(9, iChain), inTime ? 0.75f : 0.34f, pan);
	iEnv.iGc->Strike(x, y, 3.2f, 0.10f + 0.05f * aStone.iCount);
	iFx->BurstL(x, y, MaterialColour(aStone.iMaterial), inTime ? 14 : 5, inTime ? 210.f : 110.f);

	// teach the Architect
	if (aStone.iShape != KShardShape && iSincePlace > 0.15f)
		{
		TInt touch = 0;
		for (TInt i = 0; i < aStone.iCount; i++)
			{
			LatCell c = aStone.iCells[i];
			c.a = TInt16(c.a + aA);
			c.b = TInt16(c.b + aB);
			LatCell around[4];
			const TInt n = lat_neighbours(iLevel->iLattice, iLevel->iSectors, c, around);
			for (TInt j = 0; j < n; j++)
				{
				const TInt16* p = lat_at(iBoard, around[j].a, around[j].b, around[j].k);
				touch += !(p && (*p == 1 || *p == id));
				}
			}
		TMoment m;
		m.iLattice = iLevel->iLattice;
		m.iShape = aStone.iShape;
		m.iLeft = TReal32(iBoard->empty);
		m.iFill = Min(1.f, BeltFill());
		m.iContact = Min(1.f, (touch + aStone.iCount) / 10.f);
		m.iTurns = aStone.iRot;
		m.iDread = iDread / 100.f;
		m.iChain = TReal32(iChain);
		m.iSeconds = iSincePlace;
		arch_observe(iEnv.iStore->Architect(), &m, inTime);
		}
	iSincePlace = 0;
	if (aStone.iSwirl)
		{
		PayReward(x, y);
		}
	VeinL(iSet.Count() - 1);
	CheckRelicsL();
	if (iBoard->empty == 0)
		{
		PanelFilledL();
		}
	}
void CInlayBoard::PayReward(TReal32 aX, TReal32 aY)
	{
	const TInt times = iEnv.iSession.iKeepsake == EKeepLocket ? 2 : 1;
	const TInt roll = iEnv.RandInt(100);
	const TInt tool = roll < 40 ? EToolHammer : roll < 72 ? EToolNeedle : roll < 86 ? EToolHourglass : EToolBellJar;
	iEnv.iSession.iTools[tool] = Min(99, iEnv.iSession.iTools[tool] + times);
	iEnv.iAudio->Play(ESfxSwirl, 0.8f, (aX - 640.f) / 800.f);
	TRAP_IGNORE(iFx->BurstL(aX, aY, KRgbEmber, 22, 260.f));
	static const char* const KToolNames[EToolCount] = { "+needle", "+hammer", "+bell jar", "+egg timer" };
	TRAP_IGNORE(iFx->PopupL(aX, aY + 24.f, TPtrC((const TText8*)KToolNames[tool]), KRgbEmber, 24.f));
	}

// Like beside like: when three or more stones of one material touch, light runs through them and the belt hesitates.
void CInlayBoard::VeinL(TInt aStone)
	{
	RArray<TInt> group;
	CleanupClosePushL(group);
	group.AppendL(aStone);
	const TInt material = iSet[aStone].iMaterial;
	for (TInt g = 0; g < group.Count(); g++)
		{
		const TStone& s = iSet[group[g]];
		for (TInt i = 0; i < s.iCount; i++)
			{
			LatCell c = s.iCells[i];
			c.a = TInt16(c.a + s.iA);
			c.b = TInt16(c.b + s.iB);
			LatCell around[4];
			const TInt n = lat_neighbours(iLevel->iLattice, iLevel->iSectors, c, around);
			for (TInt j = 0; j < n; j++)
				{
				const TInt16* p = lat_at(iBoard, around[j].a, around[j].b, around[j].k);
				const TInt other = p ? *p - 2 : -1;
				if (other < 0 || other >= iSet.Count() || iSet[other].iMaterial != material)
					{
					continue;
					}
				TBool have = EFalse;
				for (TInt q = 0; q < group.Count(); q++)
					{
					have = have || group[q] == other;
					}
				if (!have)
					{
					group.AppendL(other);
					}
				}
			}
		}
	if (group.Count() >= 3)
		{
		const TInt n = group.Count();
		for (TInt i = 0; i < n; i++)
			{
			iSet[group[i]].iGlow = 1.6f;
			iSet[group[i]].iVein = n;
			}
		iResult.iVeins++;
		iResult.iScore += 5 * n * n;
		iFreeze = Max(iFreeze, Min(4.f, 0.5f * n));
		TReal32 x;
		TReal32 y;
		StoneCentre(iSet[aStone], x, y);
		TBuf<48> text;
		text.Format(_L("vein of %d  +%d"), n, 5 * n * n);
		iFx->PopupL(x, y + 26.f, text, MaterialColour(material).Mix(TRgba(255, 255, 255), 0.4f), 23.f);
		iEnv.iAudio->Play(ESfxVein, 0.6f, (x - 640.f) / 800.f, TReal32(Min(12, n)));
		}
	CleanupStack::PopAndDestroy();	// group
	}
void CInlayBoard::CheckRelicsL()
	{
	for (TInt i = 0; i < iRelics.Count(); i++)
		{
		TRelicPin& pin = iRelics[i];
		const TInt16* p = lat_at(iBoard, pin.iCell.a, pin.iCell.b, pin.iCell.k);
		if (!pin.iTaken && p && *p > 1)
			{
			pin.iTaken = ETrue;
			pin.iAge = 0;
			RelicL(pin);
			}
		}
	}
void CInlayBoard::RelicL(TRelicPin& aPin)
	{
	const TInt times = iEnv.iSession.iKeepsake == EKeepLocket ? 2 : 1;
	const TReal32 x = iOx + iScale * (aPin.iX * cosf(iSpin) - aPin.iY * sinf(iSpin));
	const TReal32 y = iOy + iScale * (aPin.iX * sinf(iSpin) + aPin.iY * cosf(iSpin));
	TBuf<48> text;
	switch (aPin.iKind)
		{
		case ERelicTackTin:
			iEnv.iSession.iTools[EToolHammer] += 3 * times;
			text.Format(_L("+%d hammers"), 3 * times);
			break;
		case ERelicPincushion:
			iEnv.iSession.iTools[EToolNeedle] += 3 * times;
			text.Format(_L("+%d needles"), 3 * times);
			break;
		case ERelicMoth:
			for (TInt i = 0; i < iBelt.Count(); i++)
				{
				iBelt[i].iSwirl = !iBelt[i].iHollow;
				}
			text.Copy(_L("the belt is marked"));
			break;
		case ERelicMincer:
			{
			// every stone on the belt comes out smaller, and there are more of them
			RArray<TStone> minced;
			CleanupClosePushL(minced);
			TReal32 width = 0;
			for (TInt i = 0; i < iBelt.Count(); i++)
				{
				TInt cells = iBelt[i].iCount;
				while (cells > 0 && width < KBeltW - 90.f)
					{
					TStone s;
					MakeStone(s, cells >= 2 && iEnv.Rand() < 0.55f ? 1 : 0, iEnv.RandInt(6), 0);
					s.iX = iBelt[i].iX;
					s.iSwirl = iBelt[i].iSwirl && cells == iBelt[i].iCount;
					cells -= s.iCount;
					width += s.iWidth;
					minced.AppendL(s);
					}
				}
			iBelt.Reset();
			for (TInt i = 0; i < minced.Count(); i++)
				{
				iBelt.AppendL(minced[i]);
				}
			CleanupStack::PopAndDestroy();	// minced
			text.Copy(_L("minced"));
			break;
			}
		case ERelicMatchbox:
			for (TInt i = 0; i < iBelt.Count(); i++)
				{
				iFx->BurstL(KBeltX + iBelt[i].iX + iBelt[i].iWidth * 0.5f, KBeltY + KBeltH * 0.6f, KRgbEmber, 10, 240.f);
				}
			iBelt.Reset();
			iEnv.iAudio->Play(ESfxOverflow, 0.35f, 0.f, 9.f);
			text.Copy(_L("the belt is ash"));
			break;
		default:
			{
			const TInt points = (aPin.iKind == ERelicTooth1 ? 50 : aPin.iKind == ERelicTooth2 ? 100 : 200) * times * 3;
			iResult.iScore += points;
			text.Format(_L("milk tooth  +%d"), points);
			break;
			}
		}
	iEnv.iAudio->Play(ESfxRelic, 0.9f, (x - 640.f) / 800.f);
	iFx->BurstL(x, y, KRgbArsenic, 26, 280.f);
	iFx->PopupL(x, y - 40.f, text, KRgbArsenic, 27.f);
	}
void CInlayBoard::PanelFilledL()
	{
	if (iPhase == 0 && iLevel->iThenCount > 0)
		{
		iPhase = 1;
		lat_board_add(iBoard, iLevel->iThen, iLevel->iThenCount);
		iEnv.iAudio->Play(ESfxKnock, 1.f);
		iShake = 5.f;
		AddDread(5.f);
		if (iLevel->iIndex == KStartWicks * 9 && iLevel->iMode == EModeCommission)
			{
			iFinalStone = ETrue;		// "You": a single stone remains, and it is a choice
			iBelt.Reset();
			iHolding = EFalse;
			iSpawnIn = 2.2f;
			iFreeze = 0;
			}
		return;
		}
	iState = EWinning;
	iStateAge = 0;
	iHolding = EFalse;
	if (iFinalStone)
		{
		iResult.iEnding = iDread > 80.f ? 3 : 1;
		}
	iEnv.iAudio->Play(ESfxComplete, 1.f);
	iEnv.iGc->Strike(KBoardX + KBoardW * 0.5f, KBoardY + KBoardH * 0.5f, 14.f, 0.5f);
	}

// ---- Tools -----------------------------------------------------------------

void CInlayBoard::UseToolL(TInt aTool)
	{
	if (iTool == aTool)
		{
		iTool = EToolNone;
		return;
		}
	if (iEnv.iSession.iTools[aTool] <= 0)
		{
		iEnv.iAudio->Play(ESfxBad, 0.6f);
		return;
		}
	switch (aTool)
		{
		case EToolBellJar:
			iEnv.iSession.iTools[aTool]--;
			iJar = 14.f;
			iEnv.iAudio->Play(ESfxGlass, 0.9f);
			arch_habit(iEnv.iStore->Architect(), 1);
			break;
		case EToolHourglass:
			iEnv.iSession.iTools[aTool]--;
			iFreeze = Max(iFreeze, 11.f);
			iEnv.iAudio->Play(ESfxHourglass, 0.9f);
			arch_habit(iEnv.iStore->Architect(), 1);
			break;
		default:
			iTool = aTool;
			iEnv.iAudio->Play(ESfxClick, 0.6f);
			break;
		}
	}
TBool CInlayBoard::HammerAtL(const TPoint& aPoint)
	{
	if (iLevel->iWarden && iWardenWarn > 0 && aPoint.iX > KBoardX + KBoardW - 360 && aPoint.iY < KBoardY + KBoardH && aPoint.iX < KBoardX + KBoardW)
		{
		iWardenWarn = 0;
		iWardenHurt = 1.f;
		iWardenTimer = 17.f;
		iEnv.iSession.iTools[EToolHammer]--;
		iResult.iScore += 120;
		iEnv.iAudio->Play(ESfxHammer, 1.f, 0.6f);
		iEnv.iAudio->Play(ESfxWardenHit, 0.6f, 0.6f, 7.f);
		iFx->PopupL(KBoardX + KBoardW - 180.f, 300.f, _L("driven off  +120"), KRgbArsenic, 28.f);
		AddDread(-5.f);
		return ETrue;
		}
	if (aPoint.iY > KBeltY && aPoint.iX < KBeltX + KBeltW)
		{
		for (TInt i = 0; i < iBelt.Count(); i++)
			{
			const TReal32 x = KBeltX + iBelt[i].iX;
			if (aPoint.iX >= x && aPoint.iX < x + iBelt[i].iWidth)
				{
				iFx->BurstL(x + iBelt[i].iWidth * 0.5f, KBeltY + KBeltH * 0.6f, MaterialColour(iBelt[i].iMaterial), 18, 330.f, 1);
				iBelt.Remove(i);
				iEnv.iSession.iTools[EToolHammer]--;
				iEnv.iAudio->Play(ESfxHammer, 0.8f, (aPoint.iX - 640.f) / 800.f);
				arch_habit(iEnv.iStore->Architect(), 1);
				return ETrue;
				}
			}
		return EFalse;
		}
	const TInt v = StoneAt(aPoint);
	if (v > 1)
		{
		RemoveStoneL(v - 2, EFalse);
		iEnv.iSession.iTools[EToolHammer]--;
		iEnv.iAudio->Play(ESfxHammer, 0.8f, (aPoint.iX - 640.f) / 800.f);
		arch_habit(iEnv.iStore->Architect(), 1);
		return ETrue;
		}
	return EFalse;
	}
TBool CInlayBoard::NeedleAtL(const TPoint& aPoint)
	{
	if (StoneAt(aPoint) != 1 || iFinalStone)
		{
		return EFalse;
		}
	TReal32 ux;
	TReal32 uy;
	TReal32 a;
	TReal32 b;
	ToUnit(TReal32(aPoint.iX), TReal32(aPoint.iY), ux, uy);
	lat_axes(iLevel->iLattice, iLevel->iSectors, ux, uy, &a, &b);
	TStone stone;
	Mem::FillZ(&stone, sizeof(stone));
	stone.iShape = KShardShape;
	stone.iCount = 1;
	stone.iMaterial = 6;
	stone.iCells[0].k = TInt16(iLevel->iLattice == LAT_TRI && (a - floorf(a)) + (b - floorf(b)) > 1.f);
	iEnv.iSession.iTools[EToolNeedle]--;
	iEnv.iAudio->Play(ESfxNeedle, 0.8f, (aPoint.iX - 640.f) / 800.f);
	arch_habit(iEnv.iStore->Architect(), 1);
	PlaceL(stone, TInt(floorf(a)), TInt(floorf(b)));
	return ETrue;
	}
void CInlayBoard::RemoveStoneL(TInt aIndex, TBool aToBelt)
	{
	TStone stone = iSet[aIndex];
	TReal32 x;
	TReal32 y;
	StoneCentre(stone, x, y);
	lat_put(iBoard, stone.iCells, stone.iCount, stone.iA, stone.iB, 1);
	const TInt last = iSet.Count() - 1;
	if (aIndex != last)
		{
		iSet[aIndex] = iSet[last];
		const TStone& moved = iSet[aIndex];
		lat_put(iBoard, moved.iCells, moved.iCount, moved.iA, moved.iB, aIndex + 2);
		}
	iSet.Remove(last);
	iFx->BurstL(x, y, MaterialColour(stone.iMaterial), 16, 300.f, 1);
	iEnv.iGc->Strike(x, y, 3.f, -0.2f);
	if (aToBelt && stone.iShape != KShardShape)
		{
		stone.iX = KBeltW;
		stone.iSwirl = EFalse;
		stone.iAge = 0;
		iBelt.AppendL(stone);
		}
	}

// ---- Wardens ---------------------------------------------------------------

void CInlayBoard::TickWardenL(TReal32 aDelta)
	{
	iWardenSway += aDelta;
	iWardenHurt = Max(0.f, iWardenHurt - aDelta * 0.8f);
	if (iWardenWarn > 0)
		{
		iWardenWarn -= aDelta;
		if (iWardenResist >= 2)
			{
			iWardenWarn = 0;
			iWardenHurt = 0.7f;
			iWardenTimer = 14.f;
			iResult.iScore += 80;
			iFx->PopupL(KBoardX + KBoardW - 180.f, 300.f, _L("kept out, in time  +80"), KRgbArsenic, 26.f);
			AddDread(-3.f);
			}
		else if (iWardenWarn <= 0)
			{
			WardenStrikeL();
			iWardenTimer = (iEnv.iSession.iDifficulty == EMaster ? 11.f : 15.f) * iEnv.Rand(0.8f, 1.25f);
			}
		return;
		}
	iWardenTimer -= aDelta;
	if (iWardenTimer <= 0 && !iFinalStone)
		{
		iWardenResist = 0;
		iWardenAttack = iEnv.RandInt(3);
		iWardenTarget = iSet.Count() > 0 ? iEnv.RandInt(iSet.Count()) : -1;
		if (iWardenAttack == 0 && iWardenTarget < 0)
			{
			iWardenAttack = 1;
			}
		iWardenWarn = 3.4f;
		iEnv.iAudio->Play(ESfxWardenWarn, 0.85f, 0.6f, TReal32(-2 * iLevel->iWarden));
		}
	}
void CInlayBoard::WardenStrikeL()
	{
	if (iJar > 0 || iEnv.iSession.iKeepsake == EKeepSalt)
		{
		Say(_L("It cannot reach over that."), 2.5f);
		iEnv.iAudio->Play(ESfxGlass, 0.5f, 0.4f, -5.f);
		return;
		}
	iEnv.iAudio->Play(ESfxWardenHit, 0.9f, 0.3f);
	iShake = 7.f;
	AddDread(6.f);
	static const char* const KLines[4][3] =
		{
		{ "The Lodger has taken one out.", "The Lodger is leaning on the chute.", "The Lodger has been through the belt." },
		{ "The Nurse counted one too many.", "The Nurse has locked the chute.", "The Nurse has turned them all over." },
		{ "The Tide has it. The Tide is bringing it back.", "The chute is full of water.", "You cannot see the belt for the weather." },
		{ "It wanted that one for itself.", "It is standing in front of the chute.", "It has the same stones as you now." }
		};
	Say(TPtrC((const TText8*)KLines[iLevel->iWarden - 1][iWardenAttack]), 3.6f);
	switch (iWardenAttack)
		{
		case 0:
			if (iSet.Count() > 0)
				{
				RemoveStoneL(Min(iWardenTarget, iSet.Count() - 1), iLevel->iWarden == EWardenTide);
				if (iLevel->iWarden == EWardenLodger && iSet.Count() > 3)
					{
					RemoveStoneL(iEnv.RandInt(iSet.Count()), EFalse);
					}
				}
			break;
		case 1:
			iDropBroken = 7.f;
			iDropBusy = 0;
			break;
		default:
			if (iLevel->iWarden == EWardenTide)
				{
				iFog = 8.f;
				}
			else if (iLevel->iWarden == EWardenNurse)
				{
				for (TInt i = 0; i < iBelt.Count(); i++)
					{
					iBelt[i].iMirror = !iBelt[i].iMirror;
					iBelt[i].iRot = iEnv.RandInt(6);
					iBelt[i].iShake = 0.6f;
					Reorient(iBelt[i]);
					}
				}
			else if (iLevel->iWarden == EWardenLikeness && iBelt.Count() > 0)
				{
				const TInt shape = iBelt[0].iShape;
				for (TInt i = 0; i < iBelt.Count(); i++)
					{
					TStone s;
					MakeStone(s, shape, iBelt[i].iRot % 4, 0);
					s.iX = iBelt[i].iX;
					s.iShake = 0.6f;
					iBelt[i] = s;
					}
				}
			else
				{
				for (TInt i = 0; i < 2 && iBelt.Count() > 0; i++)
					{
					const TInt at = iEnv.RandInt(iBelt.Count());
					iFx->BurstL(KBeltX + iBelt[at].iX + 40.f, KBeltY + 90.f, MaterialColour(iBelt[at].iMaterial), 12, 260.f, 1);
					iBelt.Remove(at);
					}
				}
			break;
		}
	}
void CInlayBoard::AddDread(TReal32 aAmount)
	{
	iDread = Clamp(iDread + aAmount * (aAmount > 0 && iEnv.iSession.iKeepsake == EKeepBlindfold ? 0.45f : 1.f), iLevel->iDreadFloor, 100.f);
	}
void CInlayBoard::Say(const TDesC& aText, TReal32 aSeconds)
	{
	iSay.Copy(aText.Left(128));
	iSayLeft = aSeconds;
	}

// ---- Time ------------------------------------------------------------------

void CInlayBoard::TickL(TReal32 aDelta)
	{
	iStateAge += aDelta;
	CInlayAudio& audio = *iEnv.iAudio;
	iShake = Max(0.f, iShake - aDelta * 22.f);
	iFx->Tick(aDelta);
	iEnv.iGc->StepMembrane();
	const TInt beat = TInt(audio.Beat());
	if (beat != iLastBeat)
		{
		iLastBeat = beat;
		if (iState == EPlaying && beat % audio.BeatsPerBar() == 0)
			{
			iEnv.iGc->Strike(iOx, iOy, 9.f, 0.018f + 0.02f * iDread / 100.f);
			}
		}
	for (TInt i = 0; i < iSet.Count(); i++)
		{
		iSet[i].iAge += aDelta;
		iSet[i].iGlow = Max(0.f, iSet[i].iGlow - aDelta * 1.5f);
		}
	for (TInt i = 0; i < iRelics.Count(); i++)
		{
		iRelics[i].iAge += aDelta;
		}
	const TReal32 done = 1.f - iBoard->empty / iTotalCells;
	const TReal32 dread = iDread / 100.f;
	if (iState == EPaused)
		{
		// the house does not altogether stop
		audio.SetLevels(0.55f, 0.f, 0.f, 0.35f + 0.5f * dread);
		audio.SetTape(1.f, 0.6f, 0.35f);
		return;
		}
	iAge += aDelta;
	audio.SetLevels(1.f, Clamp(0.30f + 0.9f * done + 0.08f * iChain, 0.f, 1.f), Clamp(iChain / 5.f + 0.25f * done, 0.f, 1.f), Clamp(dread * 1.25f - 0.12f, 0.f, 1.f));
	audio.SetTape(iFreeze > 0 ? 0.94f : 1.f - 0.012f * dread, 0.15f + dread * 0.9f, iState == ELosing ? 0.3f : (iFreeze > 0 ? 0.72f : 1.f));

	if (iLevel->iLattice == LAT_RND)
		{
		iSpin = 0.10f * sinf(iAge * 0.21f) + iAskew;
		}
	else
		{
		iSpin = iAskew;
		}
	if (iState == EWinning)
		{
		const TInt wave = TInt(iStateAge * 14.f);
		if (wave < iSet.Count())
			{
			iSet[wave].iGlow = 1.8f;
			if (wave % 3 == 0)
				{
				audio.PlayTuned(wave / 3 % 12, 0.16f, iEnv.Rand(-0.7f, 0.7f));
				}
			}
		if (iStateAge > 3.6f)
			{
			FinishL(ETrue);
			}
		return;
		}
	if (iState == ELosing)
		{
		if (iStateAge > 3.0f)
			{
			FinishL(EFalse);
			}
		return;
		}

	iResult.iSeconds += aDelta;
	iSincePlace += aDelta;
	iQuiet += aDelta;
	iSayLeft = Max(0.f, iSayLeft - aDelta);
	iJar = Max(0.f, iJar - aDelta);
	iFog = Max(0.f, iFog - aDelta);
	iDropBroken = Max(0.f, iDropBroken - aDelta);
	iChainDecay -= aDelta;
	if (iChainDecay <= 0 && iChain > 0)
		{
		iChain--;
		iChainDecay = 1.2f;
		}
	if (iDropBusy > 0)
		{
		iDropBusy -= aDelta * (iEnv.iSession.iKeepsake == EKeepPlumb ? 2.f : 1.f);
		if (iDropBusy <= 0)
			{
			audio.Play(ESfxDrop, 0.6f, 0.8f);
			}
		}
	if (iFreeze > 0)
		{
		iFreeze -= aDelta;
		}
	else if (!(iFinalStone && (iFinalDealt || iHolding)))
		{
		TReal32 unused;
		const TReal32 pace = arch_nudge(iEnv.iStore->Architect(), Min(1.f, BeltFill()), iLevel->iTension, &unused);
		// the house does not like to see idle hands: a short belt is hurried, a long one never is
		const TReal32 slack = BeltFill();
		const TBool gentle = iEnv.iSession.iDifficulty == EApprentice || (iLevel->iMode == EModeCommission && iLevel->iIndex < 2);
		const TReal32 haste = gentle ? (slack < 0.10f ? 1.7f : 1.f) : slack < 0.12f ? 2.8f : slack < 0.26f ? 1.7f : 1.f;
		iSpawnIn -= aDelta * haste / Clamp(pace, 0.75f, 1.35f);
		if (iSpawnIn <= 0)
			{
			SpawnL();
			TReal32 every = iLevel->iInterval * (iEnv.iSession.iDifficulty == EApprentice ? 1.45f : iEnv.iSession.iDifficulty == EMaster ? 0.77f : 1.f);
			iSpawnIn += iAge < 5.f ? Min(0.9f, every) : every;
			}
		}
	SettleBelt(aDelta);
	const TReal32 fill = BeltFill();
	iResult.iPeak = Max(iResult.iPeak, Min(1.f, fill));
	AddDread(aDelta * (fill > 0.72f ? 1.6f : fill < 0.35f ? -0.35f : 0.05f));
	if (iLevel->iWarden)
		{
		TickWardenL(aDelta);
		}
	// quiet things
	if (dread > 0.30f && iQuiet > 14.f && iEnv.Rand() < aDelta * 0.05f)
		{
		iQuiet = 0;
		audio.Play(iEnv.Rand() < 0.3f ? ESfxKnock : TSfx(ESfxMurmur0 + iEnv.RandInt(12)), 0.16f + 0.35f * dread, iEnv.Rand(-1.f, 1.f), iEnv.Rand(-3.f, 2.f), 0.5f);
		}
	}
void CInlayBoard::FinishL(TBool aWon)
	{
	iResult.iWon = aWon;
	iEnv.iSession.iDread = iDread;
	if (aWon)
		{
		const TReal32 par = Max(60.f, iTotalCells * 1.5f);
		iResult.iBonus = Max(0, TInt((par * 1.6f - iResult.iSeconds) * 6.f)) + iResult.iBestChain * 20 + iResult.iVeins * 15;
		iResult.iScore += iResult.iBonus;
		}
	if (iEnv.iSession.iDifficulty == EApprentice)
		{
		iResult.iScore = iResult.iBonus = 0;
		}
	arch_finish(iEnv.iStore->Architect(), aWon, iResult.iSeconds, iResult.iPeak, TReal32(iResult.iBestChain), -1);
	iEnv.iObserver->HandleCommandL(ECmdLevelDone, aWon);
	}

// ---- Input -----------------------------------------------------------------

void CInlayBoard::HandlePointerEventL(const TPointerEvent& aEvent)
	{
	CInlayControl::HandlePointerEventL(aEvent);
	if (iState != EPlaying)
		{
		return;
		}
	const TPoint& p = aEvent.iPosition;
	const TRect belt(TPoint(KBeltX, KBeltY), TSize(KBeltW, KBeltH));
	const TRect board(TPoint(KBoardX, KBoardY), TSize(KBoardW, KBoardH));
	const TRect drop(TPoint(KSideX, KBeltY), TSize(KSideW, KBeltH));
	const TRect palm(TPoint(KSideX, 592), TSize(KSlotW, 102));
	switch (aEvent.iType)
		{
		case TPointerEvent::EWheel:
		case TPointerEvent::EButton3Down:
			if (iHolding)
				{
				const TInt turns = iLevel->iLattice == LAT_TRI ? 6 : 4;
				const TInt by = aEvent.iType == TPointerEvent::EWheel && aEvent.iWheel < 0 ? turns - 1 : 1;
				iHeld.iRot = (iHeld.iRot + (iHeld.iMirror ? turns - by : by)) % turns;
				Reorient(iHeld);
				iHeld.iAge = 0;
				iEnv.iAudio->Play(ESfxTurn, 0.35f);
				}
			else
				{
				iTool = EToolNone;
				}
			break;
		case TPointerEvent::EButton2Down:
			if (iHolding)
				{
				iHeld.iMirror = !iHeld.iMirror;
				Reorient(iHeld);
				iEnv.iAudio->Play(ESfxTurn, 0.35f, 0.f, 4.f);
				}
			break;
		case TPointerEvent::EButton1Down:
			iPress = p;
			iPressPicked = EFalse;
			for (TInt i = 0; i < EToolCount; i++)
				{
				const TRect slot(TPoint(KSideX + (i & 1) * 154, 334 + (i >> 1) * 128), TSize(KSlotW, 116));
				if (slot.Contains(p))
					{
					UseToolL(i);
					return;
					}
				}
			if (iTool == EToolHammer)
				{
				if (!HammerAtL(p))
					{
					iEnv.iAudio->Play(ESfxBad, 0.4f);
					}
				if (iEnv.iSession.iTools[EToolHammer] <= 0 || !(board.Contains(p) || belt.Contains(p)))
					{
					iTool = EToolNone;
					}
				return;
				}
			if (iTool == EToolNeedle)
				{
				if (!NeedleAtL(p))
					{
					iEnv.iAudio->Play(ESfxBad, 0.4f);
					}
				if (iEnv.iSession.iTools[EToolNeedle] <= 0 || !board.Contains(p))
					{
					iTool = EToolNone;
					}
				return;
				}
			if (iHolding)
				{
				if (board.Contains(p))
					{
					if (!TryPlaceL(TReal32(p.iX), TReal32(p.iY)))
						{
						iEnv.iAudio->Play(ESfxBad, 0.35f);
						}
					}
				else if (drop.Contains(p))
					{
					if (iDropBroken > 0 || iDropBusy > 0)
						{
						iEnv.iAudio->Play(ESfxBad, 0.5f);
						}
					else
						{
						iHolding = EFalse;
						iDropping = iHeld;
						iDropBusy = 2.4f;
						iEnv.iAudio->Play(ESfxDrop, 0.4f, 0.8f, 5.f);
						arch_habit(iEnv.iStore->Architect(), 0);
						if (iFinalStone)
							{
							iResult.iEnding = 2;
							iState = EWinning;
							iStateAge = 0;
							iEnv.iAudio->Play(ESfxKnock, 1.f);
							}
						}
					}
				else if (palm.Contains(p))
					{
					const TInt room = iEnv.iSession.iKeepsake == EKeepThimble ? 2 : 1;
					iEnv.iAudio->Play(ESfxPick, 0.5f, 0.7f, -4.f);
					if (iPalmCount < room)
						{
						iPalm[iPalmCount++] = iHeld;
						iHolding = EFalse;
						}
					else
						{
						const TStone out = iPalm[0];
						iPalm[0] = iPalm[iPalmCount - 1];
						iPalm[iPalmCount - 1] = iHeld;
						iHeld = out;
						}
					}
				else if (belt.Contains(p))
					{
					// put it back among the others, where the cursor is
					iHeld.iX = TReal32(p.iX - KBeltX) - iHeld.iWidth * 0.5f;
					TInt at = 0;
					while (at < iBelt.Count() && iBelt[at].iX < iHeld.iX)
						{
						at++;
						}
					iBelt.InsertL(iHeld, at);
					iHolding = EFalse;
					TReal32 x = iHeld.iX + iHeld.iWidth;
					for (TInt i = at + 1; i < iBelt.Count(); i++)
						{
						iBelt[i].iX = Max(iBelt[i].iX, x);
						x = iBelt[i].iX + iBelt[i].iWidth;
						}
					iEnv.iAudio->Play(ESfxSet, 0.4f);
					}
				return;
				}
			if (belt.Contains(p))
				{
				for (TInt i = 0; i < iBelt.Count(); i++)
					{
					const TReal32 x = KBeltX + iBelt[i].iX;
					if (p.iX >= x && p.iX < x + iBelt[i].iWidth)
						{
						PickL(i);
						iPressPicked = iHolding;
						return;
						}
					}
				}
			else if (palm.Contains(p) && iPalmCount > 0)
				{
				iHeld = iPalm[--iPalmCount];
				iHolding = ETrue;
				iPressPicked = ETrue;
				iEnv.iAudio->Play(ESfxPick, 0.5f, 0.7f);
				}
			else if (iLevel->iWarden && board.Contains(p) && iWardenWarn > 0 && p.iX > KBoardX + KBoardW - 360 && iEnv.iSession.iTools[EToolHammer] > 0)
				{
				HammerAtL(p);
				}
			break;
		case TPointerEvent::EButton1Up:
			if (iHolding && iPressPicked && (Abs(p.iX - iPress.iX) + Abs(p.iY - iPress.iY)) > 60 && board.Contains(p))
				{
				TryPlaceL(TReal32(p.iX), TReal32(p.iY));		// drag and release works as well as click and click
				}
			iPressPicked = EFalse;
			break;
		default:
			break;
		}
	}
TKeyResponse CInlayBoard::OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
	{
	if (aType != EEventKeyDown)
		{
		return EKeyWasNotConsumed;
		}
	if (aKey.iCode == EStdKeyEscape || aKey.iCode == 'p')
		{
		if (iState == EPlaying || iState == EPaused)
			{
			iState = iState == EPaused ? EPlaying : EPaused;
			iClick = EFalse;
			iEnv.iAudio->Play(ESfxPaper, 0.5f);
			}
		return EKeyWasConsumed;
		}
	if (iState != EPlaying)
		{
		return EKeyWasNotConsumed;
		}
	TPointerEvent event;
	event.iPosition = iEnv.iPointer;
	event.iWheel = 1;
	switch (aKey.iCode)
		{
		case '1':
		case '2':
		case '3':
		case '4':
			UseToolL(aKey.iCode - '1');
			break;
		case 'r':
		case 'e':
			event.iType = TPointerEvent::EWheel;
			HandlePointerEventL(event);
			break;
		case 'q':
			event.iType = TPointerEvent::EWheel;
			event.iWheel = -1;
			HandlePointerEventL(event);
			break;
		case 'f':
			event.iType = TPointerEvent::EButton2Down;
			HandlePointerEventL(event);
			break;
		case EStdKeySpace:
			{
			event.iType = TPointerEvent::EButton1Down;
			event.iPosition = TPoint(KSideX + 40, 640);
			HandlePointerEventL(event);
			iPressPicked = EFalse;
			break;
			}
		default:
			return EKeyWasNotConsumed;
		}
	return EKeyWasConsumed;
	}
void CInlayBoard::GetPost(TPostParams& aPost) const
	{
	const TReal32 d = iDread / 100.f;
	aPost.iDread = d * 0.85f;
	aPost.iAberration = 0.10f + d * 0.8f + iShake * 0.06f;
	aPost.iShake = iShake;
	aPost.iDark = iState == ELosing ? Min(0.85f, iStateAge * 0.35f) : 0.f;
	aPost.iBloom = 0.42f + (iState == EWinning ? 0.35f * sinf(Min(KPi, iStateAge)) : 0.f);
	}
TReal32 CInlayBoard::Absorption() const
	{
	if (iState != EPlaying)
		{
		return 0.f;
		}
	return Clamp(iChain / 6.f, 0.f, 0.6f) + (iHolding ? 0.2f : 0.f) + (iSincePlace < 6.f ? 0.2f : 0.f);
	}
TBool CInlayBoard::ScaresAllowed() const
	{ return iLevel->iScares && iState == EPlaying && iAge > 25.f && !iFinalStone; }
void CInlayBoard::AfterScareL()
	{
	AddDread(12.f);
	iAskew += (iEnv.Rand() < 0.5f ? -1.f : 1.f) * 0.022f;
	for (TInt i = 0; i < iBelt.Count(); i++)
		{
		iBelt[i].iRot = iEnv.RandInt(6);
		iBelt[i].iShake = 1.f;
		Reorient(iBelt[i]);
		}
	Say(_L("She has put the stones back. Nearly."), 5.f);
	}
TBool CInlayBoard::ShowsCursor() const
	{ return ETrue; }

// ---- Drawing ---------------------------------------------------------------

TRgba CInlayBoard::MaterialColour(TInt aMaterial)
	{
	switch (aMaterial)
		{
		case 0: return TRgba(222, 48, 62);
		case 1: return TRgba(244, 164, 52);
		case 2: return TRgba(62, 214, 142);
		case 3: return TRgba(244, 160, 154);
		case 4: return TRgba(88, 132, 246);
		case 5: return TRgba(188, 214, 58);
		case 6: return TRgba(222, 232, 246);
		default: return TRgba(178, 92, 246);
		}
	}
void CInlayBoard::DrawStone(CInlayGc& aGc, TInt aLattice, TInt aSectors, const LatCell* aCells, TInt aCount, TInt aA, TInt aB, TReal32 aOx, TReal32 aOy, TReal32 aScale, TInt aMaterial, const TRgba& aLight, TReal32 aTiltX, TReal32 aTiltY)
	{
	LatCell moved[LAT_MAXCELLS];
	TReal32 polys[LAT_MAXCELLS * 8];
	TInt corners[LAT_MAXCELLS];
	TReal32* p = polys;
	for (TInt i = 0; i < aCount; i++)
		{
		moved[i].a = TInt16(aCells[i].a + aA);
		moved[i].b = TInt16(aCells[i].b + aB);
		moved[i].k = aCells[i].k;
		corners[i] = lat_poly(aLattice, aSectors, moved[i], p);
		for (TInt j = 0; j < corners[i]; j++)
			{
			p[2 * j] = aOx + aScale * p[2 * j];
			p[2 * j + 1] = aOy + aScale * p[2 * j + 1];
			}
		p += 2 * corners[i];
		}
	TReal32 outline[LAT_MAXPTS * 2];
	const TInt n = lat_outline(aLattice, aSectors, moved, aCount, outline, LAT_MAXPTS);
	for (TInt i = 0; i < n; i++)
		{
		outline[2 * i] = aOx + aScale * outline[2 * i];
		outline[2 * i + 1] = aOy + aScale * outline[2 * i + 1];
		}
	aGc.DrawGem(outline, n, polys, corners, aCount, aScale, aMaterial, aLight, aTiltX, aTiltY);
	}
void CInlayBoard::DrawDesk(CInlayGc& aGc)
	{ aGc.DrawTexture(ETexConsole, 0, 0, KScreenW, KScreenH, TRgba()); }

void CInlayBoard::DrawPanel(CInlayGc& aGc)
	{
	const TReal32 c = cosf(iSpin);
	const TReal32 s = sinf(iSpin);
	const TReal32 pulse = iEnv.iAudio->Pulse();
	const TReal32 d = iDread / 100.f;
	// shadow of the whole panel on the wall, then the plaster cells
	for (TInt pass = 0; pass < 2; pass++)
		{
		for (TInt set = 0; set <= iPhase; set++)
			{
			const TInt16* cells = set ? iLevel->iThen : iLevel->iCells;
			const TInt n = set ? iLevel->iThenCount : iLevel->iCount;
			for (TInt i = 0; i < n; i++)
				{
				LatCell cell;
				cell.a = cells[3 * i];
				cell.b = cells[3 * i + 1];
				cell.k = cells[3 * i + 2];
				const TInt16* v = lat_at(iBoard, cell.a, cell.b, cell.k);
				if (pass == 1 && (!v || *v != 1))
					{
					continue;
					}
				TReal32 xy[8];
				const TInt k = lat_poly(iLevel->iLattice, iLevel->iSectors, cell, xy);
				TReal32 cx = 0;
				TReal32 cy = 0;
				for (TInt j = 0; j < k; j++)
					{
					const TReal32 ux = xy[2 * j];
					const TReal32 uy = xy[2 * j + 1];
					xy[2 * j] = iOx + iScale * (ux * c - uy * s);
					xy[2 * j + 1] = iOy + iScale * (ux * s + uy * c);
					cx += xy[2 * j] / k;
					cy += xy[2 * j + 1] / k;
					}
				if (pass == 0)
					{
					for (TInt j = 0; j < k; j++)
						{
						xy[2 * j] = cx + (xy[2 * j] - cx) * 1.36f + 5.f;
						xy[2 * j + 1] = cy + (xy[2 * j + 1] - cy) * 1.36f + 7.f;
						}
					if (k == 3)
						{
						aGc.DrawTri(xy, TRgba(2, 4, 3, 105));
						}
					else
						{
						aGc.DrawQuad(xy, TRgba(2, 4, 3, 105));
						}
					continue;
					}
				// plaster: each facet a little different, like the pressed leather in an empty jewel case
				const TReal32 wave = sinf(cx * 0.011f + cy * 0.017f - iEnv.iAudio->Beat() * KPi * 0.5f);
				const TReal32 lift = 0.10f * pulse * Max(0.f, wave) + 0.08f * d * sinf(iEnv.iTime * 0.9f + cx * 0.02f);
				for (TInt j = 0; j < k; j++)
					{
					const TInt j2 = (j + 1) % k;
					const TReal32 t[6] = { cx, cy, xy[2 * j], xy[2 * j + 1], xy[2 * j2], xy[2 * j2 + 1] };
					const TReal32 mx = (t[2] + t[4]) * 0.5f - cx;
					const TReal32 my = (t[3] + t[5]) * 0.5f - cy;
					const TReal32 shade = 0.25f + 0.075f * (mx + my) / Max(1.f, fabsf(mx) + fabsf(my)) + lift;
					aGc.DrawTri(t, TRgba(TInt(255 * shade * 0.93f), TInt(255 * shade), TInt(255 * shade * 0.90f)));
					}
				for (TInt j = 0; j < k; j++)
					{
					const TInt j2 = (j + 1) % k;
					aGc.DrawLine(xy[2 * j], xy[2 * j + 1], xy[2 * j2], xy[2 * j2 + 1], 1.4f, TRgba(12, 15, 12, 210));
					}
				}
			}
		}
	// stones
	const TReal32 tx = (iEnv.iPointer.iX - 640.f) / 9000.f;
	const TReal32 ty = (330.f - iEnv.iPointer.iY) / 7000.f;
	for (TInt i = 0; i < iSet.Count(); i++)
		{
		const TStone& stone = iSet[i];
		const TReal32 glow = stone.iGlow;
		const TReal32 drop = stone.iAge < 0.13f ? 1.f + (0.13f - stone.iAge) * 2.2f : 1.f;
		const TRgba light = TRgba(178, 178, 178).Mix(TRgba(255, 255, 255), Clamp(glow + 0.18f * pulse * (stone.iVein > 2), 0.f, 1.f));
		if (iSpin == 0.f && drop == 1.f)
			{
			DrawStone(aGc, iLevel->iLattice, iLevel->iSectors, stone.iCells, stone.iCount, stone.iA, stone.iB, iOx, iOy, iScale, stone.iMaterial, light, tx + 0.02f * sinf(iEnv.iTime * 0.8f + i), ty);
			}
		else
			{
			// turned panel or a stone still landing: go through the outline by hand
			LatCell moved[LAT_MAXCELLS];
			TReal32 polys[LAT_MAXCELLS * 8];
			TInt corners[LAT_MAXCELLS];
			TReal32 cx;
			TReal32 cy;
			StoneCentre(stone, cx, cy);
			TReal32* p = polys;
			TReal32 outline[LAT_MAXPTS * 2];
			for (TInt j = 0; j < stone.iCount; j++)
				{
				moved[j].a = TInt16(stone.iCells[j].a + stone.iA);
				moved[j].b = TInt16(stone.iCells[j].b + stone.iB);
				moved[j].k = stone.iCells[j].k;
				corners[j] = lat_poly(iLevel->iLattice, iLevel->iSectors, moved[j], p);
				p += 2 * corners[j];
				}
			const TInt n = lat_outline(iLevel->iLattice, iLevel->iSectors, moved, stone.iCount, outline, LAT_MAXPTS);
			const TInt total = TInt(p - polys) / 2;
			for (TInt q = 0; q < total + n; q++)
				{
				TReal32* v = q < total ? polys + 2 * q : outline + 2 * (q - total);
				const TReal32 ux = v[0];
				const TReal32 uy = v[1];
				v[0] = cx + (iOx + iScale * (ux * c - uy * s) - cx) * drop;
				v[1] = cy + (iOy + iScale * (ux * s + uy * c) - cy) * drop;
				}
			aGc.DrawGem(outline, n, polys, corners, stone.iCount, iScale, stone.iMaterial, light, tx, ty);
			}
		if (glow > 0.05f)
			{
			TReal32 cx;
			TReal32 cy;
			StoneCentre(stone, cx, cy);
			aGc.DrawGlow(cx, cy, iScale * (1.2f + 0.3f * stone.iCount), MaterialColour(stone.iMaterial).Alpha(0.30f * Min(1.f, glow)));
			}
		}
	// relics wait on top of the plaster
	for (TInt i = 0; i < iRelics.Count(); i++)
		{
		const TRelicPin& pin = iRelics[i];
		if (pin.iTaken && pin.iAge > 0.9f)
			{
			continue;
			}
		const TReal32 x = iOx + iScale * (pin.iX * c - pin.iY * s);
		const TReal32 y = iOy + iScale * (pin.iX * s + pin.iY * c);
		const TReal32 up = pin.iTaken ? pin.iAge : 0.f;
		const TReal32 size = Clamp(iScale * 1.35f, 44.f, 74.f) * (1.f + up * 1.3f);
		if (!pin.iTaken)
			{
			aGc.DrawGlow(x, y, size * 0.8f, TRgba(150, 196, 108, TInt(60 + 40 * sinf(iEnv.iTime * 3.f + i))));
			}
		aGc.DrawSprite(ESpriteRelicTacktin + pin.iKind, x, y - 60.f * up - 2.f, size, 0.06f * sinf(iEnv.iTime * 1.4f + i), TRgba().Alpha(1.f - up));
		}
	}
void CInlayBoard::DrawWarden(CInlayGc& aGc)
	{
	if (!iLevel->iWarden)
		{
		return;
		}
	const TReal32 done = 1.f - iBoard->empty / iTotalCells;
	const TReal32 near = 1.f - 0.35f * iWardenHurt;
	const TReal32 x = KBoardX + KBoardW - 178.f + 9.f * sinf(iWardenSway * 0.55f) + 60.f * iWardenHurt;
	const TReal32 y = KBoardY + 322.f + 8.f * sinf(iWardenSway * 0.83f);
	const TReal32 size = (380.f + 60.f * done) * near;
	const TReal32 warn = iWardenWarn > 0 ? 0.5f + 0.5f * sinf(iEnv.iTime * 14.f) : 0.f;
	aGc.DrawSprite(ESpriteWarden1 + iLevel->iWarden - 1, x + 16.f, y + 20.f, size * 1.03f, 0.02f * sinf(iWardenSway * 0.4f), TRgba(0, 0, 0, 130));
	const TRgba tint = TRgba(210, 214, 206).Mix(TRgba(255, 130, 84), 0.6f * warn);
	const TReal32 fade = iState == EWinning ? Max(0.f, 1.f - iStateAge * 0.5f) : 1.f - 0.45f * iWardenHurt;
	aGc.DrawSprite(ESpriteWarden1 + iLevel->iWarden - 1, x, y, size, 0.02f * sinf(iWardenSway * 0.4f), tint.Alpha(fade));
	if (iWardenWarn > 0)
		{
		TReal32 tx = KBeltX + KBeltW * 0.5f;
		TReal32 ty = KBeltY + 30.f;
		if (iWardenAttack == 0 && iWardenTarget >= 0 && iWardenTarget < iSet.Count())
			{
			StoneCentre(iSet[iWardenTarget], tx, ty);
			}
		else if (iWardenAttack == 1)
			{
			tx = KSideX + KSideW * 0.5f;
			ty = KBeltY + 40.f;
			}
		const TReal32 k = 1.f - iWardenWarn / 3.4f;
		TReal32 px = x - 40.f;
		TReal32 py = y - 60.f;
		const TReal32 sx = px;
		const TReal32 sy = py;
		for (TInt i = 1; i <= 22; i++)
			{
			const TReal32 t = i / 22.f * k;
			const TReal32 nx = sx + (tx - sx) * t;
			const TReal32 ny = sy + (ty - sy) * t + sinf(t * 9.f + iEnv.iTime * 7.f) * 13.f * (1.f - t) + 60.f * t * (1.f - t);
			aGc.DrawLine(px, py, nx, ny, 2.2f, TRgba(236, 110, 60, 190), ETrue);
			px = nx;
			py = ny;
			}
		aGc.DrawRing(tx, ty, 20.f + 30.f * (1.f - k), 4.f, TRgba(236, 110, 60, 220));
		aGc.DrawText(EFontHud, x, KBoardY + KBoardH - 24.f, 20.f, _L("strike it, or set two in time"), TRgba(255, 196, 150, 235), EAlignCentre);
		}
	}
void CInlayBoard::DrawBelt(CInlayGc& aGc)
	{
	const TInt flat = iLevel->iLattice == LAT_RND ? TInt(LAT_SQR) : iLevel->iLattice;
	const TReal32 fill = BeltFill();
	// the slats creep while the belt runs
	const TReal32 run = iFreeze > 0 ? 0.f : fmodf(iAge * 34.f, 101.f);
	for (TInt i = 0; i < 13; i++)
		{
		const TReal32 x = KBeltX + 101.f * i - run + 40.f;
		if (x > KBeltX + 4 && x < KBeltX + KBeltW - 4)
			{
			aGc.DrawLine(x, KBeltY + 4.f, x, KBeltY + KBeltH - 4.f, 2.f, TRgba(0, 0, 0, 90));
			}
		}
	if (fill > 0.72f)
		{
		const TReal32 k = (fill - 0.72f) / 0.28f * (0.6f + 0.4f * sinf(iEnv.iTime * 8.f));
		const TReal32 q[8] = { KBeltX, KBeltY, KBeltX + KBeltW, KBeltY, KBeltX + KBeltW, KBeltY + KBeltH, KBeltX, KBeltY + KBeltH };
		const TRgba col[4] = { TRgba(200, 40, 20, 0), TRgba(200, 40, 20, TInt(110 * Clamp(k, 0.f, 1.f))), TRgba(200, 40, 20, TInt(110 * Clamp(k, 0.f, 1.f))), TRgba(200, 40, 20, 0) };
		aGc.DrawQuad(q, col, ETrue);
		}
	for (TInt i = 0; i < iBelt.Count(); i++)
		{
		const TStone& s = iBelt[i];
		TReal32 x0 = 1e9f;
		TReal32 y1 = -1e9f;
		TReal32 y0 = 1e9f;
		for (TInt j = 0; j < s.iCount; j++)
			{
			TReal32 xy[8];
			const TInt k = lat_poly(flat, 24, s.iCells[j], xy);
			for (TInt q = 0; q < k; q++)
				{
				x0 = Min(x0, xy[2 * q]);
				y0 = Min(y0, xy[2 * q + 1]);
				y1 = Max(y1, xy[2 * q + 1]);
				}
			}
		const TReal32 sh = s.iShake > 0 ? 4.f * sinf(iEnv.iTime * 60.f + i) * s.iShake : 0.f;
		const TReal32 ox = KBeltX + s.iX + KBeltGap * 0.5f - x0 * iBeltScale + sh;
		const TReal32 oy = KBeltY + KBeltH - 18.f - y1 * iBeltScale;
		if (ox + x0 * iBeltScale > KBeltX + KBeltW - 6.f)
			{
			continue;
			}
		const TReal32 cx = KBeltX + s.iX + s.iWidth * 0.5f;
		const TReal32 cy = oy + (y0 + y1) * 0.5f * iBeltScale;
		const TBool over = !iHolding && iEnv.iPointer.iY > KBeltY && iEnv.iPointer.iX >= KBeltX + s.iX && iEnv.iPointer.iX < KBeltX + s.iX + s.iWidth && iEnv.iPointer.iX < KBeltX + KBeltW;
		aGc.DrawRect(KBeltX + s.iX + 8.f, KBeltY + KBeltH - 19.f, s.iWidth - 16.f, 5.f, TRgba(0, 0, 0, 120));
		TReal32 fog = 1.f;
		if (iFog > 0)
			{
			fog = 0.25f + 0.2f * sinf(iEnv.iTime * 1.3f + i * 1.9f);
			}
		DrawStone(aGc, flat, 24, s.iCells, s.iCount, 0, 0, ox, over ? oy - 4.f : oy, iBeltScale, s.iMaterial, (over ? TRgba(255, 255, 255) : TRgba(196, 196, 196)).Mix(TRgba(60, 80, 90), 1.f - fog), 0.05f * sinf(iEnv.iTime + i), 0.f);
		if (s.iSwirl)
			{
			aGc.DrawSwirl(cx, cy, 12.f, fog);
			}
		if (s.iHollow)
			{
			// it blinks, but not often
			const TReal32 blink = sinf(iEnv.iTime * 0.9f + i * 3.f);
			if (blink > 0.55f)
				{
				const TReal32 open = Min(1.f, (blink - 0.55f) * 8.f) * 7.f;
				const TReal32 lid[8] = { cx - 15.f, cy, cx, cy - open, cx + 15.f, cy, cx, cy + open };
				aGc.DrawQuad(lid, TRgba(232, 226, 204));
				aGc.DrawGlow(cx, cy, open * 1.1f, TRgba(120, 170, 90));
				aGc.DrawRect(cx - 2.5f, cy - open * 0.5f, 5.f, open, TRgba(6, 8, 6));
				}
			}
		}
	if (iFog > 0)
		{
		const TReal32 k = Min(1.f, iFog);
		for (TInt i = 0; i < 9; i++)
			{
			aGc.DrawGlow(KBeltX + 80.f + i * 135.f + 40.f * sinf(iEnv.iTime * 0.5f + i), KBeltY + 90.f, 170.f, TRgba(120, 150, 160, TInt(90 * k)));
			}
		}
	if (iJar > 0)
		{
		const TReal32 k = Min(1.f, iJar);
		const TReal32 q[8] = { KBeltX, KBeltY, KBeltX + KBeltW, KBeltY, KBeltX + KBeltW, KBeltY + KBeltH, KBeltX, KBeltY + KBeltH };
		const TRgba col[4] = { TRgba(180, 255, 220, TInt(70 * k)), TRgba(120, 200, 170, TInt(26 * k)), TRgba(120, 200, 170, TInt(16 * k)), TRgba(180, 255, 220, TInt(40 * k)) };
		aGc.DrawQuad(q, col, ETrue);
		}
	if (iFreeze > 0)
		{
		aGc.DrawRect(KBeltX, KBeltY + KBeltH - 6.f, KBeltW * Min(1.f, iFreeze / 11.f), 4.f, TRgba(150, 196, 108, 200), ETrue);
		}
	}
void CInlayBoard::DrawSide(CInlayGc& aGc)
	{
	const TReal32 d = iDread / 100.f;
	const TBool slip = d > 0.45f && sinf(iEnv.iTime * 0.23f) > 0.86f;		// labels slip when you are tired
	TBuf<64> text;
	const TRgba label = KRgbBoneDim;
	const TReal32 u = d * 0.7f;
	aGc.DrawText(EFontHud, KSideX + 18.f, 62.f, 19.f, slip ? _L("Room") : (iLevel->iMode == EModeCommission ? _L("Panel") : _L("Depth")), label, EAlignLeft, u);
	text.Zero();
	text.AppendNum(iLevel->iIndex + 1);
	aGc.DrawText(EFontHud, KSideX + KSideW - 18.f, 64.f, 27.f, text, KRgbVerdigris, EAlignRight, u);
	aGc.DrawText(EFontHud, KSideX + 18.f, 98.f, 19.f, slip ? _L("Sorry") : _L("Score"), label, EAlignLeft, u);
	text.Zero();
	text.AppendNum(iEnv.iSession.iScore + iResult.iScore);
	aGc.DrawText(EFontHud, KSideX + KSideW - 18.f, 100.f, 27.f, text, KRgbVerdigris, EAlignRight, u);
	aGc.DrawText(EFontHud, KSideX + 18.f, 134.f, 19.f, slip ? _L("Left") : _L("Time"), label, EAlignLeft, u);
	const TInt secs = d > 0.7f && sinf(iEnv.iTime * 0.31f) > 0.7f ? Max(0, TInt(iResult.iSeconds * 2.f) - TInt(iResult.iSeconds * 3.f) + 600) : TInt(iResult.iSeconds);
	text.Format(_L("%d:%02d"), secs / 60, secs % 60);
	aGc.DrawText(EFontHud, KSideX + KSideW - 18.f, 136.f, 27.f, text, KRgbVerdigris, EAlignRight, u);
	aGc.DrawText(EFontHud, KSideX + 18.f, 170.f, 19.f, _L("In time"), label, EAlignLeft, u);
	for (TInt i = 0; i < 12; i++)
		{
		const TBool lit = i < iChain;
		aGc.DrawRect(KSideX + 112.f + i * 14.f, 158.f, 10.f, 12.f, lit ? KRgbArsenic.Mix(KRgbEmber, i / 14.f) : TRgba(44, 46, 38));
		if (lit)
			{
			aGc.DrawGlow(KSideX + 117.f + i * 14.f, 164.f, 14.f, KRgbArsenic.Alpha(0.35f));
			}
		}
	// wicks and the metronome eye
	DrawCandles(aGc, KSideX + 46.f, 264.f, iEnv.iSession.iWicks, 96.f);
	const TReal32 bx = KSideX + KSideW - 62.f;
	const TReal32 by = 261.f;
	const TReal32 pulse = iEnv.iAudio->Pulse();
	aGc.DrawRing(bx, by, 24.f + 15.f * (1.f - pulse), 3.f, KRgbArsenic.Alpha(0.25f + 0.7f * pulse));
	aGc.DrawGlow(bx, by, 14.f + 26.f * pulse, KRgbArsenic.Alpha(0.25f + 0.6f * pulse));
	aGc.DrawRing(bx, by, 40.f, 1.6f, TRgba(120, 120, 100, 90));

	// tools
	static const char* const KKeys[EToolCount] = { "1", "2", "3", "4" };
	for (TInt i = 0; i < EToolCount; i++)
		{
		const TReal32 x = KSideX + (i & 1) * 154.f + KSlotW * 0.5f;
		const TReal32 y = 334.f + (i >> 1) * 128.f + 58.f;
		const TInt n = iEnv.iSession.iTools[i];
		const TRect slot(TPoint(KSideX + (i & 1) * 154, 334 + (i >> 1) * 128), TSize(KSlotW, 116));
		const TBool over = slot.Contains(iEnv.iPointer);
		if (iTool == i)
			{
			aGc.DrawGlow(x, y, 90.f, KRgbArsenic.Alpha(0.5f + 0.2f * sinf(iEnv.iTime * 6.f)));
			}
		aGc.DrawSprite(ESpriteToolNeedle + i, x, y + (over && n ? -3.f : 0.f), over && n ? 112.f : 104.f, 0.f, n > 0 ? TRgba(236, 236, 230) : TRgba(70, 70, 66));
		text.Zero();
		text.AppendNum(n);
		aGc.DrawText(EFontHud, x + 60.f, y - 30.f, 25.f, text, n ? KRgbBone : TRgba(90, 86, 74), EAlignRight);
		aGc.DrawText(EFontHud, x - 60.f, y + 50.f, 15.f, TPtrC((const TText8*)KKeys[i]), TRgba(110, 106, 90));
		}
	// palm and keepsake
	const TInt flat = iLevel->iLattice == LAT_RND ? TInt(LAT_SQR) : iLevel->iLattice;
	if (iPalmCount == 0)
		{
		aGc.DrawText(EFontHud, KSideX + 71.f, 650.f, 18.f, _L("palm"), TRgba(96, 92, 78), EAlignCentre);
		}
	for (TInt i = 0; i < iPalmCount; i++)
		{
		TReal32 a;
		TReal32 b;
		TReal32 ux;
		TReal32 uy;
		lat_center(flat, iPalm[i].iCells, iPalm[i].iCount, &a, &b);
		lat_unit(flat, 24, a, b, &ux, &uy);
		const TReal32 sc = iPalmCount > 1 ? 21.f : 30.f;
		DrawStone(aGc, flat, 24, iPalm[i].iCells, iPalm[i].iCount, 0, 0, KSideX + 71.f + (iPalmCount > 1 ? (i * 2 - 1) * 32.f : 0.f) - ux * sc, 643.f - uy * sc, sc, iPalm[i].iMaterial, TRgba(220, 220, 220), 0, 0);
		}
	if (iEnv.iSession.iKeepsake >= 0)
		{
		aGc.DrawSprite(ESpriteKeepPlumb + iEnv.iSession.iKeepsake, KSideX + 154.f + 71.f, 643.f, 88.f, 0.05f * sinf(iEnv.iTime * 1.1f), TRgba(230, 230, 222));
		}
	// the chute
	const TRect drop(TPoint(KSideX, KBeltY), TSize(KSideW, KBeltH));
	if (iDropBroken > 0)
		{
		text.Format(_L("closed  %d"), TInt(iDropBroken) + 1);
		aGc.DrawText(EFontTitle, KSideX + KSideW * 0.5f, KBeltY + 92.f, 30.f, text, TRgba(224, 92, 60), EAlignCentre, 0.8f);
		}
	else
		{
		aGc.DrawText(EFontHud, KSideX + KSideW * 0.5f, KBeltY + 34.f, 18.f, _L("chute"), iHolding && drop.Contains(iEnv.iPointer) ? KRgbBone : TRgba(100, 96, 80), EAlignCentre);
		if (iDropBusy > 0)
			{
			const TReal32 k = 1.f - iDropBusy / 2.4f;
			TReal32 a;
			TReal32 b;
			TReal32 ux;
			TReal32 uy;
			lat_center(flat, iDropping.iCells, iDropping.iCount, &a, &b);
			lat_unit(flat, 24, a, b, &ux, &uy);
			const TReal32 sc = 34.f * (1.f - 0.75f * k);
			DrawStone(aGc, flat, 24, iDropping.iCells, iDropping.iCount, 0, 0, KSideX + KSideW * 0.5f - ux * sc, KBeltY + 88.f + 40.f * k - uy * sc, sc, iDropping.iMaterial, TRgba(200, 200, 200).Mix(KRgbBlack, k), 0, 0);
			}
		}
	}
void CInlayBoard::DrawHeld(CInlayGc& aGc)
	{
	const TReal32 mx = TReal32(iEnv.iPointer.iX);
	const TReal32 my = TReal32(iEnv.iPointer.iY);
	if (iTool == EToolHammer || iTool == EToolNeedle)
		{
		aGc.DrawSprite(ESpriteToolNeedle + iTool, mx + (iTool == EToolHammer ? 10.f : 28.f), my + (iTool == EToolHammer ? 14.f : -28.f), 96.f, iTool == EToolHammer ? -0.4f : KPi, TRgba());
		return;
		}
	if (!iHolding)
		{
		return;
		}
	const TInt lat = iLevel->iLattice;
	const TBool onBoard = mx > KBoardX && mx < KBoardX + KBoardW && my > KBoardY && my < KBoardY + KBoardH;
	TInt a;
	TInt b;
	const TBool fits = onBoard && Snap(iHeld, mx, my, a, b);
	if (fits && iSpin == 0.f)
		{
		const TRgba c = TRgba(255, 255, 255, TInt(150 + 60 * sinf(iEnv.iTime * 9.f)));
		DrawStone(aGc, lat, iLevel->iSectors, iHeld.iCells, iHeld.iCount, a, b, iOx, iOy, iScale, iHeld.iMaterial, c, 0, 0);
		}
	if (lat == LAT_RND && onBoard)
		{
		// on the wheel a stone bends to the ring it is over
		TReal32 ux;
		TReal32 uy;
		TReal32 ca;
		TReal32 cb;
		TReal32 ha;
		TReal32 hb;
		ToUnit(mx, my, ux, uy);
		lat_axes(lat, iLevel->iSectors, ux, uy, &ha, &hb);
		lat_center(lat, iHeld.iCells, iHeld.iCount, &ca, &cb);
		TStone ghost = iHeld;
		ghost.iA = fits ? a : TInt(floorf(ha - ca + 0.5f));
		ghost.iB = fits ? b : Max(0, TInt(floorf(hb - cb + 0.5f)));
		LatCell moved[LAT_MAXCELLS];
		TReal32 polys[LAT_MAXCELLS * 8];
		TInt corners[LAT_MAXCELLS];
		TReal32 outline[LAT_MAXPTS * 2];
		TReal32* p = polys;
		for (TInt j = 0; j < ghost.iCount; j++)
			{
			moved[j].a = TInt16(ghost.iCells[j].a + ghost.iA);
			moved[j].b = TInt16(ghost.iCells[j].b + ghost.iB);
			moved[j].k = 0;
			corners[j] = lat_poly(lat, iLevel->iSectors, moved[j], p);
			p += 2 * corners[j];
			}
		const TInt n = lat_outline(lat, iLevel->iSectors, moved, ghost.iCount, outline, LAT_MAXPTS);
		const TInt total = TInt(p - polys) / 2;
		const TReal32 c = cosf(iSpin);
		const TReal32 s = sinf(iSpin);
		for (TInt q = 0; q < total + n; q++)
			{
			TReal32* v = q < total ? polys + 2 * q : outline + 2 * (q - total);
			const TReal32 x = v[0];
			const TReal32 y = v[1];
			v[0] = iOx + iScale * (x * c - y * s);
			v[1] = iOy + iScale * (x * s + y * c);
			}
		aGc.DrawGem(outline, n, polys, corners, ghost.iCount, iScale, ghost.iMaterial, fits ? TRgba(255, 255, 255, 235) : TRgba(190, 150, 140, 150), 0, 0);
		return;
		}
	const TInt flat = lat == LAT_RND ? TInt(LAT_SQR) : lat;
	const TReal32 sc = onBoard ? iScale : iBeltScale;
	TReal32 ca;
	TReal32 cb;
	TReal32 ux;
	TReal32 uy;
	lat_center(flat, iHeld.iCells, iHeld.iCount, &ca, &cb);
	lat_unit(flat, 24, ca, cb, &ux, &uy);
	if (!fits || iSpin != 0.f)
		{
		DrawStone(aGc, flat, 24, iHeld.iCells, iHeld.iCount, 0, 0, mx - ux * sc + 7.f, my - uy * sc + 12.f, sc, 6, TRgba(0, 0, 0, 90), 0, 0);
		}
	DrawStone(aGc, flat, 24, iHeld.iCells, iHeld.iCount, 0, 0, mx - ux * sc, my - uy * sc, sc, iHeld.iMaterial, fits ? TRgba(255, 255, 255, 60) : TRgba(236, 230, 226, 240), 0.1f * sinf(iEnv.iTime * 2.f), 0.05f);
	if (iHeld.iSwirl)
		{
		aGc.DrawSwirl(mx, my, 12.f, 1.f);
		}
	}
void CInlayBoard::DrawPause(CInlayGc& aGc)
	{
	aGc.DrawRect(0, 0, KScreenW, KScreenH, TRgba(4, 7, 5, 190));
	aGc.DrawText(EFontTitle, 800.f, 300.f, 66.f, _L("The house is waiting"), KRgbBone, EAlignCentre, iDread / 100.f);
	static const char* const KHelp[6] =
		{
		"Click a stone, click the panel. Right-click or wheel turns it; F or middle-click flips it.",
		"Fill every cell before the belt fills. Set stones on the beat to build a chain.",
		"Three touching stones of one colour make a vein, and the belt hesitates.",
		"1 needle: fill one cell.  2 hammer: smash a stone, or a warden mid-reach.",
		"3 bell jar: nothing can overflow or be taken.  4 egg timer: the belt stops.",
		"Space keeps a stone in your palm. The chute takes what you cannot use."
		};
	for (TInt i = 0; i < 6; i++)
		{
		aGc.DrawText(EFontLetter, 800.f, 372.f + i * 36.f, 25.f, TPtrC((const TText8*)KHelp[i]), KRgbBoneDim, EAlignCentre);
		}
	if (Button(aGc, TRect(TPoint(560, 620), TSize(220, 58)), _L("Go on"), 27.f))
		{
		iState = EPlaying;
		}
	if (Button(aGc, TRect(TPoint(820, 620), TSize(220, 58)), _L("Leave the panel"), 24.f))
		{
		iEnv.iObserver->HandleCommandL(ECmdAbandon, 0);
		}
	}
void CInlayBoard::DrawL(CInlayGc& aGc)
	{
	const TReal32 d = iDread / 100.f;
	const TReal32 dim = 0.66f - 0.14f * d + (iState == EWinning ? 0.35f * Min(1.f, iStateAge * 0.6f) : 0.f);
	aGc.DrawRoomL(iLevel->iRoom, Clamp(d * 1.15f - 0.05f, 0.f, 1.f), dim, iEnv.iAudio->Pulse(), TRgba(), TReal32(iEnv.iPointer.iX), TReal32(iEnv.iPointer.iY));
	DrawPanel(aGc);
	DrawWarden(aGc);
	DrawDesk(aGc);
	DrawBelt(aGc);
	DrawSide(aGc);
	iFx->Draw(aGc);
	if (iSayLeft > 0 || (iPhase == 1 && iFinalStone && iState == EPlaying))
		{
		const TPtrC line = iSayLeft > 0 ? TPtrC(iSay) : TPtrC(_L("One stone left. It is the warm one. You may set it, or you may drop it."));
		const TReal32 k = iSayLeft > 0 ? Min(1.f, iSayLeft) : 1.f;
		const TReal32 w = aGc.TextWidth(EFontLetter, 29.f, line) + 60.f;
		aGc.DrawRect(KBoardX + KBoardW * 0.5f - w * 0.5f, KBoardY + 18.f, w, 46.f, TRgba(6, 8, 6, TInt(170 * k)));
		aGc.DrawText(EFontLetter, KBoardX + KBoardW * 0.5f, KBoardY + 50.f, 29.f, line, KRgbBone.Alpha(k), EAlignCentre, d);
		}
	if (iState == EWinning && iResult.iEnding == 0)
		{
		aGc.DrawText(EFontTitle, 634.f, KBeltY + 104.f, 62.f, _L("Panel complete"), TRgba(232, 206, 140).Alpha(Min(1.f, iStateAge)), EAlignCentre, d * 0.5f);
		}
	if (iState == ELosing)
		{
		aGc.DrawText(EFontTitle, 634.f, KBeltY + 104.f, 50.f, _L("The last wick is out"), TRgba(224, 110, 80), EAlignCentre, 1.f);
		}
	DrawHeld(aGc);
	if (iState == EPaused)
		{
		DrawPause(aGc);
		}
	iClick = EFalse;
	}

// ---- Test harness ----------------------------------------------------------

void CInlayBoard::BotStepL(TBool aFast)
	{
	if (iState != EPlaying)
		{
		return;
		}
	if (!iHolding && iPalmCount > 0)
		{
		iHeld = iPalm[--iPalmCount];
		iHolding = ETrue;
		}
	if (!iHolding && iBelt.Count() > 0)
		{
		PickL(iEnv.RandInt(iBelt.Count()));
		}
	if (!iHolding)
		{
		return;
		}
	if (iFinalStone && !aFast)
		{
		// the soak run's other opinion about the last stone
		TPointerEvent press;
		press.iType = TPointerEvent::EButton1Down;
		press.iPosition = TPoint(1424, 800);
		press.iWheel = 0;
		HandlePointerEventL(press);
		return;
		}
	LatCell* empties = static_cast<LatCell*>(User::AllocL(sizeof(LatCell) * KMaxPanelCells));
	CleanupStack::PushL(static_cast<TAny*>(empties));
	const TInt n = lat_empties(iBoard, empties, KMaxPanelCells);
	const TInt turns = iLevel->iLattice == LAT_TRI ? 6 : 4;
	TBool done = EFalse;
	for (TInt t = 0; t < (aFast ? 900 : 160) && !done && n > 0; t++)
		{
		iHeld.iRot = iEnv.RandInt(turns);
		iHeld.iMirror = iEnv.RandInt(2);
		Reorient(iHeld);
		const LatCell& c = empties[iEnv.RandInt(n)];
		for (TInt j = 0; j < iHeld.iCount && !done; j++)
			{
			if (iHeld.iCells[j].k == c.k && lat_fits(iBoard, iHeld.iCells, iHeld.iCount, c.a - iHeld.iCells[j].a, c.b - iHeld.iCells[j].b))
				{
				iHolding = EFalse;
				TStone stone = iHeld;
				PlaceL(stone, c.a - iHeld.iCells[j].a, c.b - iHeld.iCells[j].b);
				done = ETrue;
				}
			}
		}
	CleanupStack::PopAndDestroy();	// empties
	if (!done && iHolding && iDropBusy <= 0)
		{
		iHolding = EFalse;
		iDropping = iHeld;
		iDropBusy = 2.4f;
		}
	else if (!done && iHolding)
		{
		iHolding = EFalse;
		iHeld.iX = KBeltW;
		iBelt.AppendL(iHeld);
		}
	}

// End of File
