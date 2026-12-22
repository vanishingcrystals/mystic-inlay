// E32BASE.H
//
// CBase, the cleanup stack, TRAP, active objects and timers.
// As on Symbian OS v9, a leave is carried by a C++ exception that only TRAP may catch. Application code never says try or throw.
//

#ifndef __E32BASE_H__
#define __E32BASE_H__

#include "e32std.h"

class CBase
	{
public:
	virtual ~CBase();
	TAny* operator new(size_t aSize, TLeave);		// zero-filled, leaves if out of memory
	TAny* operator new(size_t aSize);
	void operator delete(TAny* aPtr);
	void operator delete(TAny* aPtr, TLeave);
protected:
	inline CBase() {}
private:
	CBase(const CBase&);
	CBase& operator=(const CBase&);
	};

typedef void (*TCleanupOperation)(TAny*);

class TCleanupItem
	{
public:
	inline TCleanupItem(TCleanupOperation aOperation, TAny* aPtr) : iOperation(aOperation), iPtr(aPtr) {}
	inline TCleanupItem() : iOperation(NULL), iPtr(NULL) {}
private:
	TCleanupOperation iOperation;
	TAny* iPtr;
	friend class CleanupStack;
	};

class CTrapCleanup : public CBase
	{
public:
	static CTrapCleanup* New();
	~CTrapCleanup();
private:
	CTrapCleanup();
	};

class CleanupStack
	{
public:
	static void PushL(TAny* aPtr);
	static void PushL(CBase* aPtr);
	static void PushL(TCleanupItem aItem);
	static void Pop();
	static void Pop(TInt aCount);
	static void Pop(TAny* aExpectedItem);
	static void PopAndDestroy();
	static void PopAndDestroy(TInt aCount);
	static void PopAndDestroy(TAny* aExpectedItem);
	static TInt Mark();
	static void UnwindTo(TInt aMark);
	};

template <class T> class CleanupClose
	{
public:
	inline static void PushL(T& aRef) { CleanupStack::PushL(TCleanupItem(&Close, &aRef)); }
private:
	static void Close(TAny* aPtr) { (static_cast<T*>(aPtr))->Close(); }
	};
template <class T> inline void CleanupClosePushL(T& aRef)
	{ CleanupClose<T>::PushL(aRef); }

class XLeaveException
	{
public:
	inline XLeaveException(TInt aReason) : iR(aReason) {}
	inline TInt Reason() const { return iR; }
private:
	TInt iR;
	};

#define TRAP(_r, _s) \
	{ \
	TInt& __rref = _r; \
	__rref = KErrNone; \
	const TInt __mark = CleanupStack::Mark(); \
	try { _s; } \
	catch (XLeaveException& __l) { __rref = __l.Reason(); CleanupStack::UnwindTo(__mark); } \
	}
#define TRAPD(_r, _s) TInt _r; TRAP(_r, _s)
#define TRAP_IGNORE(_s) { TInt _ignore; TRAP(_ignore, _s); (void)_ignore; }

class CActive : public CBase
	{
public:
	enum TPriority { EPriorityIdle = -100, EPriorityLow = -20, EPriorityStandard = 0, EPriorityUserInput = 10, EPriorityHigh = 20 };
	~CActive();
	void Cancel();
	inline TBool IsActive() const { return iActive; }
	inline TInt Priority() const { return iPriority; }
protected:
	CActive(TInt aPriority);
	void SetActive();
	virtual void DoCancel() = 0;
	virtual void RunL() = 0;
	virtual TInt RunError(TInt aError);
public:
	TRequestStatus iStatus;
private:
	TBool iActive;
	TInt iPriority;
	CActive* iNext;
	friend class CActiveScheduler;
	};

// Co-operative scheduler: one thread, many active objects, highest priority first.
class CActiveScheduler : public CBase
	{
public:
	CActiveScheduler();
	~CActiveScheduler();
	static void Install(CActiveScheduler* aScheduler);
	static CActiveScheduler* Current();
	static void Add(CActive* aActive);
	static void Start();
	static void Stop();
	virtual void WaitForAnyRequest();
	virtual void Error(TInt aError) const;
private:
	TBool RunIfReady();
	void Remove(CActive* aActive);
private:
	CActive* iHead;
	TInt iLevel;
	friend class CActive;
	};

// Repeating timer. The callback runs from the active scheduler.
class CPeriodic : public CActive
	{
public:
	static CPeriodic* NewL(TInt aPriority);
	~CPeriodic();
	void Start(TInt aDelayMicroSeconds, TInt aIntervalMicroSeconds, TCallBack aCallBack);
	void Poll();
protected:
	void RunL();
	void DoCancel();
	CPeriodic(TInt aPriority);
private:
	TUint64 iDue;
	TInt iInterval;
	TCallBack iCallBack;
	CPeriodic* iNextTimer;
	friend class CActiveScheduler;
	friend class TimerQueue;
	};

class TimerQueue
	{
public:
	static void Add(CPeriodic* aTimer);
	static void Remove(CPeriodic* aTimer);
	static void PollAll();
	};

#endif	// __E32BASE_H__

// End of File
