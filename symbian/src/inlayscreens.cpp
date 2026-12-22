// INLAYSCREENS.CPP
//
// See INLAYSCREENS.H
//

#include "inlayscreens.h"
#include "inlayboard.h"
#include "panelsdata.h"
#include <math.h>

const TInt KScareFrames = 6;

LOCAL_C TPtrC Text(const char* aText)
	{ return TPtrC((const TText8*)aText); }

// ---- Title -----------------------------------------------------------------

CInlayTitle* CInlayTitle::NewL(CInlayEnv& aEnv)
	{ return new (ELeave) CInlayTitle(aEnv); }
CInlayTitle::CInlayTitle(CInlayEnv& aEnv) : CInlayControl(aEnv)
	{
	}
void CInlayTitle::TickL(TReal32 aDelta)
	{
	iAge += aDelta;
	const TReal32 worn = Min(1.f, iEnv.iStore->Progress().iReached / 28.f);
	iEnv.iAudio->SetLevels(1.f, Clamp((iAge - 14.f) / 8.f, 0.f, 0.7f), Clamp((iAge - 5.f) / 6.f, 0.f, 1.f), worn * 0.8f);
	iEnv.iAudio->SetTape(1.f, 0.2f + worn, 1.f);
	}
void CInlayTitle::DrawL(CInlayGc& aGc)
	{
	const TReal32 in = Min(1.f, iAge * 0.6f);
	const TReal32 drift = 1.03f + 0.012f * sinf(iAge * 0.17f);
	aGc.DrawTexture(ETexTitle, 800.f - 800.f * drift, 450.f - 450.f * drift + 26.f, 1600.f * drift, 900.f * drift, TRgba(TInt(255 * in), TInt(255 * in), TInt(255 * in)));
	const TReal32 dark[8] = { 0, 0, 1600, 0, 1600, 330, 0, 330 };
	const TRgba shade[4] = { TRgba(2, 5, 3, 200), TRgba(2, 5, 3, 200), TRgba(2, 5, 3, 0), TRgba(2, 5, 3, 0) };
	aGc.DrawQuad(dark, shade, EFalse);
	aGc.DrawTexture(ETexLogo, 800.f - 540.f, 14.f + 5.f * sinf(iAge * 0.6f), 1080.f, 259.f, TRgba().Alpha(Clamp(iAge - 0.6f, 0.f, 1.f)));
	for (TInt i = 0; i < 10; i++)
		{
		const TReal32 t = fmodf(iAge * 0.13f + i * 0.1f, 1.f);
		aGc.DrawGlow(560.f + 480.f * fmodf(i * 0.618f, 1.f) + 18.f * sinf(iAge + i), 600.f - 260.f * t, 5.f + 9.f * sinf(KPi * t), TRgba(210, 255, 190, TInt(120 * sinf(KPi * t))));
		}
	const TProgress& progress = iEnv.iStore->Progress();
	static const TInlayCommand KCommands[6] = { ECmdLedger, ECmdGallery, ECmdWell, ECmdDaily, ECmdOptions, ECmdQuit };
	static const char* const KLabels[6] = { "The commission", "The long gallery", "The Well", "Tonight\xe2\x80\x99s panel", "Options", "Leave" };
	for (TInt i = 0; i < 6; i++)
		{
		const TRect r(TPoint(100 + (i % 6) * 236, 806), TSize(220, 56));
		const TPtrC label = i == 0 && progress.iReached > 0 ? _L("Resume the work") : Text(KLabels[i]);
		if (Button(aGc, r, label, 24.f))
			{
			iEnv.iObserver->HandleCommandL(KCommands[i], 0);
			iClick = EFalse;
			return;
			}
		}
	TBuf<96> line;
	if (progress.iGalleryBest > 0)
		{
		line.Format(_L("Deepest in the gallery: %d rooms.  Most rings in the Well: %d."), progress.iGalleryBest, progress.iWellBest);
		aGc.DrawText(EFontLetter, 800.f, 790.f, 22.f, line, TRgba(170, 166, 140, 200), EAlignCentre);
		}
	else
		{
		aGc.DrawText(EFontLetter, 800.f, 790.f, 22.f, _L("Headphones, if you have them. Contains sudden frights and flashing light; both can be turned off in Options."), TRgba(170, 166, 140, 200), EAlignCentre);
		}
	iClick = EFalse;
	}
void CInlayTitle::GetPost(TPostParams& aPost) const
	{
	aPost.iDread = 0.15f;
	aPost.iBloom = 0.5f;
	aPost.iDark = 1.f - Min(1.f, iAge * 0.8f);
	}

// ---- Ledger ----------------------------------------------------------------

CInlayLedger* CInlayLedger::NewL(CInlayEnv& aEnv)
	{ return new (ELeave) CInlayLedger(aEnv); }
CInlayLedger::CInlayLedger(CInlayEnv& aEnv) : CInlayControl(aEnv)
	{
	}
void CInlayLedger::TickL(TReal32 aDelta)
	{ iAge += aDelta; }
void CInlayLedger::DrawL(CInlayGc& aGc)
	{
	aGc.DrawTexture(ETexTitle, 0, 0, KScreenW, KScreenH, TRgba(120, 126, 116));
	DrawPaper(aGc, TRect(TPoint(120, 40), TSize(1360, 740)), 0.f);
	const TProgress& progress = iEnv.iStore->Progress();
	const TRgba ink(40, 32, 24);
	aGc.DrawText(EFontTitle, 800.f, 108.f, 44.f, _L("The commission"), ink, EAlignCentre);
	static const char* const KWalls[KWallCount] = { "The green room", "The nursery", "The water stair", "The plaster" };
	TInt row = 0;
	TInt wall = -1;
	for (TInt i = 0; i < N_PANELS; i++)
		{
		const TPanelDef& def = PANELS[i];
		if (def.iWall != wall)
			{
			wall = def.iWall;
			row = 0;
			aGc.DrawText(EFontTitle, 160.f + wall * 325.f, 176.f, 25.f, Text(KWalls[wall]), TRgba(84, 92, 50));
			aGc.DrawRect(160.f + wall * 325.f, 186.f, 285.f, 1.5f, TRgba(84, 72, 50, 160));
			}
		const TInt x = 150 + wall * 325;
		const TInt y = 200 + row * 76;
		const TRect r(TPoint(x, y), TSize(300, 68));
		const TBool open = i <= progress.iReached;
		const TBool done = i < progress.iReached;
		const TBool over = open && r.Contains(iEnv.iPointer);
		if (over)
			{
			aGc.DrawRect(TReal32(x), TReal32(y), 300.f, 68.f, TRgba(120, 140, 70, 70));
			}
		if (open)
			{
			// a finished panel is no longer called what it was
			const TPtrC name = Text(done ? def.iLost : def.iName);
			TReal32 size = 25.f;
			while (aGc.TextWidth(EFontLetter, size, name) > 282.f)
				{
				size -= 1.f;
				}
			aGc.DrawText(EFontLetter, x + 10.f, y + 31.f, size, name, done ? TRgba(112, 98, 76) : ink);
			TBuf<48> line;
			if (done)
				{
				line.Format(_L("best %d"), progress.iBest[i]);
				}
			else
				{
				line.Copy(def.iKind ? _L("a descent") : def.iWarden ? _L("you will not be alone") : _L("to do"));
				}
			aGc.DrawText(EFontHud, x + 10.f, y + 55.f, 17.f, line, TRgba(110, 100, 70));
			}
		else
			{
			aGc.DrawRect(x + 10.f, y + 26.f, 90.f + (i * 37) % 120, 9.f, TRgba(40, 32, 24, 40));
			}
		if (over && iClick)
			{
			iClick = EFalse;
			iEnv.iAudio->Play(ESfxPaper, 0.8f);
			iEnv.iObserver->HandleCommandL(ECmdSelectPanel, i);
			return;
			}
		row++;
		}
	static const char* const KDifficulty[3] = { "Apprentice: slow belt, no losing, no score", "Journeyman", "Master: fast belt, more score, no mercy" };
	TInt& difficulty = iEnv.iStore->Settings().iDifficulty;
	for (TInt i = 0; i < 3; i++)
		{
		const TInt w = i == 1 ? 200 : 400;
		const TInt x = i == 0 ? 200 : i == 1 ? 616 : 832;
		if (difficulty == i)
			{
			aGc.DrawRect(x - 7.f, 797.f, w + 14.f, 62.f, KRgbArsenic);
			}
		if (Button(aGc, TRect(TPoint(x, 804), TSize(w, 48)), Text(KDifficulty[i]), 19.f))
			{
			difficulty = i;
			}
		}
	if (Button(aGc, TRect(TPoint(1250, 804), TSize(150, 48)), _L("Back"), 23.f))
		{
		iEnv.iObserver->HandleCommandL(ECmdTitle, 0);
		return;
		}
	iClick = EFalse;
	}
TKeyResponse CInlayLedger::OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
	{
	if (aType == EEventKeyDown && aKey.iCode == EStdKeyEscape)
		{
		iEnv.iObserver->HandleCommandL(ECmdTitle, 0);
		return EKeyWasConsumed;
		}
	return EKeyWasNotConsumed;
	}

// ---- Letters ---------------------------------------------------------------

CInlayLetter* CInlayLetter::NewL(CInlayEnv& aEnv, TKind aKind, const TLevel& aLevel, const TDesC& aBody, const TDesC& aPostscript, const TResult* aResult)
	{
	CInlayLetter* self = new (ELeave) CInlayLetter(aEnv, aKind);
	CleanupStack::PushL(self);
	self->ConstructL(aLevel, aBody, aPostscript, aResult);
	CleanupStack::Pop(self);
	return self;
	}
CInlayLetter::CInlayLetter(CInlayEnv& aEnv, TKind aKind) : CInlayControl(aEnv), iKind(aKind), iChoice(-1)
	{
	}
CInlayLetter::~CInlayLetter()
	{
	User::Free(iLevel);
	delete iBody;
	delete iPostscript;
	}
void CInlayLetter::ConstructL(const TLevel& aLevel, const TDesC& aBody, const TDesC& aPostscript, const TResult* aResult)
	{
	iLevel = static_cast<TLevel*>(User::AllocL(sizeof(TLevel)));
	Mem::Copy(iLevel, &aLevel, sizeof(TLevel));
	iBody = HBufC::NewL(aBody.Length());
	iBody->Des().Copy(aBody);
	iPostscript = HBufC::NewL(aPostscript.Length());
	iPostscript->Des().Copy(aPostscript);
	if (aResult)
		{
		iResult = *aResult;
		}
	iOffer[0] = iEnv.RandInt(EKeepCount);
	iOffer[1] = (iOffer[0] + 1 + iEnv.RandInt(EKeepCount - 1)) % EKeepCount;
	iEnv.iAudio->Play(ESfxPaper, 0.8f);
	const TReal32 length = iEnv.iAudio->Say(iEnv.iLineKey, 0.95f, 0.05f);
	iPace = length > 1.f ? (iBody->Length() + 6) / (length - 0.7f) : 62.f;
	}
void CInlayLetter::ProceedL()
	{
	iEnv.iAudio->Hush();
	if (iKind == EBefore)
		{
		iEnv.iSession.iKeepsake = iChoice >= 0 ? iOffer[iChoice] : TInt(EKeepNone);
		iEnv.iObserver->HandleCommandL(ECmdBegin, 0);
		}
	else
		{
		iEnv.iObserver->HandleCommandL(iKind == EAfter ? ECmdNext : ECmdTitle, 0);
		}
	}
void CInlayLetter::TickL(TReal32 aDelta)
	{
	iAge += aDelta;
	iShown += aDelta * iPace;
	if (!iEchoed && iPostscript->Length() > 0 && iShown > iBody->Length() + 20 && !iEnv.iAudio->Speaking())
		{
		// the postscript is only breathed
		iEchoed = ETrue;
		iEnv.iAudio->Say(iEnv.iEchoKey, 1.0f, 0.25f);
		}
	iEnv.iAudio->SetLevels(0.9f, 0.12f, 0.45f, iEnv.iSession.iDread / 130.f);
	iEnv.iAudio->SetTape(1.f, 0.3f, 0.62f);
	}
void CInlayLetter::DrawPreview(CInlayGc& aGc, TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aH)
	{
	if (iLevel->iIsWell)
		{
		TReal32 rim[(24 + 1) * 2];
		wb_rim(iLevel->iWellShape, iLevel->iWellShape, 0.f, iLevel->iWellLanes, iAge, 1.f, rim);
		for (TInt d = 0; d < 9; d++)
			{
			const TReal32 k = Min(aW, aH) * 0.46f / (1.f + 0.42f * fmodf(d + 9.f - fmodf(iAge * 0.8f, 1.f), 9.f));
			for (TInt i = 0; i < iLevel->iWellLanes; i++)
				{
				aGc.DrawLine(aX + rim[2 * i] * k, aY + rim[2 * i + 1] * k, aX + rim[2 * i + 2] * k, aY + rim[2 * i + 3] * k, 2.f, TRgba(120, 190, 130, 170), ETrue);
				}
			}
		return;
		}
	TReal32 x0 = 1e9f;
	TReal32 y0 = 1e9f;
	TReal32 x1 = -1e9f;
	TReal32 y1 = -1e9f;
	for (TInt pass = 0; pass < 2; pass++)
		{
		const TReal32 s = pass ? Min(Min(aW / (x1 - x0), aH / (y1 - y0)), 34.f) : 1.f;
		for (TInt i = 0; i < iLevel->iCount; i++)
			{
			LatCell c;
			c.a = iLevel->iCells[3 * i];
			c.b = iLevel->iCells[3 * i + 1];
			c.k = iLevel->iCells[3 * i + 2];
			TReal32 xy[8];
			const TInt k = lat_poly(iLevel->iLattice, iLevel->iSectors, c, xy);
			for (TInt j = 0; j < k; j++)
				{
				if (!pass)
					{
					x0 = Min(x0, xy[2 * j]);
					x1 = Max(x1, xy[2 * j]);
					y0 = Min(y0, xy[2 * j + 1]);
					y1 = Max(y1, xy[2 * j + 1]);
					}
				xy[2 * j] = aX + (xy[2 * j] - (x0 + x1) * 0.5f) * s;
				xy[2 * j + 1] = aY + (xy[2 * j + 1] - (y0 + y1) * 0.5f) * s;
				}
			if (pass)
				{
				const TRgba fill = iKind == EAfter ? CInlayBoard::MaterialColour((i * 7 + i / 5) % 8).Mix(TRgba(30, 40, 30), 0.45f) : TRgba(96, 112, 90);
				if (k == 3)
					{
					aGc.DrawTri(xy, fill);
					}
				else
					{
					aGc.DrawQuad(xy, fill);
					}
				for (TInt j = 0; j < k; j++)
					{
					const TInt q = (j + 1) % k;
					aGc.DrawLine(xy[2 * j], xy[2 * j + 1], xy[2 * q], xy[2 * q + 1], 1.2f, TRgba(16, 22, 16, 200));
					}
				}
			}
		}
	}
void CInlayLetter::DrawL(CInlayGc& aGc)
	{
	aGc.DrawTexture(ETexTitle, -120.f, -60.f, 1840.f, 1035.f, TRgba(128, 136, 124));
	const TReal32 slide = Max(0.f, 1.f - iAge * 2.6f);
	const TReal32 fall = slide * slide;
	const TRect sheet(TPoint(130, TInt(84 - 760 * fall)), TSize(760, 700));
	DrawPaper(aGc, sheet, -0.012f + 0.04f * fall);
	const TRgba ink(38, 30, 24);
	const TReal32 x = 196.f;
	TReal32 y = 170.f - 760.f * fall;
	const TReal32 d = iEnv.iSession.iDread / 100.f;
	const TPtrC title(iLevel->iName);
	TReal32 size = 42.f;
	while (aGc.TextWidth(EFontTitle, size, title) > 630.f)
		{
		size -= 2.f;
		}
	aGc.DrawText(EFontTitle, x, y, size, iKind == ELost ? _L("Notice") : title, ink, EAlignLeft, d * 0.4f);
	aGc.DrawRect(x, y + 16.f, 628.f, 1.6f, TRgba(90, 76, 54, 170));
	y = aGc.DrawTextBox(EFontLetter, x, y + 64.f, 628.f, 32.f, 42.f, *iBody, ink, TInt(iShown), d * 0.5f);
	if (iPostscript->Length() > 0 && iShown > iBody->Length() + 20)
		{
		y = aGc.DrawTextBox(EFontLetter, x, y + 18.f, 628.f, 28.f, 36.f, *iPostscript, TRgba(98, 40, 30), TInt(iShown) - iBody->Length() - 20, 0.5f);
		}
	if (iShown > iBody->Length())
		{
		aGc.DrawText(EFontLetter, 824.f, Max(y + 30.f, 560.f - 760.f * fall), 30.f, _L("\xe2\x80\x94 the Household"), ink, EAlignRight, 0.3f);
		}
	if (iKind != EBefore)
		{
		TBuf<96> line;
		static const char* const KNames[4] = { "Stones set in time", "Longest chain", "Veins and rings", "Time taken" };
		for (TInt i = 0; i < 4; i++)
			{
			aGc.DrawText(EFontHud, x + (i & 1) * 330.f, 640.f + (i >> 1) * 40.f - 760.f * fall, 21.f, Text(KNames[i]), TRgba(104, 90, 62));
			switch (i)
				{
				case 0:
					line.Format(_L("%d of %d"), iResult.iOnBeat, iResult.iPlaced);
					break;
				case 1:
					line.Zero();
					line.AppendNum(iResult.iBestChain);
					break;
				case 2:
					line.Zero();
					line.AppendNum(iResult.iVeins);
					break;
				default:
					line.Format(_L("%d:%02d"), TInt(iResult.iSeconds) / 60, TInt(iResult.iSeconds) % 60);
					break;
				}
			aGc.DrawText(EFontHud, x + (i & 1) * 330.f + 300.f, 640.f + (i >> 1) * 40.f - 760.f * fall, 23.f, line, ink, EAlignRight);
			}
		line.Format(_L("%d"), iResult.iScore);
		aGc.DrawText(EFontTitle, x, 745.f - 760.f * fall, 36.f, iEnv.iSession.iDifficulty == EApprentice ? _L("Practice") : _L("Received"), TRgba(84, 92, 50));
		aGc.DrawText(EFontTitle, 824.f, 745.f - 760.f * fall, 40.f, line, TRgba(84, 92, 50), EAlignRight);
		}
	DrawPreview(aGc, 1220.f, iKind == EBefore ? 250.f : 400.f, 480.f, iKind == EBefore ? 330.f : 520.f);
	if (iKind == EBefore)
		{
		static const char* const KNames[EKeepCount] = { "Lead plumb", "Wishbone", "Locket", "Candle stub", "Salt", "Tuning fork", "Blindfold", "Thimble" };
		static const char* const KWhat[EKeepCount] = { "the chute works twice as fast", "more stones come marked", "relics and marks pay double", "takes the place of one wick", "nothing can reach the panel", "a wider beat to land on", "the house weighs on you less", "room for two in the palm" };
		aGc.DrawText(EFontTitle, 1220.f, 470.f, 30.f, _L("Take one with you"), KRgbBone, EAlignCentre);
		for (TInt i = 0; i < 2; i++)
			{
			const TRect r(TPoint(960 + i * 270, 490), TSize(250, 230));
			const TBool over = r.Contains(iEnv.iPointer);
			const TBool chosen = iChoice == i;
			aGc.DrawRect(r.iTl.iX - 3.f, r.iTl.iY - 3.f, 256.f, 236.f, chosen ? KRgbArsenic : TRgba(104, 78, 36));
			aGc.DrawRect(TReal32(r.iTl.iX), TReal32(r.iTl.iY), 250.f, 230.f, over || chosen ? TRgba(40, 44, 30) : TRgba(22, 22, 17));
			if (chosen)
				{
				aGc.DrawGlow(r.iTl.iX + 125.f, r.iTl.iY + 85.f, 130.f, KRgbArsenic.Alpha(0.35f));
				}
			aGc.DrawSprite(ESpriteKeepPlumb + iOffer[i], r.iTl.iX + 125.f, r.iTl.iY + 84.f, over ? 150.f : 140.f, 0.04f * sinf(iAge * 1.3f + i), TRgba());
			aGc.DrawText(EFontHud, r.iTl.iX + 125.f, r.iTl.iY + 184.f, 24.f, Text(KNames[iOffer[i]]), KRgbBone, EAlignCentre);
			aGc.DrawText(EFontHud, r.iTl.iX + 125.f, r.iTl.iY + 211.f, 17.f, Text(KWhat[iOffer[i]]), KRgbBoneDim, EAlignCentre);
			if (over && iClick)
				{
				iClick = EFalse;
				iChoice = i;
				iEnv.iAudio->Play(ESfxPick, 0.7f, 0.4f);
				}
			}
		if (iLevel->iWarden)
			{
			static const char* const KWho[4] = { "The Lodger will be present.", "The Nurse will be present.", "The Tide will be present.", "Somebody will be present." };
			aGc.DrawText(EFontLetter, 1220.f, 760.f, 27.f, Text(KWho[iLevel->iWarden - 1]), TRgba(230, 130, 90), EAlignCentre, 0.7f);
			}
		}
	const TBool ready = iKind != EBefore || iChoice >= 0;
	if (Button(aGc, TRect(TPoint(iKind == EBefore ? 1090 : 1060, 790), TSize(iKind == EBefore ? 260 : 320, 62)), iKind == EBefore ? (iLevel->iIsWell ? _L("Go down") : _L("Begin")) : iKind == EAfter ? _L("Next") : _L("Put down your tools"), 28.f, ready))
		{
		ProceedL();
		return;
		}
	if (iKind == EBefore && Button(aGc, TRect(TPoint(130, 812), TSize(170, 48)), _L("Not now"), 22.f))
		{
		iEnv.iAudio->Hush();
		iEnv.iObserver->HandleCommandL(ECmdAbandon, 0);
		return;
		}
	iClick = EFalse;
	}
TKeyResponse CInlayLetter::OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
	{
	if (aType != EEventKeyDown)
		{
		return EKeyWasNotConsumed;
		}
	if (aKey.iCode == EStdKeyEnter || aKey.iCode == EStdKeySpace)
		{
		if (iShown < iBody->Length())
			{
			iShown = 5000.f;
			iEnv.iAudio->Hush();
			}
		else if (iKind != EBefore || iChoice >= 0)
			{
			ProceedL();
			}
		return EKeyWasConsumed;
		}
	if (iKind == EBefore && (aKey.iCode == '1' || aKey.iCode == '2'))
		{
		iChoice = aKey.iCode - '1';
		return EKeyWasConsumed;
		}
	return EKeyWasNotConsumed;
	}
void CInlayLetter::GetPost(TPostParams& aPost) const
	{
	aPost.iDread = iEnv.iSession.iDread / 160.f;
	aPost.iBloom = 0.25f;
	}

// ---- The question ----------------------------------------------------------

CInlayQuestion* CInlayQuestion::NewL(CInlayEnv& aEnv, const TLevel& aLevel)
	{
	CInlayQuestion* self = new (ELeave) CInlayQuestion(aEnv);
	CleanupStack::PushL(self);
	self->ConstructL(aLevel);
	CleanupStack::Pop(self);
	return self;
	}
CInlayQuestion::CInlayQuestion(CInlayEnv& aEnv) : CInlayControl(aEnv), iChosen(-1)
	{
	}
CInlayQuestion::~CInlayQuestion()
	{ User::Free(iLevel); }
void CInlayQuestion::ConstructL(const TLevel& aLevel)
	{
	iLevel = static_cast<TLevel*>(User::AllocL(sizeof(TLevel)));
	Mem::Copy(iLevel, &aLevel, sizeof(TLevel));
	iAsk = iEnv.RandInt(NG_ASK);
	TBuf<8> key;
	key.Format(_L("q%02d"), iAsk);
	iEnv.iAudio->Say(key, 1.f, 0.2f);
	for (TInt i = 0; i < 3; i++)
		{
		TBool fresh;
		do
			{
			iAnswer[i] = iEnv.RandInt(NG_SEEN);
			fresh = ETrue;
			for (TInt j = 0; j < i; j++)
				{
				fresh = fresh && iAnswer[j] != iAnswer[i];
				}
			}
		while (!fresh);
		}
	}
void CInlayQuestion::TickL(TReal32 aDelta)
	{
	iAge += aDelta;
	iEnv.iAudio->SetLevels(1.f, 0.f, 0.3f, 0.7f);
	iEnv.iAudio->SetTape(0.985f, 1.f, 0.6f);
	if (iChosen >= 0)
		{
		iChosenAge += aDelta;
		if (iChosenAge > 1.5f)
			{
			iEnv.iObserver->HandleCommandL(ECmdAnswered, iAnswer[iChosen]);
			}
		}
	}
void CInlayQuestion::DrawL(CInlayGc& aGc)
	{
	// the panel again, as ink, breathing
	aGc.DrawRect(0, 0, KScreenW, KScreenH, TRgba(196, 186, 156));
	TReal32 x0 = 1e9f;
	TReal32 y0 = 1e9f;
	TReal32 x1 = -1e9f;
	TReal32 y1 = -1e9f;
	for (TInt pass = 0; pass < 3; pass++)
		{
		const TReal32 s = pass ? Min(1000.f / (x1 - x0), 480.f / (y1 - y0)) * (1.f + 0.02f * sinf(iAge * 0.9f)) : 1.f;
		for (TInt i = 0; i < iLevel->iCount; i++)
			{
			LatCell c;
			c.a = iLevel->iCells[3 * i];
			c.b = iLevel->iCells[3 * i + 1];
			c.k = iLevel->iCells[3 * i + 2];
			TReal32 xy[8];
			const TInt k = lat_poly(iLevel->iLattice, iLevel->iSectors, c, xy);
			TReal32 cx = 0;
			TReal32 cy = 0;
			for (TInt j = 0; j < k; j++)
				{
				if (!pass)
					{
					x0 = Min(x0, xy[2 * j]);
					x1 = Max(x1, xy[2 * j]);
					y0 = Min(y0, xy[2 * j + 1]);
					y1 = Max(y1, xy[2 * j + 1]);
					}
				const TReal32 px = 800.f + (xy[2 * j] - (x0 + x1) * 0.5f) * s;
				const TReal32 py = 350.f + (xy[2 * j + 1] - (y0 + y1) * 0.5f) * s;
				xy[2 * j] = px + 5.f * sinf(py * 0.03f + iAge * 0.8f);
				xy[2 * j + 1] = py + 5.f * cosf(px * 0.025f - iAge * 0.6f);
				cx += xy[2 * j] / k;
				cy += xy[2 * j + 1] / k;
				}
			if (!pass)
				{
				continue;
				}
			const TReal32 fat = pass == 1 ? 1.5f : 1.08f;
			for (TInt j = 0; j < k; j++)
				{
				xy[2 * j] = cx + (xy[2 * j] - cx) * fat;
				xy[2 * j + 1] = cy + (xy[2 * j + 1] - cy) * fat;
				}
			const TRgba ink = pass == 1 ? TRgba(70, 60, 58, 60) : TRgba(22, 20, 24, 235);
			if (k == 3)
				{
				aGc.DrawTri(xy, ink);
				}
			else
				{
				aGc.DrawQuad(xy, ink);
				}
			}
		}
	aGc.DrawText(EFontTitle, 800.f, 680.f, 40.f, Text(G_ASK[iAsk]), TRgba(40, 30, 26), EAlignCentre, 0.4f);
	for (TInt i = 0; i < 3; i++)
		{
		const TRect r(TPoint(170 + i * 430, 720), TSize(400, 78));
		const TBool over = iChosen < 0 && r.Contains(iEnv.iPointer) && iAge > 0.6f;
		const TReal32 k = iChosen < 0 ? 1.f : iChosen == i ? 1.f : Max(0.f, 1.f - iChosenAge * 2.f);
		if (over || iChosen == i)
			{
			aGc.DrawRect(TReal32(r.iTl.iX), TReal32(r.iTl.iY), 400.f, 78.f, TRgba(40, 30, 26, TInt(46 * k)));
			}
		aGc.DrawText(EFontLetter, r.iTl.iX + 200.f, r.iTl.iY + 50.f, 34.f, Text(G_SEEN[iAnswer[i]]), TRgba(50, 34, 30, TInt(255 * k)), EAlignCentre, over ? 0.9f : 0.2f);
		if (over && iClick)
			{
			iClick = EFalse;
			iChosen = i;
			iEnv.iAudio->Play(ESfxPaper, 0.8f);
			iEnv.iAudio->Say(_L("x03"), 0.9f, 0.3f);
			}
		}
	if (iChosen >= 0 && iChosenAge > 0.4f)
		{
		aGc.DrawText(EFontLetter, 800.f, 856.f, 28.f, _L("Thank you. We had it down as that too."), TRgba(110, 50, 40), EAlignCentre, 0.6f);
		}
	iClick = EFalse;
	}
void CInlayQuestion::GetPost(TPostParams& aPost) const
	{
	aPost.iDread = 0.35f;
	aPost.iBloom = 0.05f;
	aPost.iDark = Max(0.f, 1.f - iAge * 2.f);
	}

// ---- Options ---------------------------------------------------------------

CInlayOptions* CInlayOptions::NewL(CInlayEnv& aEnv)
	{ return new (ELeave) CInlayOptions(aEnv); }
CInlayOptions::CInlayOptions(CInlayEnv& aEnv) : CInlayControl(aEnv)
	{
	}
void CInlayOptions::TickL(TReal32 aDelta)
	{
	iAge += aDelta;
	const TSettings& s = iEnv.iStore->Settings();
	iEnv.iAudio->SetVolumes(s.iMusic, s.iSfx);
	iEnv.iAudio->SetVoice(s.iVoice);
	}
void CInlayOptions::HandlePointerEventL(const TPointerEvent& aEvent)
	{
	CInlayControl::HandlePointerEventL(aEvent);
	if (aEvent.iType == TPointerEvent::EButton1Down)
		{
		iDown = ETrue;
		}
	if (aEvent.iType == TPointerEvent::EButton1Up)
		{
		iDown = EFalse;
		}
	}
void CInlayOptions::Slider(CInlayGc& aGc, TInt aY, const TDesC& aLabel, TReal32& aValue, TReal32 aLow, TReal32 aHigh)
	{
	aGc.DrawText(EFontHud, 470.f, aY + 24.f, 27.f, aLabel, KRgbBone);
	const TRect r(TPoint(790, aY), TSize(340, 34));
	if (iDown && r.Contains(iEnv.iPointer))
		{
		aValue = Clamp(aLow + (aHigh - aLow) * (iEnv.iPointer.iX - 800) / 320.f, aLow, aHigh);
		}
	const TReal32 k = (aValue - aLow) / (aHigh - aLow);
	aGc.DrawRect(800.f, aY + 14.f, 320.f, 6.f, TRgba(60, 54, 38));
	aGc.DrawRect(800.f, aY + 14.f, 320.f * k, 6.f, KRgbArsenic);
	aGc.DrawGlow(800.f + 320.f * k, aY + 17.f, 26.f, KRgbArsenic);
	aGc.DrawRect(795.f + 320.f * k, aY + 4.f, 10.f, 26.f, KRgbBone);
	}
void CInlayOptions::Toggle(CInlayGc& aGc, TInt aY, const TDesC& aLabel, const TDesC& aNote, TBool& aValue)
	{
	aGc.DrawText(EFontHud, 470.f, aY + 24.f, 27.f, aLabel, KRgbBone);
	aGc.DrawText(EFontLetter, 470.f, aY + 50.f, 20.f, aNote, KRgbBoneDim);
	if (Button(aGc, TRect(TPoint(1000, aY - 4), TSize(120, 42)), aValue ? _L("On") : _L("Off"), 23.f))
		{
		aValue = !aValue;
		}
	}
void CInlayOptions::DrawL(CInlayGc& aGc)
	{
	aGc.DrawTexture(ETexTitle, 0, 0, KScreenW, KScreenH, TRgba(120, 126, 118));
	aGc.DrawRect(420.f, 60.f, 760.f, 780.f, TRgba(12, 12, 9, 225));
	aGc.DrawText(EFontTitle, 800.f, 130.f, 46.f, _L("Options"), KRgbBone, EAlignCentre);
	TSettings& s = iEnv.iStore->Settings();
	Slider(aGc, 180, _L("Music"), s.iMusic, 0.f, 1.f);
	Slider(aGc, 235, _L("Sound"), s.iSfx, 0.f, 1.f);
	Slider(aGc, 290, _L("Brightness"), s.iGamma, 0.7f, 1.7f);
	const TBool full = s.iFullScreen;
	Toggle(aGc, 360, _L("Full screen"), _L("F11 does the same anywhere."), s.iFullScreen);
	if (full != s.iFullScreen)
		{
		iEnv.iObserver->HandleCommandL(ECmdFullScreen, s.iFullScreen);
		}
	Toggle(aGc, 440, _L("The Previous Inlayer"), _L("Sudden, loud and unpleasant. Late panels, deep rooms, Master."), s.iScares);
	Toggle(aGc, 520, _L("Calm light"), _L("No strobing, gentler shake and trails."), s.iCalmLight);
	Toggle(aGc, 600, _L("Read aloud"), _L("The Household speaks its letters."), s.iVoice);
	TBuf<120> line;
	const TReal32 skill = arch_skill(iEnv.iStore->Architect());
	line.Copy(skill > 0.25f ? _L("The Architect finds you quick, and is allowing for it.") : skill < -0.25f ? _L("The Architect finds you slow, and is allowing for it.") : _L("The Architect is still making up its mind about you."));
	aGc.DrawText(EFontLetter, 800.f, 706.f, 25.f, line, KRgbVerdigris, EAlignCentre, 0.3f);
	if (Button(aGc, TRect(TPoint(470, 744), TSize(330, 48)), iForget == 0 ? _L("Forget everything about me") : iForget == 1 ? _L("Are you sure? Click again") : _L("Forgotten"), 20.f, iForget < 2))
		{
		if (++iForget == 2)
			{
			iEnv.iStore->ForgetL();
			}
		}
	if (Button(aGc, TRect(TPoint(910, 744), TSize(210, 48)), _L("Back"), 24.f))
		{
		iEnv.iObserver->HandleCommandL(ECmdTitle, 0);
		return;
		}
	iClick = EFalse;
	}
TKeyResponse CInlayOptions::OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
	{
	if (aType == EEventKeyDown && aKey.iCode == EStdKeyEscape)
		{
		iEnv.iObserver->HandleCommandL(ECmdTitle, 0);
		return EKeyWasConsumed;
		}
	return EKeyWasNotConsumed;
	}

// ---- Endings ---------------------------------------------------------------

CInlayEnding* CInlayEnding::NewL(CInlayEnv& aEnv, TInt aEnding)
	{
	aEnv.iAudio->Hush();
	return new (ELeave) CInlayEnding(aEnv, aEnding);
	}
CInlayEnding::CInlayEnding(CInlayEnv& aEnv, TInt aEnding) : CInlayControl(aEnv), iEnding(Clamp(aEnding, 1, 3)), iNextAt(1.4f)
	{
	}
void CInlayEnding::TickL(TReal32 aDelta)
	{
	iAge += aDelta;
	if (iLine < 9 && iAge > iNextAt)
		{
		TBuf<8> key;
		key.Format(_L("e%d%d"), iEnding, iLine);
		const TReal32 length = iEnv.iAudio->Say(key, 1.f, 0.12f);
		iAt[iLine++] = iAge;
		iNextAt = iAge + (length > 0.f ? length + 0.35f : 4.f);
		}
	iEnv.iAudio->SetLevels(1.f, iEnding == 2 ? 0.f : Clamp((iAge - 18.f) / 10.f, 0.f, 0.8f), Clamp((iAge - 6.f) / 8.f, 0.f, 1.f), iEnding == 3 ? 1.f : iEnding == 1 ? 0.45f : 0.f);
	iEnv.iAudio->SetTape(iEnding == 3 ? 0.94f : 1.f, iEnding == 2 ? 0.1f : 0.6f, 1.f);
	}
void CInlayEnding::DrawL(CInlayGc& aGc)
	{
	static const char* const KLines[3][9] =
		{
		{ "The household thanks you.", "It is a very good likeness.", "We have hung it in the green room, where it gets the light from the window.", "There is a lamp in the window now. We could not tell you who for.",
		  "The chair has been turned to face the wall. It seemed to want to be.", "You will find you are not hungry, and that you know all of the wallpaper.", "Somebody will be along in the autumn about the panels.", "They will have lost their stones.", "Please be kind to them. They will not have been told." },
		{ "One stone short.", "You put it down the chute, and the chute gave it back, and you put it in your pocket.", "The door on the fourth wall opens outward.", "Marl Street is quite ordinary. There are four windows. You count them twice.",
		  "You do not know the word for the thing that is lit in one of them.", "You do not know who taught you to fold paper, or that anybody did.", "On the bus a woman asks if you are all right, and you say yes, and it is nearly so.", "The stone is still warm.", "It will be warm for years." },
		{ "You did not set the last one.", "It set itself.", "We have been meaning to say how little we needed you towards the end.", "The likeness got down from the wall at about four and washed its hands.",
		  "It knows your address. It has your way of closing a door.", "Your mother has said on the telephone that you sound much better.", "You may stay here as long as you like. There are always panels.", "Mind the wallpaper.", "It is nineteen inches now." }
		};
	aGc.DrawTexture(ETexTitle, -80.f + 20.f * sinf(iAge * 0.1f), -45.f, 1760.f, 990.f, iEnding == 2 ? TRgba(120, 150, 168) : TRgba(140, 108, 98));
	aGc.DrawRect(0, 0, KScreenW, KScreenH, TRgba(3, 4, 4, 130));
	for (TInt i = 0; i < 9; i++)
		{
		const TReal32 k = i < iLine ? Clamp((iAge - iAt[i]) / 1.6f, 0.f, 1.f) : 0.f;
		aGc.DrawText(EFontLetter, 800.f, 190.f + i * 58.f, i == 0 ? 42.f : 33.f, Text(KLines[iEnding - 1][i]), (iEnding == 2 ? TRgba(214, 226, 222) : KRgbBone).Alpha(k), EAlignCentre, iEnding == 2 ? 0.f : 0.35f + 0.5f * (iEnding == 3));
		}
	const TReal32 done = iLine == 9 ? Clamp((iAge - iNextAt) / 2.f, 0.f, 1.f) : 0.f;
	if (done > 0)
		{
		static const char* const KTitles[3] = { "Ending: the likeness", "Ending: one short", "Ending: it set itself" };
		aGc.DrawText(EFontTitle, 800.f, 768.f, 34.f, Text(KTitles[iEnding - 1]), KRgbArsenic.Alpha(done), EAlignCentre);
		if (Button(aGc, TRect(TPoint(640, 800), TSize(320, 58)), _L("The gallery goes on"), 25.f))
			{
			iEnv.iObserver->HandleCommandL(ECmdEndingDone, 0);
			return;
			}
		}
	iClick = EFalse;
	}
TKeyResponse CInlayEnding::OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
	{
	if (aType == EEventKeyDown && (aKey.iCode == EStdKeyEnter || aKey.iCode == EStdKeySpace || aKey.iCode == EStdKeyEscape))
		{
		// not to be hurried twice: the first press brings the rest of the words
		iEnv.iAudio->Hush();
		while (iLine < 9)
			{
			iAt[iLine++] = iAge;
			}
		iNextAt = Min(iNextAt, iAge);
		return EKeyWasConsumed;
		}
	return EKeyWasNotConsumed;
	}
void CInlayEnding::GetPost(TPostParams& aPost) const
	{
	aPost.iDread = iEnding == 2 ? 0.05f : 0.5f;
	aPost.iBloom = 0.3f;
	aPost.iDark = Max(0.f, 1.f - iAge * 0.5f);
	}
TBool CInlayEnding::ShowsCursor() const
	{ return iLine == 9; }

// ---- The Previous Inlayer --------------------------------------------------

CInlayPrevious* CInlayPrevious::NewL(CInlayEnv& aEnv)
	{
	CInlayPrevious* self = new (ELeave) CInlayPrevious(aEnv);
	return self;
	}
CInlayPrevious::CInlayPrevious(CInlayEnv& aEnv) : iEnv(aEnv), iPatience(38.f), iSince(80.f)
	{
	}
// She waits for a stretch of real absorption, not for a clock.
void CInlayPrevious::TickL(TReal32 aDelta, CInlayControl* aControl)
	{
	iAge += aDelta;
	iSince += aDelta;
	switch (iState)
		{
		case EIdle:
			if (!iEnv.iStore->Settings().iScares || !aControl->ScaresAllowed())
				{
				return;
				}
			if (aControl->Absorption() > 0.45f)
				{
				iCalm += aDelta;
				}
			else
				{
				iCalm = Max(0.f, iCalm - aDelta * 0.25f);
				}
			if (iCalm > iPatience && iSince > 150.f)
				{
				SummonL();
				}
			break;
		case EInhale:
			if (iAge > 1.15f)
				{
				iState = EHere;
				iAge = 0;
				iFrame = 0;
				iEnv.iAudio->Play(ESfxScream, 0.78f, 0.f, iEnv.Rand(-1.5f, 1.5f), 0.4f);
				}
			break;
		case EHere:
			if (iAge > 1.05f)
				{
				iState = EGone;
				iAge = 0;
				aControl->AfterScareL();
				}
			break;
		default:
			if (iAge > 1.1f)
				{
				iState = EIdle;
				iCalm = 0;
				iSince = 0;
				iPatience = iEnv.Rand(30.f, 95.f);
				}
			break;
		}
	}
void CInlayPrevious::SummonL()
	{
	for (TInt i = 0; i < KScareFrames; i++)
		{
		iEnv.iGc->LoadScareL(i);
		}
	iState = EInhale;
	iAge = 0;
	iEnv.iAudio->SetLevels(0.f, 0.f, 0.f, 0.f);
	iEnv.iAudio->SetTape(0.6f, 0.f, 0.15f);
	iEnv.iAudio->Hush();
	iEnv.iAudio->Play(ESfxInhale, 0.9f, 0.f, 0.f, 0.4f);
	iEnv.iAudio->Play(TSfx(ESfxClose0 + iEnv.RandInt(4)), 0.9f, iEnv.Rand() < 0.5f ? -0.9f : 0.9f, 0.f, 0.05f);
	}
void CInlayPrevious::Draw(CInlayGc& aGc)
	{
	if (iState != EHere)
		{
		return;
		}
	const TBool calm = iEnv.iStore->Settings().iCalmLight;
	TInt frame = iAge < 0.07f ? 0 : iAge < 0.14f ? 1 : iAge < 0.22f ? 2 : iAge < 0.32f ? 3 : (calm ? 4 : 4 + (TInt(iAge * 16.f) & 1));
	const TReal32 grow = 0.9f + 0.75f * Min(1.f, iAge / 0.34f) + 0.22f * iAge;
	const TReal32 jitter = calm ? 0.f : 26.f * Min(1.f, iAge * 4.f);
	const TReal32 w = 1005.f * grow;
	const TReal32 h = 900.f * grow;
	const TReal32 x = 800.f - w * 0.5f + jitter * sinf(iAge * 97.f);
	const TReal32 y = 470.f - h * 0.5f + jitter * cosf(iAge * 113.f);
	aGc.DrawRect(-50.f, -50.f, 1700.f, 1000.f, TRgba(0, 0, 0));
	aGc.DrawTexture(TTextureId(ETexScare0 + frame), x, y, w, h, TRgba(206, 206, 206));
	}
void CInlayPrevious::Shape(TPostParams& aPost) const
	{
	const TBool calm = iEnv.iStore->Settings().iCalmLight;
	switch (iState)
		{
		case EInhale:
			aPost.iDark = Max(aPost.iDark, Min(0.86f, iAge * 1.3f));
			aPost.iAberration *= 1.f - Min(1.f, iAge);
			break;
		case EHere:
			aPost.iDark = 0;
			aPost.iDread = 0.7f;
			aPost.iAberration = calm ? 0.3f : 2.2f;
			aPost.iShake = calm ? 0.f : 14.f;
			aPost.iBloom = 0.5f;
			break;
		case EGone:
			aPost.iDark = Max(aPost.iDark, 1.f - iAge);
			break;
		default:
			break;
		}
	}

// End of File
