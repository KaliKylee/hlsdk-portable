//==========================================================================;
//
//  THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY
//  KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR
//  PURPOSE.
//
//  Copyright (c) 1992 - 1997  Microsoft Corporation.  All Rights Reserved.
//
//--------------------------------------------------------------------------;


#include <stdarg.h>
#include <stdio.h>

#include "extdll.h"
#include "util.h"
#include "wxdebug.h"

#include <tchar.h>

#ifdef _DEBUG

void WINAPI DbgInitModuleName(void);
void WINAPI DbgInitModuleSettings(void);
void WINAPI DbgInitGlobalSettings(void);
void WINAPI DbgInitLogTo(HKEY hKey);
void WINAPI DbgInitKeyLevels(HKEY hKey, DWORD *pdwTypes, DWORD *pdwLevel);



const INT iDEBUGINFO = 512;

HINSTANCE m_hInst;
TCHAR m_ModuleName[iDEBUGINFO];
BOOL m_bInit = FALSE;
HANDLE m_hOutput = INVALID_HANDLE_VALUE;
DWORD m_dwTypes = 0;
DWORD m_dwLevel = 0;

const TCHAR *m_pBaseKey = TEXT("SOFTWARE\\Debug");
const TCHAR *m_pGlobalKey = TEXT("GLOBAL");
TCHAR *pKeyNames[] =
{
    TEXT("Types"),
    TEXT("Level")
};


void WINAPI DbgInitialise(HINSTANCE hInst)
{
    if (!m_bInit)
    {
        m_bInit = TRUE;
        m_hInst = hInst;
        DbgInitModuleName();
        DbgInitModuleSettings();
        DbgInitGlobalSettings();
    }
}


void WINAPI DbgTerminate()
{
    if (m_bInit)
    {
        if (m_hOutput != INVALID_HANDLE_VALUE)
        {
            DBGASSERTEXECUTE(CloseHandle(m_hOutput));
            m_hOutput = INVALID_HANDLE_VALUE;
        }
        m_bInit = FALSE;
    }
}


void WINAPI DbgInitModuleName()
{
    TCHAR FullName[iDEBUGINFO];
    TCHAR *pName;

    GetModuleFileName(m_hInst,FullName,iDEBUGINFO);
    pName = _tcsrchr(FullName,'\\');
    if (pName == NULL)
    {
        pName = FullName;
    }
    else
    {
        pName++;
    }
    lstrcpy(m_ModuleName,pName);
}


void WINAPI DbgInitModuleSettings()
{
    LONG lReturn;
    TCHAR szInfo[iDEBUGINFO];
    HKEY hModuleKey;

    wsprintf(szInfo,TEXT("%s\\%s"),m_pBaseKey,m_ModuleName);

    lReturn = RegCreateKeyEx(HKEY_LOCAL_MACHINE,
                             szInfo,
                             (DWORD)0,
                             NULL,
                             (DWORD)0,
                             KEY_ALL_ACCESS,
                             NULL,
                             &hModuleKey,
                             NULL);

    if (lReturn != ERROR_SUCCESS)
    {
        DbgLogInfo(LOG_ERROR, 0, TEXT("Could not access module key"));
        return;
    }

    DbgInitLogTo(hModuleKey);
    DbgInitKeyLevels(hModuleKey, &m_dwTypes, &m_dwLevel);
    RegCloseKey(hModuleKey);
}


void WINAPI DbgInitGlobalSettings()
{
    LONG lReturn;
    TCHAR szInfo[iDEBUGINFO];
    HKEY hGlobalKey;
    DWORD dwTypes = 0;
    DWORD dwLevel = 0;

    wsprintf(szInfo,TEXT("%s\\%s"),m_pBaseKey,m_pGlobalKey);

    lReturn = RegCreateKeyEx(HKEY_LOCAL_MACHINE,
                             szInfo,
                             (DWORD)0,
                             NULL,
                             (DWORD)0,
                             KEY_ALL_ACCESS,
                             NULL,
                             &hGlobalKey,
                             NULL);

    if (lReturn != ERROR_SUCCESS)
    {
        DbgLogInfo(LOG_ERROR, 0, TEXT("Could not access GLOBAL module key"));
        return;
    }

    DbgInitKeyLevels(hGlobalKey, &dwTypes, &dwLevel);
    RegCloseKey(hGlobalKey);

    m_dwTypes |= dwTypes;
    if (dwLevel > m_dwLevel)
        m_dwLevel = dwLevel;
}


void WINAPI DbgInitLogTo(HKEY hKey)
{
    LONG  lReturn;
    DWORD dwKeyType;
    DWORD dwKeySize;
    TCHAR szFile[MAX_PATH] = {0};
    static const TCHAR cszKey[] = TEXT("LogToFile");

    dwKeySize = MAX_PATH;
    lReturn = RegQueryValueEx(
        hKey,
        cszKey,
        NULL,
        &dwKeyType,
        (LPBYTE) szFile,
        &dwKeySize);

    if (lReturn != ERROR_SUCCESS || dwKeyType != REG_SZ)
       {
       dwKeySize = 1;
       lReturn = RegSetValueEx(
            hKey,
            cszKey,
            (DWORD) 0,
            REG_SZ,
            (PBYTE)szFile,
            dwKeySize);
       }

    if (m_hOutput != INVALID_HANDLE_VALUE)
    {
       DBGASSERTEXECUTE(CloseHandle(m_hOutput));
       m_hOutput = INVALID_HANDLE_VALUE;
    }
    if (szFile[0] != 0)
    {
        if (!lstrcmpi(szFile, TEXT("Console")))
        {
            m_hOutput = GetStdHandle(STD_OUTPUT_HANDLE);
            if (m_hOutput == INVALID_HANDLE_VALUE)
            {
                AllocConsole();
                m_hOutput = GetStdHandle(STD_OUTPUT_HANDLE);
            }
            SetConsoleTitle (TEXT("Valve Debug Output"));
        } else if (szFile[0] &&
            lstrcmpi(szFile, TEXT("Debug")) &&
            lstrcmpi(szFile, TEXT("Debugger")) &&
            lstrcmpi(szFile, TEXT("Deb")))
        {
            m_hOutput = CreateFile(szFile, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (INVALID_HANDLE_VALUE != m_hOutput)
            {
                static const TCHAR cszBar[] = TEXT("\r\n\r\n=====DbgInitialize()=====\r\n\r\n");
                SetFilePointer (m_hOutput, 0, NULL, FILE_END);
                DbgOutString (cszBar);
            }
        }
    }
}


void WINAPI DbgInitKeyLevels(HKEY hKey, DWORD *pdwTypes, DWORD *pdwLevel)
{
    LONG lReturn;
    DWORD dwKeySize;
    DWORD dwKeyType;

    dwKeySize = sizeof(DWORD);
    lReturn = RegQueryValueEx(
        hKey,
        pKeyNames[0],
        NULL,
        &dwKeyType,
        (LPBYTE)pdwTypes,
        &dwKeySize );

    if (lReturn != ERROR_SUCCESS || dwKeyType != REG_DWORD)
    {
        *pdwTypes = 0;
        lReturn = RegSetValueEx(
            hKey,
            pKeyNames[0],
            (DWORD)0,
            REG_DWORD,
            (PBYTE)pdwTypes,
            sizeof(DWORD));

        if (lReturn != ERROR_SUCCESS)
        {
            DbgLogInfo(LOG_ERROR, 0, TEXT("Could not create subkey %s"),pKeyNames[0]);
            *pdwTypes = 0;
        }
    }

    dwKeySize = sizeof(DWORD);
    lReturn = RegQueryValueEx(
        hKey,
        pKeyNames[1],
        NULL,
        &dwKeyType,
        (LPBYTE)pdwLevel,
        &dwKeySize );

    if (lReturn != ERROR_SUCCESS || dwKeyType != REG_DWORD)
    {
        *pdwLevel = 0;
        lReturn = RegSetValueEx(
            hKey,
            pKeyNames[1],
            (DWORD)0,
            REG_DWORD,
            (PBYTE)pdwLevel,
            sizeof(DWORD));

        if (lReturn != ERROR_SUCCESS)
        {
            DbgLogInfo(LOG_ERROR, 0, TEXT("Could not create subkey %s"),pKeyNames[1]);
            *pdwLevel = 0;
        }
    }
}


void WINAPI DbgOutString(LPCTSTR psz)
{
    if (!m_bInit)
        return;
    if (m_hOutput != INVALID_HANDLE_VALUE) {
        UINT  cb = lstrlen(psz);
        DWORD dw;
        WriteFile (m_hOutput, psz, cb, &dw, NULL);
    } else {
        OutputDebugString (psz);
    }
}


void WINAPI DbgLogInfo(DWORD Type, DWORD Level, const TCHAR *pFormat,...)
{
    if (!m_bInit)
        return;
    if (((Type & m_dwTypes) == 0) || (m_dwLevel < Level))
        return;

    TCHAR szInfo[2000];

    va_list va;
    va_start(va, pFormat);

    wvsprintf(szInfo , pFormat, va);
    DbgOutString(szInfo);

    va_end(va);
}


void WINAPI DbgKernelAssert(const TCHAR *pCondition, const TCHAR *pFileName, INT iLine)
{
    if (!m_bInit)
        return;
	DbgLogInfo(LOG_ERROR, 0, TEXT(m_ModuleName));
    DbgLogInfo(LOG_ERROR, 0, TEXT(": Assertion FAILED (%s) at line %d in file %s\r\n"), pCondition, iLine, pFileName);
    DebugBreak();
}

#endif


