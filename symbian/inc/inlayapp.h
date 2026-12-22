// INLAYAPP.H
//
// Application, document-less: the scheduler, the window server client and the application UI.
//

#ifndef __INLAYAPP_H__
#define __INLAYAPP_H__

#include "inlayenv.h"
#include "inlayboard.h"
#include "inlaywell.h"
#include "inlayscreens.h"

class CInlayAppUi;

// Pumps the host's event queue whenever the scheduler would otherwise sleep.
class CInlayScheduler : public CActiveScheduler
	{
public:
	inline CInlayScheduler() {}
	void WaitForAnyRequest();
	void Error(TInt aError) const;
	};

// Window server session: completes when input is waiting.
class CInlayWsSession : public CActive
	{
public:
	static CInlayWsSession* NewL(CInlayAppUi& aAppUi);
	~CInlayWsSession();
	void EventReady();
protected:
	void RunL();
	void DoCancel();
private:
	CInlayWsSession(CInlayAppUi& aAppUi);
	void Request();
private:
	CInlayAppUi& iAppUi;
	TRequestStatus* iPending;
	};

struct TTestRun
	{
	TBool iOn;
	TInt iWhat;				// 0 title, 1 campaign panel, 2 gallery, 3 well, 4 letter, 5 ledger, 6 question, 7 ending, 8 options, 9 scare
	TInt iArg;
	TReal32 iSeconds;
	TReal32 iEvery;
	TBuf<200> iOut;
	};

class CInlayAppUi : public CBase, public MInlayObserver
	{
public:
	static CInlayAppUi* NewL(const TTestRun& aTest);
	~CInlayAppUi();
	void HandleWsEventL();
	void HandleCommandL(TInlayCommand aCommand, TInt aArg);	// from MInlayObserver; takes effect between frames
	void RunTestL();
private:
	CInlayAppUi(const TTestRun& aTest);
	void ConstructL();
	static TInt FrameCallBack(TAny* aSelf);
	void FrameL(TReal32 aDelta);
	void DispatchL();
	void SetControl(CInlayControl* aControl);
	void NewSession(TMode aMode);
	void BuildCampaignL(TInt aPanel);
	void BuildGalleryL(TInt aDepth);
	void BuildWellL();
	void ShowLetterL();
	void StartLevelL();
	void AfterLevelL(TBool aWon);
	TReal32 DreadFloor() const;
	void SetFullScreen(TBool aFull);
	void SaveShotL(TInt aIndex);
private:
	TTestRun iTest;
	CInlayEnv* iEnv;
	CInlayControl* iControl;
	CInlayBoard* iBoard;			// iControl, when it is a board
	CInlayWell* iWell;				// iControl, when it is the Well
	CInlayPrevious* iPrevious;
	CInlayWsSession* iWs;
	CPeriodic* iFrame;
	TAny* iWindow;
	TBuf<256> iDataPath;
	TLevel* iLevel;
	TBuf<600> iBefore;
	TBuf<400> iPostscript;
	TInt iBlind;
	TResult iResult;
	TInlayCommand iCommand;
	TInt iCommandArg;
	TBool iCommandWaiting;
	TUint64 iLast;
	TInt iAnswer;
	TBool iQuitting;
	TReal32 iCursorTurn;
	};

#endif	// __INLAYAPP_H__

// End of File
