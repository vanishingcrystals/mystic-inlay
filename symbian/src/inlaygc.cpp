// INLAYGC.CPP
//
// See INLAYGC.H. No writable static data: GL entry points live in CInlayGl, owned by the context.
//

#include "inlaygc.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <math.h>
#undef DrawText			// the Windows headers, by way of OpenGL, rename it

_LIT(KPanicGc, "INLAY-GC");
enum TGcPanic { EPanicNoRoom = 1 };

#define INLAY_GL_FUNCTIONS(X) \
	X(PFNGLCREATESHADERPROC, CreateShader) X(PFNGLSHADERSOURCEPROC, ShaderSource) X(PFNGLCOMPILESHADERPROC, CompileShader) X(PFNGLGETSHADERIVPROC, GetShaderiv) \
	X(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC, CreateProgram) X(PFNGLATTACHSHADERPROC, AttachShader) X(PFNGLLINKPROGRAMPROC, LinkProgram) \
	X(PFNGLGETPROGRAMIVPROC, GetProgramiv) X(PFNGLUSEPROGRAMPROC, UseProgram) X(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) X(PFNGLUNIFORM1IPROC, Uniform1i) \
	X(PFNGLUNIFORM1FPROC, Uniform1f) X(PFNGLUNIFORM2FPROC, Uniform2f) X(PFNGLUNIFORM3FPROC, Uniform3f) X(PFNGLUNIFORM4FPROC, Uniform4f) X(PFNGLBINDATTRIBLOCATIONPROC, BindAttribLocation) \
	X(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer) X(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray) X(PFNGLDISABLEVERTEXATTRIBARRAYPROC, DisableVertexAttribArray) \
	X(PFNGLGENBUFFERSPROC, GenBuffers) X(PFNGLBINDBUFFERPROC, BindBuffer) X(PFNGLBUFFERDATAPROC, BufferData) X(PFNGLDELETEBUFFERSPROC, DeleteBuffers) \
	X(PFNGLGENFRAMEBUFFERSPROC, GenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer) X(PFNGLFRAMEBUFFERTEXTURE2DPROC, FramebufferTexture2D) X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus) \
	X(PFNGLDELETEFRAMEBUFFERSPROC, DeleteFramebuffers) X(PFNGLGENERATEMIPMAPPROC, GenerateMipmap) X(PFNGLACTIVETEXTUREPROC, ActiveTexture) X(PFNGLDELETEPROGRAMPROC, DeleteProgram) X(PFNGLDELETESHADERPROC, DeleteShader)

class CInlayGl : public CBase
	{
public:
	static CInlayGl* NewL()
		{
		CInlayGl* self = new (ELeave) CInlayGl;
		CleanupStack::PushL(self);
		self->ConstructL();
		CleanupStack::Pop(self);
		return self;
		}
private:
	TAny* LoadL(const char* aName)
		{
		TAny* function = SDL_GL_GetProcAddress(aName);
		if (!function)
			{
			SDL_Log("missing %s", aName);
			User::Leave(KErrNotSupported);
			}
		return function;
		}
	void ConstructL()
		{
#define X(type, name) name = reinterpret_cast<type>(LoadL("gl" #name));
		INLAY_GL_FUNCTIONS(X)
#undef X
		}
public:
#define X(type, name) type name;
	INLAY_GL_FUNCTIONS(X)
#undef X
	};

CInlayGc* CInlayGc::NewL(SDL_Window* aWindow, const TDesC& aDataPath)
	{
	CInlayGc* self = new (ELeave) CInlayGc;
	CleanupStack::PushL(self);
	self->ConstructL(aWindow, aDataPath);
	CleanupStack::Pop(self);
	return self;
	}
CInlayGc::CInlayGc() : iRoomLoaded(-1)
	{
	}
void CInlayGc::ConstructL(SDL_Window* aWindow, const TDesC& aDataPath)
	{
	iWindow = aWindow;
	iPath.Copy(aDataPath);
	iContext = User::LeaveIfNull(SDL_GL_CreateContext(aWindow));
	iGl = CInlayGl::NewL();
	SDL_GL_SetSwapInterval(1);

	iProgQuad = LoadProgramL(_L("shaders/quad.vert"), _L("shaders/quad.frag"));
	iProgRoom = LoadProgramL(_L("shaders/full.vert"), _L("shaders/room.frag"));
	iProgBlur = LoadProgramL(_L("shaders/full.vert"), _L("shaders/blur.frag"));
	iProgFeed = LoadProgramL(_L("shaders/full.vert"), _L("shaders/feed.frag"));
	iProgPost = LoadProgramL(_L("shaders/full.vert"), _L("shaders/post.frag"));

	iVertices = static_cast<TVertex*>(User::AllocL(sizeof(TVertex) * EMaxVertices));
	iGl->GenBuffers(1, &iVbo);

	iTex[ETexAtlas] = LoadTextureL(_L("atlas.png"), 4, ETrue);
	iTex[ETexMatcap] = LoadTextureL(_L("matcap.png"), 4, EFalse);
	iTex[ETexFont] = LoadTextureL(_L("font.png"), 1, EFalse);
	iTex[ETexConsole] = LoadTextureL(_L("console.png"), 4, EFalse);
	iTex[ETexLogo] = LoadTextureL(_L("logo.png"), 4, ETrue);
	iTex[ETexTitle] = LoadTextureL(_L("title.jpg"), 4, EFalse);

	iWaveU = static_cast<TReal32*>(User::AllocL(sizeof(TReal32) * EWaveW * EWaveH));
	iWaveV = static_cast<TReal32*>(User::AllocL(sizeof(TReal32) * EWaveW * EWaveH));
	iWavePx = static_cast<TUint8*>(User::AllocL(4 * EWaveW * EWaveH));
	Mem::FillZ(iWaveU, sizeof(TReal32) * EWaveW * EWaveH);
	Mem::FillZ(iWaveV, sizeof(TReal32) * EWaveW * EWaveH);
	Mem::Fill(iWavePx, 4 * EWaveW * EWaveH, 128);
	glGenTextures(1, &iTex[ETexWave]);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexWave]);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, EWaveW, EWaveH, 0, GL_RGBA, GL_UNSIGNED_BYTE, iWavePx);

	TInt w;
	TInt h;
	SDL_GL_GetDrawableSize(aWindow, &w, &h);
	iWindowSize = TSize(0, 0);
	Resize(w, h);
	}
CInlayGc::~CInlayGc()
	{
	if (iGl)
		{
		DestroyTargets();
		}
	User::Free(iVertices);
	User::Free(iWaveU);
	User::Free(iWaveV);
	User::Free(iWavePx);
	delete iGl;
	if (iContext)
		{
		SDL_GL_DeleteContext(iContext);
		}
	}

// ---- Resources -------------------------------------------------------------

HBufC* CInlayGc::LoadTextLC(const TDesC& aFile)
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
	HBufC* buf = HBufC::NewLC(size + 1);
	TPtr des = buf->Des();
	SDL_RWread(file, des.WPtr(), 1, size);
	des.SetLength(size);
	des.WPtr()[size] = 0;
	SDL_RWclose(file);
	return buf;
	}
TUint CInlayGc::CompileL(TUint aType, const TDesC& aFile)
	{
	HBufC* text = LoadTextLC(aFile);
	const char* source = (const char*)text->Ptr();
	const TUint shader = iGl->CreateShader(aType);
	iGl->ShaderSource(shader, 1, &source, NULL);
	iGl->CompileShader(shader);
	TInt ok = 0;
	iGl->GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok)
		{
		TBuf<900> log;
		TInt n = 0;
		iGl->GetShaderInfoLog(shader, 899, &n, (char*)log.WPtr());
		log.WPtr()[Min(n, 899)] = 0;
		SDL_Log("shader %.*s: %s", aFile.Length(), (const char*)aFile.Ptr(), (const char*)log.Ptr());
		User::Leave(KErrCorrupt);
		}
	CleanupStack::PopAndDestroy();	// text
	return shader;
	}
TUint CInlayGc::LoadProgramL(const TDesC& aVert, const TDesC& aFrag)
	{
	const TUint vert = CompileL(GL_VERTEX_SHADER, aVert);
	const TUint frag = CompileL(GL_FRAGMENT_SHADER, aFrag);
	const TUint program = iGl->CreateProgram();
	iGl->AttachShader(program, vert);
	iGl->AttachShader(program, frag);
	iGl->BindAttribLocation(program, 0, "aPos");
	iGl->BindAttribLocation(program, 1, "aUv");
	iGl->BindAttribLocation(program, 2, "aCol");
	iGl->BindAttribLocation(program, 3, "aAux");
	iGl->LinkProgram(program);
	TInt ok = 0;
	iGl->GetProgramiv(program, GL_LINK_STATUS, &ok);
	User::LeaveIfError(ok ? KErrNone : KErrCorrupt);
	return program;
	}
TUint CInlayGc::LoadTextureL(const TDesC& aFile, TInt aChannels, TBool aMip)
	{
	TBuf<320> name;
	name.Copy(iPath);
	name.Append(aFile);
	name.Append(0);
	TInt w;
	TInt h;
	TUint8* pixels = img_load((const char*)name.Ptr(), &w, &h, aChannels);
	if (!pixels)
		{
		SDL_Log("cannot load %s", (const char*)name.Ptr());
		User::Leave(KErrNotFound);
		}
	TUint tex;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, aMip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	const TUint format = aChannels == 1 ? GL_LUMINANCE : GL_RGBA;
	glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, pixels);
	if (aMip)
		{
		iGl->GenerateMipmap(GL_TEXTURE_2D);
		}
	img_free(pixels);
	return tex;
	}
void CInlayGc::DestroyTargets()
	{
	if (iTargetTex[0])
		{
		iGl->DeleteFramebuffers(ETargetCount, iTargetFbo);
		glDeleteTextures(ETargetCount, iTargetTex);
		iTargetTex[0] = 0;
		}
	}
void CInlayGc::CreateTargetsL()
	{
	DestroyTargets();
	const TSize full(iViewport.Width(), iViewport.Height());
	const TSize quarter(Max(1, full.iWidth / 4), Max(1, full.iHeight / 4));
	iGl->GenFramebuffers(ETargetCount, iTargetFbo);
	glGenTextures(ETargetCount, iTargetTex);
	for (TInt i = 0; i < ETargetCount; i++)
		{
		iTargetSize[i] = i < ETargetBloomA ? full : quarter;
		glBindTexture(GL_TEXTURE_2D, iTargetTex[i]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, iTargetSize[i].iWidth, iTargetSize[i].iHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
		iGl->BindFramebuffer(GL_FRAMEBUFFER, iTargetFbo[i]);
		iGl->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, iTargetTex[i], 0);
		User::LeaveIfError(iGl->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE ? KErrNone : KErrNotSupported);
		glClearColor(0, 0, 0, 1);
		glClear(GL_COLOR_BUFFER_BIT);
		}
	}
void CInlayGc::Resize(TInt aWidth, TInt aHeight)
	{
	if (aWidth == iWindowSize.iWidth && aHeight == iWindowSize.iHeight)
		{
		return;
		}
	iWindowSize = TSize(Max(320, aWidth), Max(180, aHeight));
	TInt w = iWindowSize.iWidth;
	TInt h = w * 9 / 16;
	if (h > iWindowSize.iHeight)
		{
		h = iWindowSize.iHeight;
		w = h * 16 / 9;
		}
	iViewport = TRect(TPoint((iWindowSize.iWidth - w) / 2, (iWindowSize.iHeight - h) / 2), TSize(w, h));
	TRAPD(err, CreateTargetsL());
	__ASSERT_ALWAYS(err == KErrNone, User::Panic(KPanicGc, err));
	}
TPoint CInlayGc::WindowToDesk(TInt aX, TInt aY) const
	{
	return TPoint((aX - iViewport.iTl.iX) * KScreenW / iViewport.Width(), (aY - iViewport.iTl.iY) * KScreenH / iViewport.Height());
	}

// ---- Batching --------------------------------------------------------------

CInlayGc::TVertex* CInlayGc::Reserve(TInt aCount)
	{
	__ASSERT_ALWAYS(aCount < EMaxVertices, User::Panic(KPanicGc, EPanicNoRoom));
	if (iVertexCount + aCount > EMaxVertices)
		{
		Flush();
		}
	TVertex* v = iVertices + iVertexCount;
	iVertexCount += aCount;
	return v;
	}
inline void CInlayGc::Put(TVertex*& aV, TReal32 aX, TReal32 aY, TReal32 aU, TReal32 aVv, const TRgba& aC, TReal32 aMode, TReal32 aMat, TReal32 aNx, TReal32 aNy)
	{
	aV->iX = aX;
	aV->iY = aY;
	aV->iU = aU;
	aV->iV = aVv;
	aV->iColour = aC;
	aV->iMode = aMode;
	aV->iMat = aMat;
	aV->iNx = aNx;
	aV->iNy = aNy;
	aV++;
	}
void CInlayGc::SetTexture(TUint aName)
	{
	if (aName != iBound)
		{
		Flush();
		iBound = aName;
		}
	}
void CInlayGc::Flush()
	{
	if (iVertexCount == 0)
		{
		return;
		}
	iGl->UseProgram(iProgQuad);
	iGl->Uniform4f(iGl->GetUniformLocation(iProgQuad, "uView"), 2.f / KScreenW, -2.f / KScreenH, iShakeX, iShakeY);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgQuad, "uTime"), iTime);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgQuad, "uTex"), 0);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgQuad, "uMat"), 1);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgQuad, "uFont"), 2);
	iGl->ActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexMatcap]);
	iGl->ActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexFont]);
	iGl->ActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, iBound);
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	iGl->BindBuffer(GL_ARRAY_BUFFER, iVbo);
	iGl->BufferData(GL_ARRAY_BUFFER, iVertexCount * sizeof(TVertex), iVertices, GL_STREAM_DRAW);
	const TVertex* base = NULL;
	for (TInt i = 0; i < 4; i++)
		{
		iGl->EnableVertexAttribArray(i);
		}
	iGl->VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TVertex), &base->iX);
	iGl->VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TVertex), &base->iU);
	iGl->VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(TVertex), &base->iColour);
	iGl->VertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(TVertex), &base->iMode);
	glDrawArrays(GL_TRIANGLES, 0, iVertexCount);
	iVertexCount = 0;
	}
// aImage: the texture came from a file, top row first, rather than from a framebuffer.
void CInlayGc::FullQuad(TReal32 aX0, TReal32 aY0, TReal32 aX1, TReal32 aY1, TBool aImage)
	{
	const TReal32 b = aImage ? 1.f : 0.f;
	const TReal32 t = 1.f - b;
	const TReal32 v[24] = { aX0, aY0, 0, b, aX1, aY0, 1, b, aX1, aY1, 1, t, aX0, aY0, 0, b, aX1, aY1, 1, t, aX0, aY1, 0, t };
	iGl->BindBuffer(GL_ARRAY_BUFFER, 0);
	iGl->EnableVertexAttribArray(0);
	iGl->EnableVertexAttribArray(1);
	iGl->DisableVertexAttribArray(2);
	iGl->DisableVertexAttribArray(3);
	iGl->VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, v);
	iGl->VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, v + 2);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	}
void CInlayGc::BindTarget(TInt aTarget)
	{
	Flush();
	iTarget = aTarget;
	iGl->BindFramebuffer(GL_FRAMEBUFFER, iTargetFbo[aTarget]);
	glViewport(0, 0, iTargetSize[aTarget].iWidth, iTargetSize[aTarget].iHeight);
	}

// ---- Frame -----------------------------------------------------------------

void CInlayGc::BeginFrame(TReal32 aSeconds)
	{
	iTime = aSeconds;
	BindTarget(ETargetScene);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	iBound = iTex[ETexAtlas];
	}
void CInlayGc::EndFrame(const TPostParams& aPost)
	{
	Flush();
	glDisable(GL_BLEND);
	iGl->ActiveTexture(GL_TEXTURE0);
	// bright parts, blurred twice at quarter size
	iGl->UseProgram(iProgBlur);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgBlur, "uTex"), 0);
	const TInt stepLoc = iGl->GetUniformLocation(iProgBlur, "uStep");
	const TInt cutLoc = iGl->GetUniformLocation(iProgBlur, "uCut");
	TInt source = ETargetScene;
	for (TInt pass = 0; pass < 4; pass++)
		{
		const TInt target = (pass & 1) ? ETargetBloomB : ETargetBloomA;
		BindTarget(target);
		glDisable(GL_BLEND);
		glBindTexture(GL_TEXTURE_2D, iTargetTex[source]);
		const TReal32 spread = pass < 2 ? 1.f : 2.4f;
		iGl->Uniform2f(stepLoc, (pass & 1) ? 0.f : spread / iTargetSize[target].iWidth, (pass & 1) ? spread / iTargetSize[target].iHeight : 0.f);
		iGl->Uniform1f(cutLoc, pass == 0 ? 0.62f : -1.f);
		FullQuad(-1, -1, 1, 1, EFalse);
		source = target;
		}
	iGl->BindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, iWindowSize.iWidth, iWindowSize.iHeight);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	glViewport(iViewport.iTl.iX, iWindowSize.iHeight - iViewport.iBr.iY, iViewport.Width(), iViewport.Height());
	iGl->UseProgram(iProgPost);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgPost, "uTex"), 0);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgPost, "uBloom"), 1);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uTime"), fmodf(iTime, 600.f));
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uDread"), aPost.iDread);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uAb"), aPost.iAberration);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uFlash"), aPost.iFlash);
	iGl->Uniform3f(iGl->GetUniformLocation(iProgPost, "uFlashCol"), aPost.iFlashColour.iR / 255.f, aPost.iFlashColour.iG / 255.f, aPost.iFlashColour.iB / 255.f);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uGamma"), aPost.iGamma);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uDark"), aPost.iDark);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uGrain"), 0.022f + 0.03f * aPost.iDread);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgPost, "uBloomK"), aPost.iBloom);
	iGl->ActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, iTargetTex[ETargetBloomB]);
	iGl->ActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, iTargetTex[ETargetScene]);
	FullQuad(-1, -1, 1, 1, EFalse);
	const TReal32 s = aPost.iShake;
	iShakeX = s * sinf(iTime * 71.f);
	iShakeY = s * cosf(iTime * 83.f);
	iBound = 0;
	}
void CInlayGc::ReadPixels(TUint8* aRgb, TInt& aWidth, TInt& aHeight)
	{
	aWidth = iViewport.Width();
	aHeight = iViewport.Height();
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(iViewport.iTl.iX, iWindowSize.iHeight - iViewport.iBr.iY, aWidth, aHeight, GL_RGB, GL_UNSIGNED_BYTE, aRgb);
	}
void CInlayGc::BeginFeedback(TReal32 aZoom, TReal32 aRotate, TReal32 aFade, TReal32 aCx, TReal32 aCy, const TRgba& aTint)
	{
	const TInt source = iFeed ? ETargetFeedB : ETargetFeedA;
	iFeed = !iFeed;
	BindTarget(iFeed ? ETargetFeedB : ETargetFeedA);
	glDisable(GL_BLEND);
	iGl->UseProgram(iProgFeed);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgFeed, "uTex"), 0);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgFeed, "uZoom"), aZoom);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgFeed, "uRot"), aRotate);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgFeed, "uFade"), aFade);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgFeed, "uTime"), iTime);
	iGl->Uniform2f(iGl->GetUniformLocation(iProgFeed, "uCentre"), aCx / KScreenW, 1.f - aCy / KScreenH);
	iGl->Uniform3f(iGl->GetUniformLocation(iProgFeed, "uTint"), aTint.iR / 255.f, aTint.iG / 255.f, aTint.iB / 255.f);
	iGl->ActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, iTargetTex[source]);
	FullQuad(-1, -1, 1, 1, EFalse);
	iBound = iTex[ETexAtlas];
	}
void CInlayGc::EndFeedback(TReal32 aGain)
	{
	Flush();
	BindTarget(ETargetScene);
	SetTexture(iTargetTex[iFeed ? ETargetFeedB : ETargetFeedA]);
	const TInt k = TInt(255 * aGain);
	const TRgba c(k, k, k, 255);
	TVertex* v = Reserve(6);
	Put(v, 0, 0, 0, 1, c, 0);
	Put(v, KScreenW, 0, 1, 1, c, 0);
	Put(v, KScreenW, KScreenH, 1, 0, c, 0);
	Put(v, 0, 0, 0, 1, c, 0);
	Put(v, KScreenW, KScreenH, 1, 0, c, 0);
	Put(v, 0, KScreenH, 0, 0, c, 0);
	Flush();
	iBound = iTex[ETexAtlas];
	}

// ---- Rooms and textures ----------------------------------------------------

void CInlayGc::DrawRoomL(TInt aRoom, TReal32 aWrong, TReal32 aDim, TReal32 aBeat, const TRgba& aTint, TReal32 aCursorX, TReal32 aCursorY)
	{
	Flush();
	if (aRoom != iRoomLoaded)
		{
		glDeleteTextures(2, &iTex[ETexRoomA]);
		for (TInt i = 0; i < 2; i++)
			{
			TBuf<32> name;
			name.Format(_L("room_%d_%d.jpg"), aRoom + 1, i);
			iTex[ETexRoomA + i] = LoadTextureL(name, 4, EFalse);
			}
		iRoomLoaded = aRoom;
		}
	glDisable(GL_BLEND);
	iGl->UseProgram(iProgRoom);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgRoom, "uA"), 0);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgRoom, "uB"), 1);
	iGl->Uniform1i(iGl->GetUniformLocation(iProgRoom, "uWave"), 2);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgRoom, "uTime"), iTime);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgRoom, "uWrong"), aWrong);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgRoom, "uDim"), aDim);
	iGl->Uniform1f(iGl->GetUniformLocation(iProgRoom, "uBeat"), aBeat);
	iGl->Uniform3f(iGl->GetUniformLocation(iProgRoom, "uTint"), aTint.iR / 255.f, aTint.iG / 255.f, aTint.iB / 255.f);
	iGl->Uniform2f(iGl->GetUniformLocation(iProgRoom, "uCursor"), (aCursorX - KBoardX) / KBoardW, (aCursorY - KBoardY) / KBoardH);
	iGl->ActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexWave]);
	iGl->ActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexRoomB]);
	iGl->ActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexRoomA]);
	const TReal32 x0 = (KBoardX - 4 + iShakeX) * 2.f / KScreenW - 1.f;
	const TReal32 x1 = (KBoardX + KBoardW + 4 + iShakeX) * 2.f / KScreenW - 1.f;
	const TReal32 y0 = 1.f - (KBoardY + KBoardH + 4 + iShakeY) * 2.f / KScreenH;
	const TReal32 y1 = 1.f - (KBoardY - 4 + iShakeY) * 2.f / KScreenH;
	FullQuad(x0, y0, x1, y1, ETrue);
	}
void CInlayGc::LoadScareL(TInt aFrame)
	{
	if (iTex[ETexScare0 + aFrame] == 0)
		{
		TBuf<32> name;
		name.Format(_L("prev%d.jpg"), aFrame);
		iTex[ETexScare0 + aFrame] = LoadTextureL(name, 4, EFalse);
		}
	}
void CInlayGc::DrawTexture(TTextureId aTexture, TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aH, const TRgba& aColour, TBool aAdd)
	{
	SetTexture(iTex[aTexture]);
	const TReal32 m = aAdd ? 16.f : 0.f;
	TVertex* v = Reserve(6);
	Put(v, aX, aY, 0, 0, aColour, m);
	Put(v, aX + aW, aY, 1, 0, aColour, m);
	Put(v, aX + aW, aY + aH, 1, 1, aColour, m);
	Put(v, aX, aY, 0, 0, aColour, m);
	Put(v, aX + aW, aY + aH, 1, 1, aColour, m);
	Put(v, aX, aY + aH, 0, 1, aColour, m);
	SetTexture(iTex[ETexAtlas]);
	}
void CInlayGc::Strike(TReal32 aX, TReal32 aY, TReal32 aRadius, TReal32 aPower)
	{
	mb_strike(EWaveW, EWaveH, iWaveV, (aX - KBoardX) / KBoardW, (aY - KBoardY) / KBoardH, aRadius, aPower);
	}
void CInlayGc::StepMembrane()
	{
	mb_step(EWaveW, EWaveH, iWaveU, iWaveV, 0.20f, 0.985f);
	mb_step(EWaveW, EWaveH, iWaveU, iWaveV, 0.20f, 0.985f);
	mb_pack(EWaveW, EWaveH, iWaveU, iWavePx);
	glBindTexture(GL_TEXTURE_2D, iTex[ETexWave]);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, EWaveW, EWaveH, GL_RGBA, GL_UNSIGNED_BYTE, iWavePx);
	}

// ---- Primitives ------------------------------------------------------------

void CInlayGc::DrawRect(TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aH, const TRgba& aColour, TBool aAdd)
	{
	const TReal32 q[8] = { aX, aY, aX + aW, aY, aX + aW, aY + aH, aX, aY + aH };
	DrawQuad(q, aColour, aAdd);
	}
void CInlayGc::DrawTri(const TReal32* aXy, const TRgba& aColour, TBool aAdd)
	{
	TVertex* v = Reserve(3);
	for (TInt i = 0; i < 3; i++)
		{
		Put(v, aXy[2 * i], aXy[2 * i + 1], 0, 0, aColour, aAdd ? 17.f : 1.f);
		}
	}
void CInlayGc::DrawQuad(const TReal32* aXy, const TRgba& aColour, TBool aAdd)
	{
	const TRgba c[4] = { aColour, aColour, aColour, aColour };
	DrawQuad(aXy, c, aAdd);
	}
void CInlayGc::DrawQuad(const TReal32* aXy, const TRgba* aColours, TBool aAdd)
	{
	const TReal32 m = aAdd ? 17.f : 1.f;
	TVertex* v = Reserve(6);
	Put(v, aXy[0], aXy[1], 0, 0, aColours[0], m);
	Put(v, aXy[2], aXy[3], 0, 0, aColours[1], m);
	Put(v, aXy[4], aXy[5], 0, 0, aColours[2], m);
	Put(v, aXy[0], aXy[1], 0, 0, aColours[0], m);
	Put(v, aXy[4], aXy[5], 0, 0, aColours[2], m);
	Put(v, aXy[6], aXy[7], 0, 0, aColours[3], m);
	}
void CInlayGc::DrawLine(TReal32 aX0, TReal32 aY0, TReal32 aX1, TReal32 aY1, TReal32 aWidth, const TRgba& aColour, TBool aAdd)
	{
	const TReal32 dx = aX1 - aX0;
	const TReal32 dy = aY1 - aY0;
	const TReal32 l = sqrtf(dx * dx + dy * dy);
	if (l < 0.01f)
		{
		return;
		}
	const TReal32 nx = -dy / l * (aWidth * 0.5f + 0.7f);
	const TReal32 ny = dx / l * (aWidth * 0.5f + 0.7f);
	const TRgba edge = aColour.Alpha(0);
	const TReal32 a[8] = { aX0 + nx, aY0 + ny, aX1 + nx, aY1 + ny, aX1, aY1, aX0, aY0 };
	const TReal32 b[8] = { aX0 - nx, aY0 - ny, aX1 - nx, aY1 - ny, aX1, aY1, aX0, aY0 };
	const TRgba c[4] = { edge, edge, aColour, aColour };
	DrawQuad(a, c, aAdd);
	DrawQuad(b, c, aAdd);
	}
void CInlayGc::DrawGlow(TReal32 aX, TReal32 aY, TReal32 aRadius, const TRgba& aColour)
	{
	TVertex* v = Reserve(6);
	Put(v, aX - aRadius, aY - aRadius, -1, -1, aColour, 20);
	Put(v, aX + aRadius, aY - aRadius, 1, -1, aColour, 20);
	Put(v, aX + aRadius, aY + aRadius, 1, 1, aColour, 20);
	Put(v, aX - aRadius, aY - aRadius, -1, -1, aColour, 20);
	Put(v, aX + aRadius, aY + aRadius, 1, 1, aColour, 20);
	Put(v, aX - aRadius, aY + aRadius, -1, 1, aColour, 20);
	}
void CInlayGc::DrawRing(TReal32 aX, TReal32 aY, TReal32 aRadius, TReal32 aWidth, const TRgba& aColour)
	{
	const TReal32 r = aRadius * 1.25f;
	const TReal32 w = aWidth / r;
	TVertex* v = Reserve(6);
	Put(v, aX - r, aY - r, -1, -1, aColour, 21, w);
	Put(v, aX + r, aY - r, 1, -1, aColour, 21, w);
	Put(v, aX + r, aY + r, 1, 1, aColour, 21, w);
	Put(v, aX - r, aY - r, -1, -1, aColour, 21, w);
	Put(v, aX + r, aY + r, 1, 1, aColour, 21, w);
	Put(v, aX - r, aY + r, -1, 1, aColour, 21, w);
	}
void CInlayGc::DrawSwirl(TReal32 aX, TReal32 aY, TReal32 aRadius, TReal32 aAlpha)
	{
	const TRgba c = TRgba(255, 255, 255).Alpha(aAlpha);
	TVertex* v = Reserve(6);
	Put(v, aX - aRadius, aY - aRadius, -1, -1, c, 6);
	Put(v, aX + aRadius, aY - aRadius, 1, -1, c, 6);
	Put(v, aX + aRadius, aY + aRadius, 1, 1, c, 6);
	Put(v, aX - aRadius, aY - aRadius, -1, -1, c, 6);
	Put(v, aX + aRadius, aY + aRadius, 1, 1, c, 6);
	Put(v, aX - aRadius, aY + aRadius, -1, 1, c, 6);
	}
void CInlayGc::DrawSprite(TInt aSprite, TReal32 aX, TReal32 aY, TReal32 aSize, TReal32 aAngle, const TRgba& aColour, TBool aAdd)
	{
	const TSpriteRect& r = KSprites[aSprite];
	const TReal32 h = aSize * 0.5f;
	const TReal32 c = cosf(aAngle) * h;
	const TReal32 s = sinf(aAngle) * h;
	const TReal32 u0 = TReal32(r.iX) / KAtlasSize;
	const TReal32 v0 = TReal32(r.iY) / KAtlasSize;
	const TReal32 u1 = TReal32(r.iX + r.iW) / KAtlasSize;
	const TReal32 v1 = TReal32(r.iY + r.iH) / KAtlasSize;
	const TReal32 m = aAdd ? 16.f : 0.f;
	TVertex* v = Reserve(6);
	Put(v, aX - c + s, aY - s - c, u0, v0, aColour, m);
	Put(v, aX + c + s, aY + s - c, u1, v0, aColour, m);
	Put(v, aX + c - s, aY + s + c, u1, v1, aColour, m);
	Put(v, aX - c + s, aY - s - c, u0, v0, aColour, m);
	Put(v, aX + c - s, aY + s + c, u1, v1, aColour, m);
	Put(v, aX - c - s, aY - s + c, u0, v1, aColour, m);
	}

// The table of the stone is laid down cell by cell with a slight crease in each; two bands of bevel go over the top,
// lit by the direction their edge faces, so a stone catches the light differently every time it is turned.
void CInlayGc::DrawGem(const TReal32* aOutline, TInt aPoints, const TReal32* aCells, const TInt* aCorners, TInt aCellCount, TReal32 aUnit, TInt aMaterial, const TRgba& aLight, TReal32 aTiltX, TReal32 aTiltY)
	{
	const TReal32 mat = TReal32(aMaterial);
	TReal32 minX = 1e9f;
	TReal32 minY = 1e9f;
	TReal32 maxX = -1e9f;
	TReal32 maxY = -1e9f;
	TReal32 area = 0;
	for (TInt i = 0; i < aPoints; i++)
		{
		const TInt j = (i + 1) % aPoints;
		minX = Min(minX, aOutline[2 * i]);
		maxX = Max(maxX, aOutline[2 * i]);
		minY = Min(minY, aOutline[2 * i + 1]);
		maxY = Max(maxY, aOutline[2 * i + 1]);
		area += aOutline[2 * i] * aOutline[2 * j + 1] - aOutline[2 * j] * aOutline[2 * i + 1];
		}
	const TReal32 iw = 1.f / Max(1.f, maxX - minX);
	const TReal32 ih = 1.f / Max(1.f, maxY - minY);
	const TReal32* p = aCells;
	for (TInt c = 0; c < aCellCount; c++)
		{
		const TInt n = aCorners[c];
		TReal32 cx = 0;
		TReal32 cy = 0;
		for (TInt i = 0; i < n; i++)
			{
			cx += p[2 * i] / n;
			cy += p[2 * i + 1] / n;
			}
		TVertex* v = Reserve(3 * n);
		for (TInt i = 0; i < n; i++)
			{
			const TInt j = (i + 1) % n;
			const TReal32 ex = (p[2 * i] + p[2 * j]) * 0.5f - cx;
			const TReal32 ey = (p[2 * i + 1] + p[2 * j + 1]) * 0.5f - cy;
			const TReal32 el = 0.36f / Max(0.001f, sqrtf(ex * ex + ey * ey));
			const TReal32 nx = ex * el + aTiltX;
			const TReal32 ny = -ey * el + aTiltY;
			Put(v, cx, cy, (cx - minX) * iw, 1.f - (cy - minY) * ih, aLight, 3, mat, aTiltX, aTiltY);
			Put(v, p[2 * i], p[2 * i + 1], (p[2 * i] - minX) * iw, 1.f - (p[2 * i + 1] - minY) * ih, aLight, 3, mat, nx, ny);
			Put(v, p[2 * j], p[2 * j + 1], (p[2 * j] - minX) * iw, 1.f - (p[2 * j + 1] - minY) * ih, aLight, 3, mat, nx, ny);
			}
		p += 2 * n;
		}
	const TReal32 sign = area > 0 ? 1.f : -1.f;
	TReal32 in1[LAT_MAXPTS * 2];
	TReal32 in2[LAT_MAXPTS * 2];
	TReal32 nrm[LAT_MAXPTS * 2];
	for (TInt i = 0; i < aPoints; i++)
		{
		const TInt j = (i + 1) % aPoints;
		const TReal32 dx = aOutline[2 * j] - aOutline[2 * i];
		const TReal32 dy = aOutline[2 * j + 1] - aOutline[2 * i + 1];
		const TReal32 l = Max(0.001f, sqrtf(dx * dx + dy * dy));
		nrm[2 * i] = dy / l * sign;			// outward
		nrm[2 * i + 1] = -dx / l * sign;
		}
	for (TInt i = 0; i < aPoints; i++)
		{
		const TInt h = (i + aPoints - 1) % aPoints;
		const TReal32 mx = nrm[2 * i] + nrm[2 * h];
		const TReal32 my = nrm[2 * i + 1] + nrm[2 * h + 1];
		const TReal32 k = 2.f / Max(0.35f, mx * mx + my * my);
		in1[2 * i] = aOutline[2 * i] - mx * k * aUnit * 0.055f;
		in1[2 * i + 1] = aOutline[2 * i + 1] - my * k * aUnit * 0.055f;
		in2[2 * i] = aOutline[2 * i] - mx * k * aUnit * 0.150f;
		in2[2 * i + 1] = aOutline[2 * i + 1] - my * k * aUnit * 0.150f;
		}
	TVertex* v = Reserve(12 * aPoints);
	for (TInt i = 0; i < aPoints; i++)
		{
		const TInt j = (i + 1) % aPoints;
		for (TInt band = 0; band < 2; band++)
			{
			const TReal32* o = band ? in1 : aOutline;
			const TReal32* q = band ? in2 : in1;
			const TReal32 t = band ? 0.62f : 0.93f;
			const TReal32 nx = nrm[2 * i] * t + aTiltX;
			const TReal32 ny = -nrm[2 * i + 1] * t + aTiltY;
			const TInt a[6] = { i, j, j, i, j, i };
			for (TInt k = 0; k < 6; k++)
				{
				const TReal32* s = (k == 0 || k == 1 || k == 3) ? o : q;
				const TReal32 x = s[2 * a[k]];
				const TReal32 y = s[2 * a[k] + 1];
				Put(v, x, y, (x - minX) * iw, 1.f - (y - minY) * ih, aLight, 3, mat, nx, ny);
				}
			}
		}
	}

// ---- Text ------------------------------------------------------------------

const TGlyph* CInlayGc::Glyph(TFontId aFont, const TDesC& aText, TInt& aIndex) const
	{
	TUint c = aText[aIndex++];
	if (c < 128)
		{
		return (c >= 32 && c < 127) ? &KGlyphs[aFont][c - 32] : &KGlyphs[aFont][0];
		}
	TUint d = 0;
	if (c >= 0xe0 && aIndex + 1 < aText.Length())
		{
		d = ((c & 15) << 12) | ((aText[aIndex] & 63) << 6) | (aText[aIndex + 1] & 63);
		aIndex += 2;
		}
	else if (aIndex < aText.Length())
		{
		d = ((c & 31) << 6) | (aText[aIndex] & 63);
		aIndex++;
		}
	return &KGlyphs[aFont][d == 0x2019 ? 95 : d == 0x2014 ? 96 : d == 0xd7 ? 97 : 0];
	}
TReal32 CInlayGc::TextWidth(TFontId aFont, TReal32 aSize, const TDesC& aText) const
	{
	TReal32 w = 0;
	for (TInt i = 0; i < aText.Length();)
		{
		w += Glyph(aFont, aText, i)->iAdv * aSize;
		}
	return w;
	}
void CInlayGc::DrawText(TFontId aFont, TReal32 aX, TReal32 aY, TReal32 aSize, const TDesC& aText, const TRgba& aColour, TAlign aAlign, TReal32 aUnease)
	{
	if (aAlign != EAlignLeft)
		{
		aX -= TextWidth(aFont, aSize, aText) * (aAlign == EAlignCentre ? 0.5f : 1.f);
		}
	const TReal32 k = aSize / KFontPx[aFont];
	for (TInt i = 0; i < aText.Length();)
		{
		const TInt at = i;
		const TGlyph* g = Glyph(aFont, aText, i);
		if (g->iW > 0)
			{
			const TReal32 wob = aUnease * aSize * 0.05f;
			const TReal32 x = aX + g->iOx * aSize + wob * sinf(iTime * 1.7f + at * 2.1f);
			const TReal32 y = aY + g->iOy * aSize + wob * cosf(iTime * 1.3f + at * 1.3f);
			const TReal32 w = g->iW * k;
			const TReal32 h = g->iH * k;
			const TReal32 u0 = TReal32(g->iX) / KFontSheetW;
			const TReal32 v0 = TReal32(g->iY) / KFontSheetH;
			const TReal32 u1 = TReal32(g->iX + g->iW) / KFontSheetW;
			const TReal32 v1 = TReal32(g->iY + g->iH) / KFontSheetH;
			TVertex* v = Reserve(6);
			Put(v, x, y, u0, v0, aColour, 2);
			Put(v, x + w, y, u1, v0, aColour, 2);
			Put(v, x + w, y + h, u1, v1, aColour, 2);
			Put(v, x, y, u0, v0, aColour, 2);
			Put(v, x + w, y + h, u1, v1, aColour, 2);
			Put(v, x, y + h, u0, v1, aColour, 2);
			}
		aX += g->iAdv * aSize;
		}
	}
TReal32 CInlayGc::DrawTextBox(TFontId aFont, TReal32 aX, TReal32 aY, TReal32 aW, TReal32 aSize, TReal32 aLeading, const TDesC& aText, const TRgba& aColour, TInt aVisible, TReal32 aUnease)
	{
	TInt start = 0;
	while (start < aText.Length())
		{
		TInt end = start;
		TInt lastBreak = -1;
		TReal32 w = 0;
		while (end < aText.Length() && aText[end] != '\n')
			{
			if (aText[end] == ' ')
				{
				lastBreak = end;
				}
			w += Glyph(aFont, aText, end)->iAdv * aSize;
			if (w > aW && lastBreak > start)
				{
				end = lastBreak;
				break;
				}
			}
		if (aVisible > start)
			{
			DrawText(aFont, aX, aY, aSize, aText.Mid(start, Min(end, aVisible) - start), aColour, EAlignLeft, aUnease);
			}
		aY += aLeading;
		start = end;
		while (start < aText.Length() && (aText[start] == ' ' || aText[start] == '\n'))
			{
			start++;
			}
		}
	return aY;
	}

// End of File
