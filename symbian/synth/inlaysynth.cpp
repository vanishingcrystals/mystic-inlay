// INLAYSYNTH.CPP
//
// Offline voices for the soundtrack: drums, bass, acid line and gliding lead.
// Written to the same Symbian conventions as the game: leaves, cleanup stack, no STL, no writable statics.
//
// usage: inlaysynth <voice> <notes.txt> <bpm> <seconds> <out.wav> [patch]
//

#include "e32base.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

const TReal KRate = 48000.0;
const TReal KTwoPi = 6.283185307179586;
const TInt KOversample = 2;

struct TNote
	{
	TReal iBeat;
	TReal iLength;
	TInt iMidi;
	TReal iVelocity;
	};

LOCAL_C inline TReal Frequency(TReal aMidi)
	{ return 440.0 * pow(2.0, (aMidi - 69.0) / 12.0); }

// Band-limited step correction for saws and squares.
LOCAL_C inline TReal PolyBlep(TReal aT, TReal aDt)
	{
	if (aT < aDt)
		{
		aT /= aDt;
		return aT + aT - aT * aT - 1.0;
		}
	if (aT > 1.0 - aDt)
		{
		aT = (aT - 1.0) / aDt;
		return aT * aT + aT + aT + 1.0;
		}
	return 0.0;
	}

class TSaw
	{
public:
	inline TSaw() : iPhase(0) {}
	inline TReal Next(TReal aHz)
		{
		const TReal dt = aHz / KRate;
		iPhase += dt;
		if (iPhase >= 1.0)
			{
			iPhase -= 1.0;
			}
		return 2.0 * iPhase - 1.0 - PolyBlep(iPhase, dt);
		}
	inline TReal NextSquare(TReal aHz, TReal aWidth)
		{
		const TReal dt = aHz / KRate;
		iPhase += dt;
		if (iPhase >= 1.0)
			{
			iPhase -= 1.0;
			}
		TReal other = iPhase + 1.0 - aWidth;
		other -= floor(other);
		return (iPhase < aWidth ? 1.0 : -1.0) + PolyBlep(iPhase, dt) - PolyBlep(other, dt);
		}
public:
	TReal iPhase;
	};

// Four-pole ladder with a tanh in the loop, run at twice the rate.
class TLadder
	{
public:
	inline TLadder() { Mem::FillZ(iS, sizeof(iS)); }
	inline TReal Next(TReal aIn, TReal aHz, TReal aRes)
		{
		const TReal g = 1.0 - exp(-KTwoPi * Min(aHz, 19000.0) / (KRate * KOversample));
		for (TInt i = 0; i < KOversample; i++)
			{
			const TReal u = tanh(aIn - aRes * 4.0 * iS[3]);
			iS[0] += g * (u - iS[0]);
			iS[1] += g * (iS[0] - iS[1]);
			iS[2] += g * (iS[1] - iS[2]);
			iS[3] += g * (iS[2] - iS[3]) + 1e-20;
			}
		return iS[3];
		}
private:
	TReal iS[4];
	};

// Two-pole state-variable filter for drums.
class TSvf
	{
public:
	inline TSvf() : iLow(0), iBand(0) {}
	inline void Next(TReal aIn, TReal aHz, TReal aQ)
		{
		const TReal f = 2.0 * sin(KTwoPi * 0.5 * Min(aHz, KRate / 6.5) / KRate);
		iLow += f * iBand;
		iHigh = aIn - iLow - iBand / aQ;
		iBand += f * iHigh + 1e-20;
		}
public:
	TReal iLow;
	TReal iBand;
	TReal iHigh;
	};

class CInlaySynth : public CBase
	{
public:
	static CInlaySynth* NewLC(const char* aNotes, TReal aBpm, TReal aSeconds);
	~CInlaySynth();
	void DrumsL(TInt aPatch);
	void BassL(TInt aPatch);
	void AcidL();
	void LeadL(TInt aPatch);
	void SaveL(const char* aFile);
private:
	CInlaySynth(TReal aBpm);
	void ConstructL(const char* aNotes, TReal aSeconds);
	inline TInt At(TReal aBeat) const { return TInt(aBeat * 60.0 / iBpm * KRate); }
	inline void Add(TInt aAt, TReal aL, TReal aR)
		{
		if (aAt >= 0 && aAt < iFrames)
			{
			iOut[2 * aAt] += TReal32(aL);
			iOut[2 * aAt + 1] += TReal32(aR);
			}
		}
	inline TReal Noise()
		{
		iSeed = iSeed * 1664525u + 1013904223u;
		return TReal(iSeed) / 2147483648.0 - 1.0;
		}
	void KickL(TInt aAt, TReal aVel, TInt aPatch);
	void SnareL(TInt aAt, TReal aVel, TInt aPatch);
	void ClapL(TInt aAt, TReal aVel);
	void HatL(TInt aAt, TReal aVel, TReal aDecay, TReal aPan);
	void TomL(TInt aAt, TReal aVel);
	void TickL(TInt aAt, TReal aVel);
private:
	RArray<TNote> iNotes;
	TReal iBpm;
	TInt iFrames;
	TReal32* iOut;
	TUint32 iSeed;
	};

CInlaySynth* CInlaySynth::NewLC(const char* aNotes, TReal aBpm, TReal aSeconds)
	{
	CInlaySynth* self = new (ELeave) CInlaySynth(aBpm);
	CleanupStack::PushL(self);
	self->ConstructL(aNotes, aSeconds);
	return self;
	}
CInlaySynth::CInlaySynth(TReal aBpm) : iBpm(aBpm), iSeed(1893)
	{
	}
CInlaySynth::~CInlaySynth()
	{
	iNotes.Close();
	User::Free(iOut);
	}
void CInlaySynth::ConstructL(const char* aNotes, TReal aSeconds)
	{
	iFrames = TInt(aSeconds * KRate);
	iOut = static_cast<TReal32*>(User::AllocL(iFrames * 2 * TInt(sizeof(TReal32))));
	Mem::FillZ(iOut, iFrames * 2 * TInt(sizeof(TReal32)));
	FILE* file = fopen(aNotes, "r");
	User::LeaveIfError(file ? KErrNone : KErrNotFound);
	TNote note;
	while (fscanf(file, "%lf %lf %d %lf", &note.iBeat, &note.iLength, &note.iMidi, &note.iVelocity) == 4)
		{
		iNotes.AppendL(note);
		}
	fclose(file);
	}

// ---- Drums -----------------------------------------------------------------

void CInlaySynth::KickL(TInt aAt, TReal aVel, TInt aPatch)
	{
	static const TReal KFrom[4] = { 118, 150, 172, 96 };
	static const TReal KTo[4] = { 42, 47, 50, 37 };
	static const TReal KDecay[4] = { 0.24, 0.26, 0.21, 0.46 };
	static const TReal KDrive[4] = { 1.2, 1.8, 3.4, 1.4 };
	TReal phase = 0;
	const TInt n = TInt(KDecay[aPatch] * 5.5 * KRate);
	for (TInt i = 0; i < n; i++)
		{
		const TReal t = i / KRate;
		phase += KTwoPi * (KTo[aPatch] + (KFrom[aPatch] - KTo[aPatch]) * exp(-t / 0.028)) / KRate;
		const TReal env = exp(-t / KDecay[aPatch]) * (0.5 - 0.5 * cos(Min(1.0, t / 0.0012) * KTwoPi * 0.5));
		const TReal tail = i > n - 480 ? (n - i) / 480.0 : 1.0;
		const TReal click = 0.25 * Noise() * exp(-t / 0.0016);
		const TReal s = tanh((sin(phase) * env + click * env) * KDrive[aPatch]) / tanh(KDrive[aPatch]) * aVel * tail;
		Add(aAt + i, s * 0.9, s * 0.9);
		}
	}
void CInlaySynth::SnareL(TInt aAt, TReal aVel, TInt aPatch)
	{
	// noise and a body through a small dense reverb, gated: the 1986 sound, with a soft close
	const TInt gate = TInt((aPatch == 3 ? 0.42 : 0.20) * KRate);
	const TInt n = gate + 480;
	TSvf hp;
	TReal comb[4][1200];
	Mem::FillZ(comb, sizeof(comb));
	static const TInt KLen[4] = { 1187, 1033, 887, 769 };
	TReal phase = 0;
	for (TInt i = 0; i < n; i++)
		{
		const TReal t = i / KRate;
		phase += KTwoPi * (182.0 + 60.0 * exp(-t / 0.01)) / KRate;
		hp.Next(Noise(), 1500.0, 0.8);
		const TReal dry = hp.iHigh * 0.55 * exp(-t / 0.075) + 0.6 * sin(phase) * exp(-t / 0.06);
		TReal wet[2] = { 0, 0 };
		for (TInt c = 0; c < 4; c++)
			{
			TReal& cell = comb[c][i % KLen[c]];
			const TReal out = cell;
			cell = dry * 0.5 + out * 0.86;
			wet[c & 1] += out;
			}
		const TReal close = i > gate ? 0.5 + 0.5 * cos(KTwoPi * 0.5 * (i - gate) / 480.0) : 1.0;
		const TReal in = Min(1.0, t / 0.0008);
		Add(aAt + i, tanh((dry + 0.32 * wet[0]) * 1.5) * aVel * 0.55 * close * in, tanh((dry + 0.32 * wet[1]) * 1.5) * aVel * 0.55 * close * in);
		}
	}
void CInlaySynth::ClapL(TInt aAt, TReal aVel)
	{
	for (TInt layer = 0; layer < 3; layer++)
		{
		TSvf bp;
		const TInt shift = TInt(layer * 0.003 * KRate);
		const TReal pan = (layer - 1) * 0.3;
		for (TInt i = 0; i < TInt(0.26 * KRate); i++)
			{
			const TReal t = i / KRate;
			TReal env = 0;
			for (TInt b = 0; b < 4; b++)
				{
				const TReal d = t - b * 0.0105;
				env += d < 0 ? 0.0 : Min(1.0, d / 0.0006) * exp(-d / (b == 3 ? 0.055 : 0.0045));
				}
			bp.Next(Noise(), 1080.0 + 190.0 * layer, 2.4);
			const TReal s = tanh(bp.iBand * env * 1.4) * aVel * 0.30 * Min(1.0, (0.26 - t) / 0.02);
			Add(aAt + shift + i, s * (1.0 - pan), s * (1.0 + pan));
			}
		}
	}
void CInlaySynth::HatL(TInt aAt, TReal aVel, TReal aDecay, TReal aPan)
	{
	static const TReal KMetal[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
	TReal phase[6] = { 0, 0.13, 0.41, 0.27, 0.71, 0.55 };
	TSvf a;
	TSvf b;
	const TInt n = TInt(aDecay * 6.0 * KRate);
	for (TInt i = 0; i < n; i++)
		{
		TReal s = 0;
		for (TInt k = 0; k < 6; k++)
			{
			phase[k] += KMetal[k] * 3.1 / KRate;
			phase[k] -= floor(phase[k]);
			s += phase[k] < 0.5 ? 1.0 : -1.0;
			}
		a.Next(s / 6.0 + 0.25 * Noise(), 7300.0, 1.1);
		b.Next(a.iHigh, 7300.0, 0.9);
		const TReal t = i / KRate;
		const TReal out = b.iHigh * exp(-t / aDecay) * Min(1.0, t / 0.0006) * Min(1.0, (n - i) / 96.0) * aVel * 0.34;
		Add(aAt + i, out * (1.0 - aPan), out * (1.0 + aPan));
		}
	}
void CInlaySynth::TomL(TInt aAt, TReal aVel)
	{
	TReal phase = 0;
	for (TInt i = 0; i < TInt(0.7 * KRate); i++)
		{
		const TReal t = i / KRate;
		phase += KTwoPi * (62.0 + 46.0 * exp(-t / 0.06)) / KRate;
		const TReal s = tanh(1.6 * sin(phase) * exp(-t / 0.16)) * aVel * 0.55 * Min(1.0, t / 0.001) * Min(1.0, (0.7 - t) / 0.05);
		Add(aAt + i, s * 1.15, s * 0.85);
		}
	}
void CInlaySynth::TickL(TInt aAt, TReal aVel)
	{
	// fingernail on plaster
	TSvf bp;
	const TReal pan = 0.45 * Noise();
	const TReal hz = 1500.0 + 420.0 * Noise();
	for (TInt i = 0; i < TInt(0.07 * KRate); i++)
		{
		const TReal t = i / KRate;
		bp.Next(Noise() * exp(-t / 0.0022), hz, 7.0);
		const TReal s = bp.iBand * aVel * 1.0 * Min(1.0, (0.07 - t) / 0.01);
		Add(aAt + i, s * (1.0 - pan), s * (1.0 + pan));
		}
	}
void CInlaySynth::DrumsL(TInt aPatch)
	{
	for (TInt i = 0; i < iNotes.Count(); i++)
		{
		const TNote& n = iNotes[i];
		const TInt at = At(n.iBeat);
		switch (n.iMidi)
			{
			case 36:
				KickL(at, n.iVelocity, aPatch);
				break;
			case 38:
				SnareL(at, n.iVelocity, aPatch);
				break;
			case 39:
				ClapL(at, n.iVelocity);
				break;
			case 42:
				HatL(at, n.iVelocity, 0.016, i & 1 ? 0.15 : -0.15);
				break;
			case 46:
				HatL(at, n.iVelocity, 0.085, 0.1);
				break;
			case 45:
				TomL(at, n.iVelocity);
				break;
			default:
				TickL(at, n.iVelocity);
				break;
			}
		}
	}

// ---- Tuned voices ----------------------------------------------------------

void CInlaySynth::BassL(TInt aPatch)
	{
	// patches: 0 round, 1 plucked, 2 growling, 3 submerged
	static const TReal KCut[4] = { 260, 420, 700, 190 };
	static const TReal KSweep[4] = { 500, 1500, 2600, 260 };
	static const TReal KRes[4] = { 0.15, 0.35, 0.5, 0.1 };
	for (TInt i = 0; i < iNotes.Count(); i++)
		{
		const TNote& n = iNotes[i];
		const TInt at = At(n.iBeat);
		const TInt hold = At(n.iBeat + n.iLength) - at;
		const TInt rel = TInt(0.035 * KRate);
		TSaw a;
		TSaw b;
		TLadder f;
		TReal sub = 0;
		const TReal hz = Frequency(n.iMidi);
		const TReal octave = hz < 48.0 ? 2.0 : 1.0;
		for (TInt k = 0; k < hold + rel; k++)
			{
			const TReal t = k / KRate;
			const TReal amp = (0.5 - 0.5 * cos(Min(1.0, t / 0.004) * KTwoPi * 0.5)) * (k > hold ? 0.5 + 0.5 * cos(KTwoPi * 0.5 * (k - hold) / rel) : 1.0) * (0.55 + 0.45 * exp(-t / 0.25));
			const TReal osc = 0.6 * a.Next(hz * octave * 1.003) + 0.5 * b.NextSquare(hz * octave * 0.997, 0.42);
			const TReal cut = KCut[aPatch] + KSweep[aPatch] * exp(-t / 0.11) * n.iVelocity;
			sub += KTwoPi * hz * octave / KRate;
			const TReal s = (tanh(1.5 * f.Next(osc, cut, KRes[aPatch])) * 0.5 + 0.42 * sin(sub)) * amp * n.iVelocity * 0.62;
			Add(at + k, s, s);
			}
		}
	}
void CInlaySynth::AcidL()
	{
	TSaw osc;
	TLadder f;
	TReal hz = 100;
	TReal env = 0;
	TReal amp = 0;
	TInt next = 0;
	TInt off = 0;
	TReal vel = 0;
	TReal target = 100;
	for (TInt i = 0; i < iFrames; i++)
		{
		while (next < iNotes.Count() && At(iNotes[next].iBeat) <= i)
			{
			const TNote& n = iNotes[next];
			target = Frequency(n.iMidi);
			vel = n.iVelocity;
			env = (next % 5 == 0 || next % 7 == 3) ? 1.6 : 1.0;		// accents
			off = At(n.iBeat + n.iLength);
			next++;
			}
		hz += (target - hz) * 0.0011;
		env *= 0.99984;
		const TReal gate = i < off ? 1.0 : 0.0;
		amp += (gate - amp) * 0.004;
		const TReal slow = 0.5 + 0.5 * sin(KTwoPi * i / KRate / 27.8 - 1.2);
		const TReal cut = 180.0 + 900.0 * slow + (1400.0 + 2600.0 * slow) * env * env;
		const TReal s = tanh(2.4 * f.Next(osc.Next(hz), cut, 0.93)) * amp * vel * 0.34;
		const TReal pan = 0.25 * sin(KTwoPi * i / KRate * 0.21);
		Add(i, s * (1.0 - pan), s * (1.0 + pan));
		}
	}
void CInlaySynth::LeadL(TInt aPatch)
	{
	// seven detuned saws that glide between notes; patches widen, dull and tremble
	static const TReal KDetune[7] = { -0.24, -0.15, -0.06, 0.0, 0.07, 0.14, 0.25 };
	static const TReal KCut[4] = { 1500, 2600, 5200, 900 };
	static const TReal KVib[4] = { 0.10, 0.07, 0.05, 0.22 };
	TSaw osc[7];
	for (TInt k = 0; k < 7; k++)
		{
		osc[k].iPhase = k * 0.137;
		}
	TLadder left;
	TLadder right;
	TReal midi = iNotes.Count() ? iNotes[0].iMidi : 60;
	TReal target = midi;
	TReal amp = 0;
	TReal vel = 0;
	TReal age = 0;
	TInt next = 0;
	TInt off = 0;
	for (TInt i = 0; i < iFrames; i++)
		{
		while (next < iNotes.Count() && At(iNotes[next].iBeat) <= i)
			{
			target = iNotes[next].iMidi;
			vel = iNotes[next].iVelocity;
			off = At(iNotes[next].iBeat + iNotes[next].iLength * 0.96);
			age = 0;
			next++;
			}
		age += 1.0 / KRate;
		midi += (target - midi) * 0.0009;
		amp += ((i < off ? 1.0 : 0.0) - amp) * (i < off ? 0.0011 : 0.00016);
		if (amp < 1e-5)
			{
			continue;
			}
		const TReal vib = KVib[aPatch] * sin(KTwoPi * 5.1 * i / KRate) * Min(1.0, Max(0.0, age - 0.25) * 2.5);
		TReal l = 0;
		TReal r = 0;
		for (TInt k = 0; k < 7; k++)
			{
			const TReal s = osc[k].Next(Frequency(midi + vib + KDetune[k] * (aPatch == 3 ? 1.6 : 1.0)));
			const TReal pan = (k - 3) / 3.6;
			l += s * (1.0 - pan);
			r += s * (1.0 + pan);
			}
		const TReal cut = KCut[aPatch] * (0.7 + 0.5 * exp(-age / 0.5)) * (0.6 + 0.4 * vel);
		Add(i, left.Next(l * 0.20, cut, 0.18) * amp * vel * 0.62, right.Next(r * 0.20, cut, 0.18) * amp * vel * 0.62);
		}
	}
void CInlaySynth::SaveL(const char* aFile)
	{
	FILE* file = fopen(aFile, "wb");
	User::LeaveIfError(file ? KErrNone : KErrGeneral);
	const TUint32 bytes = TUint32(iFrames) * 8;
	const TUint32 head[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020003, 48000, 384000, 0x00200008, 0x61746164, bytes };
	fwrite(head, 1, sizeof(head), file);
	fwrite(iOut, 1, bytes, file);
	fclose(file);
	}

LOCAL_C void RenderL(TInt aCount, char** aArgs)
	{
	User::LeaveIfError(aCount >= 6 ? KErrNone : KErrArgument);
	const TInt patch = aCount > 6 ? atoi(aArgs[6]) : 0;
	const TPtrC voice((const TText8*)aArgs[1]);
	CInlaySynth* synth = CInlaySynth::NewLC(aArgs[2], atof(aArgs[3]), atof(aArgs[4]));
	if (voice == _L("drums"))
		{
		synth->DrumsL(patch);
		}
	else if (voice == _L("bass"))
		{
		synth->BassL(patch);
		}
	else if (voice == _L("acid"))
		{
		synth->AcidL();
		}
	else
		{
		synth->LeadL(patch);
		}
	synth->SaveL(aArgs[5]);
	CleanupStack::PopAndDestroy(synth);
	}
int main(int aCount, char** aArgs)
	{
	CTrapCleanup* cleanup = CTrapCleanup::New();
	TRAPD(err, RenderL(aCount, aArgs));
	delete cleanup;
	return err == KErrNone ? 0 : 1;
	}

// End of File
