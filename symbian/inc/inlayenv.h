// INLAYENV.H
//
// The environment every control is given (the role CCoeEnv plays in a Symbian application), plus the
// control base class, the audio server client and the persistent store.
//

#ifndef __INLAYENV_H__
#define __INLAYENV_H__

#include "e32base.h"
#include "inlay.hrh"
#include "inlaygc.h"
#include "kernels.h"

// ---- Input -----------------------------------------------------------------

struct TPointerEvent
	{
	enum TType { EButton1Down, EButton1Up, EButton2Down, EButton3Down, EMove, EWheel };
	TType iType;
	TPoint iPosition;
	TInt iWheel;
	};
enum TStdScanCode { EStdKeyEscape = 27, EStdKeySpace = 32, EStdKeyEnter = 13, EStdKeyLeftArrow = 1000, EStdKeyRightArrow, EStdKeyUpArrow, EStdKeyDownArrow, EStdKeyF11, EStdKeyF12 };
enum TEventCode { EEventKeyDown, EEventKeyUp };
enum TKeyResponse { EKeyWasNotConsumed, EKeyWasConsumed };
struct TKeyEvent
	{
	TInt iCode;
	};

// ---- Audio -----------------------------------------------------------------

class CInlayAudio : public CBase
	{
public:
	static CInlayAudio* NewL(const TDesC& aDataPath);
	~CInlayAudio();
	void PlayCueL(TCue aCue, TReal32 aFade);
	void SetLevels(TReal32 aBed, TReal32 aPulse, TReal32 aGlass, TReal32 aDread);
	void SetTape(TReal32 aRate, TReal32 aWow, TReal32 aOpen);
	void SetVolumes(TReal32 aMusic, TReal32 aSfx);
	void Play(TSfx aSfx, TReal32 aGain = 1.f, TReal32 aPan = 0.f, TReal32 aSemitones = 0.f, TReal32 aSend = 0.12f);
	void PlayTuned(TInt aStep, TReal32 aGain, TReal32 aPan);		// a chord tone of whatever bar the music is in
	TReal32 Say(const TDesC& aKey, TReal32 aGain = 1.f, TReal32 aSend = 0.f);	// one spoken line, streamed; returns its length in seconds, or 0
	void Hush();
	TBool Speaking() const;
	inline void SetVoice(TBool aVoice) { iVoice = aVoice; }
	TReal32 Beat() const;
	TReal32 BeatError() const;										// seconds from the nearest beat
	TReal32 Pulse() const;											// 1 on the beat, falling to 0
	TInt BeatsPerBar() const;
	inline TCue Cue() const { return iCue; }
	inline TBool Silent() const { return iDevice == 0; }
	void Pump(TReal32 aSeconds);									// keeps time when there is no sound device
	static void Callback(void* aSelf, unsigned char* aStream, int aBytes);
private:
	CInlayAudio();
	void ConstructL(const TDesC& aDataPath);
	HBufC* LoadL(const TDesC& aFile);
private:
	Mixer* iMixer;
	TUint iDevice;
	TBuf<256> iPath;
	TCue iCue;
	HBufC* iStem[2][4];
	HBufC* iSaid;
	TBool iVoice;
	TInt iBank;
	TReal32* iScratch;
	};

// ---- Store -----------------------------------------------------------------

struct TSettings
	{
	TReal32 iMusic;
	TReal32 iSfx;
	TReal32 iGamma;
	TBool iScares;
	TBool iCalmLight;		// no strobing, softer shake
	TBool iFullScreen;
	TInt iDifficulty;
	TBool iVoice;			// the Household reads its letters aloud
	};
struct TProgress
	{
	TInt iReached;			// next campaign panel
	TInt iBest[40];
	TInt iGalleryBest;
	TInt iGalleryScore;
	TInt iWellBest;
	TInt iDailyBest;
	TInt iDailyDate;
	TInt iEndings;			// bit per ending seen
	TInt iLaunches;
	};
class CInlayStore : public CBase
	{
public:
	static CInlayStore* NewL();
	~CInlayStore();
	void SaveL();
	inline TSettings& Settings() { return iSettings; }
	inline TProgress& Progress() { return iProgress; }
	inline TAny* Architect() { return iArchitect; }
	void ForgetL();
private:
	CInlayStore();
	void ConstructL();
	void Defaults();
private:
	enum { EMagic = 0x4d594903 };
	TSettings iSettings;
	TProgress iProgress;
	TAny* iArchitect;
	TBuf<256> iFile;
	};

// ---- Session ---------------------------------------------------------------

struct TSession
	{
	TMode iMode;
	TInt iDifficulty;
	TInt iIndex;
	TInt iScore;
	TInt iWicks;
	TInt iTools[EToolCount];
	TInt iKeepsake;
	TUint64 iSeed;
	TReal32 iDread;
	TInt iTokens;			// three wicks open the Procession
	TInt iAnswers;
	};

// ---- Commands from controls to the application -----------------------------

enum TInlayCommand
	{
	ECmdTitle, ECmdLedger, ECmdGallery, ECmdWell, ECmdDaily, ECmdOptions, ECmdQuit, ECmdSelectPanel, ECmdBegin, ECmdLevelDone, ECmdNext, ECmdAnswered, ECmdRetry, ECmdAbandon,
	ECmdFullScreen, ECmdProcessionDone, ECmdEndingDone
	};
class MInlayObserver
	{
public:
	virtual void HandleCommandL(TInlayCommand aCommand, TInt aArg) = 0;
	};

class CInlayEnv : public CBase
	{
public:
	inline CInlayEnv() {}
	inline TReal32 Rand() { return rs_rand(&iRandom); }
	inline TReal32 Rand(TReal32 aLow, TReal32 aHigh) { return aLow + (aHigh - aLow) * Rand(); }
	inline TInt RandInt(TInt aCount) { return Min(aCount - 1, TInt(Rand() * aCount)); }
public:
	CInlayGc* iGc;
	CInlayAudio* iAudio;
	CInlayStore* iStore;
	MInlayObserver* iObserver;
	TSession iSession;
	TPoint iPointer;
	TUint64 iRandom;
	TReal32 iTime;
	TBuf<8> iLineKey;		// which recording goes with the letter being opened
	TBuf<8> iEchoKey;		// and with its postscript
	};

// ---- Control base ----------------------------------------------------------

class CInlayControl : public CBase
	{
public:
	virtual void TickL(TReal32 aDelta) = 0;
	virtual void DrawL(CInlayGc& aGc) = 0;
	virtual void HandlePointerEventL(const TPointerEvent& aEvent);
	virtual TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType);
	virtual void GetPost(TPostParams& aPost) const;
	virtual TReal32 Absorption() const;		// how lost in the work the player is, 0..1
	virtual TBool ScaresAllowed() const;
	virtual void AfterScareL();
	virtual TBool ShowsCursor() const;
protected:
	CInlayControl(CInlayEnv& aEnv);
	TBool Button(CInlayGc& aGc, const TRect& aRect, const TDesC& aText, TReal32 aSize, TBool aEnabled = ETrue);
	void DrawPaper(CInlayGc& aGc, const TRect& aRect, TReal32 aAngle);
	void DrawCandles(CInlayGc& aGc, TReal32 aX, TReal32 aY, TInt aLit, TReal32 aSize);
protected:
	CInlayEnv& iEnv;
	TBool iClick;							// a press happened since the last draw
	TReal32 iAge;
	};

#endif	// __INLAYENV_H__

// End of File
