// INLAYSCREENS.H
//
// Title, ledger, letters, the question, options, endings, and the Previous Inlayer.
//

#ifndef __INLAYSCREENS_H__
#define __INLAYSCREENS_H__

#include "inlayenv.h"

class CInlayTitle : public CInlayControl
	{
public:
	static CInlayTitle* NewL(CInlayEnv& aEnv);
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	void GetPost(TPostParams& aPost) const;
private:
	CInlayTitle(CInlayEnv& aEnv);
	};

class CInlayLedger : public CInlayControl
	{
public:
	static CInlayLedger* NewL(CInlayEnv& aEnv);
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType);
private:
	CInlayLedger(CInlayEnv& aEnv);
	};

// The letter before a panel (with a keepsake to choose) and the letter after it (with the reckoning).
class CInlayLetter : public CInlayControl
	{
public:
	enum TKind { EBefore, EAfter, ELost };
	static CInlayLetter* NewL(CInlayEnv& aEnv, TKind aKind, const TLevel& aLevel, const TDesC& aBody, const TDesC& aPostscript, const TResult* aResult);
	~CInlayLetter();
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType);
	void GetPost(TPostParams& aPost) const;
private:
	CInlayLetter(CInlayEnv& aEnv, TKind aKind);
	void ConstructL(const TLevel& aLevel, const TDesC& aBody, const TDesC& aPostscript, const TResult* aResult);
	void ProceedL();
	void DrawPreview(CInlayGc& aGc, TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aH);
private:
	TKind iKind;
	TLevel* iLevel;
	HBufC* iBody;
	HBufC* iPostscript;
	TResult iResult;
	TInt iOffer[2];
	TInt iChoice;
	TReal32 iShown;
	TReal32 iPace;			// letters per second: the pen keeps up with the voice
	TBool iEchoed;
	};

// "What did you see?" The answer is remembered, and it is used.
class CInlayQuestion : public CInlayControl
	{
public:
	static CInlayQuestion* NewL(CInlayEnv& aEnv, const TLevel& aLevel);
	~CInlayQuestion();
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	void GetPost(TPostParams& aPost) const;
private:
	CInlayQuestion(CInlayEnv& aEnv);
	void ConstructL(const TLevel& aLevel);
private:
	TLevel* iLevel;
	TInt iAnswer[3];
	TInt iAsk;
	TInt iChosen;
	TReal32 iChosenAge;
	};

class CInlayOptions : public CInlayControl
	{
public:
	static CInlayOptions* NewL(CInlayEnv& aEnv);
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType);
	void HandlePointerEventL(const TPointerEvent& aEvent);
private:
	CInlayOptions(CInlayEnv& aEnv);
	void Slider(CInlayGc& aGc, TInt aY, const TDesC& aLabel, TReal32& aValue, TReal32 aLow, TReal32 aHigh);
	void Toggle(CInlayGc& aGc, TInt aY, const TDesC& aLabel, const TDesC& aNote, TBool& aValue);
private:
	TBool iDown;
	TInt iForget;
	};

class CInlayEnding : public CInlayControl
	{
public:
	static CInlayEnding* NewL(CInlayEnv& aEnv, TInt aEnding);
	void TickL(TReal32 aDelta);
	void DrawL(CInlayGc& aGc);
	TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType);
	void GetPost(TPostParams& aPost) const;
	TBool ShowsCursor() const;
private:
	CInlayEnding(CInlayEnv& aEnv, TInt aEnding);
	TInt iEnding;
	TInt iLine;				// lines begun so far
	TReal32 iNextAt;
	TReal32 iAt[9];
	};

// She had this work before you. She is only sent for when you have stopped listening for her.
class CInlayPrevious : public CBase
	{
public:
	static CInlayPrevious* NewL(CInlayEnv& aEnv);
	void TickL(TReal32 aDelta, CInlayControl* aControl);
	void Draw(CInlayGc& aGc);
	void Shape(TPostParams& aPost) const;
	inline TBool Active() const { return iState != EIdle; }
	void SummonL();
private:
	enum TState { EIdle, EInhale, EHere, EGone };
	CInlayPrevious(CInlayEnv& aEnv);
private:
	CInlayEnv& iEnv;
	TState iState;
	TReal32 iAge;
	TReal32 iCalm;
	TReal32 iPatience;
	TReal32 iSince;
	TInt iFrame;
	};

#endif	// __INLAYSCREENS_H__

// End of File
