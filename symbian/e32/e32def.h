// E32DEF.H
//
// Basic types and macros for the Symbian-style layer MYSTIC INLAY is written against.
// This is an original, minimal re-implementation for Win32/Linux. No Symbian SDK source is used.
//

#ifndef __E32DEF_H__
#define __E32DEF_H__

#include <stdarg.h>
#include <stddef.h>

typedef void TAny;
typedef signed char TInt8;
typedef unsigned char TUint8;
typedef short int TInt16;
typedef unsigned short int TUint16;
typedef int TInt32;
typedef unsigned int TUint32;
typedef signed int TInt;
typedef unsigned int TUint;
typedef long long TInt64;
typedef unsigned long long TUint64;
typedef float TReal32;
typedef double TReal64;
typedef double TReal;
typedef unsigned char TText8;
typedef TText8 TText;		// narrow build
typedef int TBool;

#define ETrue 1
#define EFalse 0
#define TRUE_L ETrue

#define IMPORT_C
#define EXPORT_C
#define LOCAL_C static
#define LOCAL_D static
#define GLDEF_C
#define GLREF_C extern
#define NONSHARABLE_CLASS(x) class x

const TInt KErrNone = 0;
const TInt KErrNotFound = -1;
const TInt KErrGeneral = -2;
const TInt KErrCancel = -3;
const TInt KErrNoMemory = -4;
const TInt KErrNotSupported = -5;
const TInt KErrArgument = -6;
const TInt KErrOverflow = -9;
const TInt KErrInUse = -14;
const TInt KErrCorrupt = -20;
const TInt KErrEof = -25;
const TInt KRequestPending = (-0x7fffffff);
const TInt KMaxTInt = 0x7fffffff;
const TInt KMinTInt = -KMaxTInt - 1;

template <class T> inline T Min(T aLeft, T aRight)
	{ return (aLeft < aRight ? aLeft : aRight); }
template <class T> inline T Max(T aLeft, T aRight)
	{ return (aLeft < aRight ? aRight : aLeft); }
template <class T> inline T Abs(T aVal)
	{ return (aVal < 0 ? -aVal : aVal); }
template <class T> inline T Clamp(T aVal, T aLow, T aHigh)
	{ return (aVal < aLow ? aLow : (aVal > aHigh ? aHigh : aVal)); }

#endif	// __E32DEF_H__

// End of File
