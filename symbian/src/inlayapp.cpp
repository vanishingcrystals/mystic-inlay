// INLAYAPP.CPP
//
// See INLAYAPP.H. E32Main is at the bottom.
//

#include "inlayapp.h"
#include "panelsdata.h"
#include "balancedata.h"
#include <SDL.h>
#include <math.h>
#include <time.h>

LOCAL_C TPtrC Text(const char* aText)
	{ return TPtrC((const TText8*)aText); }

// ---- Scheduler and window server -------------------------------------------

void CInlayScheduler::WaitForAnyRequest()
	{
	SDL_PumpEvents();
	CActiveScheduler::WaitForAnyRequest();
	}
void CInlayScheduler::Error(TInt aError) const
	{
	SDL_Log("MYSTIC INLAY left with %d", aError);
	User::Panic(_L("INLAY-LEAVE"), aError);
	}

CInlayWsSession* CInlayWsSession::NewL(CInlayAppUi& aAppUi)
	{
	CInlayWsSession* self = new (ELeave) CInlayWsSession(aAppUi);
	CActiveScheduler::Add(self);
	self->Request();
	return self;
	}
CInlayWsSession::CInlayWsSession(CInlayAppUi& aAppUi) : CActive(EPriorityUserInput), iAppUi(aAppUi)
	{
	}
CInlayWsSession::~CInlayWsSession()
	{ Cancel(); }
void CInlayWsSession::Request()
	{
	iStatus = KRequestPending;
	iPending = &iStatus;
	SetActive();
	}
void CInlayWsSession::EventReady()
	{
	if (iPending)
		{
		User::RequestComplete(iPending, KErrNone);
		}
	}
void CInlayWsSession::RunL()
	{
	Request();
	iAppUi.HandleWsEventL();
	}
void CInlayWsSession::DoCancel()
	{ iPending = NULL; }

// ---- Construction ----------------------------------------------------------

CInlayAppUi* CInlayAppUi::NewL(const TTestRun& aTest)
	{
	CInlayAppUi* self = new (ELeave) CInlayAppUi(aTest);
	CleanupStack::PushL(self);
	self->ConstructL();
	CleanupStack::Pop(self);
	return self;
	}
CInlayAppUi::CInlayAppUi(const TTestRun& aTest) : iTest(aTest), iAnswer(-1)
	{
	}
void CInlayAppUi::ConstructL()
	{
	char* base = SDL_GetBasePath();
	iDataPath.Copy(base ? Text(base) : TPtrC(_L("./")));
	SDL_free(base);
	iDataPath.Append(_L("data/"));
	iEnv = new (ELeave) CInlayEnv;
	iEnv->iObserver = this;
	iEnv->iStore = CInlayStore::NewL();
	iEnv->iRandom = iTest.iOn ? 12345 : TUint64(time(NULL)) * 2654435761u;

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
	TInt w = 1600;
	TInt h = 900;
	SDL_DisplayMode mode;
	if (!iTest.iOn && SDL_GetDesktopDisplayMode(0, &mode) == 0)
		{
		w = Min(1600, mode.w * 9 / 10);
		h = w * 9 / 16;
		if (h > mode.h * 85 / 100)
			{
			h = mode.h * 85 / 100;
			w = h * 16 / 9;
			}
		}
	iWindow = User::LeaveIfNull(SDL_CreateWindow("MYSTIC INLAY", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));
	SDL_ShowCursor(SDL_DISABLE);
	iEnv->iGc = CInlayGc::NewL(static_cast<SDL_Window*>(iWindow), iDataPath);
	iEnv->iAudio = CInlayAudio::NewL(iDataPath);
	const TSettings& settings = iEnv->iStore->Settings();
	iEnv->iAudio->SetVolumes(settings.iMusic, settings.iSfx);
	iEnv->iAudio->SetVoice(settings.iVoice);
	if (settings.iFullScreen && !iTest.iOn)
		{
		SetFullScreen(ETrue);
		}
	iLevel = static_cast<TLevel*>(User::AllocL(sizeof(TLevel)));
	iLevel->Reset();
	iPrevious = CInlayPrevious::NewL(*iEnv);
	HandleCommandL(ECmdTitle, 0);
	DispatchL();
	if (!iTest.iOn)
		{
		iWs = CInlayWsSession::NewL(*this);
		iFrame = CPeriodic::NewL(CActive::EPriorityStandard);
		iLast = User::FastCounter();
		iFrame->Start(0, 4000, TCallBack(&CInlayAppUi::FrameCallBack, this));
		}
	}
CInlayAppUi::~CInlayAppUi()
	{
	delete iFrame;
	delete iWs;
	delete iControl;
	delete iPrevious;
	User::Free(iLevel);
	if (iEnv)
		{
		if (iEnv->iStore && !iTest.iOn)
			{
			TRAP_IGNORE(iEnv->iStore->SaveL());
			}
		delete iEnv->iAudio;
		delete iEnv->iGc;
		delete iEnv->iStore;
		}
	delete iEnv;
	if (iWindow)
		{
		SDL_DestroyWindow(static_cast<SDL_Window*>(iWindow));
		}
	}
void CInlayAppUi::SetFullScreen(TBool aFull)
	{
	iEnv->iStore->Settings().iFullScreen = aFull;
	SDL_SetWindowFullscreen(static_cast<SDL_Window*>(iWindow), aFull ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	}

// ---- Input -----------------------------------------------------------------

void CInlayAppUi::HandleWsEventL()
	{
	SDL_Event ev;
	while (SDL_PollEvent(&ev))
		{
		TPointerEvent pointer;
		pointer.iWheel = 0;
		pointer.iPosition = iEnv->iPointer;
		switch (ev.type)
			{
			case SDL_QUIT:
				HandleCommandL(ECmdQuit, 0);
				break;
			case SDL_WINDOWEVENT:
				if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
					{
					TInt w;
					TInt h;
					SDL_GL_GetDrawableSize(static_cast<SDL_Window*>(iWindow), &w, &h);
					iEnv->iGc->Resize(w, h);
					}
				break;
			case SDL_MOUSEMOTION:
			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP:
				{
				// window points to drawable pixels to desk units
				TInt ww;
				TInt wh;
				TInt dw;
				TInt dh;
				SDL_GetWindowSize(static_cast<SDL_Window*>(iWindow), &ww, &wh);
				SDL_GL_GetDrawableSize(static_cast<SDL_Window*>(iWindow), &dw, &dh);
				const TInt x = ev.type == SDL_MOUSEMOTION ? ev.motion.x : ev.button.x;
				const TInt y = ev.type == SDL_MOUSEMOTION ? ev.motion.y : ev.button.y;
				iEnv->iPointer = iEnv->iGc->WindowToDesk(x * dw / Max(1, ww), y * dh / Max(1, wh));
				pointer.iPosition = iEnv->iPointer;
				if (ev.type == SDL_MOUSEMOTION)
					{
					pointer.iType = TPointerEvent::EMove;
					}
				else if (ev.button.button == SDL_BUTTON_LEFT)
					{
					pointer.iType = ev.type == SDL_MOUSEBUTTONDOWN ? TPointerEvent::EButton1Down : TPointerEvent::EButton1Up;
					}
				else if (ev.type == SDL_MOUSEBUTTONUP)
					{
					break;
					}
				else
					{
					pointer.iType = ev.button.button == SDL_BUTTON_RIGHT ? TPointerEvent::EButton3Down : TPointerEvent::EButton2Down;
					}
				if (!iPrevious->Active())
					{
					iControl->HandlePointerEventL(pointer);
					}
				break;
				}
			case SDL_MOUSEWHEEL:
				pointer.iType = TPointerEvent::EWheel;
				pointer.iWheel = ev.wheel.y;
				if (!iPrevious->Active() && ev.wheel.y != 0)
					{
					iControl->HandlePointerEventL(pointer);
					}
				break;
			case SDL_KEYDOWN:
			case SDL_KEYUP:
				{
				TKeyEvent key;
				const TInt sym = ev.key.keysym.sym;
				key.iCode = sym == SDLK_LEFT ? EStdKeyLeftArrow : sym == SDLK_RIGHT ? EStdKeyRightArrow : sym == SDLK_UP ? EStdKeyUpArrow : sym == SDLK_DOWN ? EStdKeyDownArrow : sym == SDLK_F11 ? EStdKeyF11 : sym == SDLK_RETURN || sym == SDLK_KP_ENTER ? EStdKeyEnter : sym;
				if (ev.key.repeat)
					{
					break;
					}
				if (key.iCode == EStdKeyF11)
					{
					if (ev.type == SDL_KEYDOWN)
						{
						SetFullScreen(!iEnv->iStore->Settings().iFullScreen);
						}
					break;
					}
				if (!iPrevious->Active() || ev.type == SDL_KEYUP)
					{
					iControl->OfferKeyEventL(key, ev.type == SDL_KEYDOWN ? EEventKeyDown : EEventKeyUp);
					}
				break;
				}
			default:
				break;
			}
		}
	}

// ---- Commands --------------------------------------------------------------

void CInlayAppUi::HandleCommandL(TInlayCommand aCommand, TInt aArg)
	{
	// a control may ask for its own destruction, so nothing happens until it has returned
	iCommand = aCommand;
	iCommandArg = aArg;
	iCommandWaiting = ETrue;
	}
void CInlayAppUi::SetControl(CInlayControl* aControl)
	{
	delete iControl;
	iControl = aControl;
	iBoard = NULL;
	iWell = NULL;
	}
void CInlayAppUi::NewSession(TMode aMode)
	{
	TSession& s = iEnv->iSession;
	Mem::FillZ(&s, sizeof(s));
	s.iMode = aMode;
	s.iDifficulty = iEnv->iStore->Settings().iDifficulty;
	s.iWicks = KStartWicks;
	s.iTools[EToolNeedle] = 3;
	s.iTools[EToolHammer] = 5;
	s.iTools[EToolBellJar] = 1;
	s.iTools[EToolHourglass] = 1;
	s.iKeepsake = EKeepNone;
	s.iSeed = iEnv->iRandom ^ 0x5bd1e995u;
	iAnswer = -1;
	}
TReal32 CInlayAppUi::DreadFloor() const
	{
	return iLevel->iMode == EModeCommission ? iLevel->iIndex * 1.9f : iLevel->iMode == EModeWell ? 18.f : Min(62.f, 10.f + iLevel->iIndex * 2.8f);
	}
void CInlayAppUi::DispatchL()
	{
	while (iCommandWaiting)
		{
		iCommandWaiting = EFalse;
		const TInt arg = iCommandArg;
		TSession& s = iEnv->iSession;
		switch (iCommand)
			{
			case ECmdTitle:
				TRAP_IGNORE(iEnv->iStore->SaveL());
				SetControl(NULL);
				iControl = CInlayTitle::NewL(*iEnv);
				iEnv->iAudio->PlayCueL(ECueTitle, 1.5f);
				break;
			case ECmdLedger:
				SetControl(NULL);
				iControl = CInlayLedger::NewL(*iEnv);
				break;
			case ECmdOptions:
				SetControl(NULL);
				iControl = CInlayOptions::NewL(*iEnv);
				break;
			case ECmdSelectPanel:
				NewSession(EModeCommission);
				s.iIndex = arg;
				BuildCampaignL(arg);
				ShowLetterL();
				break;
			case ECmdGallery:
			case ECmdDaily:
				{
				NewSession(iCommand == ECmdDaily ? EModeDaily : EModeGallery);
				if (iCommand == ECmdDaily)
					{
					// everybody who opens the box tonight gets the same first room
					const time_t now = time(NULL);
					const struct tm* t = localtime(&now);
					s.iSeed = TUint64((t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday) * 7919u;
					}
				BuildGalleryL(0);
				ShowLetterL();
				break;
				}
			case ECmdWell:
				NewSession(EModeWell);
				BuildWellL();
				ShowLetterL();
				break;
			case ECmdBegin:
				StartLevelL();
				break;
			case ECmdLevelDone:
				iResult = iBoard ? iBoard->Result() : iWell->Result();
				AfterLevelL(arg);
				break;
			case ECmdNext:
				if (s.iMode == EModeCommission)
					{
					s.iIndex++;
					if (s.iIndex >= N_PANELS)
						{
						HandleCommandL(ECmdTitle, 0);
						break;
						}
					s.iWicks = Max(s.iWicks, KStartWicks);
					BuildCampaignL(s.iIndex);
					ShowLetterL();
					}
				else if (iLevel->iIsWell)
					{
					s.iIndex++;
					BuildGalleryL(s.iIndex);
					ShowLetterL();
					}
				else
					{
					SetControl(NULL);
					iControl = CInlayQuestion::NewL(*iEnv, *iLevel);
					}
				break;
			case ECmdAnswered:
				iAnswer = arg;
				s.iAnswers++;
				arch_answer(iEnv->iStore->Architect(), arg);
				s.iTools[arg % EToolCount]++;
				s.iIndex++;
				if (s.iIndex % 5 == 0 && s.iWicks < 5)
					{
					s.iWicks++;
					}
				BuildGalleryL(s.iIndex);
				ShowLetterL();
				break;
			case ECmdEndingDone:
			case ECmdAbandon:
				HandleCommandL(s.iMode == EModeCommission && iCommand == ECmdAbandon ? ECmdLedger : ECmdTitle, 0);
				if (iCommand == ECmdLedger)
					{
					iEnv->iAudio->PlayCueL(ECueTitle, 1.5f);
					}
				break;
			case ECmdFullScreen:
				SetFullScreen(arg);
				break;
			case ECmdQuit:
				iQuitting = ETrue;
				CActiveScheduler::Stop();
				return;
			default:
				break;
			}
		}
	}

// ---- Building levels -------------------------------------------------------

void CInlayAppUi::BuildCampaignL(TInt aPanel)
	{
	const TPanelDef& def = PANELS[aPanel];
	TLevel& l = *iLevel;
	l.Reset();
	l.iMode = EModeCommission;
	l.iIndex = aPanel;
	l.iRoom = def.iWall;
	l.iLattice = def.iLattice;
	l.iSectors = def.iSectors;
	l.iCount = Min(def.iCount, KMaxPanelCells);
	Mem::Copy(l.iCells, def.iCells, l.iCount * 3 * TInt(sizeof(TInt16)));
	l.iThenCount = Min(def.iThenCount, KMaxPanelCells);
	Mem::Copy(l.iThen, def.iThen, l.iThenCount * 3 * TInt(sizeof(TInt16)));
	l.iInterval = Max(KBalance[aPanel].iInterval, 3.6f - 0.35f * aPanel);	// nobody is hurried on their first morning
	l.iMercy = KBalance[aPanel].iMercy;
	l.iSwirl = KBalance[aPanel].iSwirl;
	for (TInt i = 0; i < KShapeCount; i++)
		{
		// bigger and stranger stones arrive as the walls go by
		static const TReal32 KEarly[KShapeCount] = { 1.0f, 1.5f, 1.4f, 1.0f, 0.5f, 0.2f, 0.f, 0.9f, 0.f };
		static const TReal32 KLate[KShapeCount] = { 0.7f, 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 0.9f, 0.7f, 0.8f };
		const TReal32 k = Min(1.f, aPanel / 14.f);
		l.iWeights[i] = KEarly[i] + (KLate[i] - KEarly[i]) * k;
		}
	l.iWarden = def.iWarden;
	l.iRelics = def.iRelics;
	l.iTension = 0.42f + 0.014f * aPanel;
	l.iKind = -1;
	l.iIsWell = def.iKind == 1;
	if (l.iIsWell)
		{
		l.iWellLanes = 12 + 2 * def.iWall;
		l.iWellGoal = 8 + 2 * def.iWall;
		l.iWellShape = def.iWall * 2 + (def.iWall == 3);
		}
	l.iScares = def.iWall == 3 || (iEnv->iSession.iDifficulty == EMaster && aPanel >= 7);
	l.iName.Copy(Text(def.iName));
	l.iDreadFloor = DreadFloor();
	iBefore.Copy(Text(def.iBefore));
	iEnv->iLineKey.Format(_L("b%02d"), aPanel);
	iEnv->iEchoKey.Zero();
	iPostscript.Zero();
	if (aPanel == 0)
		{
		iPostscript.Copy(_L("Pick a stone from the belt and set it in the frame. Turn it with the right button. Do not let the belt fill."));
		}
	}
void CInlayAppUi::BuildWellL()
	{
	TLevel& l = *iLevel;
	l.Reset();
	l.iMode = EModeWell;
	l.iIsWell = ETrue;
	l.iWellLanes = 14;
	l.iWellGoal = KMaxTInt;
	l.iScares = iEnv->iSession.iDifficulty == EMaster;
	l.iDreadFloor = DreadFloor();
	l.iName.Copy(_L("The Well"));
	iBefore.Copy(_L("There is no bottom that we know of. Drop the stones down the lanes, close the rings, and keep what lives there off the rim. You may stop when you have run out of wicks."));
	iPostscript.Copy(_L("Three wicks caught on the way will light the procession."));
	iEnv->iLineKey.Copy(_L("x00"));
	iEnv->iEchoKey.Zero();
	}
void CInlayAppUi::BuildGalleryL(TInt aDepth)
	{
	TLevel& l = *iLevel;
	const TSession& s = iEnv->iSession;
	l.Reset();
	l.iMode = s.iMode;
	l.iIndex = aDepth;
	l.iRoom = ERoomGallery;
	l.iKind = -1;
	l.iScares = aDepth >= 9 || (s.iDifficulty == EMaster && aDepth >= 4);
	l.iDreadFloor = DreadFloor();
	const TInt open = iEnv->RandInt(NG_OPEN);
	iBefore.Copy(Text(G_OPEN[open]));
	iEnv->iLineKey.Format(_L("o%02d"), open);
	iEnv->iEchoKey.Zero();
	iPostscript.Zero();
	const TInt adj = iEnv->RandInt(NG_ADJ);
	const TInt noun = iEnv->RandInt(NG_NOUN);
	const TPtrC adjective(Text(G_ADJ[adj]));
	const TPtrC thing(Text(G_NOUN[noun]));
	l.iName.Format(_L("The %S %S"), &adjective, &thing);
	if (aDepth % 4 == 3)
		{
		l.iIsWell = ETrue;
		l.iWellLanes = Min(22, 11 + (aDepth * 5) % 7 + aDepth / 6);
		l.iWellGoal = Min(15, 7 + aDepth / 3);
		l.iWellShape = (aDepth / 4 * 2 + TInt(s.iSeed % 9)) % 9;
		iBefore.Copy(_L("The floor has given way here. It goes a good distance down. Please see to it on your way past."));
		iEnv->iLineKey.Copy(_L("x01"));
		return;
		}
	TDesign d;
	l.iCount = arch_design(iEnv->iStore->Architect(), s.iSeed, aDepth, -1, &d, l.iCells, KMaxPanelCells);
	l.iLattice = d.iLattice;
	l.iSectors = d.iSectors;
	l.iInterval = d.iInterval;
	l.iMercy = d.iMercy;
	l.iSwirl = d.iSwirl;
	Mem::Copy(l.iWeights, d.iWeights, sizeof(l.iWeights));
	l.iWarden = d.iWarden;
	l.iRelics = 1 + iEnv->RandInt(3);
	l.iTension = d.iTension;
	l.iPredTime = d.iPredTime;
	l.iKind = d.iKind;
	if (d.iGrows)
		{
		// hold some of the panel back, so that it is not finished when it looks finished
		const TInt keep = l.iCount * 4 / 5;
		l.iThenCount = l.iCount - keep;
		Mem::Copy(l.iThen, l.iCells + keep * 3, l.iThenCount * 3 * TInt(sizeof(TInt16)));
		l.iCount = keep;
		}
	// what the Architect has noticed about you
	const ShapeDef* shape = lat_shape(d.iLattice, Clamp(TInt(d.iRemarkArg), 0, KShapeCount - 1));
	const TPtrC stone(Text(shape->name));
	switch (d.iRemark)
		{
		case 1:
			iPostscript.Format(_L("We have noticed that you turn the %S over and over before you set it. We have sent you more of them."), &stone);
			break;
		case 2:
			iPostscript.Format(_L("You no longer look at the %S before you set it. That is how it began with her."), &stone);
			break;
		case 3:
			iPostscript.Format(_L("%d in every hundred, on the beat. You did not use to tap your foot."), d.iRemarkArg);
			break;
		case 4:
			iPostscript.Copy(_L("The chute tells us you throw a good deal away. It keeps all of it."));
			break;
		case 5:
			iPostscript.Copy(_L("You reach for the hammer when you could wait. We can hear it from here."));
			break;
		case 6:
			iPostscript.Copy(_L("You let the belt fill almost to the end. We think you like it there."));
			break;
		case 7:
			iPostscript.Copy(_L("You keep the belt very tidy. Who are you expecting?"));
			break;
		case 8:
			iPostscript.Format(_L("This one should take you %d minutes and %d seconds. We have already watched you do it."), d.iRemarkArg / 60, d.iRemarkArg % 60);
			break;
		case 9:
			iPostscript.Copy(_L("We chose this because of how you were with the last one like it. You were smiling."));
			break;
		default:
			break;
		}
	if (iPostscript.Length() > 0)
		{
		iEnv->iEchoKey.Format(_L("r%02d"), d.iRemark);
		}
	if (iAnswer >= 0 && (aDepth & 1))
		{
		iEnv->iEchoKey.Copy(_L("r10"));
		const TPtrC seen(Text(G_SEEN[iAnswer]));
		iPostscript.Format(_L("You said it was %S. It has been hung as that, facing your chair."), &seen);
		}
	}
void CInlayAppUi::ShowLetterL()
	{
	SetControl(NULL);
	iControl = CInlayLetter::NewL(*iEnv, CInlayLetter::EBefore, *iLevel, iBefore, iPostscript, NULL);
	}
void CInlayAppUi::StartLevelL()
	{
	SetControl(NULL);
	if (iLevel->iIsWell)
		{
		iWell = CInlayWell::NewL(*iEnv, *iLevel);
		iControl = iWell;
		iEnv->iAudio->PlayCueL(ECueWell, 1.2f);
		}
	else
		{
		iBoard = CInlayBoard::NewL(*iEnv, *iLevel);
		iControl = iBoard;
		const TCue cue = iLevel->iWarden ? ECueWarden : iLevel->iMode == EModeCommission ? TCue(ECueGreen + iLevel->iRoom) : ECueGallery;
		iEnv->iAudio->PlayCueL(cue, 2.f);
		}
	}
void CInlayAppUi::AfterLevelL(TBool aWon)
	{
	TSession& s = iEnv->iSession;
	TProgress& p = iEnv->iStore->Progress();
	s.iScore += iResult.iScore;
	TBuf<600> body;
	if (s.iMode == EModeCommission)
		{
		if (aWon)
			{
			p.iBest[s.iIndex] = Max(p.iBest[s.iIndex], iResult.iScore);
			p.iReached = Max(p.iReached, s.iIndex + 1);
			TRAP_IGNORE(iEnv->iStore->SaveL());
			if (iResult.iEnding)
				{
				p.iEndings |= 1 << iResult.iEnding;
				SetControl(NULL);
				iControl = CInlayEnding::NewL(*iEnv, iResult.iEnding);
				iEnv->iAudio->PlayCueL(ECueLikeness, 3.f);
				return;
				}
			body.Copy(Text(PANELS[s.iIndex].iAfter));
			iEnv->iLineKey.Format(_L("a%02d"), s.iIndex);
			SetControl(NULL);
			iControl = CInlayLetter::NewL(*iEnv, CInlayLetter::EAfter, *iLevel, body, KNullDesC, &iResult);
			}
		else
			{
			SetControl(NULL);
			iEnv->iLineKey.Copy(_L("x02"));
			iControl = CInlayLetter::NewL(*iEnv, CInlayLetter::ELost, *iLevel, _L("It has got dark, and the panel is not finished. Nobody is angry. Go up to bed. It will be here in the morning, and so will you."), KNullDesC, &iResult);
			}
		return;
		}
	if (s.iMode == EModeWell)
		{
		p.iWellBest = Max(p.iWellBest, iResult.iVeins);
		}
	else
		{
		const TInt rooms = s.iIndex + (aWon ? 1 : 0);
		p.iGalleryBest = Max(p.iGalleryBest, rooms);
		p.iGalleryScore = Max(p.iGalleryScore, s.iScore);
		}
	TRAP_IGNORE(iEnv->iStore->SaveL());
	SetControl(NULL);
	if (aWon)
		{
		const TInt close = iEnv->RandInt(NG_CLOSE);
		body.Copy(Text(G_CLOSE[close]));
		iEnv->iLineKey.Format(_L("c%02d"), close);
		iControl = CInlayLetter::NewL(*iEnv, CInlayLetter::EAfter, *iLevel, body, KNullDesC, &iResult);
		}
	else
		{
		iEnv->iLineKey.Copy(s.iMode == EModeWell ? _L("x04") : _L("x05"));
		if (s.iMode == EModeWell)
			{
			body.Format(_L("You closed %d rings before the last wick went. We have marked how far down that is. The mark is above where we thought it would be, and it is moving."), iResult.iVeins);
			}
		else
			{
			body.Format(_L("You were found in room %d, with your score, which was %d, written on the back of your hand. We have put you back at the beginning. You will not mind. You did not the last time."), s.iIndex + 1, s.iScore);
			}
		iControl = CInlayLetter::NewL(*iEnv, CInlayLetter::ELost, *iLevel, body, KNullDesC, &iResult);
		}
	}

// ---- Frames ----------------------------------------------------------------

TInt CInlayAppUi::FrameCallBack(TAny* aSelf)
	{
	CInlayAppUi* self = static_cast<CInlayAppUi*>(aSelf);
	self->iWs->EventReady();
	const TUint64 now = User::FastCounter();
	const TReal32 delta = Clamp(TReal32(now - self->iLast) * 1e-6f, 0.0005f, 0.05f);
	self->iLast = now;
	TRAPD(err, self->FrameL(delta));
	if (err != KErrNone)
		{
		CActiveScheduler::Current()->Error(err);
		}
	return ETrue;
	}
void CInlayAppUi::FrameL(TReal32 aDelta)
	{
	CInlayGc& gc = *iEnv->iGc;
	iEnv->iTime += aDelta;
	iEnv->iAudio->Pump(aDelta);
	iPrevious->TickL(aDelta, iControl);
	if (!iPrevious->Active())
		{
		iControl->TickL(aDelta);
		}
	DispatchL();
	if (iQuitting)
		{
		return;
		}
	if (iTest.iOn && iTest.iWhat >= 10 && (++iBlind % 90) != 0)
		{
		return;			// a soak run only looks up from the desk now and then
		}
	gc.BeginFrame(iEnv->iTime);
	iControl->DrawL(gc);
	if (iControl->ShowsCursor())
		{
		// tweezers; under enough strain, the shadow is a little late
		const TReal32 lag = iEnv->iSession.iDread / 100.f;
		const TReal32 x = TReal32(iEnv->iPointer.iX);
		const TReal32 y = TReal32(iEnv->iPointer.iY);
		iCursorTurn += (sinf(iEnv->iTime * 0.7f) * lag * 0.5f - iCursorTurn) * aDelta * 2.f;
		gc.DrawSprite(ESpriteCursor, x + 40.f, y + 46.f, 76.f, iCursorTurn, TRgba(0, 0, 0, 90));
		gc.DrawSprite(ESpriteCursor, x + 34.f, y + 34.f, 76.f, 0.f, TRgba());
		gc.DrawGlow(x, y, 15.f, TRgba(255, 240, 190, 150));
		}
	iPrevious->Draw(gc);
	TPostParams post;
	Mem::FillZ(&post, sizeof(post));
	post.iGamma = iEnv->iStore->Settings().iGamma;
	post.iBloom = 0.35f;
	post.iAberration = 0.1f;
	iControl->GetPost(post);
	iPrevious->Shape(post);
	if (iEnv->iStore->Settings().iCalmLight)
		{
		post.iAberration = Min(post.iAberration, 0.4f);
		post.iShake *= 0.35f;
		}
	gc.EndFrame(post);
	SDL_GL_SwapWindow(static_cast<SDL_Window*>(iWindow));
	DispatchL();
	}

// ---- Test harness ----------------------------------------------------------

void CInlayAppUi::SaveShotL(TInt aIndex)
	{
	TInt w = 0;
	TInt h = 0;
	TUint8* px = static_cast<TUint8*>(User::AllocL(1600 * 900 * 3 * 2));
	iEnv->iGc->ReadPixels(px, w, h);
	TBuf<260> name;
	name.Format(_L("%S_%03d.ppm"), &iTest.iOut, aIndex);
	name.Append(0);
	SDL_RWops* file = SDL_RWFromFile((const char*)name.Ptr(), "wb");
	if (file)
		{
		TBuf<32> head;
		head.Format(_L("P6\n%d %d\n255\n"), w, h);
		SDL_RWwrite(file, head.Ptr(), 1, head.Length());
		for (TInt y = h - 1; y >= 0; y--)
			{
			SDL_RWwrite(file, px + y * w * 3, 1, w * 3);
			}
		SDL_RWclose(file);
		}
	User::Free(px);
	}
void CInlayAppUi::RunTestL()
	{
	iEnv->iStore->Settings().iScares = iTest.iWhat == 9;
	iEnv->iStore->Progress().iReached = 13;
	iEnv->iPointer = TPoint(700, 330);
	switch (iTest.iWhat)
		{
		case 1:
			HandleCommandL(ECmdSelectPanel, iTest.iArg);
			DispatchL();
			HandleCommandL(ECmdBegin, 0);
			break;
		case 2:
			NewSession(EModeGallery);
			iEnv->iSession.iIndex = iTest.iArg;
			BuildGalleryL(iTest.iArg);
			ShowLetterL();
			HandleCommandL(ECmdBegin, 0);
			break;
		case 3:
			HandleCommandL(ECmdWell, 0);
			DispatchL();
			iEnv->iSession.iTokens = iTest.iArg;
			HandleCommandL(ECmdBegin, 0);
			break;
		case 4:
			HandleCommandL(ECmdSelectPanel, iTest.iArg);
			break;
		case 5:
			HandleCommandL(ECmdLedger, 0);
			break;
		case 6:
			NewSession(EModeGallery);
			BuildGalleryL(iTest.iArg);
			SetControl(NULL);
			iControl = CInlayQuestion::NewL(*iEnv, *iLevel);
			break;
		case 7:
			SetControl(NULL);
			iControl = CInlayEnding::NewL(*iEnv, iTest.iArg);
			break;
		case 8:
			HandleCommandL(ECmdOptions, 0);
			break;
		case 9:
			HandleCommandL(ECmdSelectPanel, 21);
			DispatchL();
			HandleCommandL(ECmdBegin, 0);
			break;
		case 10:
			iEnv->iStore->Settings().iDifficulty = iTest.iArg / 100;
			iEnv->iStore->Settings().iScares = ETrue;
			HandleCommandL(ECmdSelectPanel, iTest.iArg % 100);
			break;
		case 12:
			iEnv->iStore->Settings().iDifficulty = EJourneyman;
			HandleCommandL(ECmdSelectPanel, KStartWicks * 9);
			break;
		case 11:
			iEnv->iStore->Settings().iDifficulty = iTest.iArg / 100;
			iEnv->iStore->Settings().iScares = ETrue;
			HandleCommandL(ECmdGallery, 0);
			break;
		default:
			break;
		}
	DispatchL();
	TReal32 pressIn = 1.f;
	const TReal32 dt = 1.f / 30.f;
	TReal32 nextShot = iTest.iEvery;
	TReal32 botIn = 1.f;
	TInt shot = 0;
	TInt levels = 0;
	TBool scared = EFalse;
	for (TReal32 t = 0; t < iTest.iSeconds && !iQuitting; t += dt)
		{
		SDL_Event ev;
		while (SDL_PollEvent(&ev))
			{
			}
		botIn -= dt;
		if (iBoard && botIn <= 0)
			{
			iBoard->BotStepL(iTest.iWhat != 12);
			botIn = iEnv->Rand(0.7f, 1.5f);
			}
		if (iWell)
			{
			iWell->BotStepL(dt);
			}
		if (iTest.iWhat == 9 && !scared && t > iTest.iSeconds - 3.f)
			{
			iPrevious->SummonL();
			scared = ETrue;
			}
		pressIn -= dt;
		if (iTest.iWhat >= 10 && !iBoard && !iWell && pressIn < 0)
			{
			// turn the page
			pressIn = 1.f;
			TKeyEvent key;
			key.iCode = '1';
			iControl->OfferKeyEventL(key, EEventKeyDown);
			key.iCode = EStdKeyEnter;
			if (iControl->OfferKeyEventL(key, EEventKeyDown) == EKeyWasNotConsumed)
				{
				if (iLevel->iMode == EModeCommission || iResult.iEnding)
					{
					SDL_Log("test: came to rest on the title");
					break;
					}
				HandleCommandL(iResult.iWon ? ECmdAnswered : ECmdTitle, 2);
				if (!iResult.iWon)
					{
					SDL_Log("test: the run is over at room %d", iLevel->iIndex + 1);
					break;
					}
				}
			}
		const TBool wasLevel = iBoard || iWell;
		FrameL(dt);
		if (wasLevel && !iBoard && !iWell)
			{
			levels++;
			SDL_Log("test: level %d kind=%d lat=%d warden=%d cells=%d over at %.0fs ending=%d dread=%.0f won=%d score=%d wicks=%d peak=%.2f placed=%d secs=%.0f inTime=%d veins=%d", iLevel->iIndex, iLevel->iIsWell ? 99 : iLevel->iKind, iLevel->iLattice, iLevel->iWarden, iLevel->iCount + iLevel->iThenCount, t, iResult.iEnding, iEnv->iSession.iDread, iResult.iWon, iResult.iScore, iResult.iWicks, iResult.iPeak, iResult.iPlaced, iResult.iSeconds, iResult.iOnBeat, iResult.iVeins);
			}
		if (t >= nextShot)
			{
			SaveShotL(shot++);
			nextShot += iTest.iEvery;
			}
		}
	SDL_Log("test: done, %d levels finished", levels);
	}

// ---- E32Main ---------------------------------------------------------------

LOCAL_C void RunL(const TTestRun& aTest)
	{
	CInlayAppUi* ui = CInlayAppUi::NewL(aTest);
	CleanupStack::PushL(ui);
	if (aTest.iOn)
		{
		ui->RunTestL();
		}
	else
		{
		CActiveScheduler::Start();
		}
	CleanupStack::PopAndDestroy(ui);
	}
GLDEF_C TInt E32Main(TInt aCount, char** aArgs)
	{
	CTrapCleanup* cleanup = CTrapCleanup::New();
	TTestRun test;
	test.iOn = EFalse;
	if (aCount >= 7 && Text(aArgs[1]) == _L("--test"))
		{
		test.iOn = ETrue;
		test.iWhat = SDL_atoi(aArgs[2]);
		test.iArg = SDL_atoi(aArgs[3]);
		test.iSeconds = TReal32(SDL_atof(aArgs[4]));
		test.iEvery = TReal32(SDL_atof(aArgs[5]));
		test.iOut.Copy(Text(aArgs[6]));
		}
	TInt err = KErrNone;
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS) != 0 && SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
		{
		err = KErrNotSupported;
		}
	else
		{
		CInlayScheduler* scheduler = new (ELeave) CInlayScheduler;
		CActiveScheduler::Install(scheduler);
		TRAP(err, RunL(test));
		delete scheduler;
		}
	if (err != KErrNone)
		{
		TBuf<200> text;
		text.Format(_L("MYSTIC INLAY could not start (error %d).\nIt needs OpenGL 2.1 and the data folder beside the program."), err);
		text.Append(0);
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MYSTIC INLAY", (const char*)text.Ptr(), NULL);
		}
	delete cleanup;
	SDL_Quit();
	return err;
	}
int main(int aCount, char** aArgs)
	{ return E32Main(aCount, aArgs); }

// End of File
