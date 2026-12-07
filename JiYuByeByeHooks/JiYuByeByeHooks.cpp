
// JiYuKillerVirus.cpp : 定义 DLL 应用程序的导出函数。
//

#include "stdafx.h"
#include "JiYuByeByeHooks.h"
#include "resource.h"
#include "StringHlp.h"
#include "StringSplit.h"
#include "mhook-lib/mhook.h"
#include <list>
#include <string>
#include <time.h>
#include <stdio.h>
#include <Shlwapi.h>
#include <ShellAPI.h>
#include <CommCtrl.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <TlHelp32.h>
#include <vector>
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#define TIMER_WATCH_DOG_SRV 10011
#define TIMER_AUTO_HIDE 10012
#define TIMER_COUNTDOWN_TICK 10013
#define TIMER_LIGNT_DELAY1 10014
#define TIMER_LIGNT_DELAY2 10015
#define TIMER_CONN_SYNC 10016

#define DirectorySeparatorChar L'\\'
#define AltDirectorySeparatorChar  L'/'
#define VolumeSeparatorChar  L':'

#define IDC_SW_STATUS_FAKEFULL 20001
#define IDC_SW_STATUS_LOCKED 20002
#define IDC_SW_STATUS_MAIN 20003
#define IDC_SW_STATUS_MAIN_OUT 20004
#define IDC_SW_STATUS_MAIN_FLASH 20005
#define IDC_SW_STATUS_RB_FLASH 20006
#define IDC_SW_STATUS_RB 20007
#define IDC_SW_STATUS_RB_FAIL 20008
#define IDC_SW_STATUS_RB_FAIL_FLASH 20009
#define IDC_SW_STATUS_RB_FLASH_FAST 20010

#define IDM_TOPMOST 25600
#define IDM_FULL 25601
#define IDM_HELP_GB 25602
#define IDM_CLOSE_GB 25603
#define IDM_HELP_GB2 25604

#define INVALID_HHOOK_MOUSE 0x0001
#define INVALID_HHOOK_KEYBOARD 0x0002

using namespace std;

extern HINSTANCE hInst;

WNDPROC jiYuWndProc;
WNDPROC jiYuTDDeskWndProc;
list<HWND>  jiYuWnds;
list<HWND>  jiYuWndCanSize;
HWND jiYuGBWnd = NULL;
HWND jiYuGBDeskRdWnd = NULL;
HWND jiYuGBToolWnd = NULL;
int jiYuGBToolHeight = 0;

enum jiYuVersions {
	jiYuVersionsAuto,
	jiYuVersions40,
	jiYuVersions402016HH,
};
jiYuVersions jiYuVersion = jiYuVersionsAuto;

HWND hWndMsgCenter = NULL;
HWND hListBoxStatus = NULL;

HWND desktopWindow, fakeDesktopWindow;
HWND mainWindow;

HMENU hMenuGb = NULL;
HMENU hMenuGbP;
HANDLE hThreadMain = NULL;
LRESULT hWndOpConformRs = 0;
LRESULT hWndOutOfControlConformRs = 0;
INT screenWidth, screenHeight;
bool outlineEndJiy = false;
HWND hWndOpConformNoBtn = NULL;
bool bandAllRunOp = false, allowNextRunOp = false, allowAllRunOp  = false, ProhibitKillProcess = false, ProhibitCloseWindow = false;
bool allowMonitor = false, fakeMonitor = false, allowControl = false, allowGbTop = false, fakeFull = false, gbFullManual = false,
doNotShowVirusWindow = true, forceDisableWatchDog = false;
WCHAR fakeMonitorImage[MAX_PATH] = { 0 };
bool spoofDeviceNameEnabled = false, spoofUserNameEnabled = false, spoofMacEnabled = false, spoofMacValid = false;
bool hideAppList = false, hideWebList = false;
WCHAR spoofDeviceName[64] = { 0 };
WCHAR realDeviceName[64] = { 0 };
WCHAR spoofUserName[64] = { 0 };
WCHAR spoofMacStr[32] = { 0 };
BYTE spoofMacBytes[6] = { 0 };
void* g_pPassiveNameTx = NULL;
void* g_pPassiveNameVtable = NULL;
void* g_pDerivedNameVtable = NULL;
void* g_origPassiveNameOnReceive = NULL;
void* g_origPassiveNameOnTimeout = NULL;
WCHAR g_lastSentJyInfo[320] = { 0 };
DWORD g_lastThumbTick = 0;
DWORD g_lastNameTxScanTick = 0;
DWORD g_radarTickScreen = 0, g_radarTickControl = 0, g_radarTickApp = 0, g_radarTickWeb = 0, g_radarTickRun = 0, g_radarTickPower = 0, g_radarTickLock = 0;
CRITICAL_SECTION fakeScreenLock;
CRITICAL_SECTION spoofDCLock;
CRITICAL_SECTION spoofIdLock;
CRITICAL_SECTION procEnumLock;
struct ProcSnapSlot { HANDLE hSnap; DWORD count; };
ProcSnapSlot g_procSnapSlots[32] = { 0 };
int g_procSnapNextIdx = 0;
bool fakeLocksInited = false;
ULONG_PTR gdiplusToken = 0;
bool gdiplusInited = false;
HDC fakeScreenDC = NULL;
HBITMAP fakeScreenBmp = NULL;
HBITMAP fakeScreenOldBmp = NULL;
int fakeScreenW = 0, fakeScreenH = 0;
std::vector<HDC> spoofSourceDCs;
bool isLocked = false, gbCurrentIsTop = false, isGbFounded = false;
std::list<std::wstring> runOPWhiteList;
bool forceKill = false;
int wdCount = 0;
WCHAR mainIniPath[MAX_PATH];
WCHAR mainFullPath[MAX_PATH];
WCHAR mainDir[MAX_PATH];
WCHAR currOpCfPath[MAX_PATH];
WCHAR currOpCfPararm[MAX_PATH];
HWND gbWindow = NULL;
DWORD currentPid = 0;

fnTDAjustCreateInstance faTDAjustCreateInstance = NULL;

fnUnLockLocalInput UnLockLocalInput = NULL;
fnSetWindowPos raSetWindowPos = NULL;
fnMoveWindow raMoveWindow = NULL;
fnSetForegroundWindow raSetForegroundWindow = NULL;
fnBringWindowToTop faBringWindowToTop = NULL;
fnDeviceIoControl raDeviceIoControl = NULL;
fnCreateFileA faCreateFileA = NULL;
fnCreateFileW faCreateFileW = NULL;
fnSetWindowsHookExA faSetWindowsHookExA = NULL;
fnDeferWindowPos faDeferWindowPos = NULL;
fnSendInput faSendInput = NULL;
fnmouse_event famouse_event = NULL;
fnChangeDisplaySettingsW faChangeDisplaySettingsW = NULL;
fnTDDeskCreateInstance faTDDeskCreateInstance = NULL;
fnSetWindowLongA faSetWindowLongA = NULL;
fnSetWindowLongW faSetWindowLongW = NULL;
fnShowWindow faShowWindow = NULL;
fnExitWindowsEx faExitWindowsEx = NULL;
fnShellExecuteW faShellExecuteW = NULL;
fnShellExecuteExW faShellExecuteExW = NULL;
fnCreateProcessA faCreateProcessA = NULL;
fnCreateProcessW faCreateProcessW = NULL;
fnDwmEnableComposition faDwmEnableComposition = NULL;
fnWinExec faWinExec = NULL;
fnCallNextHookEx faCallNextHookEx = NULL;
fnGetDesktopWindow faGetDesktopWindow = NULL;
fnGetWindowDC faGetWindowDC = NULL;
fnGetDC faGetDC = NULL;
fnGetDCEx faGetDCEx = NULL;
fnReleaseDC faReleaseDC = NULL;
fnDeleteDC faDeleteDC = NULL;
fnBitBlt faBitBlt = NULL;
fnStretchBlt faStretchBlt = NULL;
fnEncodeToJPEGBuffer faEncodeToJPEGBuffer = NULL;
fnGetForegroundWindow faGetForegroundWindow = NULL;
fnCreateDCA faCreateDCA = NULL;
fnCreateDCW faCreateDCW = NULL;
fnEnableMenuItem faEnableMenuItem = NULL;
fnSetClassLongA faSetClassLongA = NULL;
fnSetClassLongW faSetClassLongW = NULL;
fnUnhookWindowsHookEx faUnhookWindowsHookEx = NULL;
fnPostMessageW  faPostMessageW = NULL;
fnSendMessageW faSendMessageW = NULL;
fnTerminateProcess faTerminateProcess = NULL;
fnFilterConnectCommunicationPort faFilterConnectCommunicationPort = NULL;
fnGetComputerNameW faGetComputerNameW = NULL;
fnGetComputerNameA faGetComputerNameA = NULL;
fnGetComputerNameExW faGetComputerNameExW = NULL;
fnGetComputerNameExA faGetComputerNameExA = NULL;
fnGetUserNameW faGetUserNameW = NULL;
fnGetUserNameA faGetUserNameA = NULL;
fnGetAdaptersInfo faGetAdaptersInfo = NULL;
fnPassiveNameStartup faPassiveNameStartup = NULL;
fnPassiveNameSetName faPassiveNameSetName = NULL;
fnPassiveNameNotifyChanged faPassiveNameNotifyChanged = NULL;
fnPassiveNameOnReceive faPassiveNameOnReceive = NULL;
fnPassiveNameShutdown faPassiveNameShutdown = NULL;
fnPassiveNameDtor faPassiveNameDtor = NULL;
fnSendApplicationList faSendApplicationList = NULL;
fnSendWebSiteList faSendWebSiteList = NULL;
fnSendThumbnail faSendThumbnail = NULL;
fnScreenBroadcastActiveCreate faScreenBroadcastActiveCreate = NULL;
fnProcess32FirstW faProcess32FirstW = NULL;
fnProcess32NextW faProcess32NextW = NULL;


bool loaded = false;

HHOOK g_hhook = NULL;

HMODULE hLibTDMaster;

BOOL hk1 = 0, hk2 = 0, hk3 = 0, hk4 = 0,
hk5 = 0, hk6 = 0, hk7 = 0, hk8 = 0,
hk9 = 0, hk10 = 0, hk11 = 0, hk12 = 0,
hk13 = 0, hk14 = 0, hk15 = 0, hk16 = 0,
hk17 = 0, hk18 = 0, hk19 = 0, hk20 = 0,
hk21 = 0, hk22 = 0, hk23 = 0, hk24 = 0,
hk25 = 0, hk26 = 0, hk27 = 0, hk28 = 0,
hk29 = 0, hk30 = 0, hk31 = 0, hk32 = 0,
hk33 = 0, hk34 = 0, hk35 = 0, hk36 = 0,
hk37 = 0, hk38 = 0, hk39 = 0, hk40 = 0,
hk41 = 0, hk42 = 0, hk43 = 0, hk44 = 0,
hk45 = 0, hk46 = 0, hk47 = 0, hk48 = 0,
hk49 = 0, hk50 = 0, hk51 = 0, hk52 = 0,
hk53 = 0, hk54 = 0, hk55 = 0, hk56 = 0,
hk57 = 0, hk58 = 0, hk59 = 0, hk60 = 0,
hk61 = 0, hk62 = 0, hk63 = 0, hk64 = 0,
hk65 = 0, hk66 = 0;

void VEnsureFakeLocks() {
	if (!fakeLocksInited) {
		InitializeCriticalSection(&fakeScreenLock);
		InitializeCriticalSection(&spoofDCLock);
		InitializeCriticalSection(&spoofIdLock);
		InitializeCriticalSection(&procEnumLock);
		fakeLocksInited = true;
	}
}
void VAddSpoofDC(HDC dc) {
	if (!dc) return;
	VEnsureFakeLocks();
	EnterCriticalSection(&spoofDCLock);
	for (size_t i = 0; i < spoofSourceDCs.size(); ++i) {
		if (spoofSourceDCs[i] == dc) {
			LeaveCriticalSection(&spoofDCLock);
			return;
		}
	}
	if (spoofSourceDCs.size() >= 256)
		spoofSourceDCs.erase(spoofSourceDCs.begin());
	spoofSourceDCs.push_back(dc);
	LeaveCriticalSection(&spoofDCLock);
}
void VRemoveSpoofDC(HDC dc) {
	if (!dc || !fakeLocksInited) return;
	EnterCriticalSection(&spoofDCLock);
	for (size_t i = 0; i < spoofSourceDCs.size(); ++i) {
		if (spoofSourceDCs[i] == dc) {
			spoofSourceDCs.erase(spoofSourceDCs.begin() + i);
			break;
		}
	}
	LeaveCriticalSection(&spoofDCLock);
}
bool VIsSpoofDC(HDC dc) {
	if (!dc) return false;
	if (fakeLocksInited) {
		EnterCriticalSection(&spoofDCLock);
		for (size_t i = 0; i < spoofSourceDCs.size(); ++i) {
			if (spoofSourceDCs[i] == dc) {
				LeaveCriticalSection(&spoofDCLock);
				return true;
			}
		}
		LeaveCriticalSection(&spoofDCLock);
	}
	HWND w = WindowFromDC(dc);
	if (w != NULL && (w == desktopWindow || (fakeDesktopWindow && w == fakeDesktopWindow)))
		return true;
	return false;
}
bool VParseMacAddress(LPCWSTR str, BYTE outBytes[6]) {
	if (!str || str[0] == L'\0') return false;
	BYTE tmp[6] = { 0 };
	int nibbleCount = 0;
	for (LPCWSTR p = str; *p != L'\0'; ++p) {
		WCHAR c = *p;
		if (c == L':' || c == L'-' || c == L' ') continue;
		int v = -1;
		if (c >= L'0' && c <= L'9') v = c - L'0';
		else if (c >= L'a' && c <= L'f') v = 10 + (c - L'a');
		else if (c >= L'A' && c <= L'F') v = 10 + (c - L'A');
		else return false;
		if (nibbleCount >= 12) return false;
		if ((nibbleCount & 1) == 0) tmp[nibbleCount >> 1] = (BYTE)(v << 4);
		else tmp[nibbleCount >> 1] |= (BYTE)v;
		nibbleCount++;
	}
	if (nibbleCount != 12) return false;
	memcpy(outBytes, tmp, 6);
	return true;
}
BOOL VWriteWideOutput(LPCWSTR src, LPWSTR lpBuffer, LPDWORD nSize, bool includeNullOnSuccess, DWORD errInsufficient) {
	if (!nSize) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	DWORD len = (DWORD)wcslen(src);
	DWORD needed = len + 1;
	if (!lpBuffer || *nSize < needed) {
		*nSize = needed;
		SetLastError(errInsufficient);
		return FALSE;
	}
	wcscpy_s(lpBuffer, *nSize, src);
	*nSize = includeNullOnSuccess ? needed : len;
	return TRUE;
}
BOOL VWriteAnsiOutput(LPCWSTR src, LPSTR lpBuffer, LPDWORD nSize, bool includeNullOnSuccess, DWORD errInsufficient) {
	if (!nSize) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	int req = WideCharToMultiByte(CP_ACP, 0, src, -1, NULL, 0, NULL, NULL);
	if (req <= 0) {
		SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	DWORD needed = (DWORD)req;
	if (!lpBuffer || *nSize < needed) {
		*nSize = needed;
		SetLastError(errInsufficient);
		return FALSE;
	}
	int written = WideCharToMultiByte(CP_ACP, 0, src, -1, lpBuffer, (int)*nSize, NULL, NULL);
	if (written <= 0) return FALSE;
	*nSize = includeNullOnSuccess ? (DWORD)written : (DWORD)(written - 1);
	return TRUE;
}
bool VResolveSlotTarget(DWORD slotAddr, void* expectedFn) {
	if (!slotAddr || !expectedFn) return false;
	__try {
		if ((void*)slotAddr == expectedFn) return true;
		BYTE* code = (BYTE*)slotAddr;
		// Check 6-byte import jump thunk: FF 25 <imm32>
		if (code[0] == 0xFF && code[1] == 0x25) {
			void** pIat = *(void***)(code + 2);
			if (pIat && *pIat == expectedFn) return true;
		}
		// Check relative E9 jump
		if (code[0] == 0xE9) {
			LONG rel = *(LONG*)(code + 1);
			void* target = (void*)(code + 5 + rel);
			if (target == expectedFn) return true;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
	}
	return false;
}
void VResolveDerivedNameVtable() {
	if (g_pDerivedNameVtable || !g_origPassiveNameOnReceive || !g_origPassiveNameOnTimeout) return;
	HMODULE hMainExe = GetModuleHandleW(NULL);
	if (!hMainExe) return;
	BYTE* base = (BYTE*)hMainExe;
	__try {
		IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
		if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
		IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE) return;
		DWORD imgSize = nt->OptionalHeader.SizeOfImage;
		MEMORY_BASIC_INFORMATION mbi = { 0 };
		BYTE* addr = base;
		BYTE* endAddr = base + imgSize;
		while (addr < endAddr && VirtualQuery(addr, &mbi, sizeof(mbi)) == sizeof(mbi)) {
			if (mbi.State == MEM_COMMIT &&
				(mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) &&
				!(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
				BYTE* rStart = (BYTE*)mbi.BaseAddress;
				SIZE_T rSize = mbi.RegionSize;
				if (rStart + rSize > endAddr) rSize = (SIZE_T)(endAddr - rStart);
				for (SIZE_T off = 0x0C; off + 4 <= rSize; off += 4) {
					DWORD slot3 = *(DWORD*)(rStart + off);
					if (slot3 >= (DWORD)base && slot3 < (DWORD)endAddr) {
						if (VResolveSlotTarget(slot3, g_origPassiveNameOnReceive)) {
							DWORD* pVtbl = (DWORD*)(rStart + off - 0x0C);
							if (VResolveSlotTarget(pVtbl[1], g_origPassiveNameOnTimeout)) {
								g_pDerivedNameVtable = (void*)pVtbl;
								return;
							}
						}
					}
				}
			}
			BYTE* next = (BYTE*)mbi.BaseAddress + mbi.RegionSize;
			if (next <= addr) break;
			addr = next;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
	}
}
bool VIsPassiveNameVtablePtr(void* vtbl) {
	if (!vtbl) return false;
	if (g_pPassiveNameVtable && vtbl == g_pPassiveNameVtable) return true;
	if (g_pDerivedNameVtable && vtbl == g_pDerivedNameVtable) return true;
	return false;
}
bool VIsAddressInModule(void* addr, LPCWSTR modName) {
	if (!addr || !modName) return false;
	HMODULE hTarget = GetModuleHandleW(modName);
	if (!hTarget) return false;
	HMODULE hCaller = NULL;
	if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)addr, &hCaller)) {
		return hCaller == hTarget;
	}
	return false;
}
bool VTryReadPassiveTxFields(void* pTx, DWORD* outStarted, DWORD* outTeacherIp, LPWSTR outName, size_t maxNameChars) {
	__try {
		BYTE* b = (BYTE*)pTx;
		if (!VIsPassiveNameVtablePtr(*(void**)b)) return false;
		DWORD started = *(DWORD*)(b + 0x28);
		DWORD teacherIp = *(DWORD*)(b + 0x78);
		void* pCom = *(void**)(b + 0x08);
		void* pGuid = *(void**)(b + 0x0C);
		if (!pCom || !pGuid) return false;
		if (outStarted) *outStarted = started;
		if (outTeacherIp) *outTeacherIp = teacherIp;
		if (outName && maxNameChars > 0) {
			wcsncpy_s(outName, maxNameChars, (LPCWSTR)(b + 0x38), _TRUNCATE);
		}
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}
void* VFindLivePassiveNameTx() {
	VEnsureFakeLocks();
	EnterCriticalSection(&spoofIdLock);
	void* cached = g_pPassiveNameTx;
	LeaveCriticalSection(&spoofIdLock);

	DWORD started = 0, teacherIp = 0;
	if (cached && VTryReadPassiveTxFields(cached, &started, &teacherIp, NULL, 0) && started && teacherIp) {
		return cached;
	}
	DWORD now = GetTickCount();
	if (g_lastNameTxScanTick != 0 && (now - g_lastNameTxScanTick) < 8000) {
		return NULL;
	}
	g_lastNameTxScanTick = now;

	if (!g_pDerivedNameVtable) VResolveDerivedNameVtable();
	if (!g_pPassiveNameVtable && !g_pDerivedNameVtable) return NULL;

	MEMORY_BASIC_INFORMATION mbi = { 0 };
	BYTE* addr = NULL;
	void* found = NULL;
	while (VirtualQuery(addr, &mbi, sizeof(mbi)) == sizeof(mbi)) {
		if (mbi.State == MEM_COMMIT && (mbi.Type == MEM_PRIVATE || mbi.Type == MEM_IMAGE) &&
			(mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) &&
			!(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
			mbi.RegionSize <= 32 * 1024 * 1024) {
			BYTE* base = (BYTE*)mbi.BaseAddress;
			SIZE_T limit = mbi.RegionSize;
			if (limit >= 0x84) {
				__try {
					for (SIZE_T off = 0; off + 0x84 <= limit; off += 4) {
						void* candVtbl = *(void**)(base + off);
						if (VIsPassiveNameVtablePtr(candVtbl)) {
							DWORD st = *(DWORD*)(base + off + 0x28);
							DWORD ip = *(DWORD*)(base + off + 0x78);
							void* pCom = *(void**)(base + off + 0x08);
							void* pGuid = *(void**)(base + off + 0x0C);
							if (st == 1 && ip != 0 && pCom != NULL && pGuid != NULL) {
								found = (void*)(base + off);
								break;
							}
						}
					}
				}
				__except (EXCEPTION_EXECUTE_HANDLER) {
				}
			}
			if (found) break;
		}
		BYTE* nextAddr = (BYTE*)mbi.BaseAddress + mbi.RegionSize;
		if (nextAddr <= addr) break;
		addr = nextAddr;
	}
	if (found) {
		EnterCriticalSection(&spoofIdLock);
		g_pPassiveNameTx = found;
		LeaveCriticalSection(&spoofIdLock);
	}
	return found;
}
void VApplySpoofIdentityLive() {
	if (!loaded || !faPassiveNameNotifyChanged) return;
	void* pTx = VFindLivePassiveNameTx();
	if (!pTx) return;

	VEnsureFakeLocks();
	EnterCriticalSection(&spoofIdLock);
	if (realDeviceName[0] == L'\0') {
		WCHAR txName[64] = { 0 };
		if (VTryReadPassiveTxFields(pTx, NULL, NULL, txName, _countof(txName)) && txName[0] != L'\0') {
			wcsncpy_s(realDeviceName, _countof(realDeviceName), txName, _TRUNCATE);
		}
		else if (faGetComputerNameW) {
			DWORD sz = _countof(realDeviceName);
			faGetComputerNameW(realDeviceName, &sz);
		}
	}
	bool en = spoofDeviceNameEnabled && spoofDeviceName[0] != L'\0';
	WCHAR targetName[32] = { 0 };
	if (en) wcsncpy_s(targetName, _countof(targetName), spoofDeviceName, 31);
	else if (realDeviceName[0] != L'\0') wcsncpy_s(targetName, _countof(targetName), realDeviceName, 31);
	LeaveCriticalSection(&spoofIdLock);

	if (targetName[0] != L'\0') {
		faPassiveNameNotifyChanged(pTx, targetName);
		VOutPutStatus(L"[I] Synced teacher display name: %s", targetName);
	}
}
void VReportRadarEvent(LPCWSTR type, LPCWSTR detail, DWORD throttleMs) {
	if (!loaded || !type || !detail) return;
	DWORD now = GetTickCount();
	DWORD* pLast = NULL;
	if (wcscmp(type, L"screen") == 0) pLast = &g_radarTickScreen;
	else if (wcscmp(type, L"control") == 0) pLast = &g_radarTickControl;
	else if (wcscmp(type, L"applist") == 0) pLast = &g_radarTickApp;
	else if (wcscmp(type, L"weblist") == 0) pLast = &g_radarTickWeb;
	else if (wcscmp(type, L"runop") == 0) pLast = &g_radarTickRun;
	else if (wcscmp(type, L"power") == 0) pLast = &g_radarTickPower;
	else if (wcscmp(type, L"lock") == 0) pLast = &g_radarTickLock;

	if (pLast && throttleMs > 0) {
		if (*pLast != 0 && (now - *pLast) < throttleMs) return;
		*pLast = now;
	}
	WCHAR buf[420];
	swprintf_s(buf, L"radar:%s:%s", type, detail);
	VSendMessageBack(buf, hWndMsgCenter);
}
void VSendJiYuConnInfo(bool forceSend = false) {
	if (!loaded) return;
	HWND rx = FindWindow(NULL, L"jiyu byebye");
	if (!rx) rx = FindWindow(L"JiYuByeByeWindow", NULL);
	if (!rx) rx = FindWindow(NULL, L"jiyu byebye Main Window");
	if (!rx) return;

	WCHAR teacherIpStr[64] = L"未检测到频道连接";
	WCHAR displayName[64] = { 0 };
	void* pTx = VFindLivePassiveNameTx();
	DWORD started = 0, teacherIp = 0;
	if (pTx && VTryReadPassiveTxFields(pTx, &started, &teacherIp, displayName, _countof(displayName)) && started && teacherIp != 0) {
		BYTE* b = (BYTE*)&teacherIp;
		swprintf_s(teacherIpStr, L"%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
	}
	if (displayName[0] == L'\0') {
		VEnsureFakeLocks();
		EnterCriticalSection(&spoofIdLock);
		if (spoofDeviceNameEnabled && spoofDeviceName[0] != L'\0') {
			wcsncpy_s(displayName, _countof(displayName), spoofDeviceName, 31);
		}
		LeaveCriticalSection(&spoofIdLock);
		if (displayName[0] == L'\0' && faGetComputerNameW) {
			DWORD sz = _countof(displayName);
			faGetComputerNameW(displayName, &sz);
		}
		if (displayName[0] == L'\0') wcscpy_s(displayName, L"-");
	}
	// Replace pipe separator if present in displayName
	for (WCHAR* p = displayName; *p != L'\0'; ++p) {
		if (*p == L'|') *p = L'_';
	}
	const wchar_t* monMode = allowMonitor ? L"allow" : (fakeMonitor ? L"fake" : L"black");
	WCHAR buf[320];
	swprintf_s(buf, L"jyinfo:%s|%s|%d|%s|%d|%d|%d",
		teacherIpStr, displayName, isLocked ? 1 : 0, monMode,
		allowControl ? 1 : 0, hideAppList ? 1 : 0, hideWebList ? 1 : 0);

	if (!forceSend && wcscmp(g_lastSentJyInfo, buf) == 0) return;
	wcsncpy_s(g_lastSentJyInfo, _countof(g_lastSentJyInfo), buf, _TRUNCATE);
	VSendMessageBack(buf, hWndMsgCenter);
}
void VFreeFakeScreenImage() {
	if (!fakeLocksInited) return;
	EnterCriticalSection(&fakeScreenLock);
	if (fakeScreenDC) {
		if (fakeScreenOldBmp) SelectObject(fakeScreenDC, fakeScreenOldBmp);
		DeleteDC(fakeScreenDC);
		fakeScreenDC = NULL;
		fakeScreenOldBmp = NULL;
	}
	if (fakeScreenBmp) {
		DeleteObject(fakeScreenBmp);
		fakeScreenBmp = NULL;
	}
	fakeScreenW = 0;
	fakeScreenH = 0;
	LeaveCriticalSection(&fakeScreenLock);
}
void VReloadFakeScreenImage() {
	VEnsureFakeLocks();
	if (allowMonitor || !fakeMonitor || fakeMonitorImage[0] == L'\0') {
		VFreeFakeScreenImage();
		return;
	}
	if (!gdiplusInited) {
		Gdiplus::GdiplusStartupInput input;
		if (Gdiplus::GdiplusStartup(&gdiplusToken, &input, NULL) == Gdiplus::Ok)
			gdiplusInited = true;
	}
	if (!gdiplusInited) return;

	Gdiplus::Bitmap* img = Gdiplus::Bitmap::FromFile(fakeMonitorImage, FALSE);
	if (!img || img->GetLastStatus() != Gdiplus::Ok) {
		if (img) delete img;
		VFreeFakeScreenImage();
		VOutPutStatus(L"[M] Load fake screen image failed");
		return;
	}

	int sw = screenWidth > 0 ? screenWidth : GetSystemMetrics(SM_CXSCREEN);
	int sh = screenHeight > 0 ? screenHeight : GetSystemMetrics(SM_CYSCREEN);
	if (sw <= 0) sw = 1920;
	if (sh <= 0) sh = 1080;

	HDC refDC = faGetDC ? faGetDC(NULL) : GetDC(NULL);
	HDC newDC = CreateCompatibleDC(refDC);
	HBITMAP newBmp = CreateCompatibleBitmap(refDC, sw, sh);
	if (faReleaseDC) faReleaseDC(NULL, refDC);
	else ReleaseDC(NULL, refDC);

	if (!newDC || !newBmp) {
		if (newDC) DeleteDC(newDC);
		if (newBmp) DeleteObject(newBmp);
		delete img;
		return;
	}

	HBITMAP oldBmp = (HBITMAP)SelectObject(newDC, newBmp);
	{
		Gdiplus::Graphics graphics(newDC);
		graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		graphics.Clear(Gdiplus::Color(255, 0, 0, 0));
		graphics.DrawImage(img, 0, 0, sw, sh);
	}
	delete img;

	EnterCriticalSection(&fakeScreenLock);
	if (fakeScreenDC) {
		if (fakeScreenOldBmp) SelectObject(fakeScreenDC, fakeScreenOldBmp);
		DeleteDC(fakeScreenDC);
	}
	if (fakeScreenBmp) DeleteObject(fakeScreenBmp);
	fakeScreenDC = newDC;
	fakeScreenBmp = newBmp;
	fakeScreenOldBmp = oldBmp;
	fakeScreenW = sw;
	fakeScreenH = sh;
	LeaveCriticalSection(&fakeScreenLock);

	VOutPutStatus(L"[M] Fake screen image loaded (%dx%d)", sw, sh);
}

void VUnloadAll() {

	if (loaded)
	{
		VCloseMsgCenter();
		VCloseFuckDrivers();
		jiYuWnds.clear();
		jiYuWndCanSize.clear();
		runOPWhiteList.clear();
		if (hMenuGb) DestroyMenu(hMenuGb);
		VUnInstallHooks();
		VFreeFakeScreenImage();
		if (fakeLocksInited) {
			EnterCriticalSection(&spoofDCLock);
			spoofSourceDCs.clear();
			LeaveCriticalSection(&spoofDCLock);
			EnterCriticalSection(&spoofIdLock);
			g_pPassiveNameTx = NULL;
			LeaveCriticalSection(&spoofIdLock);
		}
		loaded = false;
	}
}
void VLoad()
{
	VParamInit();

	//Get main mod name
	WCHAR mainModName[MAX_PATH];
	GetModuleFileName(NULL, mainModName, MAX_PATH);

	std::wstring path(mainModName);

	int lastQ = path.find_last_of(L'\\');
	std::wstring name = path.substr(lastQ + 1, path.length() - lastQ - 1);

	if (name == L"StudentMain.exe") {

		hLibTDMaster = GetModuleHandle(L"LibTDMaster.dll");
		if (hLibTDMaster == NULL) {
			//这不是极域, 混入了什么奇怪的东西？

			WCHAR buf[32];
			swprintf_s(buf, L"hkb:wtf:%d", GetCurrentProcessId());
			VSendMessageBack(buf, hWndMsgCenter);
			VUnloadAll();
			FreeLibrary(hInst);//卸载本体
		}

		//This is target, run virus

		GetModuleFileName(hInst, mainModName, MAX_PATH);
		path = std::wstring(mainModName);
		lastQ = path.find_last_of(L'\\');
		name = path.substr(lastQ + 1, path.length() - lastQ - 1);

		if (name == L"LibTDAjust.dll") { //Current is virus stub dll , load real and alloc
			VLoadRealVirus();
			VRunMain();
		}
		else if (name == L"JiYuByeByeHooks.dll") {//Current is virus main dll
			VRunMain();
		}
	}
	else if (name == L"JiYuByeBye.exe") {
		VLoadMainProtect();
	}
	else if (name == L"MasterHelper.exe") {
		//MasterHelper.exe 搞一些事情
		VInstallHooks(VirusModeMaster);
	}
	else if (name == L"ProcHelper64.exe") {
		//ProcHelper64.exe 搞一些事情
		VInstallHooks(VirusModeMaster);
	}

	loaded = true;
}
void VRunMain() {
	desktopWindow = GetDesktopWindow();

	VCreateMsgCenter();
	VOpenFuckDrivers();
	VInstallHooks(VirusModeHook);
	VSendMessageBack(L"hkb:succ", hWndMsgCenter);
}
void VLoadRealVirus() {
	if (_waccess_s(L"LibTDAjust.dll.bak.dll", 0) == 0)
	{
		HMODULE hrealTDAjust = LoadLibrary(L"LibTDAjust.dll.bak.dll");
		if (!hrealTDAjust) {
			MessageBox(0, L"!hrealTDAjust ", L"ERROR!", MB_ICONERROR);
			ExitProcess(0);
		}
		faTDAjustCreateInstance = (fnTDAjustCreateInstance)GetProcAddress(hrealTDAjust, "TDAjustCreateInstance");
		if (!faTDAjustCreateInstance) {
			MessageBox(0, L"!faTDAjustCreateInstance", L"ERROR!", MB_ICONERROR);
			ExitProcess(0);
		}
	}
	else {
		MessageBox(0, L"!LibTDAjust.dll.bak.dll", L"ERROR!", MB_ICONERROR);
		ExitProcess(0);
		
	}
}
void VLoadMainProtect() {

}

DWORD WINAPI VMsgCenterRunThread(LPVOID lpThreadParameter) {

	fakeDesktopWindow = CreateDialog(hInst, MAKEINTRESOURCE(IDD_FAKEDESKTOP), desktopWindow, FakeDesktopWndProc);
	hWndMsgCenter = CreateDialog(hInst, MAKEINTRESOURCE(IDD_MSGCT), desktopWindow, MainWndProc);
	ShowWindow(hWndMsgCenter, SW_SHOW);
	UpdateWindow(hWndMsgCenter);
	ShowWindow(fakeDesktopWindow, SW_SHOW);
	UpdateWindow(fakeDesktopWindow);

	hListBoxStatus = GetDlgItem(hWndMsgCenter, IDC_STATUS_LIST);

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	hThreadMain = NULL;
	return 0;
}

void VParamInit() {
	screenWidth = GetSystemMetrics(SM_CXSCREEN);
	screenHeight = GetSystemMetrics(SM_CYSCREEN);
	currentPid = GetCurrentProcessId();

	//创建广播的右键菜单

	HBITMAP hIconExit = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_EXIT));
	HBITMAP hIconHelp = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_HELP));

	hMenuGb = CreatePopupMenu();
	AppendMenu(hMenuGb, MF_STRING , IDM_HELP_GB, L"jiyu byebye 菜单");
	AppendMenu(hMenuGb, MF_STRING, IDM_HELP_GB2, L"jiyu byebye 帮助");
	AppendMenu(hMenuGb, MF_SEPARATOR, 0, NULL);
	AppendMenu(hMenuGb, MF_STRING, IDM_FULL, L"广播窗口全屏");
	AppendMenu(hMenuGb, MF_STRING, IDM_TOPMOST, L"广播窗口置顶");
	AppendMenu(hMenuGb, MF_SEPARATOR, 0, NULL);
	AppendMenu(hMenuGb, MF_STRING, IDM_CLOSE_GB, L"关闭广播窗口");

	SetMenuItemBitmaps(hMenuGb, IDM_CLOSE_GB, MF_BITMAP, hIconExit, hIconExit);
	SetMenuItemBitmaps(hMenuGb, IDM_HELP_GB2, MF_BITMAP, hIconHelp, hIconHelp);
}
void VInitSettings()
{
	WCHAR w[32];
	GetPrivateProfileString(L"JTSettings", L"AutoForceKill", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) forceKill = true;
	else forceKill = false;
	GetPrivateProfileString(L"JTSettings", L"AllowAllRunOp", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowAllRunOp = true;
	else allowAllRunOp = false;
	GetPrivateProfileString(L"JTSettings", L"BandAllRunOp", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) bandAllRunOp = false;
	else bandAllRunOp = true;
	GetPrivateProfileString(L"JTSettings", L"ProhibitKillProcess", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) ProhibitKillProcess = false;
	else ProhibitKillProcess = true;
	GetPrivateProfileString(L"JTSettings", L"ProhibitCloseWindow", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) ProhibitCloseWindow = false;
	else ProhibitCloseWindow = true;
	
	GetPrivateProfileString(L"JTSettings", L"DoNotShowVirusWindow", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) doNotShowVirusWindow = false;
	else doNotShowVirusWindow = true;

	GetPrivateProfileString(L"JTSettings", L"ForceDisableWatchDog", L"FALSE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) forceDisableWatchDog = false;
	else forceDisableWatchDog = true;

	GetPrivateProfileString(L"JTSettings", L"AllowGbTop", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowGbTop = true;
	else allowGbTop = false;

	GetPrivateProfileString(L"JTSettings", L"AllowMonitor", L"TRUE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowMonitor = true;
	else allowMonitor = false;
	GetPrivateProfileString(L"JTSettings", L"FakeMonitor", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) fakeMonitor = true;
	else fakeMonitor = false;
	GetPrivateProfileString(L"JTSettings", L"FakeMonitorImage", L"", fakeMonitorImage, MAX_PATH, mainIniPath);
	VReloadFakeScreenImage();
	GetPrivateProfileString(L"JTSettings", L"AllowControl", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowControl = true;
	else allowControl = false;

	VEnsureFakeLocks();
	EnterCriticalSection(&spoofIdLock);
	GetPrivateProfileString(L"JTSettings", L"SpoofDeviceNameEnabled", L"FALSE", w, 32, mainIniPath);
	spoofDeviceNameEnabled = (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1"));
	GetPrivateProfileString(L"JTSettings", L"SpoofDeviceName", L"", spoofDeviceName, _countof(spoofDeviceName), mainIniPath);
	spoofDeviceName[31] = L'\0';

	GetPrivateProfileString(L"JTSettings", L"SpoofUserNameEnabled", L"FALSE", w, 32, mainIniPath);
	spoofUserNameEnabled = (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1"));
	GetPrivateProfileString(L"JTSettings", L"SpoofUserName", L"", spoofUserName, _countof(spoofUserName), mainIniPath);

	GetPrivateProfileString(L"JTSettings", L"SpoofMacEnabled", L"FALSE", w, 32, mainIniPath);
	spoofMacEnabled = (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1"));
	GetPrivateProfileString(L"JTSettings", L"SpoofMac", L"", spoofMacStr, _countof(spoofMacStr), mainIniPath);
	spoofMacValid = VParseMacAddress(spoofMacStr, spoofMacBytes);

	GetPrivateProfileString(L"JTSettings", L"HideAppList", L"FALSE", w, 32, mainIniPath);
	hideAppList = (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1"));
	GetPrivateProfileString(L"JTSettings", L"HideWebList", L"FALSE", w, 32, mainIniPath);
	hideWebList = (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1"));
	LeaveCriticalSection(&spoofIdLock);

	VApplySpoofIdentityLive();
	VSendJiYuConnInfo(true);
}
void VLaterInit()
{
	if (PathFileExists(mainIniPath)) 
	{
		VInitSettings();
		VLoadOpWhiteList();
	}
}
void VCreateMsgCenter() {
	hThreadMain = CreateThread(NULL, NULL, VMsgCenterRunThread, NULL, NULL, NULL);
}
void VCloseMsgCenter() {
	DestroyWindow(hWndMsgCenter);
	if (hThreadMain) {
		TerminateThread(hThreadMain, 0);
		hThreadMain = NULL;
	}
}
void VHandleMsg(LPWSTR buff) {
	wstring act(buff);
	vector<wstring> arr;
	SplitString(act, arr, L":");
	if (arr.size() >= 2) {
		if (arr[0] == L"hw")  VHookWindow(arr[1].c_str());
		else if (arr[0] == L"hwf") VHookFWindow(arr[1].c_str());
		else if (arr[0] == L"sh") {
			HWND hWnd = (HWND)_wtol(arr[1].c_str());
			if (IsWindow(hWnd)) mainWindow = hWnd;
			VOutPutStatus(L"[S] %s", buff);
			VSendJiYuConnInfo(true);
		}
		else if (arr[0] == L"ss") VBoom();
		else if (arr[0] == L"ss2") {
			PostQuitMessage(0);
			ExitProcess(0);
		}
		else if (arr[0] == L"hk") {
			VOutPutStatus(L"[V] %s", buff);
			if (arr[1] == L"ckstat") {
				if(jiYuVersion == jiYuVersionsAuto) VGetStudentainVersion();
				VUnHookKeyBoard();
				VSendMessageBack(L"hkb:succ", hWndMsgCenter);
				VSendJiYuConnInfo(true);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_MAIN, NULL);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH, 0);
			}
			else if (arr[1] == L"getinfo") {
				VSendJiYuConnInfo(true);
			}
			else if (arr[1] == L"ckend") VManualQuit();
			else if (arr[1] == L"path" && arr.size() >= 4) {
				wcscpy_s(mainFullPath, arr[2].c_str());
				wcscat_s(mainFullPath, L":");
				wcscat_s(mainFullPath, arr[3].c_str());
			}
			else if (arr[1] == L"inipath" && arr.size() >= 4) {
				wcscpy_s(mainIniPath, arr[2].c_str());
				wcscat_s(mainIniPath, L":");
				wcscat_s(mainIniPath, arr[3].c_str());
				VLaterInit();
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH, 0);
			}
			else if (arr[1] == L"reset") {
				VInitSettings();
				VSendMessageBack(L"hkb:succ", hWndMsgCenter);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FAIL_FLASH, 0);
			}
			else if (arr[1] == L"fkfull" && arr.size() >= 3) {
				fakeFull = arr[2] == L"true";
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_FAKEFULL, NULL);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH, 0);
			}
		}
		else if (arr[0] == L"ukt") {
			VOutPutStatus(L"[T] %s", buff);
			if (UnLockLocalInput) { UnLockLocalInput(); VSendMessageBack(L"ukt:succ", hWndMsgCenter); }
			else VSendMessageBack(L"ukt:fail", hWndMsgCenter);
		}
		else if (arr[0] == L"test") {
			VOutPutStatus(L"[T] %s", buff);
			VShowOpConfirmDialog(L"test", L"test");
			VSendMessageBack(L"vback:test virus", hWndMsgCenter);
		}
		else if (arr[0] == L"test2") {
			if (arr[1] == L"f") {
				VOutPutStatus(L"test2 > f");
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_MAIN_FLASH, NULL);
			}
			//WCHAR str[300]; swprintf_s(str, L"vback:hk29 %s  faavcodec_encode_video : 0x%08X", hk29 ? L"TRUE" : L"FALSE", faavcodec_encode_video);
			//VSendMessageBack(str, hWndMsgCenter);
		}
	}
}
void VOutPutStatus(const wchar_t* str, ...) {
	if (!str || !hListBoxStatus || !IsWindow(hListBoxStatus)) return;
	time_t time_log = time(NULL);
	struct tm tm_log;
	localtime_s(&tm_log, &time_log);
	WCHAR msgBuf[768] = { 0 };
	va_list arg;
	va_start(arg, str);
	_vsnwprintf_s(msgBuf, _countof(msgBuf), _TRUNCATE, str, arg);
	va_end(arg);

	WCHAR outBuf[832] = { 0 };
	swprintf_s(outBuf, L"[%02d:%02d:%02d] %s", tm_log.tm_hour, tm_log.tm_min, tm_log.tm_sec, msgBuf);

	DWORD_PTR res = 0;
	LRESULT cnt = 0;
	if (SendMessageTimeoutW(hListBoxStatus, LB_GETCOUNT, 0, 0, SMTO_ABORTIFHUNG, 50, &res)) {
		cnt = (LRESULT)res;
		if (cnt >= 400) {
			SendMessageTimeoutW(hListBoxStatus, LB_DELETESTRING, 0, 0, SMTO_ABORTIFHUNG, 50, &res);
			cnt--;
		}
	}
	if (SendMessageTimeoutW(hListBoxStatus, LB_ADDSTRING, 0, (LPARAM)outBuf, SMTO_ABORTIFHUNG, 50, &res) && cnt >= 0) {
		SendMessageTimeoutW(hListBoxStatus, LB_SETTOPINDEX, (WPARAM)cnt, 0, SMTO_ABORTIFHUNG, 50, &res);
	}
}
bool VWindowTextIsGb(const wchar_t* text) {

	return StringHlp::StrContainsW(text, L"广播", nullptr) || StringHlp::StrContainsW(text, L"演示", nullptr)
		|| StringHlp::StrContainsW(text, L"共享", nullptr) || StringHlp::StrEqualW(text, L"屏幕演播室窗口") 
		|| StringHlp::StrContainsW(text, L"共享屏幕", nullptr);
}
void VHookFWindow(const wchar_t* hWndStr) {
	HWND hWnd = (HWND)_wtol(hWndStr);
	if (IsWindow(hWnd)) {
		//GuangBo window fix
		if (hWnd != jiYuGBWnd) {
			WCHAR text[50];
			GetWindowText(hWnd, text, 50);
			if (VWindowTextIsGb(text)) {
				VFixGuangBoWindow(hWnd);
				jiYuGBWnd = hWnd;
			}
		}
		if (!VIsInIllegalWindows(hWnd)) {
			jiYuWnds.push_back(hWnd);
		}
	}
}
void VHookWindow(const wchar_t* hWndStr) {
	HWND hWnd = (HWND)_wtol(hWndStr);
	if (IsWindow(hWnd)) {
		//GuangBo window fix
		if (hWnd != jiYuGBWnd) {
			WCHAR text[50];
			GetWindowText(hWnd, text, 50);
			if (VWindowTextIsGb(text)) {
				VFixGuangBoWindow(hWnd);
				jiYuGBWnd = hWnd;
			}
		}
		//
		if (!VIsInIllegalWindows(hWnd)) {
			jiYuWnds.push_back(hWnd);
			//jiYuWndCanSize.push_back(hWnd);
		}
	}
}
void VFixGuangBoWindow(HWND hWnd)
{
	if (gbWindow != hWnd) {
		gbWindow = hWnd;
		VOutPutStatus(L"[H] Guang Bo Window : %d", hWnd);
	}
	//WNDPROC 接管
	WNDPROC oldWndProc = (WNDPROC)GetWindowLong(hWnd, GWL_WNDPROC);
	if (oldWndProc != (WNDPROC)JiYuWndProc) {
		jiYuWndProc = (WNDPROC)oldWndProc;
		SetWindowLong(hWnd, GWL_WNDPROC, (LONG)JiYuWndProc);
		VOutPutStatus(L"[J] Hooked hWnd %d (0x%08x) WNDPROC", hWnd, hWnd);
		SendMessage(hWnd, WM_SHOWWINDOW, TRUE, FALSE);
	}
	LONG style = GetWindowLong(hWnd, GWL_STYLE);
	if ((style & WS_OVERLAPPEDWINDOW) != WS_OVERLAPPEDWINDOW)
		style |= WS_OVERLAPPEDWINDOW;
	if ((style & WS_SYSMENU) != WS_SYSMENU)
		style |= WS_SYSMENU;
	SetWindowLong(hWnd, GWL_STYLE, style);
	//增加菜单
	GetSystemMenu(gbWindow, TRUE);
	HMENU hMenu = GetSystemMenu(gbWindow, FALSE);
	AppendMenu(hMenu, MF_SEPARATOR, MF_SEPARATOR, L"");
	AppendMenu(hMenu, MF_STRING, IDM_FULL, L"广播窗口全屏");
	AppendMenu(hMenu, MF_STRING, IDM_TOPMOST, L"广播窗口置顶");

	LONG oldLong = GetWindowLong(gbWindow, GWL_EXSTYLE);
	if ((oldLong & WS_EX_TOPMOST) == WS_EX_TOPMOST) {
		CheckMenuItem(hMenu, IDM_TOPMOST, MF_CHECKED);
		CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_CHECKED);
		gbCurrentIsTop = true;
	}
	else {
		CheckMenuItem(hMenu, IDM_TOPMOST, MF_UNCHECKED);
		CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_UNCHECKED);
		gbCurrentIsTop = false;
	}
	if (gbFullManual) {
		CheckMenuItem(hMenu, IDM_FULL, MF_CHECKED);
		CheckMenuItem(hMenuGb, IDM_FULL, MF_CHECKED);
	}
	else {
		CheckMenuItem(hMenu, IDM_FULL, MF_UNCHECKED);
		CheckMenuItem(hMenuGb, IDM_FULL, MF_UNCHECKED);
	}

	//类属性
	LONG oldWndClsLong = GetClassLong(gbWindow, GCL_STYLE);
	oldWndClsLong ^= CS_NOCLOSE;
	SetClassLong(gbWindow, GCL_STYLE, oldWndClsLong);

	isGbFounded = true;
}
bool VIsInIllegalWindows(HWND hWnd) {
	list<HWND>::iterator testiterator;
	for (testiterator = jiYuWnds.begin(); testiterator != jiYuWnds.end(); testiterator++)
	{
		if ((*testiterator) == hWnd)
			return true;
	}
	return false;
}
bool VIsInIllegalCanSizeWindows(HWND hWnd) {
	list<HWND>::iterator testiterator;
	for (testiterator = jiYuWndCanSize.begin(); testiterator != jiYuWndCanSize.end(); testiterator++)
	{
		if ((*testiterator) == hWnd)
			return true;
	}
	return false;
}
bool VIsInIllegalWindowMessage(UINT msg) {
	return msg == WM_CLOSE || msg == WM_DESTROY;
}
void VBoom() {

	PostQuitMessage(0);
	ExitProcess(0);

	/*
	CHAR*P = 0;
	*P = 0;
	*/
}
void VSendMessageBack(LPCWSTR buff, HWND hDlg) {
	HWND receiveWindow = FindWindow(NULL, L"jiyu byebye");
	if (!receiveWindow) receiveWindow = FindWindow(L"JiYuByeByeWindow", NULL);
	if (!receiveWindow) receiveWindow = FindWindow(NULL, L"jiyu byebye Main Window");
	if (receiveWindow) {
		COPYDATASTRUCT copyData = { 0 };
		copyData.lpData = (PVOID)buff;
		copyData.cbData = sizeof(WCHAR) * (wcslen(buff) + 1);
		SendMessageTimeout(receiveWindow, WM_COPYDATA, (WPARAM)hDlg, (LPARAM)&copyData, SMTO_ABORTIFHUNG, 150, 0);
		if (hWndMsgCenter) PostMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH_FAST, 0);
	}
	else if(!outlineEndJiy) {
		if (hWndMsgCenter) {
			PostMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_MAIN_OUT, NULL);
			PostMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FAIL, 0);
		}
		outlineEndJiy = true;
		if (forceKill) {
			if (_waccess_s(mainFullPath, 0) == 0)
				ShellExecute(hWndMsgCenter, L"open", mainFullPath, L"-r2", NULL, SW_NORMAL);
			VBoom();
		}
		else {
			VShowOutOfControlDlg();
			if (hWndOutOfControlConformRs == IDC_KILL) {
				PostQuitMessage(0);
				ExitProcess(0);
			}
			else if (hWndOutOfControlConformRs != IDCANCEL)
			{
				outlineEndJiy = false;
				if (_waccess_s(mainFullPath, 0) == 0)
					ShellExecute(hWndMsgCenter, L"open", mainFullPath, L"-r3", NULL, SW_NORMAL);
			}
		}
	}
}
void VManualQuit()
{
	VCloseFuckDrivers();
	VCloseMsgCenter();
	jiYuWnds.clear();
	loaded = false;
}

bool VIsWindowGbOrHp(HWND hWnd) {
	WCHAR text[50];
	GetWindowText(hWnd, text, 50);
	return VWindowTextIsGb(text) || StrEqual(text, L"BlackScreen Window");
}
bool VIsWindowGb(HWND hWnd) {
	WCHAR text[50]; GetWindowText(hWnd, text, 50);
	return VWindowTextIsGb(text);
}
bool VIsWindowHp(HWND hWnd) {
	WCHAR text[50];
	GetWindowText(hWnd, text, 50);
	return StrEqual(text, L"BlackScreen Window");
}
void VSwitchLockState(bool l) {
	if (isLocked != l) {
		isLocked = l;
		if (hWndMsgCenter) PostMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_LOCKED, NULL);
		WCHAR str[32]; swprintf_s(str, L"hkb:jyk:%s", l ? L"1" : L"0");
		VSendMessageBack(str, hWndMsgCenter);
		VReportRadarEvent(L"lock", l ? L"教师端下发屏幕广播或黑屏锁定" : L"教师端已退出屏幕广播或锁定", 800);
		VSendJiYuConnInfo(true);
		if (jiYuGBDeskRdWnd) {
			RECT rc, rcTool; GetWindowRect(jiYuGBDeskRdWnd, &rc);
			if (jiYuGBToolWnd) {
				GetClientRect(jiYuGBToolWnd, &rcTool);
				jiYuGBToolHeight = rcTool.bottom - rcTool.top;
			}
			raMoveWindow(jiYuGBDeskRdWnd, 0, isLocked ? 0 : jiYuGBToolHeight,
				rc.right - rc.left, rc.bottom - rc.top - (isLocked ? 0 : jiYuGBToolHeight), TRUE);
		}
	}
}
void VSwitchLockState(HWND hWnd, bool l) {
	if (l) {
		if (!isLocked && VIsWindowGbOrHp(hWnd)) {
			if (VIsWindowGb(hWnd))
				isGbFounded = true;
			VSwitchLockState(l);
		}
	}
	else {
		if (isLocked && VIsWindowGbOrHp(hWnd)) {
			if (VIsWindowGb(hWnd))
				isGbFounded = false;
			VSwitchLockState(l);
		}
	}
}
void VUnHookKeyBoard() {
	HMODULE hTDMaster = GetModuleHandle(L"LibTDMaster.dll");
	if (hTDMaster) {
		fnDoneHook DoneHook = (fnDoneHook)GetProcAddress(hTDMaster, "DoneHook");
		UnLockLocalInput = (fnUnLockLocalInput)GetProcAddress(hTDMaster, "UnLockLocalInput");
		if (UnLockLocalInput) {
			UnLockLocalInput();
			VOutPutStatus(L"[V] Unlocked Local Input. ");
		}
		else if (DoneHook) {
			DoneHook();
			VOutPutStatus(L"[V] Forece call DoneHook .");
		}
	}
}
void VGetStudentainVersion() 
{
	//Get main mod name
	WCHAR mainModName[MAX_PATH];
	GetModuleFileName(NULL, mainModName, MAX_PATH);
	WCHAR mainModVersion[64];

	VOutPutStatus(L"[V] VGetExeInfo %s ", mainModName);
	//获取极域版本
	if (VGetExeInfo(mainModName, L"ProductVersion", mainModVersion, 64)) {

		VOutPutStatus(L"[V] JiYu Version : %s", mainModVersion);

		if (wcscmp(mainModVersion, L"5.01 Baseline") == 0) {
			jiYuVersion = jiYuVersions::jiYuVersions40;
			VOutPutStatus(L"[V] 当前是：极域 V4 2010 专业版");
		}
		else if (wcscmp(mainModVersion, L"2.07 CMPC") == 0) {
			jiYuVersion = jiYuVersions::jiYuVersions402016HH;
			VOutPutStatus(L"[V] 当前是：极域 V6.0 2016 豪华版");
		}

	}else VOutPutStatus(L"[V] VGetExeInfo err !");

}
BOOL VGetExeInfo(LPWSTR strFilePath, LPCWSTR InfoItem, LPWSTR str, int maxCount)
{
	/*
	CompanyName
	FileDescription
	FileVersion
	InternalName
	LegalCopyright
	OriginalFilename
	ProductName
	ProductVersion
	Comments
	LegalTrademarks
	PrivateBuild
	SpecialBuild
	*/

	TCHAR   szResult[256];
	TCHAR   szGetName[256];
	LPWSTR  lpVersion = { 0 };        // String pointer to Item text
	DWORD   dwVerInfoSize;    // Size of version information block
	DWORD   dwVerHnd = 0;        // An 'ignored' parameter, always '0'
	UINT    uVersionLen;
	BOOL    bRetCode;

	dwVerInfoSize = GetFileVersionInfoSize(strFilePath, &dwVerHnd);
	if (dwVerInfoSize) {
		LPSTR   lpstrVffInfo;
		HANDLE  hMem;
		hMem = GlobalAlloc(GMEM_MOVEABLE, dwVerInfoSize);
		lpstrVffInfo = (LPSTR)GlobalLock(hMem);
		GetFileVersionInfo(strFilePath, dwVerHnd, dwVerInfoSize, lpstrVffInfo);
		lstrcpy(szGetName, L"\\VarFileInfo\\Translation");
		uVersionLen = 0;
		lpVersion = NULL;
		bRetCode = VerQueryValue((LPVOID)lpstrVffInfo,
			szGetName,
			(void **)&lpVersion,
			(UINT *)&uVersionLen);
		if (bRetCode && uVersionLen && lpVersion)
			wsprintf(szResult, L"%04x%04x", (WORD)(*((DWORD *)lpVersion)),
			(WORD)(*((DWORD *)lpVersion) >> 16));
		else lstrcpy(szResult, L"041904b0");
		wsprintf(szGetName, L"\\StringFileInfo\\%s\\", szResult);
		lstrcat(szGetName, InfoItem);
		uVersionLen = 0;
		lpVersion = NULL;
		bRetCode = VerQueryValue((LPVOID)lpstrVffInfo,
			szGetName,
			(void **)&lpVersion,
			(UINT *)&uVersionLen);
		if (bRetCode && uVersionLen && lpVersion) {
			if (str) {
				wcscpy_s(str, maxCount, lpVersion);
				return TRUE;
			}
		}
	}
	return FALSE;
}

INT_PTR CALLBACK VShowOpConfirmWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT lResult = 0;
	switch (message)
	{
	case WM_INITDIALOG: {

		SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));
		SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));

		SetDlgItemText(hDlg, IDC_EDIT_OP_PATH, currOpCfPath);
		SetDlgItemText(hDlg, IDC_EDIT_OP_PARARM, currOpCfPararm);

		SetWindowLong(GetDlgItem(hDlg, IDNO), GWL_USERDATA, (LPARAM)30);
		SetTimer(hDlg, TIMER_COUNTDOWN_TICK, 1000, NULL);

		lResult = TRUE;
		break;
	}
	case WM_TIMER: {
		if (wParam == TIMER_COUNTDOWN_TICK) {
			int w = GetWindowLong(GetDlgItem(hDlg, IDNO), GWL_USERDATA);
			if (w > 0) {
				WCHAR str[18]; swprintf_s(str, L"拒绝 (%d)", w); 
				SetWindowLong(GetDlgItem(hDlg, IDNO), GWL_USERDATA, (LPARAM)(w - 1));
				SetDlgItemText(hDlg, IDNO, str);
			}
			else SendMessage(hDlg, WM_COMMAND, IDNO, NULL);
		}
		break;
	}
	case WM_COMMAND: {
		if (wParam == IDYES || wParam == IDNO || wParam == IDCANCEL) { 
			hWndOpConformRs = wParam; 
			lResult = wParam;
			DestroyWindow(hDlg);
		} 
		if (wParam == IDC_CHECK_BANDALL) {
			bandAllRunOp = IsDlgButtonChecked(hDlg, IDC_CHECK_BANDALL);
		}
		if (wParam == IDC_CHECK_ALOW) {
			allowNextRunOp = IsDlgButtonChecked(hDlg, IDC_CHECK_ALOW);
		}
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}
	return lResult;
}
INT_PTR CALLBACK VShowOutOfControlWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT lResult = 0;
	switch (message)
	{
	case WM_INITDIALOG: {

		SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));
		SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));

		SetDlgItemText(hDlg, IDC_EDIT_OP_PATH, currOpCfPath);
		SetDlgItemText(hDlg, IDC_EDIT_OP_PARARM, currOpCfPararm);

		SetWindowLong(GetDlgItem(hDlg, IDC_RESTART), GWL_USERDATA, (LPARAM)7);
		SetTimer(hDlg, TIMER_COUNTDOWN_TICK, 1000, NULL);

		lResult = TRUE;
		break;
	}
	case WM_TIMER: {
		if (wParam == TIMER_COUNTDOWN_TICK) {
			int w = GetWindowLong(GetDlgItem(hDlg, IDC_RESTART), GWL_USERDATA);
			if (w > 0) {
				WCHAR str[18]; swprintf_s(str, L"重启主程序 (%d)", w);
				SetWindowLong(GetDlgItem(hDlg, IDC_RESTART), GWL_USERDATA, (LPARAM)(w - 1));
				SetDlgItemText(hDlg, IDC_RESTART, str);
			}
			else SendMessage(hDlg, WM_COMMAND, IDC_RESTART, NULL);
		}
		break;
	}
	case WM_COMMAND: {
		if (wParam == IDC_RESTART || wParam == IDNO || wParam == IDC_KILL) {
			
			hWndOutOfControlConformRs = wParam;
			lResult = wParam; 
			DestroyWindow(hDlg);
		}
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}
	return lResult;
}
std::wstring VGetExtension(std::wstring path)
{
	if (path == L"")
		return nullptr;

	size_t length = path.size();
	size_t num = length;
	while (--num >= 0)
	{
		wchar_t c = (path)[num];
		if (c == L'.')
		{
			if (num != length - 1)
			{
				return std::wstring(path.substr(num, length - num));
			}
			return nullptr;
		}
		else if (c == DirectorySeparatorChar || c == AltDirectorySeparatorChar || c == VolumeSeparatorChar)
		{
			break;
		}
	}
	return nullptr;
}
BOOL VShowOutOfControlDlg() {

	hWndOutOfControlConformRs = 0;

	HWND hWnd = CreateDialog(hInst, MAKEINTRESOURCE(IDD_OUTCTL), NULL, VShowOutOfControlWndProc);
	ShowWindow(hWnd, SW_SHOW);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return hWndOutOfControlConformRs == IDYES;
}
BOOL VShowOpConfirmDialog(LPCWSTR file, LPCWSTR pararm) {
	if (file) wcsncpy_s(currOpCfPath, file, MAX_PATH); else wcscpy_s(currOpCfPath, L"");
	if (pararm) wcsncpy_s(currOpCfPararm, pararm, MAX_PATH); else wcscpy_s(currOpCfPararm, L"");

	allowNextRunOp = false;
	hWndOpConformRs = 0;

	HWND hWnd = CreateDialog(hInst, MAKEINTRESOURCE(IDD_OPASK), NULL, VShowOpConfirmWndProc);
	ShowWindow(hWnd, SW_SHOW);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	if (allowNextRunOp) {

		LPCWSTR exePath = NULL;
		if (!StrEmepty(file) && _waccess_s(file, 0) == 0) exePath = file;
		else if (!StrEmepty(pararm) && _waccess_s(pararm, 0) == 0) exePath = pararm;
		else if (!StrEmepty(file)) exePath = file;
		else if (!StrEmepty(pararm)) exePath = pararm;

		VAddOpToWhiteList(exePath);
	}

	return hWndOpConformRs == IDYES;
}	

LRESULT CALLBACK VCBTProc(int nCode, WPARAM wParam, LPARAM lParam) {
	return TRUE;
}

void VLoadOpWhiteList() {
	WCHAR mainWhiteListPath[MAX_PATH];
	wcscpy_s(mainWhiteListPath, mainFullPath);
	PathRemoveFileSpec(mainWhiteListPath);
	wcscat_s(mainWhiteListPath, L"\\JiYuKillerOpWhiteList.txt");

	if (PathFileExists(mainWhiteListPath)) {
		FILE * fp;
		int linenum;
		WCHAR * p, buf[1024];

	   _wfopen_s(&fp, mainWhiteListPath, L"r");
		if (fp == NULL) {
			return;
		}
		
		for (linenum = 1; fgetws(buf, sizeof(buf), fp) != NULL; ++linenum) {
			if ((p = wcschr(buf, L'\n')) == NULL) {
				p = buf + wcslen(buf);
			}
			if (p > buf && p[-1] == L'\r') {
				--p;
			}
			*p = L'\0';
			for (p = buf; *p != L'\0' && isspace((int)*p); ++p) {
				;
			}
			if (*p == L'\0' || *p == L'#') {
				continue;
			}

			VAddOpToWhiteList(p);
		}
		fclose(fp);
	}
}
void VAddOpToWhiteList(const wchar_t* cmd) {
	wstring wcmd = wstring(cmd);
	wcmd = StringHlp::StrLoW(wcmd.data());
	if (!VIsOpInWhiteList(wcmd.c_str()))
		runOPWhiteList.push_back(wcmd);
}
bool VIsOpInWhiteList(const wchar_t* cmd) {
	wstring wcmd = wstring(cmd);
	wcmd = StringHlp::StrLoW(wcmd.data());
	std::list<std::wstring>::iterator iter;
	for (iter = runOPWhiteList.begin(); iter != runOPWhiteList.end(); iter++)
	{
		if ((*iter) == wcmd)
			return true;
	}
	return false;
}

void VInstallHooks(VirusMode mode) {

	//Mhook_SetHook
	HMODULE hUser32 = GetModuleHandle(L"user32.dll");
	HMODULE hKernel32 = GetModuleHandle(L"kernel32.dll");
	HMODULE hShell32 = GetModuleHandle(L"shell32.dll");
	HMODULE hDwmApi = GetModuleHandle(L"dwmapi.dll");
	HMODULE hGdi32 = GetModuleHandle(L"gdi32.dll");
	HMODULE hLibJPEG20 = GetModuleHandle(L"LibJPEG20.dll");
	HMODULE hLibAVCodec52 = GetModuleHandle(L"LibAVCodec52.dll");
	HMODULE hFltLib = GetModuleHandle(L"FltLib.dll");
	HMODULE hAdvapi32 = GetModuleHandle(L"advapi32.dll");
	HMODULE hIphlpapi = GetModuleHandle(L"iphlpapi.dll");
	HMODULE hLibBaseTrans = GetModuleHandle(L"LibBaseTrans.dll");
	HMODULE hLibDeskMonitor = GetModuleHandle(L"LibDeskMonitor.dll");


	raSetWindowPos = (fnSetWindowPos)GetProcAddress(hUser32, "SetWindowPos");
	raMoveWindow = (fnMoveWindow)GetProcAddress(hUser32, "MoveWindow");
	raSetForegroundWindow = (fnSetForegroundWindow)GetProcAddress(hUser32, "SetForegroundWindow");
	faSetWindowsHookExA = (fnSetWindowsHookExA)GetProcAddress(hUser32, "SetWindowsHookExA");
	faDeferWindowPos = (fnDeferWindowPos)GetProcAddress(hUser32, "DeferWindowPos");
	faBringWindowToTop = (fnBringWindowToTop)GetProcAddress(hUser32, "BringWindowToTop");
	faSendInput = (fnSendInput)GetProcAddress(hUser32, "SendInput");
	faChangeDisplaySettingsW = (fnChangeDisplaySettingsW)GetProcAddress(hUser32, "ChangeDisplaySettingsW");
	famouse_event = (fnmouse_event)GetProcAddress(hUser32, "mouse_event");
	faSetWindowLongA = (fnSetWindowLongA)GetProcAddress(hUser32, "SetWindowLongA");
	faSetWindowLongW = (fnSetWindowLongW)GetProcAddress(hUser32, "SetWindowLongW");
	faShowWindow = (fnShowWindow)GetProcAddress(hUser32, "ShowWindow");
	faCallNextHookEx = (fnCallNextHookEx)GetProcAddress(hUser32, "CallNextHookEx");
	faUnhookWindowsHookEx = (fnUnhookWindowsHookEx)GetProcAddress(hUser32, "UnhookWindowsHookEx");
	faGetDesktopWindow = (fnGetDesktopWindow)GetProcAddress(hUser32, "GetDesktopWindow");
	faGetWindowDC = (fnGetWindowDC)GetProcAddress(hUser32, "GetWindowDC");
	faGetDC = (fnGetDC)GetProcAddress(hUser32, "GetDC");
	faGetDCEx = (fnGetDCEx)GetProcAddress(hUser32, "GetDCEx");
	faReleaseDC = (fnReleaseDC)GetProcAddress(hUser32, "ReleaseDC");
	faGetForegroundWindow = (fnGetForegroundWindow)GetProcAddress(hUser32, "GetForegroundWindow");
	faEnableMenuItem = (fnEnableMenuItem)GetProcAddress(hUser32, "EnableMenuItem");
	faSetClassLongA = (fnSetClassLongA)GetProcAddress(hUser32, "SetClassLongA");
	faSetClassLongW = (fnSetClassLongW)GetProcAddress(hUser32, "SetClassLongW");

	faPostMessageW = (fnPostMessageW)GetProcAddress(hUser32, "PostMessageW");
	faSendMessageW = (fnSendMessageW)GetProcAddress(hUser32, "SendMessageW");
	faTerminateProcess = (fnTerminateProcess)GetProcAddress(hKernel32, "TerminateProcess");

	raDeviceIoControl = (fnDeviceIoControl)GetProcAddress(hKernel32, "DeviceIoControl");
	faCreateFileA = (fnCreateFileA)GetProcAddress(hKernel32, "CreateFileA");
	faCreateFileW = (fnCreateFileW)GetProcAddress(hKernel32, "CreateFileW");
	faCreateProcessW = (fnCreateProcessW)GetProcAddress(hKernel32, "CreateProcessW");
	faCreateProcessA = (fnCreateProcessA)GetProcAddress(hKernel32, "CreateProcessA");
	faWinExec = (fnWinExec)GetProcAddress(hKernel32, "WinExec");
	faProcess32FirstW = (fnProcess32FirstW)GetProcAddress(hKernel32, "Process32FirstW");
	faProcess32NextW = (fnProcess32NextW)GetProcAddress(hKernel32, "Process32NextW");

	faExitWindowsEx = (fnExitWindowsEx)GetProcAddress(hUser32, "ExitWindowsEx");
	//faShellExecuteW = (fnShellExecuteW)GetProcAddress(hShell32, "ShellExecuteW");
	//faShellExecuteExW = (fnShellExecuteExW)GetProcAddress(hShell32, "ShellExecuteExW");

	faCreateDCA = (fnCreateDCA)GetProcAddress(hGdi32, "CreateDCA");
	faCreateDCW = (fnCreateDCW)GetProcAddress(hGdi32, "CreateDCW");
	faDeleteDC = (fnDeleteDC)GetProcAddress(hGdi32, "DeleteDC");
	faBitBlt = (fnBitBlt)GetProcAddress(hGdi32, "BitBlt");
	faStretchBlt = (fnStretchBlt)GetProcAddress(hGdi32, "StretchBlt");

	if (hDwmApi) faDwmEnableComposition = (fnDwmEnableComposition)GetProcAddress(hDwmApi, "DwmEnableComposition");
	if (hLibJPEG20) faEncodeToJPEGBuffer = (fnEncodeToJPEGBuffer)GetProcAddress(hLibJPEG20, "EncodeToJPEGBuffer");
	if (hFltLib) faFilterConnectCommunicationPort = (fnFilterConnectCommunicationPort)GetProcAddress(hFltLib, "FilterConnectCommunicationPort");

	faGetComputerNameW = (fnGetComputerNameW)GetProcAddress(hKernel32, "GetComputerNameW");
	faGetComputerNameA = (fnGetComputerNameA)GetProcAddress(hKernel32, "GetComputerNameA");
	faGetComputerNameExW = (fnGetComputerNameExW)GetProcAddress(hKernel32, "GetComputerNameExW");
	faGetComputerNameExA = (fnGetComputerNameExA)GetProcAddress(hKernel32, "GetComputerNameExA");
	if (hAdvapi32) {
		faGetUserNameW = (fnGetUserNameW)GetProcAddress(hAdvapi32, "GetUserNameW");
		faGetUserNameA = (fnGetUserNameA)GetProcAddress(hAdvapi32, "GetUserNameA");
	}
	if (hIphlpapi) {
		faGetAdaptersInfo = (fnGetAdaptersInfo)GetProcAddress(hIphlpapi, "GetAdaptersInfo");
	}
	if (hLibBaseTrans) {
		g_pPassiveNameVtable = (void*)GetProcAddress(hLibBaseTrans, "??_7CPassiveNameTransaction@@6B@");
		faPassiveNameStartup = (fnPassiveNameStartup)GetProcAddress(hLibBaseTrans, "?Startup@CPassiveNameTransaction@@QAEHKPAUtagCLIENTID@@PA_W@Z");
		faPassiveNameSetName = (fnPassiveNameSetName)GetProcAddress(hLibBaseTrans, "?SetName@CPassiveNameTransaction@@QAEXPA_W@Z");
		faPassiveNameNotifyChanged = (fnPassiveNameNotifyChanged)GetProcAddress(hLibBaseTrans, "?NotifyTeacherNameChanged@CPassiveNameTransaction@@QAEXPA_W@Z");
		faPassiveNameOnReceive = (fnPassiveNameOnReceive)GetProcAddress(hLibBaseTrans, "?OnReceiveComplete@CPassiveNameTransaction@@UAEXPAXK@Z");
		g_origPassiveNameOnReceive = (void*)faPassiveNameOnReceive;
		g_origPassiveNameOnTimeout = (void*)GetProcAddress(hLibBaseTrans, "?OnTimeout@CPassiveNameTransaction@@UAEXK@Z");
		VResolveDerivedNameVtable();
		faPassiveNameShutdown = (fnPassiveNameShutdown)GetProcAddress(hLibBaseTrans, "?Shutdown@CPassiveNameTransaction@@QAEXXZ");
		faPassiveNameDtor = (fnPassiveNameDtor)GetProcAddress(hLibBaseTrans, "??1CPassiveNameTransaction@@UAE@XZ");
		faSendApplicationList = (fnSendApplicationList)GetProcAddress(hLibBaseTrans, "?SendApplicationList@CPassiveApplicationTransaction@@QAEXPAXK@Z");
		faSendWebSiteList = (fnSendWebSiteList)GetProcAddress(hLibBaseTrans, "?SendWebSiteList@CPassiveWebSiteTransaction@@QAEXPAXK@Z");
		faSendThumbnail = (fnSendThumbnail)GetProcAddress(hLibBaseTrans, "?SendThumbnail@CPassiveThumbnailTransaction@@QAEXPAEK@Z");
	}
	if (hLibDeskMonitor) {
		faScreenBroadcastActiveCreate = (fnScreenBroadcastActiveCreate)GetProcAddress(hLibDeskMonitor, "?CreateInstance@IScreenBroadcastActive@@SAHPAUtagBROADCASTPARAMS@@KPAUIELCTCPServer@@HAAPAV1@@Z");
	}

	//HMODULE hTDDesk2 = GetModuleHandle(L"libtddesk2.dll");
	//if (hTDDesk2) {
	//	faTDDeskCreateInstance = (fnTDDeskCreateInstance)GetProcAddress(hTDDesk2, "TDDeskCreateInstance");
	//}

	if (mode == VirusModeHook) {

		//HMODULE hTDMaster = GetModuleHandle(L"libTDMaster.dll");
		//UnHookLocalInput = (fnUnHookLocalInput)GetProcAddress(hTDMaster, "UnHookLocalInput");
		//if (UnHookLocalInput) UnHookLocalInput();

		VOutPutStatus(L"[D] Install hook in mode VirusModeHook");

		hk1 = Mhook_SetHook((PVOID*)&raSetWindowPos, hkSetWindowPos);
		hk2 = Mhook_SetHook((PVOID*)&raMoveWindow, hkMoveWindow);
		hk3 = Mhook_SetHook((PVOID*)&raSetForegroundWindow, hkSetForegroundWindow);
		hk4 = Mhook_SetHook((PVOID*)&faBringWindowToTop, hkBringWindowToTop);
		hk5 = Mhook_SetHook((PVOID*)&raDeviceIoControl, hkDeviceIoControl);
		hk6 = Mhook_SetHook((PVOID*)&faCreateFileA, hkCreateFileA);
		hk7 = Mhook_SetHook((PVOID*)&faCreateFileW, hkCreateFileW);
		hk8 = Mhook_SetHook((PVOID*)&faSetWindowsHookExA, hkSetWindowsHookExA);
		hk9 = Mhook_SetHook((PVOID*)&faDeferWindowPos, hkDeferWindowPos);
		hk10 = Mhook_SetHook((PVOID*)&faSendInput, hkSendInput);
		hk11 = Mhook_SetHook((PVOID*)&famouse_event, hkmouse_event);

		//if(faTDDeskCreateInstance) 
		//	hk15 = Mhook_SetHook((PVOID*)&faTDDeskCreateInstance, hkTDDeskCreateInstance);

		hk16 = Mhook_SetHook((PVOID*)&faSetWindowLongA, hkSetWindowLongA);
		hk17 = Mhook_SetHook((PVOID*)&faSetWindowLongW, hkSetWindowLongW);
		hk18 = Mhook_SetHook((PVOID*)&faShowWindow, hkShowWindow);
		hk19 = Mhook_SetHook((PVOID*)&faExitWindowsEx, hkExitWindowsEx);

		//hk20 = Mhook_SetHook((PVOID*)&faShellExecuteW, hkShellExecuteW);
		//if(faShellExecuteExW) hk21 = Mhook_SetHook((PVOID*)&faShellExecuteExW, hkShellExecuteExW);

		hk22 = Mhook_SetHook((PVOID*)&faCreateProcessW, hkCreateProcessW);

		if (faDwmEnableComposition) hk23 = Mhook_SetHook((PVOID*)&faDwmEnableComposition, hkDwmEnableComposition);

		hk24 = Mhook_SetHook((PVOID*)&faWinExec, hkWinExec);
		hk25 = Mhook_SetHook((PVOID*)&faCallNextHookEx, hkCallNextHookEx);
		hk26 = Mhook_SetHook((PVOID*)&faGetWindowDC, hkGetWindowDC);
		hk27 = Mhook_SetHook((PVOID*)&faGetDesktopWindow, hkGetDesktopWindow);

		if (faEncodeToJPEGBuffer) hk28 = Mhook_SetHook((PVOID*)&faEncodeToJPEGBuffer, hkEncodeToJPEGBuffer);
		hk29 = Mhook_SetHook((PVOID*)&faUnhookWindowsHookEx, hkUnhookWindowsHookEx);

		hk30 = Mhook_SetHook((PVOID*)&faCreateProcessA, hkCreateProcessA);
		hk31 = Mhook_SetHook((PVOID*)&faGetForegroundWindow, hkGetForegroundWindow);

		hk33 = Mhook_SetHook((PVOID*)&faCreateDCW, hkCreateDCW);
		hk41 = Mhook_SetHook((PVOID*)&faGetDC, hkGetDC);
		hk42 = Mhook_SetHook((PVOID*)&faGetDCEx, hkGetDCEx);
		hk43 = Mhook_SetHook((PVOID*)&faReleaseDC, hkReleaseDC);
		hk44 = Mhook_SetHook((PVOID*)&faCreateDCA, hkCreateDCA);
		hk45 = Mhook_SetHook((PVOID*)&faDeleteDC, hkDeleteDC);
		hk46 = Mhook_SetHook((PVOID*)&faBitBlt, hkBitBlt);
		hk47 = Mhook_SetHook((PVOID*)&faStretchBlt, hkStretchBlt);
		hk34 = Mhook_SetHook((PVOID*)&faEnableMenuItem, hkEnableMenuItem);

		hk35 = Mhook_SetHook((PVOID*)&faSetClassLongA, hkSetClassLongA);
		hk36 = Mhook_SetHook((PVOID*)&faSetClassLongW, hkSetClassLongW);

		hk37 = Mhook_SetHook((PVOID*)&faPostMessageW, hkPostMessageW);
		hk38 = Mhook_SetHook((PVOID*)&faSendMessageW, hkSendMessageW);
		hk39 = Mhook_SetHook((PVOID*)&faTerminateProcess, hkTerminateProcess);

		if(faFilterConnectCommunicationPort) hk40 = Mhook_SetHook((PVOID*)&faFilterConnectCommunicationPort, hkFilterConnectCommunicationPort);

		if (faGetComputerNameW) hk48 = Mhook_SetHook((PVOID*)&faGetComputerNameW, hkGetComputerNameW);
		if (faGetComputerNameA) hk49 = Mhook_SetHook((PVOID*)&faGetComputerNameA, hkGetComputerNameA);
		if (faGetComputerNameExW) hk50 = Mhook_SetHook((PVOID*)&faGetComputerNameExW, hkGetComputerNameExW);
		if (faGetComputerNameExA) hk51 = Mhook_SetHook((PVOID*)&faGetComputerNameExA, hkGetComputerNameExA);
		if (faGetUserNameW) hk52 = Mhook_SetHook((PVOID*)&faGetUserNameW, hkGetUserNameW);
		if (faGetUserNameA) hk53 = Mhook_SetHook((PVOID*)&faGetUserNameA, hkGetUserNameA);
		if (faGetAdaptersInfo) hk54 = Mhook_SetHook((PVOID*)&faGetAdaptersInfo, hkGetAdaptersInfo);
		if (faPassiveNameStartup) hk55 = Mhook_SetHook((PVOID*)&faPassiveNameStartup, hkPassiveNameStartup);
		if (faPassiveNameSetName) hk56 = Mhook_SetHook((PVOID*)&faPassiveNameSetName, hkPassiveNameSetName);
		if (faPassiveNameNotifyChanged) hk57 = Mhook_SetHook((PVOID*)&faPassiveNameNotifyChanged, hkPassiveNameNotifyChanged);
		if (faPassiveNameOnReceive) hk58 = Mhook_SetHook((PVOID*)&faPassiveNameOnReceive, hkPassiveNameOnReceive);
		if (faPassiveNameShutdown) hk59 = Mhook_SetHook((PVOID*)&faPassiveNameShutdown, hkPassiveNameShutdown);
		if (faPassiveNameDtor) hk60 = Mhook_SetHook((PVOID*)&faPassiveNameDtor, hkPassiveNameDtor);
		if (faSendApplicationList) hk61 = Mhook_SetHook((PVOID*)&faSendApplicationList, hkSendApplicationList);
		if (faSendWebSiteList) hk62 = Mhook_SetHook((PVOID*)&faSendWebSiteList, hkSendWebSiteList);
		if (faSendThumbnail) hk63 = Mhook_SetHook((PVOID*)&faSendThumbnail, hkSendThumbnail);
		if (faScreenBroadcastActiveCreate) hk64 = Mhook_SetHook((PVOID*)&faScreenBroadcastActiveCreate, hkScreenBroadcastActiveCreate);
		if (faProcess32FirstW) hk65 = Mhook_SetHook((PVOID*)&faProcess32FirstW, hkProcess32FirstW);
		if (faProcess32NextW) hk66 = Mhook_SetHook((PVOID*)&faProcess32NextW, hkProcess32NextW);
	}
	if (mode == VirusModeMaster) {

		g_hhook = SetWindowsHookExA(WH_CBT, VCBTProc, hInst, GetCurrentThreadId());
		
		VOutPutStatus(L"[D] Install hook in mode VirusModeMaster");

		hk8 = Mhook_SetHook((PVOID*)&faSetWindowsHookExA, hkSetWindowsHookExA);
		hk19 = Mhook_SetHook((PVOID*)&faExitWindowsEx, hkExitWindowsEx);
		hk22 = Mhook_SetHook((PVOID*)&faCreateProcessW, hkCreateProcessW);
	}
}
void VUnInstallHooks() {

	if (hk1) Mhook_Unhook((PVOID*)&raSetWindowPos);
	if (hk2) Mhook_Unhook((PVOID*)&raMoveWindow);
	if (hk3) Mhook_Unhook((PVOID*)&raSetForegroundWindow);
	if (hk4) Mhook_Unhook((PVOID*)&faBringWindowToTop);
	if (hk5) Mhook_Unhook((PVOID*)&raDeviceIoControl);
	if (hk6) Mhook_Unhook((PVOID*)&faCreateFileA);
	if (hk7) Mhook_Unhook((PVOID*)&faCreateFileW);
	if (hk8) Mhook_Unhook((PVOID*)&faSetWindowsHookExA);
	if (hk9) Mhook_Unhook((PVOID*)&faDeferWindowPos);
	if (hk10) Mhook_Unhook((PVOID*)&faSendInput);
	if (hk11) Mhook_Unhook((PVOID*)&famouse_event);
	//if (hk12) Mhook_Unhook((PVOID*)&faChangeDisplaySettingsW);
	//if (hk13) Mhook_Unhook((PVOID*)&faOpenDesktopA);
	//if (hk14) Mhook_Unhook((PVOID*)&faOpenInputDesktop);
	//if (hk15) Mhook_Unhook((PVOID*)&faTDDeskCreateInstance);
	if (hk16) Mhook_Unhook((PVOID*)&faSetWindowLongA);
	if (hk17) Mhook_Unhook((PVOID*)&faSetWindowLongW);
	if (hk18) Mhook_Unhook((PVOID*)&faShowWindow);

	if (hk19) Mhook_Unhook((PVOID*)&faExitWindowsEx);
	if (hk20) Mhook_Unhook((PVOID*)&faShellExecuteW);
	if (hk21) Mhook_Unhook((PVOID*)&faShellExecuteExW);
	if (hk22) Mhook_Unhook((PVOID*)&faCreateProcessW);
	if (hk23) Mhook_Unhook((PVOID*)&faDwmEnableComposition);
	if (hk24) Mhook_Unhook((PVOID*)&faWinExec);
	if (hk25) Mhook_Unhook((PVOID*)&faCallNextHookEx);
	if (hk26) Mhook_Unhook((PVOID*)&faGetWindowDC);
	if (hk27) Mhook_Unhook((PVOID*)&faGetDesktopWindow);
	if (hk28) Mhook_Unhook((PVOID*)&faEncodeToJPEGBuffer);

	if (hk30) Mhook_Unhook((PVOID*)&faCreateProcessA);
	if (hk31) Mhook_Unhook((PVOID*)&faGetForegroundWindow);

	if (hk33) Mhook_Unhook((PVOID*)&faCreateDCW);
	if (hk41) Mhook_Unhook((PVOID*)&faGetDC);
	if (hk42) Mhook_Unhook((PVOID*)&faGetDCEx);
	if (hk43) Mhook_Unhook((PVOID*)&faReleaseDC);
	if (hk44) Mhook_Unhook((PVOID*)&faCreateDCA);
	if (hk45) Mhook_Unhook((PVOID*)&faDeleteDC);
	if (hk46) Mhook_Unhook((PVOID*)&faBitBlt);
	if (hk47) Mhook_Unhook((PVOID*)&faStretchBlt);
	if (hk34) Mhook_Unhook((PVOID*)&faEnableMenuItem);
	if (hk35) Mhook_Unhook((PVOID*)&faSetClassLongA);
	if (hk36) Mhook_Unhook((PVOID*)&faSetClassLongW);
	if (hk37) Mhook_Unhook((PVOID*)&faPostMessageW);
	if (hk38) Mhook_Unhook((PVOID*)&faSendMessageW);
	if (hk39) Mhook_Unhook((PVOID*)&faTerminateProcess);
	if (hk40) Mhook_Unhook((PVOID*)&faFilterConnectCommunicationPort);
	if (hk48) Mhook_Unhook((PVOID*)&faGetComputerNameW);
	if (hk49) Mhook_Unhook((PVOID*)&faGetComputerNameA);
	if (hk50) Mhook_Unhook((PVOID*)&faGetComputerNameExW);
	if (hk51) Mhook_Unhook((PVOID*)&faGetComputerNameExA);
	if (hk52) Mhook_Unhook((PVOID*)&faGetUserNameW);
	if (hk53) Mhook_Unhook((PVOID*)&faGetUserNameA);
	if (hk54) Mhook_Unhook((PVOID*)&faGetAdaptersInfo);
	if (hk55) Mhook_Unhook((PVOID*)&faPassiveNameStartup);
	if (hk56) Mhook_Unhook((PVOID*)&faPassiveNameSetName);
	if (hk57) Mhook_Unhook((PVOID*)&faPassiveNameNotifyChanged);
	if (hk58) Mhook_Unhook((PVOID*)&faPassiveNameOnReceive);
	if (hk59) Mhook_Unhook((PVOID*)&faPassiveNameShutdown);
	if (hk60) Mhook_Unhook((PVOID*)&faPassiveNameDtor);
	if (hk61) Mhook_Unhook((PVOID*)&faSendApplicationList);
	if (hk62) Mhook_Unhook((PVOID*)&faSendWebSiteList);
	if (hk63) Mhook_Unhook((PVOID*)&faSendThumbnail);
	if (hk64) Mhook_Unhook((PVOID*)&faScreenBroadcastActiveCreate);
	if (hk65) Mhook_Unhook((PVOID*)&faProcess32FirstW);
	if (hk66) Mhook_Unhook((PVOID*)&faProcess32NextW);

	VOutPutStatus(L"[D] UnInstall all hook");

	if (g_hhook) {
		UnhookWindowsHookEx(g_hhook);
		g_hhook = NULL;
	}
}

//Fuck driver devices
HANDLE hDeviceTDKeybd = NULL;
HANDLE hDeviceTDProcHook = NULL;
HANDLE hDeviceTDNetFilter = NULL;

void VOpenFuckDrivers() {

	hDeviceTDNetFilter = CreateFileW(L"\\\\.\\TDNetFilter", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	hDeviceTDKeybd = CreateFileW(L"\\\\.\\TDKeybd", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	hDeviceTDProcHook = CreateFileW(L"\\\\.\\TDProcHook", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}
void VCloseFuckDrivers()
{
	if (hDeviceTDNetFilter) CloseHandle(hDeviceTDNetFilter);
	if (hDeviceTDProcHook) CloseHandle(hDeviceTDProcHook);
	if (hDeviceTDKeybd) CloseHandle(hDeviceTDKeybd);
}

//Fake hook for TDMaster


HHOOK hMouseHook;
HHOOK hKeyboardHook;

HOOKPROC lpMouseHookfn = NULL;
HOOKPROC lpKeyboardHookfn = NULL;

LRESULT WINAPI LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	LRESULT result = faCallNextHookEx(hMouseHook, nCode, wParam, lParam);
	if (lpMouseHookfn)
		lpMouseHookfn(nCode, wParam, lParam);
	return result;
}
LRESULT WINAPI LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	LRESULT result = faCallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	if (lpKeyboardHookfn)
		lpKeyboardHookfn(nCode, wParam, lParam);
	return result;
}

//Hook stubs

BOOL WINAPI hkSetForegroundWindow(HWND hWnd)
{
		return TRUE;
	return raSetForegroundWindow(hWnd);
}
BOOL WINAPI hkSetWindowPos(HWND hWnd, HWND hWndInsertAfter, int x, int y, int cx, int cy, UINT uFlags)
{
	if (loaded) 
	{
		if ((uFlags & SWP_NOSIZE) == 0)
		{
			if ((x == 0 && y == 0 && cx == screenWidth && cy == screenHeight))
			{
				VSwitchLockState(hWnd, TRUE);
				if ((fakeFull) && VIsWindowGbOrHp(hWnd))
					return raSetWindowPos(hWnd, hWndInsertAfter, x, y, cx, cy, uFlags);
				if (VIsInIllegalCanSizeWindows(hWnd))
				{
					jiYuWndCanSize.remove(hWnd);
					raSetWindowPos(hWnd, hWndInsertAfter, x, y, cx, cy, uFlags | SWP_NOZORDER);
					SendMessage(hWnd, WM_SIZE, NULL, NULL);
					return TRUE;
				}
				return TRUE;
			}
			else {
				VSwitchLockState(hWnd, FALSE);
				if (fakeFull)
					return raSetWindowPos(hWnd, HWND_NOTOPMOST, x, y, cx, cy, uFlags);
			}
		}

		if (VIsInIllegalWindows(hWnd)) 
			return TRUE;
	}
	return raSetWindowPos(hWnd, hWndInsertAfter, x, y, cx, cy, uFlags);
}
HDWP WINAPI hkDeferWindowPos(HDWP hWinPosInfo, HWND hWnd, HWND hWndInsertAfter, int x, int y, int cx, int cy, UINT uFlags)
{
	if (loaded)
	{
		if ((uFlags & SWP_NOSIZE) == 0)
		{
			if (x == 0 && y == 0 && cx == screenWidth && cy == screenHeight) {
				VSwitchLockState(hWnd, TRUE);
				if (fakeFull && VIsWindowGbOrHp(hWnd))
					return faDeferWindowPos(hWinPosInfo, hWnd, hWndInsertAfter, x, y, cx, cy, uFlags);
				if (VIsInIllegalCanSizeWindows(hWnd)) {
					jiYuWndCanSize.remove(hWnd);
					HDWP rs = faDeferWindowPos(hWinPosInfo, hWnd, hWndInsertAfter, x, y, cx, cy, uFlags | SWP_NOZORDER);
					SendMessage(hWnd, WM_SIZE, NULL, NULL);
					return rs;
				}
				return NULL;
			}
			else {
				VSwitchLockState(hWnd, FALSE);
				if (fakeFull) {
					return faDeferWindowPos(hWinPosInfo, hWnd, HWND_NOTOPMOST, x, y, cx, cy, uFlags);
				}

			}
		}

		if (VIsInIllegalWindows(hWnd))
			return NULL;
	}
	return faDeferWindowPos(hWinPosInfo, hWnd, hWndInsertAfter, x, y, cx, cy, uFlags);
}
BOOL WINAPI hkMoveWindow(HWND hWnd, int x, int y, int cx, int cy, BOOL bRepaint)
{
	if (loaded)
	{
		if (x == 0 && y == 0 && cx == screenWidth && cy == screenHeight) {
			VSwitchLockState(hWnd, TRUE);
			if (fakeFull && VIsWindowGbOrHp(hWnd))
				return raMoveWindow(hWnd, x, y, cx, cy, bRepaint);
			if (VIsInIllegalCanSizeWindows(hWnd)) {
				jiYuWndCanSize.remove(hWnd);
				return raMoveWindow(hWnd,  x, y, cx, cy, bRepaint);
			}
			return TRUE;
		}
		else {
			VSwitchLockState(hWnd, FALSE);
			if (fakeFull) 
				return raMoveWindow(hWnd, x, y, cx, cy, bRepaint);
		}
		if (VIsInIllegalWindows(hWnd))
			return TRUE;
	} 
	return raMoveWindow(hWnd, x, y, cx, cy, bRepaint);
}
BOOL WINAPI hkDeviceIoControl(HANDLE hDevice, DWORD dwIoControlCode, LPVOID lpInBuffer, DWORD nInBufferSize, LPVOID lpOutBuffer, DWORD nOutBufferSize, LPDWORD lpBytesReturned,  LPOVERLAPPED lpOverlapped) {
	if (hDeviceTDKeybd) {
		if (hDevice == hDeviceTDKeybd) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	if (hDeviceTDProcHook) {
		if (hDevice == hDeviceTDProcHook) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	if (hDeviceTDNetFilter) {
		if (hDevice == hDeviceTDNetFilter) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	return raDeviceIoControl(hDevice, dwIoControlCode, lpInBuffer, nInBufferSize, lpOutBuffer, nOutBufferSize, lpBytesReturned, lpOverlapped);
}
HANDLE WINAPI hkCreateFileA(LPCSTR lpFileName,  DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile ) {
	if (loaded)
	{
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\TDKeybd")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\TDProcHook")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\TDNetFilter")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
	}
	return faCreateFileA(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}
HANDLE WINAPI hkCreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess,  DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
	if (loaded)
	{
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\TDKeybd")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\TDProcHook")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\TDNetFilter")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
	}
	return faCreateFileW(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}
VOID WINAPI hkmouse_event(DWORD dwFlags, DWORD dx, DWORD dy, DWORD dwData,  ULONG_PTR dwExtraInfo)
{
	VReportRadarEvent(L"control", allowControl ? L"教师端触发远程鼠标控制（已放行）" : L"已拦截教师端远程鼠标控制", 3000);
	if (allowControl) famouse_event(dwFlags, dx, dy, dwData, dwExtraInfo);
}
UINT WINAPI hkSendInput(UINT cInputs, LPINPUT pInputs, int cbSize)
{
	VReportRadarEvent(L"control", allowControl ? L"教师端触发远程键鼠输入（已放行）" : L"已拦截教师端远程键鼠输入", 3000);
	if (!allowControl && loaded)
		return cInputs;
	return faSendInput(cInputs, pInputs, cbSize);
}
BOOL WINAPI hkBringWindowToTop(HWND hWnd)
{
	if (loaded)
	{
		if (VIsInIllegalWindows(hWnd))
			return TRUE;
	}
	return faBringWindowToTop(hWnd);
}
BOOL WINAPI hkExitWindowsEx(UINT uFlags, DWORD dwReason) {
	const wchar_t* op = L"";
	if((uFlags & EWX_POWEROFF) == EWX_POWEROFF) op = L"关闭您的计算机";
	else if ((uFlags & EWX_REBOOT) == EWX_REBOOT) op = L"重启您的计算机";
	else if ((uFlags & EWX_LOGOFF) == EWX_LOGOFF) op = L"注销您的计算机";
	VReportRadarEvent(L"power", L"教师端尝试远程关机/重启/注销，已弹窗拦截", 1000);
	wchar_t str[37];
	swprintf_s(str, L"极域电子教室试图%s，是否允许极域继续操作？", op);
	if (MessageBox(NULL, str, L"jiyu byebye 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDYES) 
		return faExitWindowsEx(uFlags, dwReason);
	SetLastError(ERROR_ACCESS_DENIED);
	return FALSE;
}
HINSTANCE WINAPI hkShellExecuteW(HWND hwnd, LPCWSTR lpOperation, LPCWSTR lpFile, LPCWSTR lpParameters, LPCWSTR lpDirectory, INT nShowCmd) {

	/*if (StrEqual(lpOperation, L"open") || StrEqual(lpOperation, L"runas")) {
		if (VGetExtension(wstring(lpFile)) == L".exe") {
			if (bandAllRunOp || !VShowOpConfirmDialog(lpFile, lpParameters))
				return hInst;
		}
	}*/
	return faShellExecuteW(hwnd, lpOperation, lpFile, lpParameters, lpDirectory, nShowCmd);
}
BOOL WINAPI hkShellExecuteExW(SHELLEXECUTEINFOW *pExecInfo) {

	/*if (StrEqual(pExecInfo->lpFile, L"open") || StrEqual(pExecInfo->lpFile, L"runas")) {
		if (bandAllRunOp || VGetExtension(wstring(pExecInfo->lpFile)) == L".exe") {
			if (!VShowOpConfirmDialog(pExecInfo->lpFile, pExecInfo->lpParameters)) 
				return TRUE;
		}
	}*/
	return faShellExecuteExW(pExecInfo);

}
BOOL WINAPI hkCreateProcessW(LPCWSTR lpApplicationName, LPWSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory, LPSTARTUPINFOW lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)
{
	bool canContinue = true;
	if(allowAllRunOp)
		return faCreateProcessW(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);

	LPCWSTR exePath = NULL;
	if (!StrEmepty(lpApplicationName) && _waccess_s(lpApplicationName, 0) == 0) exePath = lpApplicationName;
	else if (!StrEmepty(lpCommandLine) && _waccess_s(lpCommandLine, 0) == 0) exePath = lpCommandLine;
	else if(!StrEmepty(lpApplicationName)) exePath = lpApplicationName;
	else if (!StrEmepty(lpCommandLine)) exePath = lpCommandLine;

	LPCWSTR lowStr = StringHlp::StrLoW(exePath);
	if (StringHlp::StrContainsW(lowStr, L"shutdown.exe", NULL)) {
		if (MessageBox(NULL, L"极域电子教室试图关机或重启，是否允许极域继续操作？", L"JiYu Killer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDNO) canContinue = false;
	} 
	else if (StringHlp::StrContainsW(lowStr, L"jiyubyebye.exe", NULL) 
		|| StringHlp::StrContainsW(lowStr, L"explorer", NULL)
		|| StringHlp::StrContainsW(lowStr, L"sogouinput", NULL)
		|| StringHlp::StrContainsW(lowStr, L"ime", NULL)
		|| StringHlp::StrContainsW(lowStr, L"baidupinyin", NULL)
		|| VIsOpInWhiteList(lowStr)) canContinue = true;
	else if (StringHlp::StrContainsW(lowStr, L"tdchalk.exe", NULL))
		canContinue = false;
	else {
		if (exePath && exePath[0] != L'\0') {
			WCHAR rbuf[320];
			swprintf_s(rbuf, L"教师端请求执行程序：%s", exePath);
			VReportRadarEvent(L"runop", rbuf, 800);
		}
		if (bandAllRunOp || !VShowOpConfirmDialog(lpApplicationName, lpCommandLine)) canContinue = false;
	}

	if(canContinue) return faCreateProcessW(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);
	else return TRUE;
}
BOOL WINAPI hkCreateProcessA(LPCSTR lpApplicationName, LPSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCSTR lpCurrentDirectory, LPSTARTUPINFOA lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)
{
	bool canContinue = true;
	if (allowAllRunOp)
		return faCreateProcessA(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);

	LPCWSTR lpApplicationNameW = StringHlp::AnsiToUnicode(lpApplicationName);
	LPCWSTR lpCommandLineW = StringHlp::AnsiToUnicode(lpCommandLine);

	LPCSTR exePath = NULL;
	if (!StringHlp::StrEmeptyA(lpApplicationName) && _waccess_s(lpApplicationNameW, 0) == 0) exePath = lpApplicationName;
	else if (!StringHlp::StrEmeptyA(lpCommandLine) && _waccess_s(lpCommandLineW, 0) == 0) exePath = lpCommandLine;
	else if (!StringHlp::StrEmeptyA(lpApplicationName)) exePath = lpApplicationName;
	else if (!StringHlp::StrEmeptyA(lpCommandLine)) exePath = lpCommandLine;

	LPCSTR lowStr = StringHlp::StrLoA(exePath);
	LPCWSTR lowStrW = StringHlp::AnsiToUnicode(lowStr);

	if (StringHlp::StrContainsA(lowStr, "shutdown.exe", NULL)) {
		if (MessageBox(NULL, L"极域电子教室试图关机或重启，是否允许极域继续操作？", L"JiYu Killer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDNO) canContinue = false;
	}
	else if (StringHlp::StrContainsA(lowStr, "jiyubyebye.exe", NULL)
		|| StringHlp::StrContainsA(lowStr, "explorer", NULL)
		|| StringHlp::StrContainsA(lowStr, "sogouinput", NULL)
		|| StringHlp::StrContainsA(lowStr, "ime", NULL)
		|| StringHlp::StrContainsA(lowStr, "baidupinyin", NULL)
		|| VIsOpInWhiteList(lowStrW)) canContinue = true;
	else if (StringHlp::StrContainsA(lowStr, "tdchalk.exe", NULL))
		canContinue = false;
	else {
		if (lpApplicationNameW || lpCommandLineW) {
			WCHAR rbuf[320];
			swprintf_s(rbuf, L"教师端请求执行程序：%s", (lpApplicationNameW && lpApplicationNameW[0]) ? lpApplicationNameW : (lpCommandLineW ? lpCommandLineW : L""));
			VReportRadarEvent(L"runop", rbuf, 800);
		}
		if (bandAllRunOp || !VShowOpConfirmDialog(lpApplicationNameW, lpCommandLineW)) canContinue = false;
	}

	StringHlp::FreeStringPtr(lpApplicationNameW);
	StringHlp::FreeStringPtr(lpCommandLineW);
	StringHlp::FreeStringPtr(lowStrW);

	if (canContinue) return faCreateProcessA(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);
	else return TRUE;
}
UINT WINAPI hkWinExec(LPCSTR lpCmdLine, UINT uCmdShow) {
	bool canContinue = true;
	if (allowAllRunOp)
		return faWinExec(lpCmdLine, uCmdShow);

	LPCWSTR uniStr = StringHlp::AnsiToUnicode(lpCmdLine);
	LPCWSTR lowStr = StringHlp::StrLoW(uniStr);
	if (StringHlp::StrContainsW(lowStr, L"shutdown.exe", NULL)) {
		if (MessageBox(NULL, L"极域电子教室试图关机或重启，是否允许极域继续操作？", L"JiYu Killer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDNO) canContinue = false;
	}
	else if (StringHlp::StrContainsW(lowStr, L"jiyubyebye.exe", NULL)
		|| StringHlp::StrContainsW(lowStr, L"explorer", NULL)
		|| StringHlp::StrContainsW(lowStr, L"sogouinput", NULL)
		|| StringHlp::StrContainsW(lowStr, L"baidupinyin", NULL)
		|| StringHlp::StrContainsW(lowStr, L"ime", NULL)
		|| VIsOpInWhiteList(lowStr)) canContinue = true;
	else if (StringHlp::StrContainsW(lowStr, L"tdchalk.exe", NULL)) canContinue = false;
	else {
		if (uniStr && uniStr[0] != L'\0') {
			WCHAR rbuf[320];
			swprintf_s(rbuf, L"教师端请求执行命令：%s", uniStr);
			VReportRadarEvent(L"runop", rbuf, 800);
		}
		if (bandAllRunOp || !VShowOpConfirmDialog(uniStr, L"")) canContinue = false;
	}

	delete uniStr;
	if (canContinue) return faWinExec(lpCmdLine, uCmdShow);
	else return 32;
}
LONG WINAPI hkChangeDisplaySettingsW(DEVMODEW* lpDevMode, DWORD dwFlags)
{
	return DISP_CHANGE_SUCCESSFUL;
}
HDESK WINAPI hkOpenDesktopA(LPCSTR lpszDesktop, DWORD dwFlags, BOOL fInherit, ACCESS_MASK dwDesiredAccess)
{
	SetLastError(ERROR_ACCESS_DENIED);
	return NULL;
}
HDESK WINAPI hkOpenInputDesktop(DWORD dwFlags,BOOL fInherit, ACCESS_MASK dwDesiredAccess)
{
	SetLastError(ERROR_ACCESS_DENIED);
	return NULL;
}
LONG WINAPI hkSetWindowLongA(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if (hWnd == mainWindow) return 0;
		if (fakeFull && VIsWindowGbOrHp(hWnd))
			return faSetWindowLongA(hWnd, nIndex, dwNewLong);
		if (VIsInIllegalWindows(hWnd))
			return GetWindowLongA(hWnd, nIndex);
	}
	return faSetWindowLongA(hWnd, nIndex, dwNewLong);
}
LONG WINAPI hkSetWindowLongW(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if (hWnd == mainWindow) return 0;
		if(fakeFull && VIsWindowGbOrHp(hWnd))
			return faSetWindowLongW(hWnd, nIndex, dwNewLong);
		if (VIsInIllegalWindows(hWnd))
			return GetWindowLongW(hWnd, nIndex);
	}
	return faSetWindowLongW(hWnd, nIndex, dwNewLong);
}
BOOL WINAPI hkShowWindow(HWND hWnd, int nCmdShow)
{
	if (VIsWindowGbOrHp(hWnd)) 
	{
		if (nCmdShow == SW_SHOW || nCmdShow == SW_SHOWNORMAL  || nCmdShow == SW_MAXIMIZE || nCmdShow == SW_MAX || nCmdShow == SW_SHOWNA
			|| nCmdShow ==  SW_SHOWMAXIMIZED || nCmdShow == SW_SHOWNOACTIVATE || nCmdShow == SW_SHOWDEFAULT) {
			if(VIsWindowHp(hWnd))
				VSwitchLockState(hWnd, TRUE);
			if (VIsWindowGb(hWnd)) isGbFounded = true;
			VSendMessageBack(L"hkb:immck", hWndMsgCenter);
		}
		else if (nCmdShow == SW_HIDE) {
			if (VIsWindowGb(hWnd)) isGbFounded = false;
			VSwitchLockState(hWnd, FALSE);
		}
	}
	return faShowWindow(hWnd, nCmdShow);
}
HRESULT WINAPI hkDwmEnableComposition(UINT uCompositionAction)
{
	if(!allowMonitor && uCompositionAction == DWM_EC_DISABLECOMPOSITION)
		return  S_OK;
	return faDwmEnableComposition(uCompositionAction);
}
HHOOK WINAPI hkSetWindowsHookExA(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId)
{
	if (loaded)
	{
		if (idHook == WH_CBT) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
		if (idHook == WH_MOUSE_LL || idHook == WH_MOUSE || idHook == WH_KEYBOARD_LL) {
			if (hmod == hLibTDMaster) {
				switch (idHook)
				{
				case WH_MOUSE_LL:
					lpMouseHookfn = lpfn;
					hMouseHook = faSetWindowsHookExA(idHook, LowLevelMouseProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] hMouseHook WH_MOUSE_LL hooked 0x%08x", hMouseHook);
					VOutPutStatus(L"[K] lpfn : 0x%08x hmod :  0x%08x dwThreadId : %d", hMouseHook, hmod, dwThreadId);
					return (HHOOK)INVALID_HHOOK_MOUSE;
				case WH_MOUSE:
					lpMouseHookfn = lpfn;
					hMouseHook = faSetWindowsHookExA(idHook, LowLevelMouseProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] hMouseHook WH_MOUSE hooked 0x%08x", hMouseHook);
					VOutPutStatus(L"[K] lpfn : 0x%08x hmod :  0x%08x dwThreadId : %d", hMouseHook, hmod, dwThreadId);
					return (HHOOK)INVALID_HHOOK_MOUSE;
				case WH_KEYBOARD_LL:
					lpKeyboardHookfn = lpfn;
					hKeyboardHook = faSetWindowsHookExA(idHook, LowLevelKeyboardProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] hMouseHook WH_KEYBOARD_LL hooked 0x%08x", hKeyboardHook);
					VOutPutStatus(L"[K] lpfn : 0x%08x hmod :  0x%08x dwThreadId : %d", hMouseHook, hmod, dwThreadId);
					return (HHOOK)INVALID_HHOOK_KEYBOARD;
				}
			}
			return FALSE;
		}
	}
	return faSetWindowsHookExA(idHook, lpfn, hmod, dwThreadId);
}
LRESULT WINAPI hkCallNextHookEx(HHOOK hhk, int nCode, WPARAM wParam, LPARAM lParam) 
{
	if (hhk == (HHOOK)INVALID_HHOOK_MOUSE) return 0;
	if (hhk == (HHOOK)INVALID_HHOOK_KEYBOARD) return 0;
	return faCallNextHookEx(hhk, nCode, wParam, lParam);
}
BOOL WINAPI hkUnhookWindowsHookEx(HHOOK hhk)
{
	if (hhk == (HHOOK)INVALID_HHOOK_MOUSE) {
		BOOL rs = faUnhookWindowsHookEx(hMouseHook);
		hMouseHook = NULL;
		VOutPutStatus(L"[K] hMouseHook Unkooked !");
		return rs;
	}
	if (hhk == (HHOOK)INVALID_HHOOK_KEYBOARD) {
		BOOL rs = faUnhookWindowsHookEx(hKeyboardHook);
		hMouseHook = hKeyboardHook;
		VOutPutStatus(L"[K] hKeyboardHook Unkooked !");
		return rs;
	}
	return faUnhookWindowsHookEx(hhk);
}
BOOL WINAPI hkPostMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	if (loaded && hWnd == mainWindow) return 0;
	if (loaded && VIsInIllegalWindowMessage(Msg)  && ProhibitCloseWindow) {
		DWORD pid;
		GetWindowThreadProcessId(hWnd, &pid);
		if(pid != currentPid)
			return 0;
	}
	return faPostMessageW(hWnd, Msg, wParam, lParam);
}
LRESULT WINAPI hkSendMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	if (loaded && hWnd == mainWindow) return 0;
	if (loaded && VIsInIllegalWindowMessage(Msg) && ProhibitCloseWindow) {
		DWORD pid;
		GetWindowThreadProcessId(hWnd, &pid);
		if (pid != currentPid)
			return 0;
	}
	return faSendMessageW(hWnd, Msg,  wParam,  lParam);
}
BOOL WINAPI hkTerminateProcess(HANDLE hProcess, UINT uExitCode)
{
	if (loaded && ProhibitKillProcess  && hProcess != GetCurrentProcess()) {
		SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}
	return faTerminateProcess(hProcess, uExitCode);
}
HRESULT WINAPI hkFilterConnectCommunicationPort(LPCWSTR lpPortName, DWORD dwOptions, LPCVOID lpContext, WORD wSizeOfContext, LPSECURITY_ATTRIBUTES lpSecurityAttributes, HANDLE * hPort)
{
	if (loaded && StrEqual(lpPortName, L"\\TDFileFilterPort"))
		return S_FALSE;
	return faFilterConnectCommunicationPort(lpPortName, dwOptions, lpContext, wSizeOfContext, lpSecurityAttributes,  hPort);
}
HWND WINAPI hkGetDesktopWindow(VOID)
{
	if (loaded)
		return (allowMonitor || fakeMonitor) ? desktopWindow : fakeDesktopWindow;
	return desktopWindow;
}
HDC WINAPI hkGetWindowDC(__in_opt HWND hWnd) {
	if (loaded && hWnd == desktopWindow && !allowMonitor && !fakeMonitor)
		return faGetWindowDC(fakeDesktopWindow);
	HDC dc = faGetWindowDC(hWnd);
	if (loaded && !allowMonitor && fakeMonitor && dc && (hWnd == NULL || hWnd == desktopWindow || hWnd == fakeDesktopWindow))
		VAddSpoofDC(dc);
	return dc;
}
HDC WINAPI hkGetDC(__in_opt HWND hWnd) {
	HDC dc = faGetDC(hWnd);
	if (loaded && !allowMonitor && fakeMonitor && dc && (hWnd == NULL || hWnd == desktopWindow || hWnd == fakeDesktopWindow))
		VAddSpoofDC(dc);
	return dc;
}
HDC WINAPI hkGetDCEx(__in_opt HWND hWnd, __in_opt HRGN hrgnClip, __in DWORD flags) {
	HDC dc = faGetDCEx(hWnd, hrgnClip, flags);
	if (loaded && !allowMonitor && fakeMonitor && dc && (hWnd == NULL || hWnd == desktopWindow || hWnd == fakeDesktopWindow))
		VAddSpoofDC(dc);
	return dc;
}
int WINAPI hkReleaseDC(__in_opt HWND hWnd, __in HDC hDC) {
	VRemoveSpoofDC(hDC);
	return faReleaseDC(hWnd, hDC);
}
BOOL WINAPI hkDeleteDC(__in HDC hdc) {
	VRemoveSpoofDC(hdc);
	return faDeleteDC(hdc);
}
BOOL WINAPI hkBitBlt(__in HDC hdc, __in int x, __in int y, __in int cx, __in int cy, __in_opt HDC hdcSrc, __in int x1, __in int y1, __in DWORD rop) {
	if (loaded && !allowMonitor && fakeMonitor && hdcSrc && VIsSpoofDC(hdcSrc)) {
		EnterCriticalSection(&fakeScreenLock);
		if (fakeScreenDC) {
			DWORD cleanRop = rop & ~0x40000000u;
			BOOL res = faBitBlt(hdc, x, y, cx, cy, fakeScreenDC, x1, y1, cleanRop);
			LeaveCriticalSection(&fakeScreenLock);
			return res;
		}
		LeaveCriticalSection(&fakeScreenLock);
	}
	return faBitBlt(hdc, x, y, cx, cy, hdcSrc, x1, y1, rop);
}
BOOL WINAPI hkStretchBlt(__in HDC hdcDest, __in int xDest, __in int yDest, __in int wDest, __in int hDest, __in_opt HDC hdcSrc, __in int xSrc, __in int ySrc, __in int wSrc, __in int hSrc, __in DWORD rop) {
	if (loaded && !allowMonitor && fakeMonitor && hdcSrc && VIsSpoofDC(hdcSrc)) {
		EnterCriticalSection(&fakeScreenLock);
		if (fakeScreenDC) {
			DWORD cleanRop = rop & ~0x40000000u;
			BOOL res = faStretchBlt(hdcDest, xDest, yDest, wDest, hDest, fakeScreenDC, xSrc, ySrc, wSrc, hSrc, cleanRop);
			LeaveCriticalSection(&fakeScreenLock);
			return res;
		}
		LeaveCriticalSection(&fakeScreenLock);
	}
	return faStretchBlt(hdcDest, xDest, yDest, wDest, hDest, hdcSrc, xSrc, ySrc, wSrc, hSrc, rop);
}
BOOL __cdecl hkEncodeToJPEGBuffer(int a1, int a2, int a3, int a4, int a5, DWORD * a6, int a7, int a8, int a9)
{
	if (loaded && !isGbFounded && VIsAddressInModule(_ReturnAddress(), L"libTDDesk2.dll")) {
		if (!allowMonitor && !fakeMonitor)
			VReportRadarEvent(L"screen", L"教师端开启实时屏幕监视，已阻断为黑屏", 30000);
		else if (!allowMonitor && fakeMonitor)
			VReportRadarEvent(L"screen", L"教师端开启实时屏幕监视，已发送伪造画面", 30000);
		else
			VReportRadarEvent(L"screen", L"教师端正在实时监视你的屏幕（当前允许监视）", 30000);
	}
	if (!allowMonitor && !(fakeMonitor && fakeScreenDC != NULL)) return FALSE;
	return faEncodeToJPEGBuffer(a1, a2, a3, a4, a5, a6, a7, a8, a9);
}
HWND WINAPI hkGetForegroundWindow(VOID)
{
	return allowAllRunOp ? faGetForegroundWindow() : NULL;
}
HDC WINAPI hkCreateDCA(LPCSTR pszDriver, LPCSTR pszDevice, LPCSTR pszPort, const DEVMODEA * pdm)
{
	if (isGbFounded)
		return faCreateDCA(pszDriver, pszDevice, pszPort, pdm);
	if (!allowMonitor && pszDriver && _stricmp(pszDriver, "DISPLAY") == 0)
	{
		if (!fakeMonitor) return NULL;
		HDC dc = faCreateDCA(pszDriver, pszDevice, pszPort, pdm);
		if (loaded && dc) VAddSpoofDC(dc);
		return dc;
	}
	return faCreateDCA(pszDriver, pszDevice, pszPort, pdm);
}
HDC WINAPI hkCreateDCW(LPCWSTR pwszDriver, LPCWSTR pwszDevice, LPCWSTR pszPort, const DEVMODEW * pdm)
{
	if (isGbFounded)
		return faCreateDCW(pwszDriver, pwszDevice, pszPort, pdm);
	if (!allowMonitor && pwszDriver && _wcsicmp(pwszDriver, L"DISPLAY") == 0)
	{
		if (!fakeMonitor) return NULL;
		HDC dc = faCreateDCW(pwszDriver, pwszDevice, pszPort, pdm);
		if (loaded && dc) VAddSpoofDC(dc);
		return dc;
	}
	return faCreateDCW(pwszDriver, pwszDevice, pszPort, pdm);
}
BOOL WINAPI hkEnableMenuItem(HMENU hMenu, UINT uIDEnableItem, UINT uEnable)
{
	if(uIDEnableItem == SC_CLOSE)
		return 0;
	return faEnableMenuItem(hMenu, uIDEnableItem, uEnable);
}
DWORD WINAPI hkSetClassLongA(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if (nIndex == GCL_STYLE && (dwNewLong & CS_NOCLOSE) == CS_NOCLOSE)
			return faSetClassLongA(hWnd, nIndex, dwNewLong ^ CS_NOCLOSE);
	}
	return faSetClassLongA(hWnd, nIndex, dwNewLong);
}
DWORD WINAPI hkSetClassLongW(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if(nIndex == GCL_STYLE && (dwNewLong & CS_NOCLOSE) == CS_NOCLOSE)
			return faSetClassLongA(hWnd, nIndex, dwNewLong ^ CS_NOCLOSE);
	}
	return faSetClassLongA(hWnd, nIndex, dwNewLong);
}

// Identity & Activity Spoof Hooks
bool VGetSpoofDeviceNameCopy(WCHAR outBuf[64]) {
	if (!loaded) return false;
	VEnsureFakeLocks();
	EnterCriticalSection(&spoofIdLock);
	bool enabled = spoofDeviceNameEnabled && spoofDeviceName[0] != L'\0';
	if (enabled) wcsncpy_s(outBuf, 64, spoofDeviceName, 31);
	LeaveCriticalSection(&spoofIdLock);
	return enabled;
}
bool VGetSpoofUserNameCopy(WCHAR outBuf[64]) {
	if (!loaded) return false;
	VEnsureFakeLocks();
	EnterCriticalSection(&spoofIdLock);
	bool enabled = spoofUserNameEnabled && spoofUserName[0] != L'\0';
	if (enabled) wcsncpy_s(outBuf, 64, spoofUserName, _TRUNCATE);
	LeaveCriticalSection(&spoofIdLock);
	return enabled;
}
void VRecordPassiveNameTx(void* pThis, LPCWSTR realNameCand) {
	VEnsureFakeLocks();
	EnterCriticalSection(&spoofIdLock);
	g_pPassiveNameTx = pThis;
	if (realDeviceName[0] == L'\0' && realNameCand && realNameCand[0] != L'\0') {
		wcsncpy_s(realDeviceName, _countof(realDeviceName), realNameCand, _TRUNCATE);
	}
	LeaveCriticalSection(&spoofIdLock);
}
void VClearPassiveNameTx(void* pThis) {
	if (!fakeLocksInited) return;
	EnterCriticalSection(&spoofIdLock);
	if (g_pPassiveNameTx == pThis) g_pPassiveNameTx = NULL;
	LeaveCriticalSection(&spoofIdLock);
}

BOOL WINAPI hkGetComputerNameW(LPWSTR lpBuffer, LPDWORD nSize) {
	WCHAR fakeName[64] = { 0 };
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		return VWriteWideOutput(fakeName, lpBuffer, nSize, false, ERROR_BUFFER_OVERFLOW);
	}
	return faGetComputerNameW(lpBuffer, nSize);
}
BOOL WINAPI hkGetComputerNameA(LPSTR lpBuffer, LPDWORD nSize) {
	WCHAR fakeName[64] = { 0 };
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		return VWriteAnsiOutput(fakeName, lpBuffer, nSize, false, ERROR_BUFFER_OVERFLOW);
	}
	return faGetComputerNameA(lpBuffer, nSize);
}
BOOL WINAPI hkGetComputerNameExW(COMPUTER_NAME_FORMAT NameType, LPWSTR lpBuffer, LPDWORD nSize) {
	WCHAR fakeName[64] = { 0 };
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		return VWriteWideOutput(fakeName, lpBuffer, nSize, false, ERROR_MORE_DATA);
	}
	return faGetComputerNameExW(NameType, lpBuffer, nSize);
}
BOOL WINAPI hkGetComputerNameExA(COMPUTER_NAME_FORMAT NameType, LPSTR lpBuffer, LPDWORD nSize) {
	WCHAR fakeName[64] = { 0 };
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		return VWriteAnsiOutput(fakeName, lpBuffer, nSize, false, ERROR_MORE_DATA);
	}
	return faGetComputerNameExA(NameType, lpBuffer, nSize);
}
BOOL WINAPI hkGetUserNameW(LPWSTR lpBuffer, LPDWORD pcbBuffer) {
	WCHAR fakeUser[64] = { 0 };
	if (VGetSpoofUserNameCopy(fakeUser)) {
		return VWriteWideOutput(fakeUser, lpBuffer, pcbBuffer, true, ERROR_INSUFFICIENT_BUFFER);
	}
	return faGetUserNameW(lpBuffer, pcbBuffer);
}
BOOL WINAPI hkGetUserNameA(LPSTR lpBuffer, LPDWORD pcbBuffer) {
	WCHAR fakeUser[64] = { 0 };
	if (VGetSpoofUserNameCopy(fakeUser)) {
		return VWriteAnsiOutput(fakeUser, lpBuffer, pcbBuffer, true, ERROR_INSUFFICIENT_BUFFER);
	}
	return faGetUserNameA(lpBuffer, pcbBuffer);
}
ULONG WINAPI hkGetAdaptersInfo(PIP_ADAPTER_INFO AdapterInfo, PULONG SizePointer) {
	ULONG ret = faGetAdaptersInfo(AdapterInfo, SizePointer);
	if (ret == ERROR_SUCCESS && AdapterInfo && loaded) {
		VEnsureFakeLocks();
		EnterCriticalSection(&spoofIdLock);
		bool en = spoofMacEnabled && spoofMacValid;
		BYTE mac[6];
		memcpy(mac, spoofMacBytes, 6);
		LeaveCriticalSection(&spoofIdLock);
		if (en) {
			BYTE idx = 0;
			for (PIP_ADAPTER_INFO cur = AdapterInfo; cur != NULL; cur = cur->Next, ++idx) {
				cur->AddressLength = 6;
				memcpy(cur->Address, mac, 6);
				cur->Address[5] = (BYTE)(mac[5] + idx);
			}
		}
	}
	return ret;
}
BOOL __fastcall hkPassiveNameStartup(void* pThis, void* edxUnused, DWORD dwTeacherIp, void* pClientId, LPWSTR lpName) {
	VRecordPassiveNameTx(pThis, lpName);
	WCHAR fakeName[64] = { 0 };
	BOOL res = FALSE;
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		VOutPutStatus(L"[I] Spoof startup name: %s", fakeName);
		res = faPassiveNameStartup(pThis, dwTeacherIp, pClientId, fakeName);
	}
	else {
		res = faPassiveNameStartup(pThis, dwTeacherIp, pClientId, lpName);
	}
	VSendJiYuConnInfo(true);
	return res;
}
void __fastcall hkPassiveNameSetName(void* pThis, void* edxUnused, LPWSTR lpName) {
	VRecordPassiveNameTx(pThis, lpName);
	WCHAR fakeName[64] = { 0 };
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		faPassiveNameSetName(pThis, fakeName);
		VSendJiYuConnInfo(true);
		return;
	}
	faPassiveNameSetName(pThis, lpName);
	VSendJiYuConnInfo(true);
}
void __fastcall hkPassiveNameNotifyChanged(void* pThis, void* edxUnused, LPWSTR lpName) {
	VRecordPassiveNameTx(pThis, lpName);
	WCHAR fakeName[64] = { 0 };
	if (VGetSpoofDeviceNameCopy(fakeName)) {
		faPassiveNameNotifyChanged(pThis, fakeName);
		VSendJiYuConnInfo(true);
		return;
	}
	faPassiveNameNotifyChanged(pThis, lpName);
	VSendJiYuConnInfo(true);
}
void __fastcall hkPassiveNameOnReceive(void* pThis, void* edxUnused, PVOID pBuf, DWORD dwSize) {
	VRecordPassiveNameTx(pThis, NULL);
	faPassiveNameOnReceive(pThis, pBuf, dwSize);
	VSendJiYuConnInfo(false);
}
void __fastcall hkPassiveNameShutdown(void* pThis, void* edxUnused) {
	VClearPassiveNameTx(pThis);
	faPassiveNameShutdown(pThis);
	VSendJiYuConnInfo(true);
}
void __fastcall hkPassiveNameDtor(void* pThis, void* edxUnused) {
	VClearPassiveNameTx(pThis);
	faPassiveNameDtor(pThis);
}
void __fastcall hkSendApplicationList(void* pThis, void* edxUnused, PVOID pData, DWORD dwCount) {
	VReportRadarEvent(L"applist", hideAppList ? L"教师端拉取正在运行的程序列表，已返回空清单屏蔽" : L"教师端正在查看你正在运行的程序列表", 2000);
	if (loaded && hideAppList) {
		faSendApplicationList(pThis, NULL, 0);
		return;
	}
	faSendApplicationList(pThis, pData, dwCount);
}
void __fastcall hkSendWebSiteList(void* pThis, void* edxUnused, PVOID pData, DWORD dwCount) {
	VReportRadarEvent(L"weblist", hideWebList ? L"教师端拉取浏览网页历史，已返回空清单屏蔽" : L"教师端正在查看你打开的网页记录", 2000);
	if (loaded && hideWebList) {
		faSendWebSiteList(pThis, NULL, 0);
		return;
	}
	faSendWebSiteList(pThis, pData, dwCount);
}
void __fastcall hkSendThumbnail(void* pThis, void* edxUnused, LPBYTE pData, DWORD dwSize) {
	if (loaded) {
		g_lastThumbTick = GetTickCount();
	}
	faSendThumbnail(pThis, pData, dwSize);
}
int __cdecl hkScreenBroadcastActiveCreate(void* pParams, DWORD a2, void* pServer, int a4, void** ppOut) {
	if (loaded) {
		if (!allowMonitor && !fakeMonitor)
			VReportRadarEvent(L"screen", L"教师端发起实时屏幕监视/演示，已屏蔽为黑屏", 15000);
		else if (!allowMonitor && fakeMonitor)
			VReportRadarEvent(L"screen", L"教师端发起实时屏幕监视/演示，已返回伪造画面", 15000);
		else
			VReportRadarEvent(L"screen", L"教师端发起实时屏幕监视/演示（当前允许监视）", 15000);
	}
	return faScreenBroadcastActiveCreate(pParams, a2, pServer, a4, ppOut);
}
static int VFindSnapSlotLocked(HANDLE hSnapshot) {
	for (int i = 0; i < 32; ++i) {
		if (g_procSnapSlots[i].hSnap == hSnapshot) return i;
	}
	return -1;
}
static int VAllocSnapSlotLocked(HANDLE hSnapshot, DWORD initialCount) {
	int idx = VFindSnapSlotLocked(hSnapshot);
	if (idx < 0) {
		idx = g_procSnapNextIdx;
		g_procSnapNextIdx = (g_procSnapNextIdx + 1) % 32;
	}
	g_procSnapSlots[idx].hSnap = hSnapshot;
	g_procSnapSlots[idx].count = initialCount;
	return idx;
}
// StudentMain allocates 256 (0x100) slots of 0x20C bytes for Process32FirstW/NextW
// without bounds-checking the returned count, overflowing the heap when >256 processes exist.
BOOL WINAPI hkProcess32FirstW(HANDLE hSnapshot, LPPROCESSENTRY32W lppe) {
	BOOL ok = faProcess32FirstW(hSnapshot, lppe);
	if (ok && VIsAddressInModule(_ReturnAddress(), L"StudentMain.exe")) {
		VEnsureFakeLocks();
		EnterCriticalSection(&procEnumLock);
		VAllocSnapSlotLocked(hSnapshot, 1);
		LeaveCriticalSection(&procEnumLock);
	}
	return ok;
}
BOOL WINAPI hkProcess32NextW(HANDLE hSnapshot, LPPROCESSENTRY32W lppe) {
	if (VIsAddressInModule(_ReturnAddress(), L"StudentMain.exe")) {
		VEnsureFakeLocks();
		EnterCriticalSection(&procEnumLock);
		int idx = VFindSnapSlotLocked(hSnapshot);
		if (idx >= 0 && g_procSnapSlots[idx].count >= 240) {
			LeaveCriticalSection(&procEnumLock);
			SetLastError(ERROR_NO_MORE_FILES);
			return FALSE;
		}
		LeaveCriticalSection(&procEnumLock);

		BOOL ok = faProcess32NextW(hSnapshot, lppe);
		if (ok) {
			EnterCriticalSection(&procEnumLock);
			int curIdx = VFindSnapSlotLocked(hSnapshot);
			if (curIdx < 0) VAllocSnapSlotLocked(hSnapshot, 2);
			else g_procSnapSlots[curIdx].count++;
			LeaveCriticalSection(&procEnumLock);
		}
		return ok;
	}
	return faProcess32NextW(hSnapshot, lppe);
}

//HOOK Virus stub
EXTERN_C HRESULT __declspec(dllexport) __cdecl TDAjustCreateInstance(CLSID *rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, IID *riid, LPVOID *ppv)
{
	return faTDAjustCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv);
}

HBITMAP hIconRed, hIconGreen, hIconGrey;
HWND hStatusFakeFull, hStatusMain, hStatusLock;


INT_PTR CALLBACK FakeDesktopWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message)
	{
	case WM_INITDIALOG: {
		if(raSetWindowPos) raSetWindowPos(hDlg, HWND_BOTTOM, -screenWidth, -screenHeight, screenWidth, screenHeight, SWP_NOACTIVATE);
		else SetWindowPos(hDlg, HWND_BOTTOM, -screenWidth, -screenHeight, screenWidth, screenHeight, SWP_NOACTIVATE);
		return TRUE;
	}
	case WM_DESTROY: {

		break;
	}
	case WM_DISPLAYCHANGE: {
		VParamInit();
		SendMessage(hDlg, WM_INITDIALOG, NULL, NULL);
		break;
	}
	case WM_QUERYENDSESSION: {
		DestroyWindow(hDlg);
		break;
	}
	default:
		break;
	}
	return 0;
}
INT_PTR CALLBACK MainWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG: {
		SetWindowText(hDlg, L"jiyu byebye Virus Window");

		hIconRed = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_RED));
		hIconGreen = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_GREEN));
		hIconGrey = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_GRRY));

		hStatusMain = GetDlgItem(hDlg, IDC_STATUS_RUNNING);
		hStatusLock = GetDlgItem(hDlg, IDC_STATUS_LOCK);
		hStatusFakeFull = GetDlgItem(hDlg, IDC_STATUS_FAKEFULL);

		SetTimer(hDlg, TIMER_WATCH_DOG_SRV, 6666, NULL);
		SetTimer(hDlg, TIMER_AUTO_HIDE, 2600, NULL);
		SetTimer(hDlg, TIMER_CONN_SYNC, 3000, NULL);
		break;
	}
	case WM_DESTROY: {
		DeleteBitmap(hIconRed);
		DeleteBitmap(hIconGreen);
		DeleteBitmap(hIconGrey);
		KillTimer(hDlg, TIMER_WATCH_DOG_SRV);
		KillTimer(hDlg, TIMER_CONN_SYNC);
		PostQuitMessage(0);
		break;
	}
	case WM_SYSCOMMAND: {
		if (wParam == SC_CLOSE)
			DestroyWindow(hWndMsgCenter);
		break;
	}
	case WM_DISPLAYCHANGE: {
		VParamInit();
		break;
	}
	case WM_COMMAND: {
		switch (wParam)
		{
		case IDC_KILL: {
			PostQuitMessage(0);
			ExitProcess(0);
			break;
		}
		case IDC_SMINSIZE: {
			ShowWindow(hDlg, SW_MINIMIZE);
			break;
		}
		case IDC_SHIDE: {
			RECT rc; GetWindowRect(hDlg, &rc);
			SetWindowPos(hDlg, 0, rc.left, -(rc.bottom - rc.top - 8), 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
			break;
		}
		case IDC_SW_STATUS_FAKEFULL:
		case IDC_SW_STATUS_LOCKED: {
			if (isLocked) {
				if (fakeFull) SendMessage(hStatusLock, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
				else SendMessage(hStatusLock, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			}
			else SendMessage(hStatusLock, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGrey);
			break;
		}
		case IDC_SW_STATUS_MAIN_FLASH: {
			SendMessage(hStatusMain, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
			SetTimer(hDlg, TIMER_LIGNT_DELAY1, 1000, NULL);
			break;
		}
		case IDC_SW_STATUS_MAIN: {
			SendMessage(hStatusMain, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGrey);
			break;
		}
		case IDC_SW_STATUS_MAIN_OUT: {
			SendMessage(hStatusMain, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			break;
		}
		case IDC_SW_STATUS_RB_FLASH: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
			SetTimer(hDlg, TIMER_LIGNT_DELAY2, 500, NULL);
			break;
		}
		case IDC_SW_STATUS_RB: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGrey);
			break;
		}
		case IDC_SW_STATUS_RB_FAIL: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			break;
		}
		case IDC_SW_STATUS_RB_FAIL_FLASH: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			SetTimer(hDlg, TIMER_LIGNT_DELAY2, 500, NULL);
			break;
		}
		case IDC_SW_STATUS_RB_FLASH_FAST: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
			SetTimer(hDlg, TIMER_LIGNT_DELAY2, 200, NULL);
		}
		default:
			break;
		}
		break;
	}
	case WM_COPYDATA: {
		PCOPYDATASTRUCT  pCopyDataStruct = (PCOPYDATASTRUCT)lParam;
		if (pCopyDataStruct->cbData > 0)
		{
			WCHAR recvData[512] = { 0 };
			wcsncpy_s(recvData, 512, (WCHAR *)pCopyDataStruct->lpData, _TRUNCATE);
			VHandleMsg(recvData);
		}
		break;
	}
	case WM_LBUTTONDOWN: {
		RECT rc; GetWindowRect(hDlg, &rc);
		if (rc.top < 0) {
			SetWindowPos(hDlg, 0, rc.left, 0, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
		}
		else {
			ReleaseCapture();
			SendMessage(hDlg, WM_NCLBUTTONDOWN, HTCAPTION, 0);
		}
		break;
	}
	case WM_TIMER: {
		if (wParam == TIMER_AUTO_HIDE) {
			KillTimer(hDlg, TIMER_AUTO_HIDE);
			SendMessage(hDlg, WM_COMMAND, IDC_SHIDE, NULL);
			if (doNotShowVirusWindow)
				ShowWindow(hDlg, SW_HIDE);
			if (forceDisableWatchDog)
				KillTimer(hDlg, TIMER_WATCH_DOG_SRV);
		}
		if (wParam == TIMER_WATCH_DOG_SRV) {
			if (wdCount < 32768)  wdCount++;
			else wdCount = 0;
			WCHAR str[21];
			swprintf_s(str, L"wcd:%d", wdCount);
			VSendMessageBack(str, hDlg);
			SendMessage(hDlg, WM_COMMAND, IDC_SW_STATUS_MAIN_FLASH, NULL);
		}
		if (wParam == TIMER_LIGNT_DELAY1) {
			KillTimer(hDlg, TIMER_LIGNT_DELAY1);
			SendMessage(hDlg, WM_COMMAND, IDC_SW_STATUS_MAIN, NULL);
		}
		if (wParam == TIMER_LIGNT_DELAY2) {
			KillTimer(hDlg, TIMER_LIGNT_DELAY2);
			SendMessage(hDlg, WM_COMMAND, IDC_SW_STATUS_RB, NULL);
		}
		if (wParam == TIMER_CONN_SYNC) {
			VSendJiYuConnInfo(false);
		}
		break;
	}
	case WM_QUERYENDSESSION: {
		VCloseMsgCenter();
		break;
	}
	default:
		break;
	}
	return 0;
}
INT_PTR CALLBACK JiYuWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	/*
	if (message == WM_TIMER) {
		KillTimer(hWnd, wParam);
		return 0;
	}
	*/
	if (message == WM_GETMINMAXINFO) {
		PMINMAXINFO pMinMaxInfo = (PMINMAXINFO)lParam;
		pMinMaxInfo->ptMinTrackSize.x = 0;
		pMinMaxInfo->ptMinTrackSize.y = 0;
		return 0;
	}
	else if (message == WM_SIZE) {
		RECT rcWindow;
		RECT rcClient;
		GetWindowRect(hWnd, &rcWindow);
		GetClientRect(hWnd, &rcClient);
	REGIET:
		if (jiYuGBDeskRdWnd == NULL) {
			jiYuGBDeskRdWnd = FindWindowExW(hWnd, NULL, NULL, L"TDDesk Render Window");
			if (jiYuGBDeskRdWnd == NULL) goto JOUT;

			//处理新版极域的广播工具栏
			if (jiYuVersion == jiYuVersions::jiYuVersions402016HH) {
				jiYuGBToolWnd = FindWindowExW(hWnd, jiYuGBDeskRdWnd, NULL, L"");
				if (jiYuGBToolWnd != NULL) {
					RECT rcTool; GetClientRect(jiYuGBToolWnd, &rcTool);
					jiYuGBToolHeight = rcTool.bottom - rcTool.top;
					VOutPutStatus(L"[D] jiYuGBToolWnd : 0x%08x", jiYuGBToolWnd);
					VOutPutStatus(L"[D] jiYuGBToolHeight : %d", jiYuGBToolHeight);
					//Find tool bar window
					//HWND hBtnTop = GetDlgItem(jiYuGBToolWnd, 0x07E5);
					//HWND hBtnFull = GetDlgItem(jiYuGBToolWnd, 0x03EC);
					//EnableWindow(hBtnFull, FALSE);
				}
			}

			//HOOK TDDesk Render Window for WM_SIZE
			WNDPROC oldWndProc = (WNDPROC)GetWindowLong(jiYuGBDeskRdWnd, GWL_WNDPROC);
			if (oldWndProc != (WNDPROC)JiYuTDDeskWndProc) {
				jiYuTDDeskWndProc = (WNDPROC)oldWndProc;
				SetWindowLong(jiYuGBDeskRdWnd, GWL_WNDPROC, (LONG)JiYuTDDeskWndProc);
				VOutPutStatus(L"[J] Hooked jiYuGBDeskRdWnd %d (0x%08x) WNDPROC", jiYuGBDeskRdWnd, jiYuGBDeskRdWnd);
			}
		}
		if (!IsWindow(jiYuGBDeskRdWnd) || GetParent(jiYuGBDeskRdWnd) != hWnd) {
			jiYuGBDeskRdWnd = NULL;
			goto REGIET;
		}
		if (jiYuGBDeskRdWnd != NULL) {
			ShowWindow(jiYuGBDeskRdWnd, SW_SHOW);
			raMoveWindow(jiYuGBDeskRdWnd, 0, isLocked ? 0 : jiYuGBToolHeight, rcClient.right - rcClient.left,
				rcClient.bottom - rcClient.top - (isLocked ? 0 : jiYuGBToolHeight), TRUE);
		}
	}
	else if (message == WM_SHOWWINDOW)
	{
		if (wParam)
		{
			SendMessage(hWnd, WM_SIZE, NULL, NULL);
			int w = (int)((double)screenWidth * (3.0 / 4.0)), h = (int)((double)screenHeight * (double)(4.0 / 5.0));
			if (raSetWindowPos) raSetWindowPos(hWnd, 0, (screenWidth - w) / 2, (screenHeight - h) / 2, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
			else SetWindowPos(hWnd, 0, (screenWidth - w) / 2, (screenHeight - h) / 2, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
		}
		else jiYuWndCanSize.push_back(hWnd);
	}
	else if (message == WM_DESTROY)
	{
		jiYuWnds.remove(hWnd);
		jiYuWndCanSize.remove(hWnd);
		VSwitchLockState(false);
		isGbFounded = false;
	}
	else if (message == WM_COMMAND) {
		switch (wParam)
		{
		case IDM_FULL:
		case IDM_TOPMOST: return SendMessage(hWnd, WM_SYSCOMMAND, wParam, NULL);
		case IDM_HELP_GB: {
			MessageBox(hWnd, L"这个右键菜单是 jiyu byebye 为方便您控制广播全屏和窗口添加的。\n如果您需要打开极域的右键菜单，请在窗口中心右键。\n关于更多帮助，请查看 jiyu byebye 帮助文档。 ", L"jiyu byebye 提示", MB_ICONINFORMATION);
			return 0;
		}
		case IDM_HELP_GB2: {
			VSendMessageBack(L"hkb:showhelp", hWndMsgCenter);
			return 0;
		}
		case IDM_CLOSE_GB: return SendMessage(hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL);
		}
		if (jiYuVersion == jiYuVersions::jiYuVersions402016HH) {
			switch (wParam)
			{
			case 0x07E5://Top
				return SendMessage(hWnd, WM_SYSCOMMAND, IDM_TOPMOST, (LPARAM)-1);
			case 0x03EC://Full
				return SendMessage(hWnd, WM_SYSCOMMAND, IDM_FULL, NULL);
			default: break;
			}
		}
	}
	else if (message == WM_SYSCOMMAND) {
		switch (wParam)
		{
		case IDM_TOPMOST: {
			LONG oldLong = GetWindowLong(hWnd, GWL_EXSTYLE);
			if ((oldLong & WS_EX_TOPMOST) == WS_EX_TOPMOST)
			{
				gbCurrentIsTop = false;

				CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_UNCHECKED);
				CheckMenuItem(GetSystemMenu(hWnd, FALSE), IDM_TOPMOST, MF_UNCHECKED);
				VSendMessageBack(L"hkb:gbuntop", hWndMsgCenter);
			}
			else {
				//通知允许置顶设置
				if (!allowGbTop) VSendMessageBack(L"hkb:algbtop", hWndMsgCenter);
				gbCurrentIsTop = true;

				CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_CHECKED);
				CheckMenuItem(GetSystemMenu(hWnd, FALSE), IDM_TOPMOST, MF_CHECKED);
				VSendMessageBack(L"hkb:gbtop", hWndMsgCenter);
			}
			if (jiYuVersion == jiYuVersions::jiYuVersions402016HH)
				CheckDlgButton(jiYuGBToolWnd, 0x07E5, gbCurrentIsTop);
			break;
		}
		case IDM_FULL: {
			HMENU hMenu = GetSystemMenu(hWnd, FALSE);
			gbFullManual = !gbFullManual;
			if (gbFullManual) {
				CheckMenuItem(hMenuGb, IDM_FULL, MF_CHECKED);
				CheckMenuItem(hMenu, IDM_FULL, MF_CHECKED);
				VSendMessageBack(L"hkb:gbmfull", hWndMsgCenter);
			}
			else {
				CheckMenuItem(hMenuGb, IDM_FULL, MF_UNCHECKED);
				CheckMenuItem(hMenu, IDM_FULL, MF_UNCHECKED);
				VSendMessageBack(L"hkb:gbmnofull", hWndMsgCenter);
			}
			break;
		}
		case SC_CLOSE: {
			if (MessageBox(hWnd, L"您真的要关闭广播窗口吗？", L"jiyu byebye - 提示", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
			{
				CloseWindow(hWnd);
				DestroyWindow(hWnd);
			}
			break;
		}
		default: break;
		}
	}
	else if (message == WM_KEYUP) {
		if (wParam == VK_ESCAPE && fakeFull)
			SendMessage(hWnd, WM_SYSCOMMAND, IDM_FULL, NULL);
	}
	else if (message == WM_RBUTTONUP) {

		bool showMenu = true;
		POINT pos;
		pos.x = GET_X_LPARAM(lParam);
		pos.y = GET_Y_LPARAM(lParam);

		if (jiYuVersion == jiYuVersions::jiYuVersions40 && (pos.x > 60 || pos.y > 20)) 
			showMenu = false;
		if (showMenu) {
			ClientToScreen(hWnd, &pos);
			int id = TrackPopupMenu(hMenuGb, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, pos.x + 10, pos.y + 10, NULL, hWnd, NULL);
			SendMessage(hWnd, WM_COMMAND, id, NULL);
		}
	}
JOUT:
	if (jiYuWndProc) return jiYuWndProc(hWnd, message, wParam, lParam);
	else return DefWindowProc(hWnd, message, wParam, lParam);
}
INT_PTR CALLBACK JiYuTDDeskWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_SIZE) {
		RECT rcParent;
		GetClientRect(GetParent(hWnd), &rcParent);
		int w = LOWORD(lParam), h = HIWORD(lParam),
			rw = rcParent.right - rcParent.left, rh = rcParent.bottom - rcParent.top - (isLocked ? 0 : jiYuGBToolHeight);
		if (w != rw || h != rh) 
			raMoveWindow(hWnd, 0, isLocked ? 0 : jiYuGBToolHeight, rw, rh, TRUE);
	}
	else if (message == WM_RBUTTONUP) SendMessage(GetParent(hWnd), message, wParam, lParam);
	else if (message == WM_KEYUP) SendMessage(GetParent(hWnd), message, wParam, lParam);
	if (jiYuTDDeskWndProc) return jiYuTDDeskWndProc(hWnd, message, wParam, lParam);
	else return DefWindowProc(hWnd, message, wParam, lParam);
}


