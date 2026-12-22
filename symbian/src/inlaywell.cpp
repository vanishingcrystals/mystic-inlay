// INLAYWELL.CPP
//
// See INLAYWELL.H
//

#include "inlaywell.h"
#include <math.h>

const TReal32 KRimRadius = 392.f;
const TReal32 KBoltSpeed = 34.f;
const TReal32 KFallSpeed = 46.f;
const TInt KGateCount = 26;

LOCAL_C TRgba TokenColour(TInt aKind)
	{
	static const TUint8 KRgb[7][3] = { { 255, 240, 160 }, { 255, 170, 70 }, { 150, 220, 255 }, { 200, 255, 170 }, { 255, 140, 210 }, { 255, 190, 90 }, { 255, 255, 255 } };
	return TRgba(KRgb[aKind][0], KRgb[aKind][1], KRgb[aKind][2]);
	}

CInlayWell* CInlayWell::NewL(CInlayEnv& aEnv, const TLevel& aLevel)
	{
	CInlayWell* self = new (ELeave) CInlayWell(aEnv);
	CleanupStack::PushL(self);
	self->ConstructL(aLevel);
	CleanupStack::Pop(self);
	return self;
	}
CInlayWell::CInlayWell(CInlayEnv& aEnv) : CInlayControl(aEnv), iLastBeat(-1)
	{
	}
CInlayWell::~CInlayWell()
	{
	User::Free(iLevel);
	delete iFx;
	iFalling.Close();
	iEnemies.Close();
	iBolts.Close();
	iTokens.Close();
	iGates.Close();
	}
void CInlayWell::ConstructL(const TLevel& aLevel)
	{
	iLevel = static_cast<TLevel*>(User::AllocL(sizeof(TLevel)));
	Mem::Copy(iLevel, &aLevel, sizeof(TLevel));
	iFx = CInlayFx::NewL(iEnv);
	iLanes = Clamp(aLevel.iWellLanes, 10, KMaxLanes);
	iGoal = aLevel.iWellGoal;
	iShapeA = aLevel.iWellShape;
	iShapeB = iShapeA;
	iDread = Max(aLevel.iDreadFloor, iEnv.iSession.iDread * 0.6f);
	iBells = 1;
	iSpawnIn = 3.f;
	iCx = 800.f;
	iCy = 450.f;
	iResult.iWicks = iEnv.iSession.iWicks;
	for (TInt i = 0; i < 3; i++)
		{
		iNext[i] = iEnv.RandInt(6);
		}
	wb_rim(iShapeA, iShapeB, 0.f, iLanes, 0.f, 0.f, iRim);
	RaiseL(2);
	NextStoneL();
	}

// ---- Web geometry ----------------------------------------------------------

// Depth 0 is the rim, KDepth the bottom. The tube twists slightly and leans away from the claw.
void CInlayWell::Project(TReal32 aLane, TReal32 aDepth, TReal32& aX, TReal32& aY) const
	{
	TReal32 lane = fmodf(aLane, TReal32(iLanes));
	if (lane < 0)
		{
		lane += iLanes;
		}
	const TInt i = Min(iLanes - 1, TInt(lane));
	const TReal32 f = lane - i;
	const TReal32 x = iRim[2 * i] + (iRim[2 * i + 2] - iRim[2 * i]) * f;
	const TReal32 y = iRim[2 * i + 1] + (iRim[2 * i + 3] - iRim[2 * i + 1]) * f;
	const TReal32 z = aDepth - iDive;
	const TReal32 k = z > -3.2f ? 1.f / (1.f + 0.265f * z) : 6.5f;
	const TReal32 a = 0.018f * z * sinf(iEnv.iTime * 0.27f);
	const TReal32 c = cosf(a);
	const TReal32 s = sinf(a);
	const TReal32 depthLean = 1.f - k;
	aX = 800.f + (iCx - 800.f) * depthLean + KRimRadius * k * (x * c - y * s);
	aY = 452.f + (iCy - 452.f) * depthLean + KRimRadius * k * (x * s + y * c);
	}
void CInlayWell::EdgeQuad(TReal32 aLane0, TReal32 aLane1, TReal32 aDepth0, TReal32 aDepth1, TReal32* aXy) const
	{
	Project(aLane0, aDepth0, aXy[0], aXy[1]);
	// the far edge of the last lane is the seam: sample just short of it
	Project(aLane1 - 0.001f, aDepth0, aXy[2], aXy[3]);
	Project(aLane1 - 0.001f, aDepth1, aXy[4], aXy[5]);
	Project(aLane0, aDepth1, aXy[6], aXy[7]);
	}
TRgba CInlayWell::WebColour(TReal32 aShift) const
	{
	// the web's hue walks round slowly and jumps with every ring that closes
	const TReal32 h = iEnv.iTime * 0.045f + iSealed * 0.17f + aShift + 0.28f;
	const TReal32 r = 0.5f + 0.5f * cosf(2.f * KPi * h);
	const TReal32 g = 0.5f + 0.5f * cosf(2.f * KPi * (h + 0.36f));
	const TReal32 b = 0.5f + 0.5f * cosf(2.f * KPi * (h + 0.67f));
	return TRgba(TInt(60 + 180 * r), TInt(70 + 180 * g), TInt(70 + 180 * b));
	}

// ---- Stones ----------------------------------------------------------------

void CInlayWell::NextStoneL()
	{
	Mem::FillZ(&iStone, sizeof(iStone));
	iStone.iShape = iNext[0];
	iNext[0] = iNext[1];
	iNext[1] = iNext[2];
	static const TInt KBag[14] = { 0, 1, 1, 1, 2, 2, 3, 3, 3, 4, 4, 5, 6, 7 };
	iNext[2] = KBag[iEnv.RandInt(14)];
	iStone.iMaterial = lat_shape(LAT_SQR, iStone.iShape)->mat;
	iStone.iCount = lat_orient(LAT_SQR, iStone.iShape, 0, 0, iStone.iCells);
	}
void CInlayWell::TurnStone(TInt aBy)
	{
	iStone.iRot = (iStone.iRot + aBy + 4) % 4;
	iStone.iCount = lat_orient(LAT_SQR, iStone.iShape, iStone.iRot, iStone.iMirror, iStone.iCells);
	iEnv.iAudio->Play(ESfxTurn, 0.3f);
	}
// Where the stone would come to rest: offset of its cell row 0, counted from the rim.
TInt CInlayWell::Landing(const TFalling& aStone) const
	{
	TInt width = 0;
	for (TInt i = 0; i < aStone.iCount; i++)
		{
		width = Max(width, TInt(aStone.iCells[i].a));
		}
	TInt rest = -3;
	for (TInt d = -3; d < KDepth; d++)
		{
		TBool ok = ETrue;
		for (TInt i = 0; i < aStone.iCount && ok; i++)
			{
			const TInt lane = Wrap(aStone.iLane + aStone.iCells[i].a - (width + 1) / 2);
			const TInt depth = d + aStone.iCells[i].b;
			ok = depth < KDepth && (depth < 0 || iCell[lane][depth] == 0) && depth < KDepth - iThread[lane] + 0.5f;
			}
		if (!ok)
			{
			break;
			}
		rest = d;
		}
	return rest;
	}
void CInlayWell::LaunchL()
	{
	if (iReload > 0 || iJump > 0)
		{
		return;
		}
	TFalling f = iStone;
	f.iLane = Wrap(TInt(floorf(iPos + 0.5f)));
	f.iLand = Landing(f);
	f.iDepthPos = -1.f;
	f.iInTime = fabsf(iEnv.iAudio->BeatError()) < 0.105f * (iEnv.iSession.iKeepsake == EKeepFork ? 1.7f : 1.f);
	iFalling.AppendL(f);
	iReload = 0.16f;
	iEnv.iAudio->Play(ESfxLaunch, 0.65f, (iEnv.iPointer.iX - 800.f) / 900.f, TReal32(4 - f.iCount));
	NextStoneL();
	}
void CInlayWell::SettleL(TFalling& aStone)
	{
	TInt width = 0;
	for (TInt i = 0; i < aStone.iCount; i++)
		{
		width = Max(width, TInt(aStone.iCells[i].a));
		}
	aStone.iLand = Landing(aStone);
	TBool choked = EFalse;
	TReal32 x = 800.f;
	TReal32 y = 450.f;
	for (TInt i = 0; i < aStone.iCount; i++)
		{
		const TInt lane = Wrap(aStone.iLane + aStone.iCells[i].a - (width + 1) / 2);
		const TInt depth = aStone.iLand + aStone.iCells[i].b;
		if (depth < 0)
			{
			choked = ETrue;
			continue;
			}
		iCell[lane][depth] = TInt8(2 + aStone.iMaterial);
		iFlash[lane][depth] = 1.f;
		Project(lane + 0.5f, depth + 0.5f, x, y);
		}
	if (aStone.iInTime)
		{
		iChain++;
		iChainDecay = 8.f;
		iResult.iOnBeat++;
		iResult.iBestChain = Max(iResult.iBestChain, iChain);
		iDread = Max(iLevel->iDreadFloor, iDread - 0.6f);
		}
	iResult.iPlaced++;
	const TInt gain = 8 * aStone.iCount * (4 + Min(16, iChain)) / 4;
	iResult.iScore += gain;
	iFx->BurstL(x, y, CInlayBoard::MaterialColour(aStone.iMaterial), aStone.iInTime ? 12 : 5, 200.f);
	iEnv.iAudio->Play(ESfxSet, 0.6f, (x - 800.f) / 900.f, TReal32(3 - aStone.iCount));
	iEnv.iAudio->PlayTuned(1 + Min(10, iChain), aStone.iInTime ? 0.55f : 0.25f, (x - 800.f) / 900.f);
	// teach the Architect with the same signal the boards use
	TInt open = 0;
	for (TInt l = 0; l < iLanes; l++)
		{
		for (TInt d = 0; d < KDepth; d++)
			{
			open += iCell[l][d] == 0;
			}
		}
	TMoment m;
	m.iLattice = LAT_RND;
	m.iShape = aStone.iShape;
	m.iLeft = TReal32(open) * 0.6f;
	m.iFill = 1.f - TReal32(open) / (iLanes * KDepth);
	m.iContact = 0.5f;
	m.iTurns = aStone.iRot;
	m.iDread = iDread / 100.f;
	m.iChain = TReal32(iChain);
	m.iSeconds = iSinceSet;
	arch_observe(iEnv.iStore->Architect(), &m, aStone.iInTime);
	iSinceSet = 0;
	iPeak = Max(iPeak, m.iFill);
	SealL();
	if (choked)
		{
		for (TInt l = 0; l < iLanes; l++)
			{
			for (TInt d = 0; d < 5; d++)
				{
				if (iCell[l][d])
					{
					iCell[l][d] = 0;
					Project(l + 0.5f, d + 0.5f, x, y);
					iFx->BurstL(x, y, TRgba(200, 200, 190), 3, 320.f, 1);
					}
				}
			}
		HurtL(_L("The well has choked."));
		}
	}
void CInlayWell::SealL()
	{
	TInt closed = 0;
	for (TInt d = KDepth - 1; d >= 0; d--)
		{
		TBool full = ETrue;
		for (TInt l = 0; l < iLanes; l++)
			{
			full = full && iCell[l][d] != 0;
			}
		if (!full)
			{
			continue;
			}
		closed++;
		for (TInt l = 0; l < iLanes; l++)
			{
			TReal32 x;
			TReal32 y;
			Project(l + 0.5f, d + 0.5f, x, y);
			iFx->BurstL(x, y, iCell[l][d] > 1 ? CInlayBoard::MaterialColour(iCell[l][d] - 2) : TRgba(210, 206, 190), 4, 420.f, l & 1);
			for (TInt q = d; q > 0; q--)
				{
				iCell[l][q] = iCell[l][q - 1];
				iFlash[l][q] = Max(iFlash[l][q - 1], 0.6f);
				}
			iCell[l][0] = 0;
			}
		d++;	// the row that slid down has to be looked at again
		}
	if (closed == 0)
		{
		return;
		}
	iSealed += closed;
	const TInt gain = 400 * closed * closed * (4 + Min(16, iChain)) / 4;
	iResult.iScore += gain;
	iResult.iVeins += closed;
	TBuf<48> text;
	text.Format(closed == 1 ? _L("ring sealed  +%d") : _L("rings sealed  +%d"), gain);
	iFx->PopupL(800.f, 430.f, text, TRgba(255, 240, 200), 40.f);
	iEnv.iAudio->Play(ESfxRing, 1.f, 0.f, TReal32(Min(12, 2 * iSealed % 13)));
	iShake = iEnv.iStore->Settings().iCalmLight ? 2.f : 8.f;
	iBellFlash = 0.5f;
	// whatever was climbing is thrown back
	for (TInt i = 0; i < iEnemies.Count(); i++)
		{
		iEnemies[i].iDepthPos = Min(TReal32(KDepth), iEnemies[i].iDepthPos + 4.f);
		iEnemies[i].iGnaw = 0;
		}
	if (iSealed % 3 == 0 || closed > 1)
		{
		iShapeA = iMorph >= 1.f ? iShapeB : iShapeA;
		iShapeB = (iShapeB + 1 + iEnv.RandInt(7)) % 9;
		iMorph = 0.f;
		}
	if (iSealed >= iGoal || (iLevel->iMode == EModeWell && iEnv.iSession.iTokens >= 3))
		{
		iState = EDiving;
		iStateAge = 0;
		iEnv.iAudio->Play(ESfxComplete, 0.9f);
		return;
		}
	if (iSealed % 4 == 0)
		{
		RaiseL(1 + (iSealed > 12));
		}
	}
// A new storey rises from below: dead plaster with a skyline cut by the generator.
void CInlayWell::RaiseL(TInt aRows)
	{
	TInt sky[KMaxLanes];
	rs_skyline(&iEnv.iRandom, iLanes, aRows, 1.f, sky);
	for (TInt l = 0; l < iLanes; l++)
		{
		for (TInt d = 0; d < KDepth - sky[l]; d++)
			{
			iCell[l][d] = iCell[l][d + sky[l]];
			}
		for (TInt d = KDepth - sky[l]; d < KDepth; d++)
			{
			iCell[l][d] = 1;
			iFlash[l][d] = 0.5f;
			}
		}
	}

// ---- What lives there ------------------------------------------------------

void CInlayWell::SpawnEnemyL()
	{
	const TInt level = iLevel->iIndex + iSealed / 2 + (iEnv.iSession.iDifficulty == EMaster ? 6 : 0);
	const TInt roll = iEnv.RandInt(100);
	TEnemy e;
	Mem::FillZ(&e, sizeof(e));
	e.iKind = EFinger;
	if (level > 8 && roll < 14)
		{
		e.iKind = EBlink;
		}
	else if (level > 5 && roll < 30)
		{
		e.iKind = EMoth;
		}
	else if (level > 3 && roll < 46)
		{
		e.iKind = ECradle;
		}
	else if (roll < 66)
		{
		e.iKind = EThread;
		}
	e.iTo = iEnv.RandInt(iLanes);
	e.iLane = TReal32(e.iTo);
	e.iDepthPos = KDepth;
	e.iHealth = e.iKind == ECradle || e.iKind == EBlink ? 2 : 1;
	e.iTimer = iEnv.Rand(0.4f, 1.2f);
	e.iPhase = iEnv.Rand(0.f, 6.f);
	iEnemies.AppendL(e);
	}
void CInlayWell::KillL(TInt aIndex, TBool aScore)
	{
	const TEnemy e = iEnemies[aIndex];
	TReal32 x;
	TReal32 y;
	Project(e.iLane + 0.5f, e.iDepthPos, x, y);
	iEnemies.Remove(aIndex);
	iFx->BurstL(x, y, WebColour(0.5f), 18, 380.f);
	iFx->BurstL(x, y, TRgba(255, 230, 200), 8, 300.f, 1);
	iEnv.iAudio->Play(ESfxBurst, 0.55f, (x - 800.f) / 900.f, iEnv.Rand(-3.f, 3.f));
	if (e.iKind == ECradle)
		{
		for (TInt i = -1; i <= 1; i += 2)
			{
			TEnemy f;
			Mem::FillZ(&f, sizeof(f));
			f.iKind = EFinger;
			f.iTo = Wrap(TInt(e.iLane) + i);
			f.iLane = TReal32(f.iTo);
			f.iDepthPos = e.iDepthPos;
			f.iHealth = 1;
			f.iTimer = 0.8f;
			iEnemies.AppendL(f);
			}
		}
	if (!aScore)
		{
		return;
		}
	static const TInt KWorth[5] = { 150, 50, 250, 200, 100 };
	iResult.iScore += KWorth[e.iKind];
	iKills++;
	if (iKills % 7 == 0)
		{
		static const TInt KOrder[9] = { EPowerLaser, EPowerWick, EPowerLevitate, EPowerPoints, EPowerApprentice, EPowerWick, EPowerBell, EPowerWick, EPowerOut };
		TToken t;
		t.iKind = KOrder[iTokenStep++ % 9];
		if (t.iKind == EPowerOut && iLevel->iMode == EModeWell)
			{
			t.iKind = EPowerPoints;
			}
		t.iLane = Wrap(TInt(e.iLane));
		t.iDepthPos = e.iDepthPos;
		iTokens.AppendL(t);
		}
	}
void CInlayWell::HurtL(const TDesC& aWhy)
	{
	if (iGrace > 0 || iState != EPlaying)
		{
		return;
		}
	iState = EHurt;
	iStateAge = 0;
	iChain = 0;
	iDread = Min(100.f, iDread + 12.f);
	iShake = iEnv.iStore->Settings().iCalmLight ? 4.f : 16.f;
	iEnv.iAudio->Play(ESfxGrab, 1.f);
	Say(aWhy, 3.f);
	if (iEnv.iSession.iDifficulty != EApprentice)
		{
		if (iEnv.iSession.iKeepsake == EKeepCandle)
			{
			iEnv.iSession.iKeepsake = EKeepNone;
			}
		else
			{
			iResult.iWicks = --iEnv.iSession.iWicks;
			}
		}
	iEnemies.Reset();
	iBolts.Reset();
	if (iEnv.iSession.iWicks <= 0)
		{
		iState = ELosing;
		}
	}
void CInlayWell::BellL()
	{
	if (iBells <= 0 || iState != EPlaying)
		{
		iEnv.iAudio->Play(ESfxBad, 0.5f);
		return;
		}
	iBells--;
	iBellFlash = 1.f;
	iEnv.iAudio->Play(ESfxZap, 1.f);
	for (TInt i = iEnemies.Count() - 1; i >= 0; i--)
		{
		KillL(i, ETrue);
		}
	for (TInt i = iEnemies.Count() - 1; i >= 0; i--)
		{
		KillL(i, ETrue);		// including what the cradles let go
		}
	for (TInt l = 0; l < iLanes; l++)
		{
		iThread[l] = 0;
		}
	}
void CInlayWell::TakeTokenL(TInt aKind)
	{
	static const char* const KNames[EPowerCount] = { "needle fire", "2000", "you may lift", "the apprentice", "bell mended", "a wick", "out of here" };
	TBuf<48> text(TPtrC((const TText8*)KNames[aKind]));
	switch (aKind)
		{
		case EPowerLaser:
			iLaser = 40.f;
			break;
		case EPowerPoints:
			iResult.iScore += 2000;
			break;
		case EPowerLevitate:
			iCanJump = ETrue;
			text.Append(_L(" (space)"));
			break;
		case EPowerApprentice:
			iApprentice = 40.f;
			iApprenticePos = iPos + iLanes * 0.5f;
			break;
		case EPowerBell:
			iBells++;
			break;
		case EPowerWick:
			iEnv.iSession.iTokens++;
			text.Format(_L("wick %d of 3"), Min(3, iEnv.iSession.iTokens));
			break;
		default:
			iSealed = iGoal;
			iState = EDiving;
			iStateAge = 0;
			break;
		}
	iFx->PopupL(800.f, 380.f, text, KRgbArsenic, 38.f);
	iEnv.iAudio->Play(ESfxPower, 0.9f);
	}
void CInlayWell::TickEnemiesL(TReal32 aDelta)
	{
	const TReal32 speed = 0.95f + 0.045f * Min(20, iLevel->iIndex + iSealed) + (iEnv.iSession.iDifficulty == EMaster ? 0.35f : iEnv.iSession.iDifficulty == EApprentice ? -0.3f : 0.f);
	const TInt claw = Wrap(TInt(floorf(iPos + 0.5f)));
	for (TInt i = iEnemies.Count() - 1; i >= 0; i--)
		{
		TEnemy& e = iEnemies[i];
		e.iPhase += aDelta;
		e.iTimer -= aDelta;
		const TReal32 delta = e.iTo - e.iLane;
		if (fabsf(delta) > 0.02f)
			{
			e.iLane += Clamp(delta, -aDelta * 5.f, aDelta * 5.f);
			}
		const TInt lane = Wrap(TInt(floorf(e.iLane + 0.5f)));
		const TInt row = TInt(e.iDepthPos);
		const TBool atRim = e.iDepthPos <= 0.05f;
		if (e.iGnaw > 0)
			{
			e.iGnaw -= aDelta;
			if (e.iGnaw <= 0 && row >= 0 && row < KDepth && iCell[lane][row] > 1)
				{
				// it takes the stone, and the ones above settle into the gap
				TReal32 x;
				TReal32 y;
				Project(lane + 0.5f, row + 0.5f, x, y);
				iFx->BurstL(x, y, CInlayBoard::MaterialColour(iCell[lane][row] - 2), 12, 300.f, 1);
				for (TInt q = row; q > 0; q--)
					{
					iCell[lane][q] = iCell[lane][q - 1];
					}
				iCell[lane][0] = 0;
				iEnv.iAudio->Play(ESfxHammer, 0.4f, (x - 800.f) / 900.f, -5.f);
				iDread = Min(100.f, iDread + 0.8f);
				}
			continue;
			}
		switch (e.iKind)
			{
			case EFinger:
			case ECradle:
				if (atRim)
					{
					e.iDepthPos = 0;
					TInt way = claw - lane;
					if (way > iLanes / 2)
						{
						way -= iLanes;
						}
					if (way < -iLanes / 2)
						{
						way += iLanes;
						}
					if (way == 0 && iJump <= 0)
						{
						HurtL(_L("It had hold of you."));
						return;
						}
					if (e.iTimer <= 0 && way != 0)
						{
						e.iTo = TInt(floorf(e.iLane + 0.5f)) + (way > 0 ? 1 : -1);
						e.iTimer = 0.42f;
						}
					}
				else
					{
					e.iDepthPos -= speed * (e.iKind == ECradle ? 0.7f : 1.f) * aDelta;
					if (e.iTimer <= 0)
						{
						e.iTimer = iEnv.Rand(0.6f, 1.5f);
						if (e.iKind == EFinger && iEnv.Rand() < 0.62f)
							{
							e.iTo = TInt(floorf(e.iLane + 0.5f)) + (iEnv.Rand() < 0.5f ? 1 : -1);
							}
						else if (row >= 0 && row < KDepth && iCell[lane][row] > 1)
							{
							e.iGnaw = 1.5f;
							}
						}
					if (e.iKind == ECradle && e.iDepthPos < 2.5f)
						{
						KillL(i, EFalse);
						}
					}
				break;
			case EThread:
				if (!e.iBack)
					{
					e.iDepthPos -= speed * 1.5f * aDelta;
					iThread[lane] = Max(iThread[lane], KDepth - e.iDepthPos);
					if (e.iDepthPos < 4.f + 2.f * sinf(e.iPhase * 3.f))
						{
						e.iBack = ETrue;
						}
					}
				else
					{
					e.iDepthPos += speed * 2.f * aDelta;
					if (e.iDepthPos > KDepth)
						{
						iEnemies.Remove(i);
						}
					}
				break;
			case EMoth:
				e.iDepthPos = Max(0.4f, e.iDepthPos - speed * (0.8f + 0.9f * sinf(e.iPhase * 2.1f)) * aDelta);
				if (e.iTimer <= 0)
					{
					e.iTimer = 0.35f;
					e.iTo = TInt(floorf(e.iLane + 0.5f)) + iEnv.RandInt(3) - 1;
					}
				if (e.iDepthPos < 0.6f && lane == claw && iJump <= 0)
					{
					NextStoneL();
					iFx->PopupL(800.f, 400.f, _L("it took your stone"), KRgbEmber, 30.f);
					iEnv.iAudio->Play(TSfx(ESfxMurmur0 + iEnv.RandInt(12)), 0.8f);
					iDread = Min(100.f, iDread + 3.f);
					KillL(i, EFalse);
					}
				break;
			default:	// EBlink
				if (e.iDepthPos > 1.2f)
					{
					e.iDepthPos -= speed * 0.6f * aDelta;
					}
				if (e.iDepthPos < 6.f && sinf(e.iPhase * 1.6f) > 0.72f && lane == claw && iJump <= 0)
					{
					HurtL(_L("You were in the lane when it looked."));
					return;
					}
				break;
			}
		}
	}

// ---- Time ------------------------------------------------------------------

void CInlayWell::Say(const TDesC& aText, TReal32 aSeconds)
	{
	iSay.Copy(aText.Left(96));
	iSayLeft = aSeconds;
	}
void CInlayWell::TickL(TReal32 aDelta)
	{
	CInlayAudio& audio = *iEnv.iAudio;
	const TReal32 dread = iDread / 100.f;
	if (iState == EPaused)
		{
		audio.SetLevels(0.6f, 0.f, 0.f, 0.4f);
		audio.SetTape(1.f, 0.6f, 0.3f);
		return;
		}
	iAge += aDelta;
	iStateAge += aDelta;
	iFx->Tick(aDelta);
	iShake = Max(0.f, iShake - aDelta * 24.f);
	iBellFlash = Max(0.f, iBellFlash - aDelta * 1.6f);
	iSayLeft = Max(0.f, iSayLeft - aDelta);
	iMorph = Min(1.f, iMorph + aDelta * 0.45f);
	const TReal32 pulse = audio.Pulse();
	wb_rim(iShapeA, iShapeB, iMorph, iLanes, iAge * 1.1f, 0.5f + dread + 0.5f * pulse, iRim);
	for (TInt l = 0; l < iLanes; l++)
		{
		for (TInt d = 0; d < KDepth; d++)
			{
			iFlash[l][d] = Max(0.f, iFlash[l][d] - aDelta * 2.2f);
			}
		}
	audio.SetLevels(1.f, iState == EArriving ? 0.4f : 1.f, Clamp(0.25f + iChain / 6.f + iSealed * 0.05f, 0.f, 1.f), Clamp(dread * 1.2f - 0.1f, 0.f, 1.f));
	audio.SetTape(iState == EDiving ? 1.f + 0.06f * iStateAge : iState == EHurt ? 0.8f : 1.f, 0.05f + 0.4f * dread, iState == ELosing || iState == EHurt ? 0.35f : 1.f);

	// the claw follows the pointer round the rim
	if (iByKeys)
		{
		iPosTarget += iKeyDir * aDelta * 13.f;
		}
	else
		{
		TReal32 best = 1e9f;
		TInt lane = 0;
		for (TInt l = 0; l < iLanes; l++)
			{
			TReal32 x;
			TReal32 y;
			Project(l + 0.5f, 0, x, y);
			const TReal32 a = atan2f(y - 452.f, x - 800.f) - atan2f(iEnv.iPointer.iY - 452.f, iEnv.iPointer.iX - 800.f);
			const TReal32 d = 1.f - cosf(a);
			if (d < best)
				{
				best = d;
				lane = l;
				}
			}
		TReal32 delta = lane - fmodf(iPosTarget, TReal32(iLanes));
		delta -= iLanes * floorf(delta / iLanes + 0.5f);
		iPosTarget += delta;
		}
	iPos += (iPosTarget - iPos) * Min(1.f, aDelta * 26.f);
	TReal32 cx;
	TReal32 cy;
	Project(iPos + 0.5f, 0, cx, cy);
	iCx += (800.f - (cx - 800.f) * 0.24f - iCx) * Min(1.f, aDelta * 3.f);
	iCy += (452.f - (cy - 452.f) * 0.24f - iCy) * Min(1.f, aDelta * 3.f);

	switch (iState)
		{
		case EArriving:
			iDive = -9.f * (1.f - Min(1.f, iStateAge / 1.6f)) * (1.f - Min(1.f, iStateAge / 1.6f));
			if (iStateAge > 1.6f)
				{
				iDive = 0;
				iState = EPlaying;
				iGrace = 1.5f;
				}
			return;
		case EHurt:
			if (iStateAge > 1.4f)
				{
				iState = EPlaying;
				iGrace = 2.f;
				}
			return;
		case EDiving:
			iDive = iStateAge * iStateAge * 5.5f;
			if (iStateAge > 2.2f)
				{
				if (iEnv.iSession.iTokens >= 3)
					{
					iEnv.iSession.iTokens -= 3;
					iState = EProcession;
					iStateAge = 0;
					iGatesMade = 0;
					iGatesHit = 0;
					iFlyX = iFlyY = 0;
					Say(_L("The procession. Steer with the mouse. Pass through every wreath."), 4.f);
					}
				else
					{
					iResult.iWon = ETrue;
					iResult.iPeak = iPeak;
					iEnv.iSession.iDread = iDread;
					if (iEnv.iSession.iDifficulty == EApprentice)
						{
						iResult.iScore = 0;
						}
					arch_finish(iEnv.iStore->Architect(), 1, iResult.iSeconds, iPeak, TReal32(iResult.iBestChain), -1);
					iEnv.iObserver->HandleCommandL(ECmdLevelDone, 1);
					}
				}
			return;
		case EProcession:
			TickProcessionL(aDelta);
			return;
		case ELosing:
			iDive = -iStateAge * 0.6f;
			if (iStateAge > 2.6f)
				{
				iResult.iWon = EFalse;
				iResult.iPeak = 1.f;
				iEnv.iSession.iDread = iDread;
				arch_finish(iEnv.iStore->Architect(), 0, iResult.iSeconds, 1.f, TReal32(iResult.iBestChain), -1);
				iEnv.iObserver->HandleCommandL(ECmdLevelDone, 0);
				}
			return;
		default:
			break;
		}

	iResult.iSeconds += aDelta;
	iSinceSet += aDelta;
	iGrace = Max(0.f, iGrace - aDelta);
	iReload = Max(0.f, iReload - aDelta);
	iJump = Max(0.f, iJump - aDelta);
	iLaser = Max(0.f, iLaser - aDelta);
	iApprentice = Max(0.f, iApprentice - aDelta);
	iChainDecay -= aDelta;
	if (iChainDecay <= 0 && iChain > 0)
		{
		iChain--;
		iChainDecay = 1.2f;
		}
	iDread = Clamp(iDread + aDelta * 0.10f, iLevel->iDreadFloor, 100.f);
	// bolts
	iFireIn -= aDelta;
	if (iFireIn <= 0)
		{
		iFireIn = iLaser > 0 ? 0.055f : 0.115f;
		TBolt b;
		b.iLane = Wrap(TInt(floorf(iPos + 0.5f)));
		b.iDepthPos = 0;
		b.iStrong = iLaser > 0;
		iBolts.AppendL(b);
		if (iApprentice > 0)
			{
			b.iLane = Wrap(TInt(floorf(iApprenticePos + 0.5f)));
			iBolts.AppendL(b);
			}
		iEnv.iAudio->Play(ESfxShot, 0.10f, (cx - 800.f) / 900.f, iLaser > 0 ? 5.f : 0.f, 0.f);
		}
	if (iApprentice > 0 && iEnemies.Count() > 0)
		{
		TReal32 delta = iEnemies[0].iLane - fmodf(iApprenticePos, TReal32(iLanes));
		delta -= iLanes * floorf(delta / iLanes + 0.5f);
		iApprenticePos += Clamp(delta, -aDelta * 9.f, aDelta * 9.f);
		}
	for (TInt i = iBolts.Count() - 1; i >= 0; i--)
		{
		TBolt& b = iBolts[i];
		b.iDepthPos += KBoltSpeed * aDelta;
		TBool spent = b.iDepthPos > KDepth;
		if (iThread[b.iLane] > 0 && b.iDepthPos > KDepth - iThread[b.iLane])
			{
			iThread[b.iLane] = Max(0.f, iThread[b.iLane] - (b.iStrong ? 0.9f : 0.42f));
			spent = ETrue;
			}
		for (TInt j = iEnemies.Count() - 1; j >= 0 && !spent; j--)
			{
			TEnemy& e = iEnemies[j];
			if (Wrap(TInt(floorf(e.iLane + 0.5f))) == b.iLane && fabsf(e.iDepthPos - b.iDepthPos) < 0.9f)
				{
				spent = ETrue;
				e.iHealth -= b.iStrong ? 2 : 1;
				if (e.iHealth <= 0)
					{
					KillL(j, ETrue);
					}
				}
			}
		if (spent)
			{
			iBolts.Remove(i);
			}
		}
	// stones on their way down crush what they meet
	for (TInt i = iFalling.Count() - 1; i >= 0; i--)
		{
		TFalling& f = iFalling[i];
		f.iDepthPos += KFallSpeed * aDelta;
		TInt width = 0;
		for (TInt j = 0; j < f.iCount; j++)
			{
			width = Max(width, TInt(f.iCells[j].a));
			}
		for (TInt e = iEnemies.Count() - 1; e >= 0; e--)
			{
			const TInt lane = Wrap(TInt(floorf(iEnemies[e].iLane + 0.5f)));
			for (TInt j = 0; j < f.iCount; j++)
				{
				if (lane == Wrap(f.iLane + f.iCells[j].a - (width + 1) / 2) && fabsf(iEnemies[e].iDepthPos - f.iDepthPos) < 1.4f && iEnemies[e].iDepthPos <= f.iLand + 1.5f)
					{
					KillL(e, ETrue);
					break;
					}
				}
			}
		if (f.iDepthPos >= f.iLand)
			{
			TFalling done = f;
			iFalling.Remove(i);
			SettleL(done);
			if (iState != EPlaying)
				{
				return;
				}
			}
		}
	for (TInt i = iTokens.Count() - 1; i >= 0; i--)
		{
		iTokens[i].iDepthPos -= aDelta * 2.6f;
		if (iTokens[i].iDepthPos <= 0.2f)
			{
			TInt away = Abs(iTokens[i].iLane - Wrap(TInt(floorf(iPos + 0.5f))));
			away = Min(away, iLanes - away);
			if (away <= 1)
				{
				const TInt kind = iTokens[i].iKind;
				iTokens.Remove(i);
				TakeTokenL(kind);
				continue;
				}
			if (iTokens[i].iDepthPos < -1.2f)
				{
				iTokens.Remove(i);
				}
			}
		}
	iSpawnIn -= aDelta;
	if (iSpawnIn <= 0)
		{
		SpawnEnemyL();
		const TReal32 ease = iEnv.iSession.iDifficulty == EApprentice ? 1.6f : iEnv.iSession.iDifficulty == EMaster ? 0.72f : 1.f;
		iSpawnIn = Max(0.45f, (2.3f - 0.055f * Min(24, iLevel->iIndex + iSealed)) * ease) * iEnv.Rand(0.7f, 1.3f);
		}
	TickEnemiesL(aDelta);
	}
void CInlayWell::TickProcessionL(TReal32 aDelta)
	{
	const TReal32 tx = Clamp((iEnv.iPointer.iX - 800.f) / 430.f, -1.f, 1.f);
	const TReal32 ty = Clamp((iEnv.iPointer.iY - 450.f) / 330.f, -1.f, 1.f);
	iFlyX += (tx - iFlyX) * Min(1.f, aDelta * 6.f);
	iFlyY += (ty - iFlyY) * Min(1.f, aDelta * 6.f);
	const TInt beat = TInt(iEnv.iAudio->Beat());
	if (beat != iLastBeat)
		{
		iLastBeat = beat;
		if ((beat & 1) == 0 && iGatesMade < KGateCount)
			{
			TGate g;
			const TReal32 a = iGatesMade * 0.72f + 0.6f * sinf(iGatesMade * 0.31f);
			const TReal32 r = 0.25f + 0.5f * fabsf(sinf(iGatesMade * 0.47f));
			g.iX = cosf(a) * r;
			g.iY = sinf(a) * r;
			g.iZ = 24.f;
			g.iDone = g.iHit = EFalse;
			iGates.AppendL(g);
			iGatesMade++;
			}
		}
	for (TInt i = iGates.Count() - 1; i >= 0; i--)
		{
		TGate& g = iGates[i];
		g.iZ -= aDelta * 9.f;
		if (!g.iDone && g.iZ < 0.6f)
			{
			g.iDone = ETrue;
			const TReal32 d = sqrtf((g.iX - iFlyX) * (g.iX - iFlyX) + (g.iY - iFlyY) * (g.iY - iFlyY));
			g.iHit = d < 0.34f;
			if (g.iHit)
				{
				iGatesHit++;
				iResult.iScore += 150 * iGatesHit;
				iEnv.iAudio->PlayTuned(iGatesHit % 12, 0.8f, g.iX);
				iFx->BurstL(800.f + g.iX * 430.f, 450.f + g.iY * 330.f, WebColour(0.4f), 20, 500.f);
				}
			else
				{
				iEnv.iAudio->Play(ESfxBad, 0.4f, g.iX);
				}
			}
		if (g.iZ < -0.7f)
			{
			iGates.Remove(i);
			}
		}
	if (iGatesMade >= KGateCount && iGates.Count() == 0)
		{
		for (TInt i = 0; i < EToolCount; i++)
			{
			iEnv.iSession.iTools[i] += iGatesHit / 7;
			}
		if (iLevel->iMode == EModeWell)
			{
			// the endless Well only lets go of you for a moment: back to a clean, deeper rim
			Mem::FillZ(iCell, sizeof(iCell));
			Mem::FillZ(iThread, sizeof(iThread));
			iEnemies.Reset();
			iBolts.Reset();
			iFalling.Reset();
			iTokens.Reset();
			iBells++;
			iEnv.iSession.iWicks = Min(5, iEnv.iSession.iWicks + 1);
			iResult.iWicks = iEnv.iSession.iWicks;
			iDread = Max(0.f, iDread - iGatesHit);
			RaiseL(1 + Min(3, iSealed / 10));
			iState = EArriving;
			iStateAge = 0;
			iSpawnIn = 3.f;
			Say(_L("Further down. It has given you back a wick."), 4.f);
			return;
			}
		iResult.iWon = ETrue;
		iResult.iPeak = iPeak;
		iEnv.iSession.iDread = Max(0.f, iDread - iGatesHit);
		arch_finish(iEnv.iStore->Architect(), 1, iResult.iSeconds, iPeak, TReal32(iResult.iBestChain), -1);
		iEnv.iObserver->HandleCommandL(ECmdLevelDone, 1);
		}
	}

// ---- Input -----------------------------------------------------------------

void CInlayWell::HandlePointerEventL(const TPointerEvent& aEvent)
	{
	CInlayControl::HandlePointerEventL(aEvent);
	if (aEvent.iType == TPointerEvent::EMove)
		{
		iByKeys = EFalse;
		}
	if (iState != EPlaying)
		{
		return;
		}
	switch (aEvent.iType)
		{
		case TPointerEvent::EButton1Down:
			LaunchL();
			break;
		case TPointerEvent::EButton3Down:
			TurnStone(1);
			break;
		case TPointerEvent::EWheel:
			TurnStone(aEvent.iWheel < 0 ? -1 : 1);
			break;
		case TPointerEvent::EButton2Down:
			BellL();
			break;
		default:
			break;
		}
	}
TKeyResponse CInlayWell::OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
	{
	const TInt code = aKey.iCode;
	const TInt dir = code == EStdKeyLeftArrow || code == 'a' ? 1 : code == EStdKeyRightArrow || code == 'd' ? -1 : 0;
	if (dir)
		{
		iByKeys = ETrue;
		if (aType == EEventKeyDown)
			{
			iKeyDir = dir;
			}
		else if (iKeyDir == dir)
			{
			iKeyDir = 0;
			iPosTarget = floorf(iPosTarget + 0.5f);
			}
		return EKeyWasConsumed;
		}
	if (aType != EEventKeyDown)
		{
		return EKeyWasNotConsumed;
		}
	if (code == EStdKeyEscape || code == 'p')
		{
		if (iState == EPaused)
			{
			iState = iResume;
			}
		else
			{
			iResume = iState;
			iState = EPaused;
			}
		iClick = EFalse;
		return EKeyWasConsumed;
		}
	if (iState != EPlaying)
		{
		return EKeyWasNotConsumed;
		}
	switch (code)
		{
		case EStdKeyEnter:
		case 's':
		case EStdKeyDownArrow:
			LaunchL();
			break;
		case 'r':
		case 'w':
		case EStdKeyUpArrow:
			TurnStone(1);
			break;
		case 'q':
			TurnStone(-1);
			break;
		case 'e':
			BellL();
			break;
		case 'f':
			iStone.iMirror = !iStone.iMirror;
			TurnStone(0);
			break;
		case EStdKeySpace:
			if (iCanJump && iJump <= 0)
				{
				iJump = 0.95f;
				iEnv.iAudio->Play(ESfxPower, 0.5f, 0.f, 7.f);
				}
			break;
		default:
			return EKeyWasNotConsumed;
		}
	return EKeyWasConsumed;
	}
void CInlayWell::GetPost(TPostParams& aPost) const
	{
	const TBool calm = iEnv.iStore->Settings().iCalmLight;
	aPost.iDread = iDread / 100.f * 0.5f;
	aPost.iAberration = 0.25f + iBellFlash * 0.8f + iShake * 0.05f;
	aPost.iShake = iShake;
	aPost.iBloom = 0.75f;
	aPost.iFlash = calm ? 0.f : Max(0.f, iBellFlash - 0.6f) * 0.7f;
	aPost.iFlashColour = TRgba(214, 255, 226);
	aPost.iDark = iState == ELosing ? Min(0.9f, iStateAge * 0.4f) : iState == EDiving ? Clamp((iStateAge - 1.7f) * 2.f, 0.f, 1.f) : iState == EArriving ? 1.f - Min(1.f, iStateAge * 1.4f) : 0.f;
	}
TReal32 CInlayWell::Absorption() const
	{ return iState == EPlaying ? 0.35f + Clamp(iChain / 8.f, 0.f, 0.4f) + (iEnemies.Count() < 3 ? 0.2f : 0.f) : 0.f; }
TBool CInlayWell::ScaresAllowed() const
	{ return iLevel->iScares && iState == EPlaying && iAge > 25.f; }
void CInlayWell::AfterScareL()
	{
	iDread = Min(100.f, iDread + 10.f);
	iEnemies.Reset();
	iGrace = 2.5f;
	Say(_L("She went down past you."), 4.f);
	}
TBool CInlayWell::ShowsCursor() const
	{ return iState == EPaused; }

// ---- Drawing ---------------------------------------------------------------

void CInlayWell::DrawWeb(CInlayGc& aGc, TReal32 aGain)
	{
	const TReal32 pulse = iEnv.iAudio->Pulse();
	const TInt claw = Wrap(TInt(floorf(iPos + 0.5f)));
	for (TInt l = 0; l < iLanes; l++)
		{
		TReal32 px;
		TReal32 py;
		Project(TReal32(l), 0, px, py);
		for (TInt d = 1; d <= KDepth; d++)
			{
			TReal32 x;
			TReal32 y;
			Project(TReal32(l), TReal32(d), x, y);
			const TReal32 k = aGain * (0.95f - 0.055f * d);
			aGc.DrawLine(px, py, x, y, 2.6f - 0.15f * d, WebColour(0.02f * d).Alpha(k), ETrue);
			px = x;
			py = y;
			}
		const TReal32 wave = iEnv.iAudio->Beat() * 3.f;
		for (TInt d = 0; d <= KDepth; d++)
			{
			TReal32 q[8];
			EdgeQuad(TReal32(l), TReal32(l + 1), TReal32(d), TReal32(d) + 0.01f, q);
			const TReal32 ripple = 0.5f + 0.5f * sinf(d * 0.9f - wave);
			aGc.DrawLine(q[0], q[1], q[2], q[3], d == 0 ? 3.4f : 1.3f, WebColour(0.03f * d + 0.1f).Alpha(aGain * (d == 0 ? 0.95f : (0.13f + 0.30f * ripple * pulse))), ETrue);
			}
		if (l == claw)
			{
			TReal32 q[8];
			EdgeQuad(TReal32(l), TReal32(l + 1), 0, KDepth, q);
			const TRgba c[4] = { WebColour(0.5f).Alpha(0.20f * aGain), WebColour(0.5f).Alpha(0.20f * aGain), TRgba(0, 0, 0, 0), TRgba(0, 0, 0, 0) };
			aGc.DrawQuad(q, c, ETrue);
			}
		if (iThread[l] > 0.1f)
			{
			TReal32 x0;
			TReal32 y0;
			TReal32 x1;
			TReal32 y1;
			Project(l + 0.5f, KDepth, x0, y0);
			Project(l + 0.5f, KDepth - iThread[l], x1, y1);
			aGc.DrawLine(x0, y0, x1, y1, 3.f, TRgba(240, 232, 210, TInt(220 * aGain)), ETrue);
			aGc.DrawGlow(x1, y1, 14.f, TRgba(255, 240, 210, TInt(200 * aGain)));
			}
		}
	}
void CInlayWell::DrawCells(CInlayGc& aGc, TBool aGlowOnly)
	{
	for (TInt d = KDepth - 1; d >= 0; d--)
		{
		for (TInt l = 0; l < iLanes; l++)
			{
			const TInt v = iCell[l][d];
			if (v == 0)
				{
				continue;
				}
			TReal32 q[8];
			EdgeQuad(l + 0.03f, l + 0.97f, d + 0.04f, d + 0.96f, q);
			const TReal32 fog = 1.f - 0.045f * d;
			if (aGlowOnly)
				{
				if (v > 1)
					{
					aGc.DrawQuad(q, CInlayBoard::MaterialColour(v - 2).Alpha(0.12f + 0.55f * iFlash[l][d]), ETrue);
					}
				continue;
				}
			if (v == 1)
				{
				const TRgba c = TRgba(TInt(92 * fog), TInt(94 * fog), TInt(84 * fog));
				aGc.DrawQuad(q, c.Mix(TRgba(220, 214, 196), 0.6f * iFlash[l][d]));
				aGc.DrawLine(q[0], q[1], q[4], q[5], 1.2f, TRgba(20, 20, 18, 150));
				aGc.DrawLine(q[2], q[3], q[6], q[7], 1.2f, TRgba(20, 20, 18, 150));
				continue;
				}
			const TInt corners = 4;
			const TReal32 unit = Min(60.f, sqrtf((q[0] - q[2]) * (q[0] - q[2]) + (q[1] - q[3]) * (q[1] - q[3])));
			const TReal32 a = 2.f * KPi * l / iLanes + iAge * 0.3f;
			aGc.DrawGem(q, 4, q, &corners, 1, unit, v - 2, TRgba(TInt(210 * fog), TInt(210 * fog), TInt(210 * fog)).Mix(TRgba(255, 255, 255), iFlash[l][d]), 0.2f * cosf(a), 0.2f * sinf(a));
			}
		}
	}
void CInlayWell::DrawCreatures(CInlayGc& aGc, TReal32 aGain)
	{
	for (TInt i = 0; i < iEnemies.Count(); i++)
		{
		const TEnemy& e = iEnemies[i];
		TReal32 x;
		TReal32 y;
		TReal32 x2;
		TReal32 y2;
		TReal32 xa;
		TReal32 ya;
		Project(e.iLane + 0.5f, e.iDepthPos, x, y);
		Project(e.iLane, e.iDepthPos, xa, ya);
		Project(e.iLane + 1.f, e.iDepthPos, x2, y2);
		const TReal32 w = Max(8.f, sqrtf((x2 - xa) * (x2 - xa) + (y2 - ya) * (y2 - ya)));
		const TReal32 ang = atan2f(y - iCy, x - iCx);
		const TReal32 ca = cosf(ang);
		const TReal32 sa = sinf(ang);
		switch (e.iKind)
			{
			case EFinger:
				{
				// a hand with too few fingers, walking
				for (TInt f = 0; f < 4; f++)
					{
					const TReal32 u = (f - 1.5f) / 1.5f;
					const TReal32 step = sinf(e.iPhase * 13.f + f * 1.7f);
					const TReal32 jx = x - sa * u * w * 0.42f + ca * w * 0.20f * (1.f + 0.4f * step);
					const TReal32 jy = y + ca * u * w * 0.42f + sa * w * 0.20f * (1.f + 0.4f * step);
					const TReal32 ex = x - sa * u * w * 0.52f + ca * w * (0.52f + 0.16f * step);
					const TReal32 ey = y + ca * u * w * 0.52f + sa * w * (0.52f + 0.16f * step);
					const TRgba c = TRgba(255, 116, 84, TInt(235 * aGain));
					aGc.DrawLine(x, y, jx, jy, 4.f, c, ETrue);
					aGc.DrawLine(jx, jy, ex, ey, 2.6f, c, ETrue);
					}
				aGc.DrawGlow(x, y, w * 0.45f, TRgba(255, 90, 50, TInt(150 * aGain)));
				if (e.iGnaw > 0)
					{
					aGc.DrawRing(x, y, w * 0.5f, 3.f, TRgba(255, 210, 90, TInt(220 * aGain)));
					}
				break;
				}
			case EThread:
				for (TInt f = 0; f < 3; f++)
					{
					const TReal32 t = e.iPhase * 12.f + f * 2.094f;
					aGc.DrawLine(x, y, x + cosf(t) * w * 0.42f, y + sinf(t) * w * 0.42f, 3.f, TRgba(240, 236, 214, TInt(240 * aGain)), ETrue);
					}
				break;
			case EMoth:
				{
				const TReal32 flap = 0.35f + 0.65f * fabsf(sinf(e.iPhase * 15.f));
				for (TInt f = -1; f <= 1; f += 2)
					{
					const TReal32 t[6] = { x, y, x - sa * f * w * 0.62f * flap + ca * w * 0.34f, y + ca * f * w * 0.62f * flap + sa * w * 0.34f, x - sa * f * w * 0.42f * flap - ca * w * 0.34f, y + ca * f * w * 0.42f * flap - sa * w * 0.34f };
					aGc.DrawTri(t, TRgba(214, 190, 255, TInt(210 * aGain)), ETrue);
					}
				aGc.DrawGlow(x, y, w * 0.5f, TRgba(180, 130, 255, TInt(170 * aGain)));
				break;
				}
			case ECradle:
				{
				const TReal32 rock = 0.35f * sinf(e.iPhase * 4.f);
				for (TInt f = 0; f < 6; f++)
					{
					const TReal32 t0 = ang + rock + KPi * (f / 6.f - 0.5f);
					const TReal32 t1 = ang + rock + KPi * ((f + 1) / 6.f - 0.5f);
					aGc.DrawLine(x + cosf(t0) * w * 0.5f, y + sinf(t0) * w * 0.5f, x + cosf(t1) * w * 0.5f, y + sinf(t1) * w * 0.5f, 4.f, TRgba(110, 220, 255, TInt(230 * aGain)), ETrue);
					}
				aGc.DrawLine(x + cosf(ang + rock - KPi / 2) * w * 0.5f, y + sinf(ang + rock - KPi / 2) * w * 0.5f, x + cosf(ang + rock + KPi / 2) * w * 0.5f, y + sinf(ang + rock + KPi / 2) * w * 0.5f, 3.f, TRgba(110, 220, 255, TInt(230 * aGain)), ETrue);
				aGc.DrawGlow(x, y, w * 0.4f, TRgba(255, 120, 90, TInt(140 * aGain)));
				break;
				}
			default:
				{
				const TReal32 look = sinf(e.iPhase * 1.6f);
				const TReal32 open = Clamp((look - 0.2f) * 2.f, 0.06f, 1.f);
				const TReal32 lid[8] = { x - sa * w * 0.55f, y + ca * w * 0.55f, x + ca * w * 0.40f * open, y + sa * w * 0.40f * open, x + sa * w * 0.55f, y - ca * w * 0.55f, x - ca * w * 0.40f * open, y - sa * w * 0.40f * open };
				aGc.DrawQuad(lid, TRgba(250, 246, 226, TInt(230 * aGain)));
				aGc.DrawGlow(x, y, w * 0.34f * open, TRgba(140, 220, 90, TInt(255 * aGain)));
				aGc.DrawRect(x - 3.f, y - 3.f, 6.f, 6.f, TRgba(0, 0, 0, TInt(255 * aGain)));
				if (look > 0.5f)
					{
					TReal32 q[8];
					EdgeQuad(floorf(e.iLane + 0.5f), floorf(e.iLane + 0.5f) + 1.f, 0, e.iDepthPos, q);
					aGc.DrawQuad(q, TRgba(255, 250, 200, TInt((look > 0.72f ? 120 + 80 * sinf(iEnv.iTime * 60.f) : 34) * aGain)), ETrue);
					}
				break;
				}
			}
		}
	for (TInt i = 0; i < iBolts.Count(); i++)
		{
		TReal32 x0;
		TReal32 y0;
		TReal32 x1;
		TReal32 y1;
		Project(iBolts[i].iLane + 0.5f, iBolts[i].iDepthPos, x0, y0);
		Project(iBolts[i].iLane + 0.5f, iBolts[i].iDepthPos + 0.9f, x1, y1);
		aGc.DrawLine(x0, y0, x1, y1, iBolts[i].iStrong ? 6.f : 3.6f, iBolts[i].iStrong ? TRgba(200, 255, 220, TInt(255 * aGain)) : TRgba(255, 244, 200, TInt(240 * aGain)), ETrue);
		}
	for (TInt i = 0; i < iFalling.Count(); i++)
		{
		const TFalling& f = iFalling[i];
		TInt width = 0;
		for (TInt j = 0; j < f.iCount; j++)
			{
			width = Max(width, TInt(f.iCells[j].a));
			}
		for (TInt j = 0; j < f.iCount; j++)
			{
			const TInt lane = Wrap(f.iLane + f.iCells[j].a - (width + 1) / 2);
			TReal32 q[8];
			EdgeQuad(lane + 0.04f, lane + 0.96f, f.iDepthPos + f.iCells[j].b, f.iDepthPos + f.iCells[j].b + 0.95f, q);
			aGc.DrawQuad(q, CInlayBoard::MaterialColour(f.iMaterial).Alpha(aGain), ETrue);
			}
		}
	for (TInt i = 0; i < iTokens.Count(); i++)
		{
		TReal32 x;
		TReal32 y;
		Project(iTokens[i].iLane + 0.5f, iTokens[i].iDepthPos, x, y);
		const TReal32 r = 26.f / (1.f + 0.2f * Max(0.f, iTokens[i].iDepthPos));
		const TReal32 a = iEnv.iTime * 5.f;
		for (TInt j = 0; j < 3; j++)
			{
			aGc.DrawLine(x + r * cosf(a + j * 2.094f), y + r * sinf(a + j * 2.094f), x + r * cosf(a + (j + 1) * 2.094f), y + r * sinf(a + (j + 1) * 2.094f), 4.f, TokenColour(iTokens[i].iKind).Alpha(aGain), ETrue);
			}
		aGc.DrawGlow(x, y, r * 1.5f, TokenColour(iTokens[i].iKind).Alpha(0.6f * aGain));
		}
	}
void CInlayWell::DrawClaw(CInlayGc& aGc, TReal32 aGain)
	{
	const TReal32 lift = iJump > 0 ? -1.3f * sinf(KPi * iJump / 0.95f) : 0.f;
	const TReal32 blink = iGrace > 0 ? 0.55f + 0.45f * sinf(iEnv.iTime * 30.f) : 1.f;
	const TRgba c = TRgba(255, 226, 130).Alpha(aGain * blink);
	TReal32 p[14];
	Project(iPos - 0.10f, lift, p[0], p[1]);
	Project(iPos + 0.18f, lift - 0.55f, p[2], p[3]);
	Project(iPos + 0.50f, lift - 0.75f, p[4], p[5]);
	Project(iPos + 0.82f, lift - 0.55f, p[6], p[7]);
	Project(iPos + 1.10f, lift, p[8], p[9]);
	Project(iPos + 0.72f, lift - 0.28f, p[10], p[11]);
	Project(iPos + 0.28f, lift - 0.28f, p[12], p[13]);
	for (TInt i = 0; i < 7; i++)
		{
		const TInt j = (i + 1) % 7;
		aGc.DrawLine(p[2 * i], p[2 * i + 1], p[2 * j], p[2 * j + 1], 5.f, c, ETrue);
		}
	if (iApprentice > 0)
		{
		TReal32 x;
		TReal32 y;
		Project(iApprenticePos + 0.5f, -0.9f, x, y);
		const TReal32 a = iEnv.iTime * 3.f;
		for (TInt i = 0; i < 4; i++)
			{
			aGc.DrawLine(x + 20.f * cosf(a + i * 1.571f), y + 20.f * sinf(a + i * 1.571f), x + 20.f * cosf(a + (i + 1) * 1.571f), y + 20.f * sinf(a + (i + 1) * 1.571f), 4.f, TRgba(200, 255, 170, TInt(230 * aGain)), ETrue);
			}
		}
	}
// Something at the bottom keeps an eye on the claw.
void CInlayWell::DrawEye(CInlayGc& aGc)
	{
	TReal32 x = 0;
	TReal32 y = 0;
	for (TInt l = 0; l < iLanes; l++)
		{
		TReal32 px;
		TReal32 py;
		Project(l + 0.5f, KDepth, px, py);
		x += px / iLanes;
		y += py / iLanes;
		}
	const TReal32 r = 62.f / (1.f + 0.265f * Max(-2.f, -iDive)) * (iDive > 0 ? 1.f + iDive * 0.6f : 1.f);
	const TReal32 awake = Clamp(0.25f + iDread / 90.f + 0.5f * iBellFlash, 0.f, 1.f) * (sinf(iEnv.iTime * 0.7f) > 0.97f ? 0.05f : 1.f);
	aGc.DrawGlow(x, y, r * 1.9f, WebColour(0.4f).Alpha(0.35f));
	const TInt n = 20;
	for (TInt i = 0; i < n; i++)
		{
		const TReal32 u0 = -1.f + 2.f * i / n;
		const TReal32 u1 = -1.f + 2.f * (i + 1) / n;
		const TReal32 h0 = (1.f - u0 * u0) * 0.62f * awake * r;
		const TReal32 h1 = (1.f - u1 * u1) * 0.62f * awake * r;
		const TReal32 q[8] = { x + u0 * r, y - h0, x + u1 * r, y - h1, x + u1 * r, y + h1, x + u0 * r, y + h0 };
		aGc.DrawQuad(q, TRgba(206, 200, 178));
		}
	TReal32 cx;
	TReal32 cy;
	Project(iPos + 0.5f, 0, cx, cy);
	const TReal32 d = Max(1.f, sqrtf((cx - x) * (cx - x) + (cy - y) * (cy - y)));
	const TReal32 ix = x + (cx - x) / d * r * 0.26f;
	const TReal32 iy = y + (cy - y) / d * r * 0.16f * awake;
	const TReal32 ir = Min(r * 0.36f, 0.62f * awake * r);
	for (TInt i = 0; i < 18; i++)
		{
		const TReal32 a0 = i * KPi / 9.f;
		const TReal32 a1 = (i + 1) * KPi / 9.f;
		const TReal32 t[6] = { ix, iy, ix + cosf(a0) * ir, iy + sinf(a0) * ir, ix + cosf(a1) * ir, iy + sinf(a1) * ir };
		aGc.DrawTri(t, i & 1 ? TRgba(70, 96, 40) : TRgba(96, 128, 52));
		const TReal32 b[6] = { ix, iy, ix + cosf(a0) * ir * 0.46f, iy + sinf(a0) * ir * 0.46f, ix + cosf(a1) * ir * 0.46f, iy + sinf(a1) * ir * 0.46f };
		aGc.DrawTri(b, TRgba(4, 5, 4));
		}
	aGc.DrawGlow(ix - ir * 0.3f, iy - ir * 0.35f, ir * 0.3f, TRgba(255, 255, 250));
	}
// Everything in the procession is hung on one curve, which is straight only where you are.
void CInlayWell::Along(TReal32 aZ, TReal32& aX, TReal32& aY, TReal32& aScale) const
	{
	aScale = 1.f / (0.862f + 0.23f * Max(-2.6f, aZ));		// exactly 1 where the wreaths are judged
	const TReal32 ahead = Max(0.f, aZ - 0.6f);
	const TReal32 t = iStateAge;
	aX = 800.f + (sinf(0.15f * ahead + t * 0.55f) - sinf(t * 0.55f)) * 190.f - iFlyX * 120.f * (1.f - Min(1.f, aScale));
	aY = 450.f + (cosf(0.12f * ahead + t * 0.41f) - cosf(t * 0.41f)) * 120.f - iFlyY * 80.f * (1.f - Min(1.f, aScale));
	}
void CInlayWell::DrawProcession(CInlayGc& aGc, TReal32 aGain)
	{
	const TInt KLayers = 26;
	const TInt KTiles = 18;
	const TReal32 KStep = 1.15f;
	const TBool calm = iEnv.iStore->Settings().iCalmLight;
	const TReal32 pulse = iEnv.iAudio->Pulse();
	const TReal32 travel = iStateAge * 9.f / KStep;
	const TInt first = TInt(travel);
	for (TInt n = KLayers - 1; n >= 0; n--)
		{
		// a corridor of inlay, laid just ahead of you and lifted just behind
		const TInt serial = first + n;
		const TReal32 z = (n + 1.f - (travel - first)) * KStep - 1.6f;
		TReal32 x0;
		TReal32 y0;
		TReal32 k0;
		TReal32 x1;
		TReal32 y1;
		TReal32 k1;
		Along(z, x0, y0, k0);
		Along(z + KStep, x1, y1, k1);
		const TReal32 fog = Clamp(1.15f - z / (KLayers * KStep), 0.f, 1.f) * Clamp((z + 1.6f) / 2.f, 0.f, 1.f);
		for (TInt j = 0; j < KTiles; j++)
			{
			const TInt pick = (serial * 7 + j * 5 + serial * j) % 11;
			if (pick < 3)
				{
				continue;			// stones are missing here too
				}
			const TReal32 spin = 0.22f * sinf(serial * 0.09f) + iStateAge * 0.10f;
			const TReal32 a = (j + (serial & 1) * 0.5f) * 2.f * KPi / KTiles + spin;
			const TReal32 w = 2.f * KPi / KTiles * 0.47f;
			const TReal32 rx0 = 1000.f * k0;
			const TReal32 ry0 = 660.f * k0;
			const TReal32 rx1 = 1000.f * k1;
			const TReal32 ry1 = 660.f * k1;
			const TBool up = (serial + j) & 1;
			TReal32 t[6];
			if (up)
				{
				const TReal32 v[6] = { x0 + cosf(a - w) * rx0, y0 + sinf(a - w) * ry0, x0 + cosf(a + w) * rx0, y0 + sinf(a + w) * ry0, x1 + cosf(a) * rx1, y1 + sinf(a) * ry1 };
				Mem::Copy(t, v, sizeof(t));
				}
			else
				{
				const TReal32 v[6] = { x1 + cosf(a - w) * rx1, y1 + sinf(a - w) * ry1, x1 + cosf(a + w) * rx1, y1 + sinf(a + w) * ry1, x0 + cosf(a) * rx0, y0 + sinf(a) * ry0 };
				Mem::Copy(t, v, sizeof(t));
				}
			const TReal32 lit = pick == 10 ? 0.30f + (calm ? 0.2f : 0.7f) * pulse : 0.24f + 0.035f * pick;
			const TRgba c = CInlayBoard::MaterialColour((serial / 3 + j) % 8).Mix(WebColour(0.03f * serial), 0.45f);
			aGc.DrawTri(t, c.Alpha(lit * fog * aGain * (aGain > 0.9f ? 0.62f : 0.40f)), ETrue);
			}
		if (aGain > 0.9f && serial % 5 == 0 && z > -0.8f)
			{
			// they have come out to see you go past
			const TInt side = (serial / 5) & 1 ? 1 : -1;
			const TReal32 size = 620.f * k0;
			const TReal32 fx = x0 + side * 640.f * k0;
			const TReal32 fy = y0 + 230.f * k0;
			aGc.DrawGlow(fx, fy - size * 0.2f, size * 0.62f, TRgba(255, 170, 80, TInt(46 * fog)));
			aGc.DrawSprite(ESpriteWarden1 + (serial / 5) % 4, fx, fy, size, side * 0.03f * sinf(iEnv.iTime + serial), TRgba(150, 140, 130, TInt(235 * fog)));
			aGc.DrawSprite(ESpriteWickLit, x0 + side * 420.f * k0, y0 + 430.f * k0, 210.f * k0, 0.f, TRgba(255, 255, 255, TInt(255 * fog)));
			}
		}
	for (TInt i = iGates.Count() - 1; i >= 0; i--)
		{
		const TGate& g = iGates[i];
		TReal32 x;
		TReal32 y;
		TReal32 k;
		Along(g.iZ, x, y, k);
		x += g.iX * 430.f * k;
		y += g.iY * 330.f * k;
		const TReal32 r = 128.f * k;
		const TRgba c = g.iDone ? (g.iHit ? TRgba(200, 255, 170) : TRgba(150, 40, 30)) : TRgba(255, 236, 190).Mix(WebColour(0.06f * i), 0.35f);
		const TReal32 fade = Clamp(1.5f - g.iZ / 20.f, 0.f, 1.f) * aGain * (g.iZ < 0.f ? Clamp(1.f + g.iZ * 1.4f, 0.f, 1.f) : 1.f);
		for (TInt j = 0; j < 14; j++)
			{
			const TReal32 a = j * 2.f * KPi / 14.f + iEnv.iTime * 0.8f;
			const TReal32 b = a + 0.30f;
			const TReal32 t[6] = { x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, x + cosf((a + b) * 0.5f) * r * 1.26f, y + sinf((a + b) * 0.5f) * r * 1.26f };
			aGc.DrawTri(t, c.Alpha(fade), ETrue);
			}
		aGc.DrawRing(x, y, r, 3.f + 7.f * k, c.Alpha(fade));
		aGc.DrawGlow(x, y, r * 1.5f, c.Alpha(fade * 0.16f));
		}
	const TReal32 px = 800.f + iFlyX * 430.f;
	const TReal32 py = 450.f + iFlyY * 330.f;
	for (TInt pass = 0; pass < 2; pass++)
		{
		for (TInt j = 0; j < 3 && aGain > 0.9f; j++)
			{
			const TReal32 a = -KPi / 2 + j * 2.094f + iFlyX * 0.5f;
			aGc.DrawLine(px + cosf(a) * 34.f, py + sinf(a) * 34.f, px + cosf(a + 2.094f) * 34.f, py + sinf(a + 2.094f) * 34.f, pass ? 7.f : 16.f, pass ? TRgba(255, 214, 90) : TRgba(8, 6, 4, 220));
			}
		}
	aGc.DrawGlow(px, py, 60.f, TRgba(255, 220, 130, TInt(120 * aGain)));
	}
void CInlayWell::DrawHud(CInlayGc& aGc)
	{
	TBuf<64> text;
	aGc.DrawText(EFontHud, 44.f, 58.f, 22.f, iLevel->iMode == EModeWell ? _L("Rings") : _L("Rings to seal"), KRgbBoneDim);
	if (iLevel->iMode == EModeWell)
		{
		text.AppendNum(iSealed);
		}
	else
		{
		text.AppendNum(Max(0, iGoal - iSealed));
		}
	aGc.DrawText(EFontTitle, 44.f, 118.f, 62.f, text, KRgbBone);
	aGc.DrawText(EFontHud, 1556.f, 58.f, 22.f, _L("Score"), KRgbBoneDim, EAlignRight);
	text.Zero();
	text.AppendNum(iEnv.iSession.iScore + iResult.iScore);
	aGc.DrawText(EFontTitle, 1556.f, 112.f, 48.f, text, KRgbVerdigris, EAlignRight);
	DrawCandles(aGc, 70.f, 822.f, iEnv.iSession.iWicks, 104.f);
	text.Format(_L("bell %d (E)"), iBells);
	aGc.DrawText(EFontHud, 1556.f, 858.f, 24.f, text, iBells ? KRgbBone : TRgba(90, 86, 74), EAlignRight);
	for (TInt i = 0; i < 3; i++)
		{
		aGc.DrawRing(1470.f + i * 34.f, 812.f, 10.f, 3.f, i < iEnv.iSession.iTokens ? TRgba(255, 190, 90) : TRgba(80, 76, 62, 160));
		}
	if (iChain > 1)
		{
		text.Format(_L("in time \xc3\x97%d"), iChain);
		aGc.DrawText(EFontHud, 1556.f, 152.f, 28.f, text, KRgbArsenic, EAlignRight);
		}
	// what is on the claw, and what is after it
	for (TInt i = 0; i < 4; i++)
		{
		LatCell cells[LAT_MAXCELLS];
		const TInt shape = i == 0 ? iStone.iShape : iNext[i - 1];
		const TInt n = lat_orient(LAT_SQR, shape, i == 0 ? iStone.iRot : 0, i == 0 ? iStone.iMirror : 0, cells);
		TReal32 a;
		TReal32 b;
		TReal32 ux;
		TReal32 uy;
		lat_center(LAT_SQR, cells, n, &a, &b);
		lat_unit(LAT_SQR, 24, a, b, &ux, &uy);
		const TReal32 s = i == 0 ? 34.f : 19.f;
		const TReal32 y = i == 0 ? 330.f : 420.f + i * 78.f;
		CInlayBoard::DrawStone(aGc, LAT_SQR, 24, cells, n, 0, 0, 104.f - ux * s, y - uy * s, s, lat_shape(LAT_SQR, shape)->mat, i == 0 ? TRgba(235, 235, 235) : TRgba(140, 140, 140), 0.1f * sinf(iEnv.iTime + i), 0);
		}
	aGc.DrawText(EFontHud, 104.f, 246.f, 18.f, _L("on the claw"), KRgbBoneDim, EAlignCentre);
	if (iSayLeft > 0)
		{
		aGc.DrawText(EFontLetter, 800.f, 872.f, 32.f, iSay, KRgbBone.Alpha(Min(1.f, iSayLeft)), EAlignCentre, iDread / 100.f);
		}
	else if (iAge < 14.f && iState == EPlaying)
		{
		aGc.DrawText(EFontLetter, 800.f, 872.f, 27.f, _L("Move round the rim. Click drops the stone, right-click turns it. Close whole rings. Your needle fires by itself."), KRgbBoneDim, EAlignCentre);
		}
	}
void CInlayWell::DrawL(CInlayGc& aGc)
	{
	const TReal32 pulse = iEnv.iAudio->Pulse();
	const TReal32 d = iDread / 100.f;
	const TBool calm = iEnv.iStore->Settings().iCalmLight;
	const TReal32 zoom = iState == EDiving ? 0.93f : iState == EProcession ? 1.035f : 0.982f - 0.006f * pulse;
	aGc.BeginFeedback(zoom, (0.0035f + 0.006f * d) * sinf(iEnv.iTime * 0.23f), calm ? 0.82f : 0.905f + 0.03f * d, 800.f + (iCx - 800.f) * 0.75f, 452.f + (iCy - 452.f) * 0.75f, TRgba(250, 255, 246));
	if (iState == EProcession)
		{
		DrawProcession(aGc, 0.4f);
		}
	else
		{
		DrawWeb(aGc, 0.20f + 0.12f * pulse);
		DrawCells(aGc, ETrue);
		DrawCreatures(aGc, 0.45f);
		DrawClaw(aGc, 0.4f);
		iFx->Draw(aGc);
		}
	aGc.EndFeedback(0.80f);
	if (iState == EProcession)
		{
		DrawProcession(aGc, 1.f);
		iFx->Draw(aGc);
		TBuf<32> text;
		text.Format(_L("%d of %d"), iGatesHit, KGateCount);
		aGc.DrawText(EFontTitle, 800.f, 90.f, 48.f, text, KRgbBone, EAlignCentre);
		if (iSayLeft > 0)
			{
			aGc.DrawText(EFontLetter, 800.f, 860.f, 34.f, iSay, KRgbBone.Alpha(Min(1.f, iSayLeft)), EAlignCentre);
			}
		}
	else
		{
		DrawEye(aGc);
		DrawCells(aGc, EFalse);
		DrawWeb(aGc, 0.8f);
		if (iState == EPlaying && iReload <= 0)
			{
			// where the stone will come to rest
			TFalling ghost = iStone;
			ghost.iLane = Wrap(TInt(floorf(iPos + 0.5f)));
			const TInt land = Landing(ghost);
			TInt width = 0;
			for (TInt j = 0; j < ghost.iCount; j++)
				{
				width = Max(width, TInt(ghost.iCells[j].a));
				}
			for (TInt j = 0; j < ghost.iCount; j++)
				{
				const TInt lane = Wrap(ghost.iLane + ghost.iCells[j].a - (width + 1) / 2);
				const TInt at = land + ghost.iCells[j].b;
				if (at < 0)
					{
					continue;
					}
				TReal32 q[8];
				EdgeQuad(lane + 0.05f, lane + 0.95f, at + 0.05f, at + 0.95f, q);
				const TRgba c = CInlayBoard::MaterialColour(ghost.iMaterial);
				aGc.DrawQuad(q, c.Alpha(0.24f + 0.10f * pulse), ETrue);
				for (TInt e = 0; e < 4; e++)
					{
					const TInt f = (e + 1) % 4;
					aGc.DrawLine(q[2 * e], q[2 * e + 1], q[2 * f], q[2 * f + 1], 2.f, c.Alpha(0.9f), ETrue);
					}
				}
			}
		DrawCreatures(aGc, 1.f);
		DrawClaw(aGc, 1.f);
		iFx->Draw(aGc);
		DrawHud(aGc);
		}
	if (iState == EPaused)
		{
		aGc.DrawRect(0, 0, KScreenW, KScreenH, TRgba(2, 4, 3, 190));
		aGc.DrawText(EFontTitle, 800.f, 330.f, 66.f, _L("Hold on to the edge"), KRgbBone, EAlignCentre, d);
		aGc.DrawText(EFontLetter, 800.f, 400.f, 26.f, _L("Mouse or A/D: move.  Click or S: drop.  Right-click, wheel or W: turn.  E: bell.  Space: lift, once you have it."), KRgbBoneDim, EAlignCentre);
		aGc.DrawText(EFontLetter, 800.f, 440.f, 26.f, _L("Hands walk the rim and take hold. Threads catch stones until you shoot them down. Do not be in a lane when it looks."), KRgbBoneDim, EAlignCentre);
		if (Button(aGc, TRect(TPoint(560, 520), TSize(220, 58)), _L("Go on"), 27.f))
			{
			iState = iResume;
			}
		if (Button(aGc, TRect(TPoint(820, 520), TSize(220, 58)), _L("Climb out"), 26.f))
			{
			iEnv.iObserver->HandleCommandL(ECmdAbandon, 0);
			}
		}
	iClick = EFalse;
	}

// ---- Test harness ----------------------------------------------------------

void CInlayWell::BotStepL(TReal32 aDelta)
	{
	if (iState == EProcession && iGates.Count() > 0)
		{
		const TGate& g = iGates[iGates[0].iDone && iGates.Count() > 1 ? 1 : 0];
		iEnv.iPointer = TPoint(TInt(800 + g.iX * 430), TInt(450 + g.iY * 330));
		}
	if (iState != EPlaying)
		{
		return;
		}
	iByKeys = ETrue;
	iKeyDir = 0;
	// look for the drop that lands deepest and leaves the fewest gaps beneath it
	TInt bestLane = 0;
	TInt bestRot = 0;
	TReal32 best = -1e9f;
	for (TInt r = 0; r < 4; r++)
		{
		TFalling f = iStone;
		f.iRot = r;
		f.iCount = lat_orient(LAT_SQR, f.iShape, r, f.iMirror, f.iCells);
		TInt width = 0;
		for (TInt j = 0; j < f.iCount; j++)
			{
			width = Max(width, TInt(f.iCells[j].a));
			}
		for (TInt l = 0; l < iLanes; l++)
			{
			f.iLane = l;
			const TInt land = Landing(f);
			TReal32 score = 0;
			for (TInt j = 0; j < f.iCount; j++)
				{
				const TInt lane = Wrap(l + f.iCells[j].a - (width + 1) / 2);
				const TInt depth = land + f.iCells[j].b;
				score += depth * 2.f;
				if (depth >= 0 && depth + 1 < KDepth && iCell[lane][depth + 1] == 0)
					{
					TBool own = EFalse;
					for (TInt q = 0; q < f.iCount; q++)
						{
						own = own || (f.iCells[q].a == f.iCells[j].a && f.iCells[q].b == f.iCells[j].b + 1);
						}
					score -= own ? 0.f : 9.f;
					}
				}
			if (score > best)
				{
				best = score;
				bestLane = l;
				bestRot = r;
				}
			}
		}
	TReal32 delta = bestLane - fmodf(iPosTarget, TReal32(iLanes));
	delta -= iLanes * floorf(delta / iLanes + 0.5f);
	iPosTarget += Clamp(delta, -aDelta * 16.f, aDelta * 16.f);
	if (fabsf(delta) < 0.3f && iReload <= 0 && iFalling.Count() == 0)
		{
		iStone.iRot = bestRot;
		iStone.iCount = lat_orient(LAT_SQR, iStone.iShape, bestRot, iStone.iMirror, iStone.iCells);
		LaunchL();
		iReload = iEnv.Rand(0.8f, 1.5f);
		}
	}

// End of File
