#ifndef __WXDEBUG__
#define __WXDEBUG__

#ifdef _DEBUG


enum
{
	LOG_TRACE		= 0x00000001,
    LOG_ENTRY		= 0x00000002,
    LOG_EXIT		= 0x00000004,
    LOG_MEMORY		= 0x00000008,
    LOG_ERROR		= 0x00000010,
	LOG_UNUSED0		= 0x00000020,
	LOG_UNUSED1		= 0x00000040,
	LOG_UNUSED2		= 0x00000080,
	LOG_CHUM		= 0x00000100,
	LOG_LEECH		= 0x00000200,
	LOG_ICHTHYOSAUR = 0x00000400,
};


void WINAPI DbgInitialise(HINSTANCE hInst);
void WINAPI DbgTerminate();
void WINAPI DbgKernelAssert(const TCHAR *pCondition,const TCHAR *pFileName,INT iLine);
void WINAPI DbgLogInfo(DWORD Type,DWORD Level,const TCHAR *pFormat,...);
void WINAPI DbgOutString(LPCTSTR psz);


#define DBGASSERT(_x_) \
    if (!(_x_)) \
        DbgKernelAssert(TEXT(#_x_),TEXT(__FILE__),__LINE__)

#define DBGBREAK(_x_)                   \
    DbgKernelAssert(TEXT(#_x_),TEXT(__FILE__),__LINE__)

#define DBGASSERTEXECUTE(_x_) DBGASSERT(_x_)

#define DBGLOG(_x_) DbgLogInfo _x_

#define DBGOUT(_x_) DbgOutString(_x_)

#define ValidateReadPtr(p,cb) \
    {if(IsBadReadPtr((PVOID)p,cb) == TRUE) \
        DBGBREAK("Invalid read pointer");}

#define ValidateWritePtr(p,cb) \
    {if(IsBadWritePtr((PVOID)p,cb) == TRUE) \
        DBGBREAK("Invalid write pointer");}

#define ValidateReadWritePtr(p,cb) \
    {ValidateReadPtr(p,cb) ValidateWritePtr(p,cb)}

#define ValidateStringPtr(p) \
    {if(IsBadStringPtr((LPCTSTR)p,INFINITE) == TRUE) \
        DBGBREAK("Invalid string pointer");}

#define ValidateStringPtrA(p) \
    {if(IsBadStringPtrA((LPCSTR)p,INFINITE) == TRUE) \
        DBGBREAK("Invalid ANSII string pointer");}

#define ValidateStringPtrW(p) \
    {if(IsBadStringPtrW((LPCWSTR)p,INFINITE) == TRUE) \
        DBGBREAK("Invalid UNICODE string pointer");}

#else

#define DBGASSERT(_x_)
#define DBGBREAK(_x_)
#define DBGASSERTEXECUTE(_x_) _x_
#define DBGLOG(_x_)
#define DBGOUT(_x_)
#define ValidateReadPtr(p,cb)
#define ValidateWritePtr(p,cb)
#define ValidateReadWritePtr(p,cb)
#define ValidateStringPtr(p)
#define ValidateStringPtrA(p)
#define ValidateStringPtrW(p)

#endif


#ifndef REMIND

    #define REMINDQUOTE(x) #x
    #define REMINDQQUOTE(y) REMINDQUOTE(y)
    #define REMIND(str) __FILE__ "(" REMINDQQUOTE(__LINE__) ") :  " str
#endif

#endif


