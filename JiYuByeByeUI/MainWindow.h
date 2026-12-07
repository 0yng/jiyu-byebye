#pragma once
#include "stdafx.h"

#define MAIN_WND_CLS_NAME L"JiYuByeByeWindow"
#define MAIN_WND_NAME L"jiyu byebye"

#ifdef JIYUBYEBYEUI_EXPORTS

#include "sciter-x.h"
#include "sciter-x-host-callback.h"
#include <ShellAPI.h>
#include "../JiYuByeBye/TrainerWorker.h"
#include "../JiYuByeBye/Logger.h"
#include "../JiYuByeBye/SysHlp.h"
#include "HelpWindow.h"
#include "ScanIPWindow.h"
#include <list>
#include <vector>
#include "../JiYuByeBye/AppPublic.h"

extern JTApp* currentApp;

class MainWindow : public sciter::host<MainWindow>, public sciter::event_handler, public TrainerWorkerCallback
{
	HWND _hWnd;
	bool _firstShow = true;

	static LRESULT CALLBACK	wndProc(HWND, UINT, WPARAM, LPARAM);
	static MainWindow* ptr(HWND hwnd);

	bool initClass();

public:
	// notification_handler traits:
	HWND get_hwnd() { return _hWnd; }
	HINSTANCE get_resource_instance() { return currentApp->GetInstance(); }

	WCHAR wndClassName[64];

	MainWindow();
	~MainWindow();
	bool init(); // instance
	bool isValid() const { return _hWnd != 0; }

	int RunLoop();
	void Close();

	sciter::value inspectorIsPresent();
	sciter::value docunmentComplete();
	sciter::value exitClick();
	sciter::value toGithub();
	sciter::value toUpstream();

	// Native script APIs for the redesigned multi-page UI
	sciter::value apiToggleTopMost();
	sciter::value apiToggleWorker();
	sciter::value apiSwitchFakeFull();
	sciter::value apiKillJiYu();
	sciter::value apiRerunJiYu();
	sciter::value apiLocateJiYu();
	sciter::value apiHideToTray();
	sciter::value apiReadPassword(sciter::value mode);
	sciter::value apiCopyText(sciter::value text);
	sciter::value apiUnloadNetFilter();
	sciter::value apiFindProcess(sciter::value name);
	sciter::value apiKillProcess(sciter::value pid, sciter::value force);
	sciter::value apiRunWorkerOp(sciter::value opName);
	sciter::value apiPowerAction(sciter::value action, sciter::value arg);
	sciter::value apiDriverAction(sciter::value action);
	sciter::value apiOpenScanIpWindow();
	sciter::value apiCheckUdpPort();
	sciter::value apiSendQuickUdp(sciter::value type, sciter::value ip, sciter::value port, sciter::value payload);
	sciter::value apiOpenHelpWindow();
	sciter::value apiOpenLegacyConfig();
	sciter::value apiUninstallApp();
	sciter::value apiRunCommand(sciter::value cmd);
	sciter::value apiGetAllSettings();
	sciter::value apiSaveAllSettings(sciter::value settingsMap);
	sciter::value apiResetDefaultSettings();
	sciter::value apiGetNetworkInfo();
	sciter::value apiBrowseFakeImage();
	sciter::value apiGetSystemIdentityInfo();
	sciter::value apiRestartJiYu();
	sciter::value apiRefreshConnInfo();

	BEGIN_FUNCTION_MAP
		FUNCTION_0("inspectorIsPresent", inspectorIsPresent);
		FUNCTION_0("docunmentComplete", docunmentComplete);
		FUNCTION_0("toGithub", toGithub);
		FUNCTION_0("toUpstream", toUpstream);
		FUNCTION_0("exitClick", exitClick);
		FUNCTION_0("toggleTopMost", apiToggleTopMost);
		FUNCTION_0("toggleWorker", apiToggleWorker);
		FUNCTION_0("switchFakeFull", apiSwitchFakeFull);
		FUNCTION_0("killJiYu", apiKillJiYu);
		FUNCTION_0("rerunJiYu", apiRerunJiYu);
		FUNCTION_0("locateJiYu", apiLocateJiYu);
		FUNCTION_0("hideToTray", apiHideToTray);
		FUNCTION_1("readPassword", apiReadPassword);
		FUNCTION_1("copyText", apiCopyText);
		FUNCTION_0("unloadNetFilter", apiUnloadNetFilter);
		FUNCTION_1("findProcess", apiFindProcess);
		FUNCTION_2("killProcess", apiKillProcess);
		FUNCTION_1("runWorkerOp", apiRunWorkerOp);
		FUNCTION_2("powerAction", apiPowerAction);
		FUNCTION_1("driverAction", apiDriverAction);
		FUNCTION_0("openScanIpWindow", apiOpenScanIpWindow);
		FUNCTION_0("checkUdpPort", apiCheckUdpPort);
		FUNCTION_4("sendQuickUdp", apiSendQuickUdp);
		FUNCTION_0("openHelpWindow", apiOpenHelpWindow);
		FUNCTION_0("openLegacyConfig", apiOpenLegacyConfig);
		FUNCTION_0("uninstallApp", apiUninstallApp);
		FUNCTION_1("runCommand", apiRunCommand);
		FUNCTION_0("getAllSettings", apiGetAllSettings);
		FUNCTION_1("saveAllSettings", apiSaveAllSettings);
		FUNCTION_0("resetDefaultSettings", apiResetDefaultSettings);
		FUNCTION_0("getNetworkInfo", apiGetNetworkInfo);
		FUNCTION_0("browseFakeImage", apiBrowseFakeImage);
		FUNCTION_0("getSystemIdentityInfo", apiGetSystemIdentityInfo);
		FUNCTION_0("restartJiYu", apiRestartJiYu);
		FUNCTION_0("refreshConnInfo", apiRefreshConnInfo);
	END_FUNCTION_MAP

	//Tray
	void CreateTrayIcon(HWND hDlg);
	void ShowTrayBaloonTip(const wchar_t* title, const wchar_t* text);

	bool on_event(HELEMENT he, HELEMENT target, BEHAVIOR_EVENTS type, UINT_PTR reason) override;

private:

	NOTIFYICONDATA nid;
	int WM_TASKBARCREATED = 0;
	HMENU hMenuTray = NULL;

	int hotkeyShowHide = 0;
	int hotkeySwFull = 0;

	bool isUserCancel = false;
	bool hideTipShowed = false;
	bool domComplete = false;
	bool trayCreated = false;

	// Settings
	bool setTopMost = false;
	bool setAutoIncludeFullWindow = false;
	bool setAllowAllRunOp = true;
	bool setAllowGbTop = false;
	bool setAllowMonitor = true;
	bool setFakeMonitor = false;
	std::wstring setFakeMonitorImage;
	bool setSpoofDeviceNameEnabled = false;
	std::wstring setSpoofDeviceName;
	bool setSpoofUserNameEnabled = false;
	std::wstring setSpoofUserName;
	bool setSpoofMacEnabled = false;
	std::wstring setSpoofMac;
	bool setHideAppList = false;
	bool setHideWebList = false;
	bool setAllowControl = false;
	bool setAutoForceKill = false;
	bool setProhibitKillProcess = true;
	bool setProhibitCloseWindow = true;
	bool setBandAllRunOp = false;
	bool setDoNotShowTrayIcon = false;
	bool setDisableDriver = false;
	bool setSelfProtect = true;
	bool setDoNotShowVirusWindow = true;
	bool setForceInstallInCurrentDir = false;
	bool setForceDisableWatchDog = false;
	bool setInjectMasterHelper = false;
	bool setInjectProcHelper64 = false;
	int setCkInterval = 3100;
	int setHotKeyFakeFull = 1606;
	int setHotKeyShowHide = 1604;
	std::wstring setKillProcess = L"NtTerminateProcess";
	std::wstring setInjectMode = L"RemoteThread";

	HelpWindow* currentHelpWindow = nullptr;
	ScanIPWindow* currentScanIPWindow = nullptr;

	Logger* currentLogger = nullptr;
	TrainerWorker* currentWorker = nullptr;
	TrainerStatus currentStatus = TrainerStatusNotFound;
	bool currentControlled = false;

	// Cached initial state before DOM completes
	bool hasCachedState = false;
	TrainerStatus cachedStatus = TrainerStatusNotFound;
	std::wstring cachedTextMain;
	std::wstring cachedTextMore;
	bool hasCachedStudentInfo = false;
	bool cachedStudentRunning = false;
	std::wstring cachedStudentPath;
	DWORD cachedStudentPid = 0;

	bool hasCachedConnInfo = false;
	std::wstring cachedTeacherIp = L"未连接";
	std::wstring cachedDisplayName = L"-";
	bool cachedConnLocked = false;
	std::wstring cachedConnMonMode = L"allow";
	bool cachedConnCtrlAllowed = false;
	bool cachedConnHideApps = false;
	bool cachedConnHideWebs = false;
	struct RadarCacheItem { std::wstring type; std::wstring detail; };
	std::vector<RadarCacheItem> pendingRadarEvents;

	sciter::dom::element status_area;
	sciter::dom::element input_cmd;

	int autoShutSec = 0;

	void OnWmCommand(WPARAM wParam);
	BOOL OnWmCreate();
	void OnWmDestroy();
	void OnWmHotKey(WPARAM wParam);
	void OnFirstShow();
	void OnWmTimer(WPARAM wParam);
	void OnWmUser(WPARAM wParam, LPARAM lParam);
	void OnRunCmd(LPCWSTR cmd);

	void OnUpdateStudentMainInfo(bool running, LPCWSTR fullPath, DWORD pid, bool byuser) override;
	void OnUpdateState(TrainerStatus status, LPCWSTR textMain, LPCWSTR textMore) override;
	void OnResolveBlackScreenWindow() override;
	void OnBeforeSendStartConf() override;
	HWND GetMainHWND() override { return _hWnd; }
	void OnSimpleMessageCallback(LPCWSTR text) override;
	void OnAllowGbTop() override;
	void OnShowHelp() override;
	void OnSwitchLockStatus(bool locked) override;
	void OnRadarEvent(LPCWSTR eventType, LPCWSTR detail) override;
	void OnUpdateJiYuConnInfo(LPCWSTR teacherIp, LPCWSTR displayName, bool locked, LPCWSTR monMode, bool controlAllowed, bool hideApps, bool hideWebs) override;

	void ShowHelp();
	void CloseHelp();
	void ApplyTopMost(bool enable);
	void ApplyTrayIconVisibility(bool show);
	void RegisterAppHotkeys();
	void PushStateToUi(TrainerStatus status, LPCWSTR textMain, LPCWSTR textMore);
	void PushStudentInfoToUi(bool running, LPCWSTR fullPath, DWORD pid);
	void PushConnInfoToUi();
	void PushRadarEventToUi(LPCWSTR eventType, LPCWSTR detail);

	void ShowFastTip(LPCWSTR text);
	void CloseFastTip();
	void ShowFastMessage(LPCWSTR title, LPCWSTR text);
	void CloseCmdsTip();

	void LoadSettings();
	void LoadSettingsToUi();
	void SaveSettings();
	void SaveSettingsOnQuit();
	void ResetSettings();

	static void LogCallBack(const wchar_t* str, LogLevel level, LPARAM lParam);
	void WriteLogItem(const wchar_t* str, LogLevel level);
	void WritePendingLogs();
};

#endif
