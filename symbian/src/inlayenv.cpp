// INLAYENV.CPP
//
// See INLAYENV.H
//

#include "inlayenv.h"
#include "scoredata.h"
#include <SDL.h>
#include <math.h>

const TInt KRate = 48000;

// ---- CInlayAudio -----------------------------------------------------------

CInlayAudio* CInlayAudio::NewL(const TDesC& aDataPath)
	{
	CInlayAudio* self = new (ELeave) CInlayAudio;
	CleanupStack::PushL(self);
	self->ConstructL(aDataPath);
	CleanupStack::Pop(self);
	return self;
	}
CInlayAudio::CInlayAudio() : iCue(ECueCount), iVoice(ETrue)
	{
	}
HBufC* CInlayAudio::LoadL(const TDesC& aFile)
	{
	TBuf<320> name;
	name.Copy(iPath);
	name.Append(aFile);
	name.Append(0);
	SDL_RWops* file = SDL_RWFromFile((const char*)name.Ptr(), "rb");
	if (!file)
		{
		SDL_Log("cannot open %s", (const char*)name.Ptr());
		User::Leave(KErrNotFound);
		}
	const TInt size = TInt(SDL_RWsize(file));
	HBufC* buf = HBufC::NewL(size);
	TPtr des = buf->Des();
	SDL_RWread(file, des.WPtr(), 1, size);
	des.SetLength(size);
	SDL_RWclose(file);
	return buf;
	}
void CInlayAudio::ConstructL(const TDesC& aDataPath)
	{
	iPath.Copy(aDataPath);
	iPath.Append(_L("music/"));
	iMixer = static_cast<Mixer*>(User::LeaveIfNull(mx_open(KRate)));
	iScratch = static_cast<TReal32*>(User::AllocL(sizeof(TReal32) * 2 * 4096));
	for (TInt i = 0; i < ESfxCount; i++)
		{
		TBuf<32> name;
		name.Format(_L("sfx_%02d.ogg"), i);
		HBufC* data = NULL;
		TRAPD(err, data = LoadL(name));
		if (err == KErrNone)
			{
			mx_sfx_load(iMixer, i, data->Ptr(), data->Length());
			delete data;
			}
		}
	SDL_AudioSpec want;
	SDL_AudioSpec have;
	Mem::FillZ(&want, sizeof(want));
	want.freq = KRate;
	want.format = AUDIO_F32SYS;
	want.channels = 2;
	want.samples = 512;
	want.callback = &CInlayAudio::Callback;
	want.userdata = this;
	iDevice = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (iDevice)
		{
		SDL_PauseAudioDevice(iDevice, 0);
		}
	else
		{
		SDL_Log("no sound device: %s", SDL_GetError());
		}
	}
CInlayAudio::~CInlayAudio()
	{
	if (iDevice)
		{
		SDL_CloseAudioDevice(iDevice);
		}
	mx_close(iMixer);
	User::Free(iScratch);
	delete iSaid;
	for (TInt b = 0; b < 2; b++)
		{
		for (TInt i = 0; i < 4; i++)
			{
			delete iStem[b][i];
			}
		}
	}
void CInlayAudio::Callback(void* aSelf, unsigned char* aStream, int aBytes)
	{
	CInlayAudio* self = static_cast<CInlayAudio*>(aSelf);
	mx_render(self->iMixer, reinterpret_cast<TReal32*>(aStream), aBytes / TInt(sizeof(TReal32) * 2));
	}
void CInlayAudio::Pump(TReal32 aSeconds)
	{
	if (!iDevice)
		{
		mx_render(iMixer, iScratch, Clamp(TInt(aSeconds * KRate), 1, 4096));
		}
	}
void CInlayAudio::PlayCueL(TCue aCue, TReal32 aFade)
	{
	if (aCue == iCue)
		{
		return;
		}
	const TInt bank = !iBank;
	const unsigned char* data[4];
	TInt len[4];
	HBufC* fresh[4] = { NULL, NULL, NULL, NULL };
	for (TInt i = 0; i < 4; i++)
		{
		TBuf<32> name;
		name.Format(_L("cue_%d_%d.ogg"), TInt(aCue), i);
		TRAP_IGNORE(fresh[i] = LoadL(name));
		data[i] = fresh[i] ? fresh[i]->Ptr() : NULL;
		len[i] = fresh[i] ? fresh[i]->Length() : 0;
		}
	if (iDevice)
		{
		SDL_LockAudioDevice(iDevice);
		}
	mx_cue(iMixer, data, len, KCueBpm[aCue], aFade);
	if (iDevice)
		{
		SDL_UnlockAudioDevice(iDevice);
		}
	// the bank just replaced belonged to the deck mx_cue has closed
	for (TInt i = 0; i < 4; i++)
		{
		delete iStem[bank][i];
		iStem[bank][i] = fresh[i];
		}
	iBank = bank;
	iCue = aCue;
	}
void CInlayAudio::SetLevels(TReal32 aBed, TReal32 aPulse, TReal32 aGlass, TReal32 aDread)
	{
	const TReal32 levels[4] = { aBed, aPulse, aGlass, aDread };
	mx_levels(iMixer, levels);
	}
void CInlayAudio::SetTape(TReal32 aRate, TReal32 aWow, TReal32 aOpen)
	{ mx_tape(iMixer, aRate, aWow, aOpen); }
void CInlayAudio::SetVolumes(TReal32 aMusic, TReal32 aSfx)
	{ mx_master(iMixer, aMusic * aMusic, aSfx * aSfx); }
void CInlayAudio::Play(TSfx aSfx, TReal32 aGain, TReal32 aPan, TReal32 aSemitones, TReal32 aSend)
	{
	if (iDevice)
		{
		SDL_LockAudioDevice(iDevice);
		}
	mx_sfx(iMixer, aSfx, aGain, aPan, aSemitones, aSend);
	if (iDevice)
		{
		SDL_UnlockAudioDevice(iDevice);
		}
	}
TReal32 CInlayAudio::Say(const TDesC& aKey, TReal32 aGain, TReal32 aSend)
	{
	if (!iVoice || aKey.Length() == 0)
		{
		return 0.f;
		}
	TBuf<32> name;
	name.Format(_L("../voice/%S.ogg"), &aKey);
	HBufC* fresh = NULL;
	TRAPD(err, fresh = LoadL(name));
	if (err != KErrNone)
		{
		return 0.f;
		}
	if (iDevice)
		{
		SDL_LockAudioDevice(iDevice);
		}
	const TReal32 length = mx_say(iMixer, fresh->Ptr(), fresh->Length(), aGain, aSend);
	if (iDevice)
		{
		SDL_UnlockAudioDevice(iDevice);
		}
	delete iSaid;
	iSaid = fresh;
	return length;
	}
void CInlayAudio::Hush()
	{ mx_hush(iMixer); }
TBool CInlayAudio::Speaking() const
	{ return mx_speaking(iMixer); }
TReal32 CInlayAudio::Beat() const
	{ return TReal32(mx_beat(iMixer)); }
TReal32 CInlayAudio::BeatError() const
	{
	if (iCue >= ECueCount)
		{
		return 1.f;
		}
	const TReal32 b = Beat();
	return (b - floorf(b + 0.5f)) * 60.f / KCueBpm[iCue];
	}
TReal32 CInlayAudio::Pulse() const
	{
	const TReal32 b = Beat();
	const TReal32 f = b - floorf(b);
	return (1.f - f) * (1.f - f) * (1.f - f);
	}
TInt CInlayAudio::BeatsPerBar() const
	{ return iCue < ECueCount ? KCueMeter[iCue] : 4; }
void CInlayAudio::PlayTuned(TInt aStep, TReal32 aGain, TReal32 aPan)
	{
	TInt semitones = 0;
	if (iCue < ECueCount)
		{
		const TInt bar = TInt(Beat() / KCueMeter[iCue]) % KCueBars[iCue];
		const TInt chord = KCueChords[iCue][bar];		// packed: root, then three intervals above it
		const TInt tones[4] = { chord & 15, (chord & 15) + ((chord >> 4) & 15), (chord & 15) + ((chord >> 8) & 15), (chord & 15) + ((chord >> 12) & 15) };
		const TInt step = Clamp(aStep, 0, 11);
		semitones = tones[step % 4] + 12 * (step / 4) - 12;
		}
	Play(ESfxPluck, aGain, aPan, TReal32(semitones), 0.35f);
	}

// ---- CInlayStore -----------------------------------------------------------

CInlayStore* CInlayStore::NewL()
	{
	CInlayStore* self = new (ELeave) CInlayStore;
	CleanupStack::PushL(self);
	self->ConstructL();
	CleanupStack::Pop(self);
	return self;
	}
CInlayStore::CInlayStore()
	{
	}
CInlayStore::~CInlayStore()
	{ User::Free(iArchitect); }
void CInlayStore::Defaults()
	{
	iSettings.iMusic = 0.85f;
	iSettings.iSfx = 0.85f;
	iSettings.iGamma = 1.0f;
	iSettings.iScares = ETrue;
	iSettings.iVoice = ETrue;
	iSettings.iCalmLight = EFalse;
	iSettings.iFullScreen = EFalse;
	iSettings.iDifficulty = EJourneyman;
	Mem::FillZ(&iProgress, sizeof(iProgress));
	}
void CInlayStore::ConstructL()
	{
	Defaults();
	const TInt archSize = arch_size();
	iArchitect = User::AllocL(archSize);
	Mem::FillZ(iArchitect, archSize);
	char* path = SDL_GetPrefPath("Marl Street", "Mystic Inlay");
	iFile.Copy(path ? TPtrC((const TText8*)path) : TPtrC(_L("./")));
	SDL_free(path);
	iFile.Append(_L("ledger.dat"));
	iFile.Append(0);
	SDL_RWops* file = SDL_RWFromFile((const char*)iFile.Ptr(), "rb");
	if (file)
		{
		TInt magic = 0;
		TSettings settings;
		TProgress progress;
		TBool ok = SDL_RWread(file, &magic, sizeof(magic), 1) == 1 && magic == EMagic;
		ok = ok && SDL_RWread(file, &settings, sizeof(settings), 1) == 1 && SDL_RWread(file, &progress, sizeof(progress), 1) == 1;
		if (ok)
			{
			iSettings = settings;
			iProgress = progress;
			if (SDL_RWread(file, iArchitect, archSize, 1) != 1)
				{
				Mem::FillZ(iArchitect, archSize);
				}
			}
		SDL_RWclose(file);
		}
	arch_init(iArchitect);
	iProgress.iLaunches++;
	}
void CInlayStore::SaveL()
	{
	SDL_RWops* file = SDL_RWFromFile((const char*)iFile.Ptr(), "wb");
	User::LeaveIfNull(file);
	const TInt magic = EMagic;
	SDL_RWwrite(file, &magic, sizeof(magic), 1);
	SDL_RWwrite(file, &iSettings, sizeof(iSettings), 1);
	SDL_RWwrite(file, &iProgress, sizeof(iProgress), 1);
	SDL_RWwrite(file, iArchitect, arch_size(), 1);
	SDL_RWclose(file);
	}
void CInlayStore::ForgetL()
	{
	Mem::FillZ(&iProgress, sizeof(iProgress));
	Mem::FillZ(iArchitect, arch_size());
	arch_init(iArchitect);
	SaveL();
	}

// ---- CInlayControl ---------------------------------------------------------

CInlayControl::CInlayControl(CInlayEnv& aEnv) : iEnv(aEnv)
	{
	}
void CInlayControl::HandlePointerEventL(const TPointerEvent& aEvent)
	{
	if (aEvent.iType == TPointerEvent::EButton1Down)
		{
		iClick = ETrue;
		}
	}
TKeyResponse CInlayControl::OfferKeyEventL(const TKeyEvent& /*aKey*/, TEventCode /*aType*/)
	{ return EKeyWasNotConsumed; }
void CInlayControl::GetPost(TPostParams& /*aPost*/) const
	{
	}
TReal32 CInlayControl::Absorption() const
	{ return 0.f; }
TBool CInlayControl::ScaresAllowed() const
	{ return EFalse; }
void CInlayControl::AfterScareL()
	{
	}
TBool CInlayControl::ShowsCursor() const
	{ return ETrue; }

// Immediate-mode button: draws itself and reports a click in the same call.
TBool CInlayControl::Button(CInlayGc& aGc, const TRect& aRect, const TDesC& aText, TReal32 aSize, TBool aEnabled)
	{
	const TBool over = aEnabled && aRect.Contains(iEnv.iPointer);
	const TReal32 x = TReal32(aRect.iTl.iX);
	const TReal32 y = TReal32(aRect.iTl.iY);
	const TReal32 w = TReal32(aRect.Width());
	const TReal32 h = TReal32(aRect.Height());
	const TRgba lit = over ? TRgba(74, 58, 30) : TRgba(38, 30, 20);
	const TRgba dark(20, 15, 10);
	const TReal32 body[8] = { x, y, x + w, y, x + w, y + h, x, y + h };
	const TRgba shades[4] = { lit, lit, dark, dark };
	aGc.DrawRect(x - 3, y - 3, w + 6, h + 6, over ? TRgba(196, 150, 70) : TRgba(104, 78, 36));
	aGc.DrawQuad(body, shades, EFalse);
	aGc.DrawRect(x, y, w, 1.5f, TRgba(255, 230, 170, over ? 90 : 40));
	aGc.DrawText(EFontHud, x + w * 0.5f, y + h * 0.5f + aSize * 0.34f, aSize, aText, !aEnabled ? TRgba(110, 100, 84) : (over ? TRgba(255, 240, 204) : KRgbBone), EAlignCentre);
	if (over && iClick)
		{
		iClick = EFalse;
		iEnv.iAudio->Play(ESfxClick, 0.7f);
		return ETrue;
		}
	return EFalse;
	}
void CInlayControl::DrawPaper(CInlayGc& aGc, const TRect& aRect, TReal32 aAngle)
	{
	const TPoint c = aRect.Center();
	const TReal32 hw = aRect.Width() * 0.5f;
	const TReal32 hh = aRect.Height() * 0.5f;
	const TReal32 ca = cosf(aAngle);
	const TReal32 sa = sinf(aAngle);
	for (TInt pass = 0; pass < 2; pass++)
		{
		const TReal32 o = pass ? 0.f : 14.f;
		TReal32 q[8];
		const TReal32 px[4] = { -hw, hw, hw, -hw };
		const TReal32 py[4] = { -hh, -hh, hh, hh };
		for (TInt i = 0; i < 4; i++)
			{
			q[2 * i] = c.iX + o + px[i] * ca - py[i] * sa;
			q[2 * i + 1] = c.iY + o * 1.3f + px[i] * sa + py[i] * ca;
			}
		if (pass == 0)
			{
			aGc.DrawQuad(q, TRgba(0, 0, 0, 120));
			}
		else
			{
			const TRgba col[4] = { TRgba(219, 209, 180), TRgba(206, 194, 162), TRgba(184, 168, 132), TRgba(204, 190, 156) };
			aGc.DrawQuad(q, col, EFalse);
			aGc.DrawLine(q[0], q[1], q[2], q[3], 1.5f, TRgba(255, 250, 230, 120));
			aGc.DrawLine((q[0] + q[6]) / 2, (q[1] + q[7]) / 2, (q[2] + q[4]) / 2, (q[3] + q[5]) / 2, 1.f, TRgba(120, 104, 74, 50));
			}
		}
	}
void CInlayControl::DrawCandles(CInlayGc& aGc, TReal32 aX, TReal32 aY, TInt aLit, TReal32 aSize)
	{
	for (TInt i = 0; i < Max(KStartWicks, aLit); i++)
		{
		const TReal32 x = aX + i * aSize * 0.52f;
		const TReal32 flicker = 0.85f + 0.15f * sinf(iEnv.iTime * 11.f + i * 2.4f) * sinf(iEnv.iTime * 7.3f + i);
		if (i < aLit)
			{
			aGc.DrawGlow(x, aY - aSize * 0.22f, aSize * 0.75f, TRgba(255, 150, 60, TInt(70 * flicker)));
			}
		aGc.DrawSprite(i < aLit ? ESpriteWickLit : ESpriteWickOut, x, aY, aSize, 0.f, TRgba());
		}
	}

// End of File
