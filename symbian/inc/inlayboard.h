// INLAYBOARD.H
//
// The inlay board: panel, belt, tools, relics, wardens, Resonance and Dread.
//

#ifndef __INLAYBOARD_H__
#define __INLAYBOARD_H__

#include "inlayenv.h"

const TInt KShardShape = 100;		// a single-cell splinter set with the needle

struct TStone
	{
	TInt iShape;
	TInt iRot;
	TInt iMirror;
	TInt iMaterial;
	TInt iCount;
	LatCell iCells[LAT_MAXCELLS];
	TInt iA;					// placed offset in lattice axes
	TInt iB;
	TBool iSwirl;
	TBool iHollow;				// it is not a stone; it closes when you reach for it
	TReal32 iX;					// belt position
	TReal32 iWidth;
	TReal32 iAge;
	TReal32 iGlow;
	TReal32 iShake;
	TInt iVein;
	};
struct TRelicPin
	{
	TInt iKind;
	LatCell iCell;
	TReal32 iX;					// unit plane
	TReal32 iY;
	TBool iTaken;
	TReal32 iAge;
	};
struct TParticle
	{
	TReal32 iX, iY, iVx, iVy, iLife, iMax, iSize, iSpin;
	TRgba iColour;
	TInt iKind;					// 0 glow, 1 shard, 2 thread
	};
struct TPopup
	{
	TReal32 iX, iY, iAge, iSize;
	TRgba iColour;
	TBuf<48> iText;
	};

// Particles and rising text, shared by the board and the Well.
class CInlayFx : public CBase
	{
public:
	static CInlayFx* NewL(CInlayEnv& aEnv);
	~CInlayFx();
	void Tick(TReal32 aDelta);
	void Draw(CInlayGc& aGc);
	void BurstL(TReal32 aX, TReal32 aY, const TRgba& aColour, TInt aCount, TReal32 aSpeed, TInt aKind = 0);
	void PopupL(TReal32 aX, TReal32 aY, const TDesC& aText, const TRgba& aColour, TReal32 aSize = 26.f);
private:
	CInlayFx(CInlayEnv& aEnv);
private:
	CInlayEnv& iEnv;
	RArray<TParticle> iParticles;
	RArray<TPopup> iPopups;
	};

class CInlayBoard : public CInlayControl
	{
public:
	static CInlayBoard* NewL(CInlayEnv& aEnv, const TLevel& aLevel);
	~CInlayBoard();
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	void HandlePointerEventL(const TPointerEvent& aEvent);
	TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType);
	void GetPost(TPostParams& aPost) const;
	TReal32 Absorption() const;
	TBool ScaresAllowed() const;
	void AfterScareL();
	TBool ShowsCursor() const;
	inline const TResult& Result() const { return iResult; }
	inline const TLevel& Level() const { return *iLevel; }
	void BotStepL(TBool aFast);				// used by the test harness only

	static TRgba MaterialColour(TInt aMaterial);
	static void DrawStone(CInlayGc& aGc, TInt aLattice, TInt aSectors, const LatCell* aCells, TInt aCount, TInt aA, TInt aB, TReal32 aOx, TReal32 aOy, TReal32 aScale, TInt aMaterial, const TRgba& aLight, TReal32 aTiltX, TReal32 aTiltY);
	static void DrawDesk(CInlayGc& aGc);

private:
	enum TState { EPlaying, EWinning, ELosing, EPaused, EChoosing };
	CInlayBoard(CInlayEnv& aEnv);
	void ConstructL(const TLevel& aLevel);
	void LayOut();
	void MakeStone(TStone& aStone, TInt aShape, TInt aRot, TInt aMirror) const;
	void Reorient(TStone& aStone) const;
	void SpawnL();
	void SettleBelt(TReal32 aDelta);
	void OverflowL();
	void PickL(TInt aIndex);
	TBool TryPlaceL(TReal32 aX, TReal32 aY);
	void PlaceL(TStone& aStone, TInt aA, TInt aB);
	void VeinL(TInt aStone);
	void PayReward(TReal32 aX, TReal32 aY);
	void CheckRelicsL();
	void RelicL(TRelicPin& aPin);
	void PanelFilledL();
	void UseToolL(TInt aTool);
	TBool HammerAtL(const TPoint& aPoint);
	TBool NeedleAtL(const TPoint& aPoint);
	void RemoveStoneL(TInt aIndex, TBool aToBelt);
	void TickWardenL(TReal32 aDelta);
	void WardenStrikeL();
	void AddDread(TReal32 aAmount);
	void Say(const TDesC& aText, TReal32 aSeconds);
	void DrawPanel(CInlayGc& aGc);
	void DrawBelt(CInlayGc& aGc);
	void DrawSide(CInlayGc& aGc);
	void DrawHeld(CInlayGc& aGc);
	void DrawWarden(CInlayGc& aGc);
	void DrawPause(CInlayGc& aGc);
	TBool Snap(const TStone& aStone, TReal32 aX, TReal32 aY, TInt& aA, TInt& aB);
	void ToUnit(TReal32 aX, TReal32 aY, TReal32& aUx, TReal32& aUy) const;
	void StoneCentre(const TStone& aStone, TReal32& aX, TReal32& aY) const;
	TReal32 BeltFill() const;
	TInt StoneAt(const TPoint& aPoint) const;
	void FinishL(TBool aWon);

private:
	TLevel* iLevel;
	LatBoard* iBoard;
	CInlayFx* iFx;
	RArray<TStone> iSet;
	RArray<TStone> iBelt;
	RArray<TRelicPin> iRelics;
	TStone iHeld;
	TBool iHolding;
	TStone iPalm[2];
	TInt iPalmCount;
	TState iState;
	TReal32 iStateAge;
	TReal32 iScale;
	TReal32 iOx;
	TReal32 iOy;
	TReal32 iSpin;				// wheels turn a little
	TReal32 iBeltScale;
	TReal32 iSpawnIn;
	TReal32 iFreeze;			// hourglass, veins
	TReal32 iJar;
	TReal32 iDropBusy;
	TStone iDropping;
	TReal32 iDropBroken;
	TReal32 iFog;
	TInt iTool;
	TReal32 iSincePlace;
	TReal32 iChainDecay;
	TInt iChain;
	TReal32 iDread;
	TInt iPhase;
	TReal32 iWardenTimer;
	TReal32 iWardenWarn;
	TInt iWardenAttack;
	TInt iWardenTarget;
	TReal32 iWardenHurt;
	TInt iWardenResist;
	TReal32 iWardenSway;
	TReal32 iSayLeft;
	TBuf<128> iSay;
	TPoint iPress;
	TBool iPressPicked;
	TReal32 iShake;
	TReal32 iTotalCells;
	TReal32 iAskew;				// after she has been, the panel hangs slightly wrong
	TBool iFinalStone;
	TBool iFinalDealt;
	TReal32 iQuiet;
	TResult iResult;
	TReal32 iBeatFlash;
	TInt iLastBeat;
	};

#endif	// __INLAYBOARD_H__

// End of File
