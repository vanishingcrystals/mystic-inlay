// INLAYWELL.H
//
// The Well: a tube shooter and an inlay board on the same web. Stones are dropped from the rim and must close whole
// rings; what lives at the bottom climbs up the lanes and takes them out again.
//

#ifndef __INLAYWELL_H__
#define __INLAYWELL_H__

#include "inlayenv.h"
#include "inlayboard.h"

const TInt KMaxLanes = 24;
const TInt KDepth = 12;

class CInlayWell : public CInlayControl
	{
public:
	static CInlayWell* NewL(CInlayEnv& aEnv, const TLevel& aLevel);
	~CInlayWell();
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
	void BotStepL(TReal32 aDelta);

private:
	enum TState { EArriving, EPlaying, EHurt, EDiving, EProcession, ELosing, EPaused };
	enum TCreature { EFinger, EThread, EMoth, EBlink, ECradle };
	enum TPower { EPowerLaser, EPowerPoints, EPowerLevitate, EPowerApprentice, EPowerBell, EPowerWick, EPowerOut, EPowerCount };
	struct TEnemy
		{
		TInt iKind;
		TReal32 iLane;			// may be between lanes while flipping
		TInt iTo;
		TReal32 iDepthPos;
		TReal32 iTimer;
		TReal32 iGnaw;
		TInt iHealth;
		TReal32 iPhase;
		TBool iBack;
		};
	struct TBolt
		{
		TInt iLane;
		TReal32 iDepthPos;
		TBool iStrong;
		};
	struct TFalling
		{
		TInt iShape, iRot, iMirror, iMaterial, iCount;
		LatCell iCells[LAT_MAXCELLS];
		TInt iLane;
		TReal32 iDepthPos;
		TInt iLand;
		TBool iInTime;
		};
	struct TToken
		{
		TInt iKind;
		TInt iLane;
		TReal32 iDepthPos;
		};
	struct TGate
		{
		TReal32 iX, iY, iZ;
		TBool iDone;
		TBool iHit;
		};

	CInlayWell(CInlayEnv& aEnv);
	void ConstructL(const TLevel& aLevel);
	void Project(TReal32 aLane, TReal32 aDepth, TReal32& aX, TReal32& aY) const;
	inline TInt Wrap(TInt aLane) const { return ((aLane % iLanes) + iLanes) % iLanes; }
	void NextStoneL();
	void TurnStone(TInt aBy);
	TInt Landing(const TFalling& aStone) const;
	void LaunchL();
	void SettleL(TFalling& aStone);
	void SealL();
	void RaiseL(TInt aRows);
	void SpawnEnemyL();
	void KillL(TInt aIndex, TBool aScore);
	void HurtL(const TDesC& aWhy);
	void BellL();
	void TakeTokenL(TInt aKind);
	void TickEnemiesL(TReal32 aDelta);
	void TickProcessionL(TReal32 aDelta);
	void EdgeQuad(TReal32 aLane0, TReal32 aLane1, TReal32 aDepth0, TReal32 aDepth1, TReal32* aXy) const;
	void DrawWeb(CInlayGc& aGc, TReal32 aGain);
	void DrawCells(CInlayGc& aGc, TBool aGlowOnly);
	void DrawCreatures(CInlayGc& aGc, TReal32 aGain);
	void DrawClaw(CInlayGc& aGc, TReal32 aGain);
	void DrawEye(CInlayGc& aGc);
	void Along(TReal32 aZ, TReal32& aX, TReal32& aY, TReal32& aScale) const;
	void DrawProcession(CInlayGc& aGc, TReal32 aGain);
	void DrawHud(CInlayGc& aGc);
	TRgba WebColour(TReal32 aShift) const;
	void Say(const TDesC& aText, TReal32 aSeconds);

private:
	TLevel* iLevel;
	CInlayFx* iFx;
	TInt iLanes;
	TInt iGoal;
	TInt iSealed;
	TInt iShapeA;
	TInt iShapeB;
	TReal32 iMorph;
	TReal32 iRim[(KMaxLanes + 1) * 2];
	TInt8 iCell[KMaxLanes][KDepth];		// 0 open, 1 dead plaster, 2+material
	TReal32 iFlash[KMaxLanes][KDepth];
	TReal32 iThread[KMaxLanes];			// how far up a thread hangs, in rows from the bottom
	TReal32 iPos;
	TReal32 iPosTarget;
	TBool iByKeys;
	TInt iKeyDir;
	TFalling iStone;
	TInt iNext[3];
	RArray<TFalling> iFalling;
	RArray<TEnemy> iEnemies;
	RArray<TBolt> iBolts;
	RArray<TToken> iTokens;
	RArray<TGate> iGates;
	TState iState;
	TState iResume;
	TReal32 iStateAge;
	TReal32 iFireIn;
	TReal32 iSpawnIn;
	TReal32 iReload;
	TInt iKills;
	TInt iTokenStep;
	TReal32 iLaser;
	TReal32 iJump;
	TBool iCanJump;
	TReal32 iApprentice;
	TReal32 iApprenticePos;
	TInt iBells;
	TReal32 iBellFlash;
	TReal32 iGrace;
	TInt iChain;
	TReal32 iChainDecay;
	TReal32 iDread;
	TReal32 iShake;
	TReal32 iSayLeft;
	TBuf<96> iSay;
	TReal32 iDive;
	TReal32 iCx;
	TReal32 iCy;
	TReal32 iPeak;
	TReal32 iSinceSet;
	TReal32 iFlyX;
	TReal32 iFlyY;
	TInt iGatesHit;
	TInt iGatesMade;
	TInt iLastBeat;
	TResult iResult;
	};

#endif	// __INLAYWELL_H__

// End of File
