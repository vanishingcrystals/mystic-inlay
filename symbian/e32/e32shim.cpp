// E32SHIM.CPP
//
// The "operating system" side of the layer. This is the only C++ file allowed to own writable static data,
// because it stands in for the kernel and EUSER.DLL.
//

#include "e32base.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>

const TInt KCleanupMax = 512;

struct TShimState
	{
	TCleanupItem* iStack;
	TInt iTop;
	CActiveScheduler* iScheduler;
	CPeriodic* iTimers;
	};
LOCAL_D TShimState gShim;

// ---- User ------------------------------------------------------------------

void User::Leave(TInt aReason)
	{ throw XLeaveException(aReason); }
void User::LeaveNoMemory()
	{ Leave(KErrNoMemory); }
TInt User::LeaveIfError(TInt aReason)
	{
	if (aReason < 0)
		{
		Leave(aReason);
		}
	return aReason;
	}
TAny* User::LeaveIfNull(TAny* aPtr)
	{
	if (!aPtr)
		{
		LeaveNoMemory();
		}
	return aPtr;
	}
void User::Panic(const TDesC& aCategory, TInt aReason)
	{
	char text[128];
	snprintf(text, sizeof(text), "Program closed: MysticInlay\n%.*s %d", aCategory.Length(), (const char*)aCategory.Ptr(), aReason);
	fprintf(stderr, "%s\n", text);
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MYSTIC INLAY", text, NULL);
	exit(100);
	}
void User::Invariant()
	{ Panic(_L("USER"), 0); }
TAny* User::Alloc(TInt aSize)
	{ return malloc(aSize); }
TAny* User::AllocL(TInt aSize)
	{ return LeaveIfNull(malloc(aSize)); }
TAny* User::ReAllocL(TAny* aCell, TInt aSize)
	{ return LeaveIfNull(realloc(aCell, aSize)); }
void User::Free(TAny* aCell)
	{ free(aCell); }
TUint32 User::NTickCount()
	{ return SDL_GetTicks(); }
TUint64 User::FastCounter()
	{ return TUint64(double(SDL_GetPerformanceCounter()) * 1e6 / double(SDL_GetPerformanceFrequency())); }
void User::After(TInt aMicroSeconds)
	{ SDL_Delay(Max(0, aMicroSeconds) / 1000); }
void User::RequestComplete(TRequestStatus*& aStatus, TInt aReason)
	{
	*aStatus = aReason;
	aStatus = NULL;
	}
TAny* operator new(size_t aSize, TLeave)
	{ return User::AllocL(TInt(aSize)); }
void operator delete(TAny* aPtr, TLeave)
	{ User::Free(aPtr); }
TUint8* Mem::Copy(TAny* aTrg, const TAny* aSrc, TInt aLength)
	{
	memmove(aTrg, aSrc, aLength);
	return static_cast<TUint8*>(aTrg) + aLength;
	}
void Mem::Fill(TAny* aTrg, TInt aLength, TUint aChar)
	{ memset(aTrg, TInt(aChar), aLength); }
GLDEF_C void E32PanicArray(TInt aReason)
	{ User::Panic(_L("USER"), aReason); }

// ---- Descriptors -----------------------------------------------------------

const TUint8* TDesC8::Ptr() const
	{
	switch (Type())
		{
		case EPtrC:
			return static_cast<const TPtrC8*>(this)->iPtr;
		case EPtr:
			return static_cast<const TPtr8*>(this)->iPtr;
		case EBuf:
			return reinterpret_cast<const TUint8*>(this) + sizeof(TUint) + sizeof(TInt);
		default:	// EBufC: a literal
			break;
		}
	return reinterpret_cast<const TUint8*>(this) + sizeof(TUint);
	}
const TUint8& TDesC8::operator[](TInt aIndex) const
	{
	__ASSERT_ALWAYS(TUint(aIndex) < TUint(Length()), E32PanicArray(EDesIndex));
	return Ptr()[aIndex];
	}
TInt TDesC8::Compare(const TDesC8& aDes) const
	{
	const TInt n = Min(Length(), aDes.Length());
	const TInt r = memcmp(Ptr(), aDes.Ptr(), n);
	return r ? r : Length() - aDes.Length();
	}
TInt TDesC8::Locate(TUint8 aChar) const
	{
	for (TInt i = 0; i < Length(); i++)
		{
		if (Ptr()[i] == aChar)
			{
			return i;
			}
		}
	return KErrNotFound;
	}
TInt TDesC8::Find(const TDesC8& aDes) const
	{
	for (TInt i = 0; i + aDes.Length() <= Length(); i++)
		{
		if (memcmp(Ptr() + i, aDes.Ptr(), aDes.Length()) == 0)
			{
			return i;
			}
		}
	return KErrNotFound;
	}
TPtrC8 TDesC8::Left(TInt aLength) const
	{ return TPtrC8(Ptr(), Min(aLength, Length())); }
TPtrC8 TDesC8::Mid(TInt aPos) const
	{ return TPtrC8(Ptr() + Min(aPos, Length()), Max(0, Length() - aPos)); }
TPtrC8 TDesC8::Mid(TInt aPos, TInt aLength) const
	{ return TPtrC8(Ptr() + Min(aPos, Length()), Clamp(aLength, 0, Max(0, Length() - aPos))); }

TPtrC8::TPtrC8()
	{ Set(NULL, 0); }
TPtrC8::TPtrC8(const TDesC8& aDes)
	{ Set(aDes); }
TPtrC8::TPtrC8(const TText8* aString)
	{ Set(aString, TInt(strlen((const char*)aString))); }
TPtrC8::TPtrC8(const TUint8* aBuf, TInt aLength)
	{ Set(aBuf, aLength); }
void TPtrC8::Set(const TUint8* aBuf, TInt aLength)
	{
	iLength = (TUint(EPtrC) << KDesTypeShift) | TUint(aLength);
	iPtr = aBuf;
	}
void TPtrC8::Set(const TDesC8& aDes)
	{ Set(aDes.Ptr(), aDes.Length()); }
TPtr8::TPtr8(TUint8* aBuf, TInt aLength, TInt aMaxLength, TUint* aOwner)
	{
	iLength = (TUint(EPtr) << KDesTypeShift) | TUint(aLength);
	iMaxLength = aMaxLength;
	iPtr = aBuf;
	iOwner = aOwner;
	}
void TDes8::DoSetLen(TInt aLength)
	{
	DoSetLength(aLength);
	if (Type() == EPtr && static_cast<TPtr8*>(this)->iOwner)
		{
		TUint& owner = *static_cast<TPtr8*>(this)->iOwner;
		owner = (owner & ~KMaskDesLength8) | TUint(aLength);
		}
	}
TUint8* TDes8::WPtr()
	{ return const_cast<TUint8*>(Ptr()); }
void TDes8::Zero()
	{ DoSetLen(0); }
void TDes8::SetLength(TInt aLength)
	{
	__ASSERT_ALWAYS(aLength <= iMaxLength, E32PanicArray(EDesOverflow));
	DoSetLen(aLength);
	}
void TDes8::Copy(const TDesC8& aDes)
	{
	__ASSERT_ALWAYS(aDes.Length() <= iMaxLength, E32PanicArray(EDesOverflow));
	memmove(WPtr(), aDes.Ptr(), aDes.Length());
	DoSetLen(aDes.Length());
	}
void TDes8::Copy(const TText8* aString)
	{ Copy(TPtrC8(aString)); }
void TDes8::Append(TUint aChar)
	{
	__ASSERT_ALWAYS(Length() < iMaxLength, E32PanicArray(EDesOverflow));
	WPtr()[Length()] = TUint8(aChar);
	DoSetLen(Length() + 1);
	}
void TDes8::Append(const TDesC8& aDes)
	{
	__ASSERT_ALWAYS(Length() + aDes.Length() <= iMaxLength, E32PanicArray(EDesOverflow));
	memmove(WPtr() + Length(), aDes.Ptr(), aDes.Length());
	DoSetLen(Length() + aDes.Length());
	}
void TDes8::AppendNum(TInt aVal)
	{
	char num[16];
	snprintf(num, sizeof(num), "%d", aVal);
	Append(TPtrC8((const TText8*)num));
	}
void TDes8::Format(const TDesC8& aFmt, ...)
	{
	Zero();
	va_list list;
	va_start(list, aFmt);
	AppendFormatList(aFmt, list);
	va_end(list);
	}
void TDes8::Format(const TDesC8* aFmt, ...)
	{
	Zero();
	va_list list;
	va_start(list, aFmt);
	AppendFormatList(*aFmt, list);
	va_end(list);
	}
// %S takes a descriptor pointer; %d %u %x %c %f and widths behave as in C.
void TDes8::AppendFormatList(const TDesC8& aFmt, va_list aList)
	{
	const TInt len = aFmt.Length();
	for (TInt i = 0; i < len; i++)
		{
		const TUint8 ch = aFmt[i];
		if (ch != '%' || i + 1 >= len)
			{
			Append(ch);
			continue;
			}
		char spec[16];
		TInt n = 0;
		spec[n++] = '%';
		i++;
		while (i < len - 1 && n < 14 && strchr("0123456789.-+ ,", aFmt[i]))
			{
			spec[n++] = char(aFmt[i++]);
			}
		const TUint8 conv = aFmt[i];
		spec[n++] = char(conv);
		spec[n] = 0;
		char out[64];
		out[0] = 0;
		switch (conv)
			{
			case 'S':
				Append(*va_arg(aList, const TDesC8*));
				continue;
			case '%':
				Append('%');
				continue;
			case 'f':
				snprintf(out, sizeof(out), spec, va_arg(aList, double));
				break;
			default:
				snprintf(out, sizeof(out), spec, va_arg(aList, int));
				break;
			}
		Append(TPtrC8((const TText8*)out));
		}
	}

// HBufC8 is laid out like a TBuf8: length word, maximum length, then the data.
HBufC8* HBufC8::NewL(TInt aMaxLength)
	{
	HBufC8* self = static_cast<HBufC8*>(User::AllocL(TInt(sizeof(TUint)) * 2 + aMaxLength + 1));
	self->iLength = TUint(EBuf) << KDesTypeShift;
	self->iMax = aMaxLength;
	return self;
	}
HBufC8* HBufC8::NewLC(TInt aMaxLength)
	{
	HBufC8* self = NewL(aMaxLength);
	CleanupStack::PushL(static_cast<TAny*>(self));
	return self;
	}
TPtr8 HBufC8::Des()
	{ return TPtr8(iData, Length(), iMax, &iLength); }
void HBufC8::operator delete(TAny* aPtr)
	{ User::Free(aPtr); }

// ---- CBase and cleanup -----------------------------------------------------

CBase::~CBase()
	{
	}
TAny* CBase::operator new(size_t aSize, TLeave)
	{
	// see build.sh: must be compiled with -fno-lifetime-dse, or the zeroes may never be written
	return User::LeaveIfNull(calloc(1, aSize));
	}
TAny* CBase::operator new(size_t aSize)
	{ return operator new(aSize, ELeave); }
void CBase::operator delete(TAny* aPtr)
	{ User::Free(aPtr); }
void CBase::operator delete(TAny* aPtr, TLeave)
	{ User::Free(aPtr); }

LOCAL_C void DeleteCBase(TAny* aPtr)
	{ delete static_cast<CBase*>(aPtr); }

CTrapCleanup::CTrapCleanup()
	{
	}
CTrapCleanup* CTrapCleanup::New()
	{
	gShim.iStack = static_cast<TCleanupItem*>(malloc(sizeof(TCleanupItem) * KCleanupMax));
	return new CTrapCleanup;
	}
CTrapCleanup::~CTrapCleanup()
	{
	free(gShim.iStack);
	gShim.iStack = NULL;
	}
void CleanupStack::PushL(TCleanupItem aItem)
	{
	if (gShim.iTop >= KCleanupMax)
		{
		(*aItem.iOperation)(aItem.iPtr);
		User::LeaveNoMemory();
		}
	gShim.iStack[gShim.iTop++] = aItem;
	}
void CleanupStack::PushL(TAny* aPtr)
	{ PushL(TCleanupItem(&User::Free, aPtr)); }
void CleanupStack::PushL(CBase* aPtr)
	{ PushL(TCleanupItem(&DeleteCBase, aPtr)); }
void CleanupStack::Pop()
	{
	__ASSERT_ALWAYS(gShim.iTop > 0, User::Panic(_L("E32USER-CBase"), 64));
	gShim.iTop--;
	}
void CleanupStack::Pop(TInt aCount)
	{
	while (aCount--)
		{
		Pop();
		}
	}
void CleanupStack::Pop(TAny* aExpectedItem)
	{
	__ASSERT_ALWAYS(gShim.iTop > 0 && gShim.iStack[gShim.iTop - 1].iPtr == aExpectedItem, User::Panic(_L("E32USER-CBase"), 90));
	Pop();
	}
void CleanupStack::PopAndDestroy()
	{
	Pop();
	TCleanupItem item = gShim.iStack[gShim.iTop];
	(*item.iOperation)(item.iPtr);
	}
void CleanupStack::PopAndDestroy(TInt aCount)
	{
	while (aCount--)
		{
		PopAndDestroy();
		}
	}
void CleanupStack::PopAndDestroy(TAny* aExpectedItem)
	{
	__ASSERT_ALWAYS(gShim.iTop > 0 && gShim.iStack[gShim.iTop - 1].iPtr == aExpectedItem, User::Panic(_L("E32USER-CBase"), 90));
	PopAndDestroy();
	}
TInt CleanupStack::Mark()
	{ return gShim.iTop; }
void CleanupStack::UnwindTo(TInt aMark)
	{
	while (gShim.iTop > aMark)
		{
		PopAndDestroy();
		}
	}

// ---- Active objects --------------------------------------------------------

CActive::CActive(TInt aPriority) : iStatus(KErrNone), iActive(EFalse), iPriority(aPriority), iNext(NULL)
	{
	}
CActive::~CActive()
	{
	__ASSERT_ALWAYS(!iActive, User::Panic(_L("E32USER-CBase"), 40));
	if (gShim.iScheduler)
		{
		gShim.iScheduler->Remove(this);
		}
	}
void CActive::Cancel()
	{
	if (iActive)
		{
		DoCancel();
		iActive = EFalse;
		}
	}
void CActive::SetActive()
	{
	__ASSERT_ALWAYS(!iActive, User::Panic(_L("E32USER-CBase"), 42));
	iActive = ETrue;
	}
TInt CActive::RunError(TInt aError)
	{ return aError; }

CActiveScheduler::CActiveScheduler() : iHead(NULL), iLevel(0)
	{
	}
CActiveScheduler::~CActiveScheduler()
	{
	if (gShim.iScheduler == this)
		{
		gShim.iScheduler = NULL;
		}
	}
void CActiveScheduler::Install(CActiveScheduler* aScheduler)
	{ gShim.iScheduler = aScheduler; }
CActiveScheduler* CActiveScheduler::Current()
	{ return gShim.iScheduler; }
void CActiveScheduler::Add(CActive* aActive)
	{
	CActive** link = &gShim.iScheduler->iHead;
	while (*link && (*link)->iPriority >= aActive->iPriority)
		{
		link = &(*link)->iNext;
		}
	aActive->iNext = *link;
	*link = aActive;
	}
void CActiveScheduler::Remove(CActive* aActive)
	{
	for (CActive** link = &iHead; *link; link = &(*link)->iNext)
		{
		if (*link == aActive)
			{
			*link = aActive->iNext;
			return;
			}
		}
	}
TBool CActiveScheduler::RunIfReady()
	{
	for (CActive* active = iHead; active; active = active->iNext)
		{
		if (active->iActive && active->iStatus != KRequestPending)
			{
			active->iActive = EFalse;
			TRAPD(err, active->RunL());
			if (err != KErrNone && active->RunError(err) != KErrNone)
				{
				Error(err);
				}
			return ETrue;
			}
		}
	return EFalse;
	}
void CActiveScheduler::Start()
	{
	CActiveScheduler* self = gShim.iScheduler;
	const TInt level = ++self->iLevel;
	while (self->iLevel >= level)
		{
		self->WaitForAnyRequest();
		while (self->iLevel >= level && self->RunIfReady())
			{
			TimerQueue::PollAll();
			}
		}
	}
void CActiveScheduler::Stop()
	{ gShim.iScheduler->iLevel--; }
void CActiveScheduler::WaitForAnyRequest()
	{
	TimerQueue::PollAll();
	}
void CActiveScheduler::Error(TInt aError) const
	{ User::Panic(_L("E32USER-CBase"), aError); }

CPeriodic::CPeriodic(TInt aPriority) : CActive(aPriority), iDue(0), iInterval(0), iNextTimer(NULL)
	{
	}
CPeriodic* CPeriodic::NewL(TInt aPriority)
	{
	CPeriodic* self = new (ELeave) CPeriodic(aPriority);
	CActiveScheduler::Add(self);
	return self;
	}
CPeriodic::~CPeriodic()
	{ Cancel(); }
void CPeriodic::Start(TInt aDelayMicroSeconds, TInt aIntervalMicroSeconds, TCallBack aCallBack)
	{
	iDue = User::FastCounter() + aDelayMicroSeconds;
	iInterval = aIntervalMicroSeconds;
	iCallBack = aCallBack;
	iStatus = KRequestPending;
	TimerQueue::Add(this);
	SetActive();
	}
void CPeriodic::Poll()
	{
	if (IsActive() && iStatus == KRequestPending && User::FastCounter() >= iDue)
		{
		TRequestStatus* status = &iStatus;
		User::RequestComplete(status, KErrNone);
		}
	}
void CPeriodic::RunL()
	{
	const TUint64 now = User::FastCounter();
	iDue += iInterval;
	if (iDue < now)
		{
		iDue = now;
		}
	iStatus = KRequestPending;
	SetActive();
	iCallBack.CallBack();
	}
void CPeriodic::DoCancel()
	{ TimerQueue::Remove(this); }

void TimerQueue::Add(CPeriodic* aTimer)
	{
	aTimer->iNextTimer = gShim.iTimers;
	gShim.iTimers = aTimer;
	}
void TimerQueue::Remove(CPeriodic* aTimer)
	{
	for (CPeriodic** link = &gShim.iTimers; *link; link = &(*link)->iNextTimer)
		{
		if (*link == aTimer)
			{
			*link = aTimer->iNextTimer;
			return;
			}
		}
	}
void TimerQueue::PollAll()
	{
	for (CPeriodic* timer = gShim.iTimers; timer; timer = timer->iNextTimer)
		{
		timer->Poll();
		}
	}

// End of File
