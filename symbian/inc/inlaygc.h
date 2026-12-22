// INLAYGC.H
//
// Graphics context: a batching OpenGL 2.1 renderer behind a CWindowGc-like interface.
//

#ifndef __INLAYGC_H__
#define __INLAYGC_H__

#include "e32base.h"
#include "inlay.hrh"
#include "atlasdata.h"
#include "kernels.h"

struct SDL_Window;
class CInlayGl;

// Everything the last pass over the frame needs to know.
struct TPostParams
	{
	TReal32 iDread;
	TReal32 iAberration;
	TReal32 iFlash;
	TRgba iFlashColour;
	TReal32 iDark;
	TReal32 iBloom;
	TReal32 iGamma;
	TReal32 iShake;
	};

enum TTextureId { ETexAtlas, ETexMatcap, ETexFont, ETexConsole, ETexLogo, ETexTitle, ETexRoomA, ETexRoomB, ETexWave, ETexScare0, ETexCount = ETexScare0 + 6 };

class CInlayGc : public CBase
	{
public:
	static CInlayGc* NewL(SDL_Window* aWindow, const TDesC& aDataPath);
	~CInlayGc();

	void BeginFrame(TReal32 aSeconds);
	void EndFrame(const TPostParams& aPost);
	void Resize(TInt aWidth, TInt aHeight);
	TPoint WindowToDesk(TInt aX, TInt aY) const;
	void ReadPixels(TUint8* aRgb, TInt& aWidth, TInt& aHeight);

	// Feedback surface used by the Well
	void BeginFeedback(TReal32 aZoom, TReal32 aRotate, TReal32 aFade, TReal32 aCx, TReal32 aCy, const TRgba& aTint);
	void EndFeedback(TReal32 aGain);

	void DrawRoomL(TInt aRoom, TReal32 aWrong, TReal32 aDim, TReal32 aBeat, const TRgba& aTint, TReal32 aCursorX, TReal32 aCursorY);
	void DrawTexture(TTextureId aTexture, TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aH, const TRgba& aColour, TBool aAdd = EFalse);
	void LoadScareL(TInt aFrame);

	void DrawRect(TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aH, const TRgba& aColour, TBool aAdd = EFalse);
	void DrawTri(const TReal32* aXy, const TRgba& aColour, TBool aAdd = EFalse);
	void DrawQuad(const TReal32* aXy, const TRgba& aColour, TBool aAdd = EFalse);
	void DrawQuad(const TReal32* aXy, const TRgba* aColours, TBool aAdd);
	void DrawLine(TReal32 aX0, TReal32 aY0, TReal32 aX1, TReal32 aY1, TReal32 aWidth, const TRgba& aColour, TBool aAdd = EFalse);
	void DrawGlow(TReal32 aX, TReal32 aY, TReal32 aRadius, const TRgba& aColour);
	void DrawRing(TReal32 aX, TReal32 aY, TReal32 aRadius, TReal32 aWidth, const TRgba& aColour);
	void DrawSwirl(TReal32 aX, TReal32 aY, TReal32 aRadius, TReal32 aAlpha);
	void DrawSprite(TInt aSprite, TReal32 aX, TReal32 aY, TReal32 aSize, TReal32 aAngle, const TRgba& aColour, TBool aAdd = EFalse);

	// A cut stone. aOutline is a closed loop in desk pixels, aCells the polygons that fill it.
	void DrawGem(const TReal32* aOutline, TInt aPoints, const TReal32* aCells, const TInt* aCorners, TInt aCellCount, TReal32 aUnit, TInt aMaterial, const TRgba& aLight, TReal32 aTiltX, TReal32 aTiltY);

	TReal32 TextWidth(TFontId aFont, TReal32 aSize, const TDesC& aText) const;
	void DrawText(TFontId aFont, TReal32 aX, TReal32 aY, TReal32 aSize, const TDesC& aText, const TRgba& aColour, TAlign aAlign = EAlignLeft, TReal32 aUnease = 0.f);
	TReal32 DrawTextBox(TFontId aFont, TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aSize, TReal32 aLeading, const TDesC& aText, const TRgba& aColour, TInt aVisible = KMaxTInt, TReal32 aUnease = 0.f);

	void Strike(TReal32 aX, TReal32 aY, TReal32 aRadius, TReal32 aPower);	// desk pixels, on the board
	void StepMembrane();
	inline TReal32 Time() const { return iTime; }

private:
	struct TVertex
		{
		TReal32 iX, iY, iU, iV;
		TRgba iColour;
		TReal32 iMode, iMat, iNx, iNy;
		};
	enum { EMaxVertices = 49152, EWaveW = 128, EWaveH = 68 };

	CInlayGc();
	void ConstructL(SDL_Window* aWindow, const TDesC& aDataPath);
	void Flush();
	void SetTexture(TUint aName);
	TVertex* Reserve(TInt aCount);
	void Put(TVertex*& aV, TReal32 aX, TReal32 aY, TReal32 aU, TReal32 aVv, const TRgba& aC, TReal32 aMode, TReal32 aMat = 0.f, TReal32 aNx = 0.f, TReal32 aNy = 0.f);
	void FullQuad(TReal32 aX0, TReal32 aY0, TReal32 aX1, TReal32 aY1, TBool aImage);
	TUint LoadTextureL(const TDesC& aFile, TInt aChannels, TBool aMip);
	TUint LoadProgramL(const TDesC& aVert, const TDesC& aFrag);
	TUint CompileL(TUint aType, const TDesC& aFile);
	HBufC* LoadTextLC(const TDesC& aFile);
	void CreateTargetsL();
	void DestroyTargets();
	void BindTarget(TInt aTarget);
	const TGlyph* Glyph(TFontId aFont, const TDesC& aText, TInt& aIndex) const;

private:
	enum { ETargetScene, ETargetFeedA, ETargetFeedB, ETargetBloomA, ETargetBloomB, ETargetCount };
	SDL_Window* iWindow;			// not owned
	TAny* iContext;
	CInlayGl* iGl;
	TBuf<256> iPath;
	TUint iTex[ETexCount];
	TUint iTargetTex[ETargetCount];
	TUint iTargetFbo[ETargetCount];
	TSize iTargetSize[ETargetCount];
	TUint iProgQuad, iProgRoom, iProgBlur, iProgFeed, iProgPost;
	TUint iVbo;
	TVertex* iVertices;
	TInt iVertexCount;
	TUint iBound;
	TInt iTarget;
	TInt iFeed;
	TInt iRoomLoaded;
	TSize iWindowSize;
	TRect iViewport;
	TReal32 iTime;
	TReal32 iShakeX, iShakeY;
	TReal32* iWaveU;
	TReal32* iWaveV;
	TUint8* iWavePx;
	};

#endif	// __INLAYGC_H__

// End of File
