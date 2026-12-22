// E32STD.H
//
// Descriptors, dynamic arrays, geometry, timers and the User class.
//

#ifndef __E32STD_H__
#define __E32STD_H__

#include "e32def.h"

const TInt KDesTypeShift = 28;
const TUint KMaskDesLength8 = 0x0fffffff;

// Descriptors carry their own length and never overrun: a write past MaxLength() is a panic, not a bug.
class TDesC8
	{
public:
	inline TInt Length() const { return TInt(iLength & KMaskDesLength8); }
	inline TInt Size() const { return Length(); }
	const TUint8* Ptr() const;
	const TUint8& operator[](TInt aIndex) const;
	TInt Compare(const TDesC8& aDes) const;
	inline TBool operator==(const TDesC8& aDes) const { return Compare(aDes) == 0; }
	inline TBool operator!=(const TDesC8& aDes) const { return Compare(aDes) != 0; }
	TInt Locate(TUint8 aChar) const;
	TInt Find(const TDesC8& aDes) const;
	class TPtrC8 Left(TInt aLength) const;
	class TPtrC8 Mid(TInt aPos) const;
	class TPtrC8 Mid(TInt aPos, TInt aLength) const;
protected:
	enum TType { EBufC, EPtrC, EPtr, EBuf };
	inline TDesC8() {}
	inline TInt Type() const { return TInt(iLength >> KDesTypeShift); }
	inline void DoSetLength(TInt aLength) { iLength = (iLength & ~KMaskDesLength8) | TUint(aLength); }
	TUint iLength;
	};

class TPtrC8 : public TDesC8
	{
public:
	TPtrC8();
	TPtrC8(const TDesC8& aDes);
	TPtrC8(const TText8* aString);
	TPtrC8(const TUint8* aBuf, TInt aLength);
	void Set(const TUint8* aBuf, TInt aLength);
	void Set(const TDesC8& aDes);
private:
	const TUint8* iPtr;
	friend class TDesC8;
	};

class TDes8 : public TDesC8
	{
public:
	inline TInt MaxLength() const { return iMaxLength; }
	TUint8* WPtr();
	void Zero();
	void SetLength(TInt aLength);
	void Copy(const TDesC8& aDes);
	void Copy(const TText8* aString);
	void Append(TUint aChar);
	void Append(const TDesC8& aDes);
	void AppendNum(TInt aVal);
	void Format(const TDesC8* aFmt, ...);
	void Format(const TDesC8& aFmt, ...);
	void AppendFormatList(const TDesC8& aFmt, va_list aList);
	inline TDes8& operator=(const TDesC8& aDes) { Copy(aDes); return *this; }
protected:
	inline TDes8() {}
	void DoSetLen(TInt aLength);		// also tells the heap descriptor behind a TPtr8
	TInt iMaxLength;
	};

template <TInt S> class TBuf8 : public TDes8
	{
public:
	inline TBuf8() { iLength = TUint(EBuf) << KDesTypeShift; iMaxLength = S; }
	inline TBuf8(const TDesC8& aDes) { iLength = TUint(EBuf) << KDesTypeShift; iMaxLength = S; Copy(aDes); }
	inline TBuf8(const TBuf8<S>& aDes) : TDes8() { iLength = TUint(EBuf) << KDesTypeShift; iMaxLength = S; Copy(aDes); }
	inline TBuf8<S>& operator=(const TDesC8& aDes) { Copy(aDes); return *this; }
	inline TBuf8<S>& operator=(const TBuf8<S>& aDes) { Copy(aDes); return *this; }
private:
	TUint8 iBuf[S + 1];
	};

class TPtr8 : public TDes8
	{
public:
	TPtr8(TUint8* aBuf, TInt aLength, TInt aMaxLength, TUint* aOwner = NULL);
private:
	TUint8* iPtr;
	TUint* iOwner;
	friend class TDesC8;
	friend class TDes8;
	};

// Heap descriptor. Allocate with NewL/NewLC, write through Des().
class HBufC8 : public TDesC8
	{
public:
	static HBufC8* NewL(TInt aMaxLength);
	static HBufC8* NewLC(TInt aMaxLength);
	TPtr8 Des();
	void operator delete(TAny* aPtr);
private:
	inline HBufC8() {}
	TInt iMax;
	TUint8 iData[1];
	friend class TDesC8;
	friend class TPtr8;
	};

template <TInt S> class TLitC8
	{
public:
	inline const TDesC8* operator&() const { return reinterpret_cast<const TDesC8*>(this); }
	inline operator const TDesC8&() const { return *reinterpret_cast<const TDesC8*>(this); }
	inline const TDesC8& operator()() const { return *reinterpret_cast<const TDesC8*>(this); }
public:
	TUint iTypeLength;
	TText8 iData[S];
	};

typedef TDesC8 TDesC;
typedef TPtrC8 TPtrC;
typedef TDes8 TDes;
typedef TPtr8 TPtr;
typedef HBufC8 HBufC;
#define TBuf TBuf8

#define _LIT8(name, s) const TLitC8<sizeof(s)> name = { sizeof(s) - 1, s }
#define _LIT(name, s) _LIT8(name, s)
#define _L8(s) (TPtrC8((const TText8*)(s)))
#define _L(s) _L8(s)
_LIT(KNullDesC, "");

class TPoint
	{
public:
	inline TPoint() : iX(0), iY(0) {}
	inline TPoint(TInt aX, TInt aY) : iX(aX), iY(aY) {}
	inline TBool operator==(const TPoint& aP) const { return iX == aP.iX && iY == aP.iY; }
	inline TPoint operator+(const TPoint& aP) const { return TPoint(iX + aP.iX, iY + aP.iY); }
	inline TPoint operator-(const TPoint& aP) const { return TPoint(iX - aP.iX, iY - aP.iY); }
public:
	TInt iX;
	TInt iY;
	};

class TSize
	{
public:
	inline TSize() : iWidth(0), iHeight(0) {}
	inline TSize(TInt aWidth, TInt aHeight) : iWidth(aWidth), iHeight(aHeight) {}
public:
	TInt iWidth;
	TInt iHeight;
	};

class TRect
	{
public:
	inline TRect() {}
	inline TRect(TInt aAx, TInt aAy, TInt aBx, TInt aBy) : iTl(aAx, aAy), iBr(aBx, aBy) {}
	inline TRect(const TPoint& aTl, const TSize& aSize) : iTl(aTl), iBr(aTl.iX + aSize.iWidth, aTl.iY + aSize.iHeight) {}
	inline TInt Width() const { return iBr.iX - iTl.iX; }
	inline TInt Height() const { return iBr.iY - iTl.iY; }
	inline TPoint Center() const { return TPoint((iTl.iX + iBr.iX) / 2, (iTl.iY + iBr.iY) / 2); }
	inline TBool Contains(const TPoint& aP) const { return aP.iX >= iTl.iX && aP.iX < iBr.iX && aP.iY >= iTl.iY && aP.iY < iBr.iY; }
	inline void Shrink(TInt aDx, TInt aDy) { iTl.iX += aDx; iTl.iY += aDy; iBr.iX -= aDx; iBr.iY -= aDy; }
	inline void Move(TInt aDx, TInt aDy) { iTl.iX += aDx; iBr.iX += aDx; iTl.iY += aDy; iBr.iY += aDy; }
public:
	TPoint iTl;
	TPoint iBr;
	};

class TRequestStatus
	{
public:
	inline TRequestStatus() : iStatus(0) {}
	inline TRequestStatus(TInt aVal) : iStatus(aVal) {}
	inline TInt operator=(TInt aVal) { return (iStatus = aVal); }
	inline TBool operator==(TInt aVal) const { return iStatus == aVal; }
	inline TBool operator!=(TInt aVal) const { return iStatus != aVal; }
	inline TInt Int() const { return iStatus; }
private:
	TInt iStatus;
	};

class TCallBack
	{
public:
	inline TCallBack() : iFunction(NULL), iPtr(NULL) {}
	inline TCallBack(TInt (*aFunction)(TAny* aPtr), TAny* aPtr) : iFunction(aFunction), iPtr(aPtr) {}
	inline TInt CallBack() const { return iFunction ? (*iFunction)(iPtr) : 0; }
public:
	TInt (*iFunction)(TAny* aPtr);
	TAny* iPtr;
	};

enum TLeave { ELeave };

class User
	{
public:
	static void Leave(TInt aReason);
	static void LeaveNoMemory();
	static TInt LeaveIfError(TInt aReason);
	static TAny* LeaveIfNull(TAny* aPtr);
	static void Panic(const TDesC& aCategory, TInt aReason);
	static void Invariant();
	static TAny* Alloc(TInt aSize);
	static TAny* AllocL(TInt aSize);
	static TAny* ReAllocL(TAny* aCell, TInt aSize);
	static void Free(TAny* aCell);
	static TUint32 NTickCount();
	static TUint64 FastCounter();		// microseconds
	static void After(TInt aMicroSeconds);
	static void RequestComplete(TRequestStatus*& aStatus, TInt aReason);
	};

TAny* operator new(size_t aSize, TLeave);
void operator delete(TAny* aPtr, TLeave);

class Mem
	{
public:
	static TUint8* Copy(TAny* aTrg, const TAny* aSrc, TInt aLength);
	static void Fill(TAny* aTrg, TInt aLength, TUint aChar);
	inline static void FillZ(TAny* aTrg, TInt aLength) { Fill(aTrg, aLength, 0); }
	};

#define __ASSERT_ALWAYS(c, p) (void)((c) || ((p), 0))
#ifdef _DEBUG
#define __ASSERT_DEBUG(c, p) __ASSERT_ALWAYS(c, p)
#else
#define __ASSERT_DEBUG(c, p)
#endif

GLREF_C void E32PanicArray(TInt aReason);
enum TE32UserPanic { EArrayIndex = 130, EArrayRemove = 131, EDesOverflow = 11, EDesIndex = 21 };

template <class T, TInt S> class TFixedArray
	{
public:
	inline T& operator[](TInt aIndex) { __ASSERT_ALWAYS(TUint(aIndex) < TUint(S), E32PanicArray(EArrayIndex)); return iRep[aIndex]; }
	inline const T& operator[](TInt aIndex) const { __ASSERT_ALWAYS(TUint(aIndex) < TUint(S), E32PanicArray(EArrayIndex)); return iRep[aIndex]; }
	inline TInt Count() const { return S; }
	inline T* Begin() { return iRep; }
	inline const T* Begin() const { return iRep; }
	inline void Reset() { Mem::FillZ(iRep, sizeof(iRep)); }
private:
	T iRep[S];
	};

// Growable array of plain T-class elements. Close() before it goes out of scope; it has no destructor, as on the phone.
template <class T> class RArray
	{
public:
	inline RArray() : iCount(0), iAllocated(0), iEntries(NULL) {}
	inline void Close() { Reset(); }
	inline void Reset() { User::Free(iEntries); iEntries = NULL; iCount = iAllocated = 0; }
	inline void ResetKeep() { iCount = 0; }
	inline TInt Count() const { return iCount; }
	inline T& operator[](TInt aIndex) { __ASSERT_ALWAYS(TUint(aIndex) < TUint(iCount), E32PanicArray(EArrayIndex)); return iEntries[aIndex]; }
	inline const T& operator[](TInt aIndex) const { __ASSERT_ALWAYS(TUint(aIndex) < TUint(iCount), E32PanicArray(EArrayIndex)); return iEntries[aIndex]; }
	void ReserveL(TInt aCount)
		{
		if (aCount > iAllocated)
			{
			const TInt newSize = Max(aCount, iAllocated * 2 + 8);
			iEntries = static_cast<T*>(User::ReAllocL(iEntries, newSize * TInt(sizeof(T))));
			iAllocated = newSize;
			}
		}
	void AppendL(const T& aEntry)
		{
		ReserveL(iCount + 1);
		Mem::Copy(iEntries + iCount++, &aEntry, sizeof(T));		// elements move as bits, never by operator=
		}
	void InsertL(const T& aEntry, TInt aPos)
		{
		AppendL(aEntry);
		for (TInt i = iCount - 1; i > aPos; i--)
			{
			Mem::Copy(iEntries + i, iEntries + i - 1, sizeof(T));
			}
		Mem::Copy(iEntries + aPos, &aEntry, sizeof(T));
		}
	void Remove(TInt aIndex)
		{
		__ASSERT_ALWAYS(TUint(aIndex) < TUint(iCount), E32PanicArray(EArrayRemove));
		for (TInt i = aIndex; i < iCount - 1; i++)
			{
			Mem::Copy(iEntries + i, iEntries + i + 1, sizeof(T));
			}
		iCount--;
		}
	inline T* Begin() { return iEntries; }
	inline const T* Begin() const { return iEntries; }
private:
	TInt iCount;
	TInt iAllocated;
	T* iEntries;
	};

template <class T> class RPointerArray
	{
public:
	inline RPointerArray() {}
	inline void Close() { iRep.Close(); }
	inline void Reset() { iRep.Reset(); }
	inline TInt Count() const { return iRep.Count(); }
	inline T* operator[](TInt aIndex) const { return iRep[aIndex]; }
	inline void AppendL(T* aEntry) { iRep.AppendL(aEntry); }
	inline void Remove(TInt aIndex) { iRep.Remove(aIndex); }
	void ResetAndDestroy()
		{
		for (TInt i = 0; i < iRep.Count(); i++)
			{
			delete iRep[i];
			}
		iRep.Reset();
		}
private:
	RArray<T*> iRep;
	};

#endif	// __E32STD_H__

// End of File
