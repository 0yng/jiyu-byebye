#include "stdafx.h"
#include "MainWindow.h"
#include "ConfigWindow.h"
#include "ScanIPWindow.h"
#include "resource.h"
#include "../JiYuByeBye/JiYuByeBye.h"
#include "../JiYuByeBye/AppPublic.h"
#include "../JiYuByeBye/StringHlp.h"
#include "../JiYuByeBye/StringSplit.h"
#include "../JiYuByeBye/KernelUtils.h"
#include "../JiYuByeBye/DriverLoader.h"
#include "../JiYuByeBye/SysHlp.h"
#include "../JiYuByeBye/NetUtils.h"
#include <iphlpapi.h>
#include "../JiYuByeBye/MD5Utils.h"
#include "../JiYuByeBye/PathHelper.h"
#include <regex>

using namespace std;

#define TIMER_AOP 2
#define TIMER_RB_DELAY 3
#define TIMER_HIDE_DELAY 4
#define TIMER_AUTO_SHUT 5

extern JTApp* currentApp;
Logger* currentLogger;

HWND hWndMain = NULL;
int screenWidth, screenHeight;

MainWindow::MainWindow()
{
	currentLogger = currentApp->GetLogger();

	asset_add_ref();
	swprintf_s(wndClassName, MAIN_WND_CLS_NAME);

	if (!initClass()) return;

	screenWidth = GetSystemMetrics(SM_CXSCREEN);
	screenHeight = GetSystemMetrics(SM_CYSCREEN);

	hWndMain = CreateWindow(wndClassName, MAIN_WND_NAME, WS_POPUP, 0, 0, 860, 580, NULL, NULL, currentApp->GetInstance(), this);
	if (!hWndMain)
		return;

	_hWnd = hWndMain;

	init();

	if (currentApp->GetAppIsHiddenMode())
		ShowWindow(_hWnd, SW_SHOW);
	else
		ShowWindow(_hWnd, currentApp->GetAppShowCmd());

	UpdateWindow(_hWnd);
}
MainWindow::~MainWindow()
{
	fuck();
	_hWnd = nullptr;
}

bool MainWindow::initClass()
{
	WNDCLASSEXW wcex;
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = wndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = currentApp->GetInstance();
	wcex.hIcon = (HICON)LoadImage(currentApp->GetInstance(), MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName = 0;
	wcex.lpszClassName = wndClassName;
	wcex.hIconSm = (HICON)LoadImage(wcex.hInstance, MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);

	if (RegisterClassExW(&wcex) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
		return TRUE;
	return FALSE;
}
MainWindow* MainWindow::ptr(HWND hwnd)
{
	return reinterpret_cast<MainWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
}
bool MainWindow::init()
{
	SciterSetOption(_hWnd, SCITER_ALPHA_WINDOW, TRUE);
	SetWindowLongPtr(_hWnd, GWLP_USERDATA, LONG_PTR(this));
	setup_callback();
	attach_dom_event_handler(_hWnd, this);

	LoadSettings();

	currentLogger = currentApp->GetLogger();
	currentLogger->SetLogOutPut(LogOutPutCallback);
	currentLogger->SetLogOutPutCallback(LogCallBack, (LPARAM)this);

	currentWorker = currentApp->GetTrainerWorker();
	currentWorker->SetUpdateInfoCallback(this);

	currentApp->LoadDriver();

	BOOL result = FALSE;
	HRSRC hResource = FindResource(currentApp->GetInstance(), MAKEINTRESOURCE(IDR_HTML_MAIN), RT_HTML);
	if (hResource) {
		HGLOBAL hg = LoadResource(currentApp->GetInstance(), hResource);
		if (hg) {
			LPVOID pData = LockResource(hg);
			if (pData)
				result = load_html((LPCBYTE)pData, SizeofResource(currentApp->GetInstance(), hResource));
		}
	}

	return result;
}
sciter::value MainWindow::inspectorIsPresent()
{
	HWND hwnd = FindWindow(WSTR("H-SMILE-FRAME"), WSTR("Sciter's Inspector"));
	return sciter::value(hwnd != NULL);
}
sciter::value MainWindow::docunmentComplete()
{
	sciter::dom::element root = get_root();
	status_area = root.get_element_by_id(L"status_area");
	input_cmd = root.get_element_by_id(L"input_cmd");

	domComplete = true;

	LoadSettingsToUi();
	WritePendingLogs();

	if (hasCachedState) {
		PushStateToUi(cachedStatus, cachedTextMain.c_str(), cachedTextMore.c_str());
	}
	if (hasCachedStudentInfo) {
		PushStudentInfoToUi(cachedStudentRunning, cachedStudentPath.c_str(), cachedStudentPid);
	}
	if (hasCachedConnInfo) {
		PushConnInfoToUi();
	}
	for (size_t i = 0; i < pendingRadarEvents.size(); ++i) {
		PushRadarEventToUi(pendingRadarEvents[i].type.c_str(), pendingRadarEvents[i].detail.c_str());
	}
	pendingRadarEvents.clear();

	return sciter::value(domComplete);
}
sciter::value MainWindow::exitClick()
{
	SendMessage(_hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL);
	return sciter::value::null();
}
sciter::value MainWindow::toGithub() {
	SysHlp::OpenUrl(L"https://github.com/0yng/jiyu-byebye");
	return sciter::value::null();
}
sciter::value MainWindow::toUpstream() {
	SysHlp::OpenUrl(L"https://github.com/imengyu/JiYuTrainer");
	return sciter::value::null();
}

// ---------- Native Script APIs ----------

void MainWindow::ApplyTopMost(bool enable)
{
	setTopMost = enable;
	if (enable) {
		SetTimer(_hWnd, TIMER_AOP, 400, NULL);
		SetWindowPos(hWndMain, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	}
	else {
		KillTimer(_hWnd, TIMER_AOP);
		SetWindowPos(hWndMain, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	}
}

void MainWindow::RegisterAppHotkeys()
{
	if (hotkeyShowHide) UnregisterHotKey(_hWnd, hotkeyShowHide);
	if (hotkeySwFull) UnregisterHotKey(_hWnd, hotkeySwFull);

	UINT mod = 0, vk = 0;
	SysHlp::HotKeyCtlToKeyCode(setHotKeyShowHide, &mod, &vk);
	if (!RegisterHotKey(_hWnd, hotkeyShowHide, mod, vk))
		currentLogger->LogWarn(L"热键 快速显示/隐藏窗口 注册失败，请检查是否有程序占用，错误：%d", GetLastError());

	mod = 0; vk = 0;
	SysHlp::HotKeyCtlToKeyCode(setHotKeyFakeFull, &mod, &vk);
	if (!RegisterHotKey(_hWnd, hotkeySwFull, mod, vk))
		currentLogger->LogWarn(L"热键 紧急全屏 注册失败，请检查是否有程序占用，错误：%d", GetLastError());
}

sciter::value MainWindow::apiToggleTopMost()
{
	ApplyTopMost(!setTopMost);
	currentApp->GetSettings()->SetSettingBool(L"TopMost", setTopMost);
	return sciter::value(setTopMost);
}

sciter::value MainWindow::apiToggleWorker()
{
	if (!currentWorker) return sciter::value(false);
	if (currentWorker->Running()) {
		currentWorker->Stop();
		currentLogger->LogInfo(L"控制器已停止");
	}
	else {
		currentWorker->Start();
		currentLogger->LogInfo(L"控制器正在运行");
	}
	return sciter::value(currentWorker->Running());
}

sciter::value MainWindow::apiSwitchFakeFull()
{
	if (!currentWorker) return sciter::value(false);
	bool fakeFull = currentWorker->SwitchFakeFull();
	if (!fakeFull)
		ShowFastTip(L"已退出紧急全屏模式");
	else
		ShowFastTip(L"已切换至紧急全屏模式（再按快捷键或点击按钮退出）");
	return sciter::value(fakeFull);
}

sciter::value MainWindow::apiKillJiYu()
{
	if (!currentWorker) return sciter::value(false);
	bool ok = currentWorker->Kill();
	if (ok) ShowFastTip(L"已成功结束极域电子教室");
	return sciter::value(ok);
}

sciter::value MainWindow::apiRerunJiYu()
{
	if (!currentWorker) return sciter::value(false);
	bool ok = currentWorker->Rerun();
	if (ok) ShowFastTip(L"已启动极域电子教室");
	return sciter::value(ok);
}

sciter::value MainWindow::apiLocateJiYu()
{
	TCHAR strFilename[MAX_PATH] = { 0 };
	if (SysHlp::ChooseFileSingal(_hWnd, NULL, L"请选择极域主进程 StudentMain.exe 的位置",
		L"StudentMain.exe\0*.exe\0所有文件(*.*)\0*.*\0\0\0",
		strFilename, NULL, strFilename, MAX_PATH)) {
		if (currentWorker->AppointStudentMainLocation(strFilename)) {
			ShowFastTip(L"已更改极域主进程位置");
			return sciter::value(strFilename);
		}
		else {
			ShowFastMessage(L"路径无效", L"您选择的主进程位置无效，请选择正确的 StudentMain.exe。");
		}
	}
	return sciter::value(L"");
}

sciter::value MainWindow::apiHideToTray()
{
	ShowWindow(_hWnd, SW_HIDE);
	if (!setTopMost) SetWindowPos(_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	if (!hideTipShowed) {
		ShowTrayBaloonTip(L"jiyu byebye 提示", L"窗口隐藏到此处了，双击这里显示主界面");
		hideTipShowed = true;
	}
	return sciter::value(true);
}

sciter::value MainWindow::apiReadPassword(sciter::value mode)
{
	sciter::value res = sciter::value::make_map();
	if (!currentWorker) {
		res.set_item("ok", sciter::value(false));
		return res;
	}

	int m = mode.get(1);
	LPCWSTR passwd = (LPCWSTR)currentWorker->RunOperation(m == 1 ? TrainerWorkerOp3 : TrainerWorkerOp2);
	if (passwd) {
		res.set_item("ok", sciter::value(true));
		res.set_item("empty", sciter::value(StrEmepty(passwd)));
		res.set_item("password", sciter::value(passwd));
	}
	else {
		res.set_item("ok", sciter::value(false));
		res.set_item("empty", sciter::value(false));
		res.set_item("password", sciter::value(L""));
	}
	return res;
}

sciter::value MainWindow::apiCopyText(sciter::value text)
{
	std::wstring s = text.to_string();
	bool ok = SysHlp::CopyToClipBoard(s.c_str());
	if (ok) ShowFastTip(L"已复制到剪贴板");
	return sciter::value(ok);
}

sciter::value MainWindow::apiUnloadNetFilter()
{
	if (MessageBox(_hWnd,
		L"您是否希望解除极域的网络控制？此操作会卸载极域的网络过滤驱动（TDNetFilter），卸载后网络将不受其控制。\n"
		L"卸载过程中可能短暂卡顿，此操作开机后执行一次即可。\n提示：卸载后如网页仍无法打开，可在“控制面板 > 网络和共享中心 > 更改适配器选项”中将网卡禁用再启用。",
		L"jiyu byebye - 解除网络控制", MB_ICONWARNING | MB_YESNO) == IDYES) {
		if (currentWorker && currentWorker->RunOperation(TrainerWorkerOp5)) {
			ShowFastTip(L"卸载极域网络过滤驱动成功");
			return sciter::value(true);
		}
		else {
			ShowFastTip(L"未能卸载网络过滤驱动（可能未安装或无权限）");
		}
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiFindProcess(sciter::value name)
{
	if (!currentWorker) return sciter::value(0);
	std::wstring pname = name.to_string();
	if (pname.empty()) return sciter::value(0);
	DWORD pid = 0;
	if (currentWorker->FindProcess(pname.c_str(), &pid)) {
		currentLogger->LogInfo(L"进程 %s 的首个 PID 为：%d", pname.c_str(), pid);
		return sciter::value((int)pid);
	}
	currentLogger->LogWarn(L"未找到进程：%s", pname.c_str());
	return sciter::value(0);
}

sciter::value MainWindow::apiKillProcess(sciter::value pidVal, sciter::value forceVal)
{
	if (!currentWorker) return sciter::value(false);
	DWORD pid = (DWORD)pidVal.get(0);
	bool force = forceVal.get(false);
	bool ok = currentWorker->KillProcess(pid, force);
	if (ok) ShowFastTip(L"结束进程操作已执行，详情见日志");
	else ShowFastTip(L"结束进程失败，详情见日志");
	return sciter::value(ok);
}

sciter::value MainWindow::apiRunWorkerOp(sciter::value opName)
{
	if (!currentWorker) return sciter::value(false);
	std::wstring op = opName.to_string();
	if (op == L"boom") {
		currentWorker->RunOperation(TrainerWorkerOpVirusBoom);
		currentLogger->Log(L"已发送强制爆破指令 (ss)");
		ShowFastTip(L"已向极域注入端发送强制爆破指令");
		return sciter::value(true);
	}
	else if (op == L"quit") {
		currentWorker->RunOperation(TrainerWorkerOpVirusQuit);
		currentLogger->Log(L"已与极域分离 (ckend)");
		ShowFastTip(L"已发送与极域分离指令");
		return sciter::value(true);
	}
	else if (op == L"unload_virus") {
		currentWorker->RunOperation(TrainerWorkerOpVirusBoom);
		currentWorker->RunOperation(TrainerWorkerOpForceUnLoadVirus);
		ShowFastTip(L"已执行强制卸载注入模块");
		return sciter::value(true);
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiPowerAction(sciter::value actionVal, sciter::value argVal)
{
	std::wstring act = actionVal.to_string();
	if (act == L"shutdown") {
		if (MessageBox(_hWnd, L"确认立即关闭计算机？", L"jiyu byebye - 警告", MB_YESNO | MB_ICONEXCLAMATION) == IDYES) {
			OnRunCmd(L"sss");
			return sciter::value(true);
		}
	}
	else if (act == L"reboot") {
		if (MessageBox(_hWnd, L"确认立即重启计算机？", L"jiyu byebye - 警告", MB_YESNO | MB_ICONEXCLAMATION) == IDYES) {
			OnRunCmd(L"ssr");
			return sciter::value(true);
		}
	}
	else if (act == L"kshutdown") {
		if (MessageBox(_hWnd, L"确认执行内核级立即关机（极域无法拦截，注意保存数据）？", L"jiyu byebye - 危险操作", MB_YESNO | MB_ICONWARNING) == IDYES) {
			currentApp->RunOperation(AppOperationKShutdown);
			return sciter::value(true);
		}
	}
	else if (act == L"kreboot") {
		if (MessageBox(_hWnd, L"确认执行内核级立即重启（极域无法拦截，注意保存数据）？", L"jiyu byebye - 危险操作", MB_YESNO | MB_ICONWARNING) == IDYES) {
			currentApp->RunOperation(AppOperationKReboot);
			return sciter::value(true);
		}
	}
	else if (act == L"timer") {
		int sec = argVal.get(-1);
		if (sec < 0) {
			KillTimer(_hWnd, TIMER_AUTO_SHUT);
			autoShutSec = 0;
			currentLogger->Log(L"定时关机已取消");
			ShowFastTip(L"定时关机已取消");
			return sciter::value(0);
		}
		else if (sec > 0) {
			autoShutSec = sec;
			SetTimer(_hWnd, TIMER_AUTO_SHUT, 1000, NULL);
			currentLogger->Log(L"预定将在 %d 秒后关机", autoShutSec);
			ShowFastTip(L"已设定定时关机");
			return sciter::value(autoShutSec);
		}
	}
	else if (act == L"kill_exit") {
		isUserCancel = true;
		if (currentWorker) currentWorker->Kill(true);
		Close();
		return sciter::value(true);
	}
	else if (act == L"detach_exit") {
		isUserCancel = true;
		if (currentWorker) currentWorker->RunOperation(TrainerWorkerOpVirusQuit);
		Close();
		return sciter::value(true);
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiDriverAction(sciter::value actionVal)
{
	std::wstring act = actionVal.to_string();
	if (act == L"load") {
		currentApp->RunOperation(AppOperationForceLoadDriver);
		ShowFastTip(XDriverLoaded() ? L"内核驱动已加载" : L"驱动加载失败（64位系统或无签名限制时可能不可用）");
		return sciter::value(XDriverLoaded() != FALSE);
	}
	else if (act == L"unload") {
		currentApp->RunOperation(AppOperationUnLoadDriver);
		ShowFastTip(L"已执行驱动卸载");
		return sciter::value(XDriverLoaded() != FALSE);
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiOpenScanIpWindow()
{
	if (currentScanIPWindow == nullptr)
		currentScanIPWindow = new ScanIPWindow(_hWnd);
	else
		currentScanIPWindow->Show();
	return sciter::value(true);
}

sciter::value MainWindow::apiCheckUdpPort()
{
	if (JyUdpAttack::currentJyUdpAttack) {
		JyUdpAttack::currentJyUdpAttack->CheckStudentMainTCPPort(_hWnd);
		return sciter::value(true);
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiSendQuickUdp(sciter::value typeVal, sciter::value ipVal, sciter::value portVal, sciter::value payloadVal)
{
	if (!JyUdpAttack::currentJyUdpAttack) return sciter::value(false);

	std::wstring type = typeVal.to_string();
	std::wstring ipStr = ipVal.to_string();
	int port = portVal.get(4705);
	std::wstring payload = payloadVal.to_string();

	if (ipStr.empty()) {
		ShowFastTip(L"请输入目标主机 IP 地址");
		return sciter::value(false);
	}
	if (port < 0 || port > 65535) {
		ShowFastTip(L"端口必须是 0 - 65535 之间的数字");
		return sciter::value(false);
	}

	vector<wstring> ips;
	SplitString(ipStr, ips, L",");
	wregex express(L"^(25[0-5]|2[0-4]\\d|[0-1]?\\d?\\d)(\\.(25[0-5]|2[0-4]\\d|[0-1]?\\d?\\d)){3}$");
	for (size_t i = 0; i < ips.size(); ++i) {
		if (!regex_match(ips[i].begin(), ips[i].end(), express)) {
			ShowFastTip(L"IP 地址格式不正确，多个 IP 请用英文逗号分隔");
			return sciter::value(false);
		}
	}

	JyUdpAttack::currentJyUdpAttack->sendResultReceivehWnd = _hWnd;

	if (type == L"msg") {
		if (payload.empty() || payload.length() > 100) {
			ShowFastTip(L"文字内容不能为空且长度不超过 100 个字符");
			return sciter::value(false);
		}
		for (auto& ip : ips) JyUdpAttack::currentJyUdpAttack->SendText(ip, (DWORD)port, payload);
	}
	else if (type == L"cmd") {
		if (payload.empty() || payload.length() > 512) {
			ShowFastTip(L"命令不能为空且长度不超过 512 个字符");
			return sciter::value(false);
		}
		for (auto& ip : ips) JyUdpAttack::currentJyUdpAttack->SendCommand(ip, (DWORD)port, payload);
	}
	else if (type == L"shutdown") {
		if (MessageBox(_hWnd, L"确认向目标主机发送关机指令？", L"jiyu byebye - 提示", MB_YESNO | MB_ICONEXCLAMATION) != IDYES)
			return sciter::value(false);
		for (auto& ip : ips) JyUdpAttack::currentJyUdpAttack->SendShutdown(ip, (DWORD)port);
	}
	else if (type == L"reboot") {
		if (MessageBox(_hWnd, L"确认向目标主机发送重启指令？", L"jiyu byebye - 提示", MB_YESNO | MB_ICONEXCLAMATION) != IDYES)
			return sciter::value(false);
		for (auto& ip : ips) JyUdpAttack::currentJyUdpAttack->SendReboot(ip, (DWORD)port);
	}
	return sciter::value(true);
}

sciter::value MainWindow::apiGetNetworkInfo()
{
	sciter::value m = sciter::value::make_map();
	std::wstring ips = NetUtils::GetIP(AF_INET);
	m.set_item("localIps", sciter::value(ips.c_str()));
	return m;
}

sciter::value MainWindow::apiBrowseFakeImage()
{
	TCHAR strFilename[MAX_PATH] = { 0 };
	if (SysHlp::ChooseFileSingal(_hWnd, NULL, L"选择用于伪造屏幕的图片",
		L"图片文件 (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0所有文件 (*.*)\0*.*\0\0\0",
		strFilename, NULL, strFilename, MAX_PATH)) {
		return sciter::value(strFilename);
	}
	return sciter::value(L"");
}

sciter::value MainWindow::apiGetSystemIdentityInfo()
{
	sciter::value m = sciter::value::make_map();

	WCHAR compName[MAX_COMPUTERNAME_LENGTH + 1] = { 0 };
	DWORD compLen = _countof(compName);
	if (!GetComputerNameW(compName, &compLen)) compName[0] = L'\0';

	WCHAR userName[256] = { 0 };
	DWORD userLen = _countof(userName);
	if (!GetUserNameW(userName, &userLen)) userName[0] = L'\0';

	WCHAR macStr[32] = L"-";
	HMODULE hIp = GetModuleHandleW(L"iphlpapi.dll");
	if (!hIp) hIp = LoadLibraryW(L"iphlpapi.dll");
	if (hIp) {
		typedef ULONG (WINAPI *fnGetAdaptersInfo)(PIP_ADAPTER_INFO, PULONG);
		auto pGetAdaptersInfo = (fnGetAdaptersInfo)GetProcAddress(hIp, "GetAdaptersInfo");
		if (pGetAdaptersInfo) {
			ULONG bufLen = sizeof(IP_ADAPTER_INFO) * 8;
			IP_ADAPTER_INFO* pInfo = (IP_ADAPTER_INFO*)malloc(bufLen);
			if (pInfo) {
				ULONG ret = pGetAdaptersInfo(pInfo, &bufLen);
				if (ret == ERROR_BUFFER_OVERFLOW) {
					free(pInfo);
					pInfo = (IP_ADAPTER_INFO*)malloc(bufLen);
					if (pInfo) ret = pGetAdaptersInfo(pInfo, &bufLen);
				}
				if (ret == ERROR_SUCCESS && pInfo) {
					for (PIP_ADAPTER_INFO cur = pInfo; cur != NULL; cur = cur->Next) {
						if (cur->Type != MIB_IF_TYPE_LOOPBACK && cur->AddressLength == 6) {
							swprintf_s(macStr, L"%02X-%02X-%02X-%02X-%02X-%02X",
								cur->Address[0], cur->Address[1], cur->Address[2],
								cur->Address[3], cur->Address[4], cur->Address[5]);
							break;
						}
					}
				}
				if (pInfo) free(pInfo);
			}
		}
	}

	std::wstring ips = NetUtils::GetIP(AF_INET);
	m.set_item("computerName", sciter::value(compName));
	m.set_item("userName", sciter::value(userName));
	m.set_item("macAddress", sciter::value(macStr));
	m.set_item("localIps", sciter::value(ips.c_str()));
	return m;
}

sciter::value MainWindow::apiRestartJiYu()
{
	if (!currentWorker) return sciter::value(false);
	currentWorker->Kill(true);
	Sleep(600);
	bool ok = currentWorker->Rerun(false);
	if (ok) ShowFastTip(L"已重启极域电子教室，伪装参数将在初始化阶段生效");
	return sciter::value(ok);
}

sciter::value MainWindow::apiRefreshConnInfo()
{
	if (currentWorker) {
		currentWorker->SendMessageToVirus(L"hk:getinfo");
		return sciter::value(true);
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiOpenHelpWindow()
{
	ShowHelp();
	return sciter::value(true);
}

sciter::value MainWindow::apiOpenLegacyConfig()
{
	ShowMoreSettings(_hWnd);
	LoadSettings();
	LoadSettingsToUi();
	return sciter::value(true);
}

sciter::value MainWindow::apiUninstallApp()
{
	if (MessageBox(_hWnd, L"你是否真的要卸载本软件？\n卸载会删除本软件相关安装文件，但不会删除源安装包；并且卸载过程中会暂时结束极域主进程，稍后您需要手动启动极域。", L"jiyu byebye - 警告", MB_YESNO | MB_ICONEXCLAMATION) == IDYES) {
		currentApp->UnInstall();
		return sciter::value(true);
	}
	return sciter::value(false);
}

sciter::value MainWindow::apiRunCommand(sciter::value cmdVal)
{
	std::wstring cmd = cmdVal.to_string();
	OnRunCmd(cmd.c_str());
	return sciter::value(true);
}

sciter::value MainWindow::apiGetAllSettings()
{
	sciter::value m = sciter::value::make_map();
	m.set_item("topMost", sciter::value(setTopMost));
	m.set_item("autoIncludeFullWindow", sciter::value(setAutoIncludeFullWindow));
	m.set_item("allowOp", sciter::value(!setAllowAllRunOp));
	m.set_item("bandOp", sciter::value(setBandAllRunOp));
	m.set_item("autoForceKill", sciter::value(setAutoForceKill));
	m.set_item("allowMonitor", sciter::value(setAllowMonitor));
	m.set_item("fakeMonitor", sciter::value(setFakeMonitor));
	m.set_item("fakeMonitorImage", sciter::value(setFakeMonitorImage.c_str()));
	m.set_item("spoofDeviceNameEnabled", sciter::value(setSpoofDeviceNameEnabled));
	m.set_item("spoofDeviceName", sciter::value(setSpoofDeviceName.c_str()));
	m.set_item("spoofUserNameEnabled", sciter::value(setSpoofUserNameEnabled));
	m.set_item("spoofUserName", sciter::value(setSpoofUserName.c_str()));
	m.set_item("spoofMacEnabled", sciter::value(setSpoofMacEnabled));
	m.set_item("spoofMac", sciter::value(setSpoofMac.c_str()));
	m.set_item("hideAppList", sciter::value(setHideAppList));
	m.set_item("hideWebList", sciter::value(setHideWebList));
	m.set_item("allowControl", sciter::value(setAllowControl));
	m.set_item("allowTop", sciter::value(setAllowGbTop));
	m.set_item("prohibitKillProcess", sciter::value(setProhibitKillProcess));
	m.set_item("prohibitCloseWindow", sciter::value(setProhibitCloseWindow));
	m.set_item("doNotShowTrayIcon", sciter::value(setDoNotShowTrayIcon));
	m.set_item("disableDriver", sciter::value(setDisableDriver));
	m.set_item("selfProtect", sciter::value(setSelfProtect));
	m.set_item("doNotShowVirusWindow", sciter::value(setDoNotShowVirusWindow));
	m.set_item("forceInstallInCurrentDir", sciter::value(setForceInstallInCurrentDir));
	m.set_item("forceDisableWatchDog", sciter::value(setForceDisableWatchDog));
	m.set_item("injectMasterHelper", sciter::value(setInjectMasterHelper));
	m.set_item("injectProcHelper64", sciter::value(setInjectProcHelper64));
	m.set_item("ckInterval", sciter::value(setCkInterval));
	m.set_item("hotKeyFakeFull", sciter::value(setHotKeyFakeFull));
	m.set_item("hotKeyShowHide", sciter::value(setHotKeyShowHide));
	m.set_item("killProcess", sciter::value(setKillProcess.c_str()));
	m.set_item("injectMode", sciter::value(setInjectMode.c_str()));

	// Runtime environment info
	m.set_item("is64Bit", sciter::value(SysHlp::Is64BitOS()));
	m.set_item("driverLoaded", sciter::value(XDriverLoaded() != FALSE));
	m.set_item("workerRunning", sciter::value(currentWorker ? currentWorker->Running() : false));
	m.set_item("controlled", sciter::value(currentControlled));
	m.set_item("version", sciter::value::make_string(CURRENT_VERSION));
	m.set_item("appPath", sciter::value(currentApp->GetFullPath() ? currentApp->GetFullPath() : L""));
	m.set_item("iniPath", sciter::value(currentApp->GetPartFullPath(PART_INI) ? currentApp->GetPartFullPath(PART_INI) : L""));
	m.set_item("autoShutSec", sciter::value(autoShutSec));
	return m;
}

sciter::value MainWindow::apiSaveAllSettings(sciter::value m)
{
	if (!m.is_map() && !m.is_object_array()) {
		// Map in Sciter is T_MAP
	}

	auto getBoolField = [&](const char* key, bool def) -> bool {
		sciter::value v = m.get_item(key);
		return v.is_undefined() ? def : v.get(def);
	};
	auto getIntField = [&](const char* key, int def) -> int {
		sciter::value v = m.get_item(key);
		return v.is_undefined() ? def : v.get(def);
	};
	auto getStrField = [&](const char* key, const wchar_t* def) -> std::wstring {
		sciter::value v = m.get_item(key);
		if (v.is_undefined() || v.is_null()) return def;
		std::wstring s = v.to_string();
		return s.empty() ? def : s;
	};

	setAllowAllRunOp = !getBoolField("allowOp", !setAllowAllRunOp);
	setBandAllRunOp = getBoolField("bandOp", setBandAllRunOp);
	setAllowGbTop = getBoolField("allowTop", setAllowGbTop);
	setProhibitKillProcess = getBoolField("prohibitKillProcess", setProhibitKillProcess);
	setProhibitCloseWindow = getBoolField("prohibitCloseWindow", setProhibitCloseWindow);
	setAllowMonitor = getBoolField("allowMonitor", setAllowMonitor);
	setFakeMonitor = getBoolField("fakeMonitor", setFakeMonitor);
	{
		sciter::value imgVal = m.get_item("fakeMonitorImage");
		if (!imgVal.is_undefined() && !imgVal.is_null())
			setFakeMonitorImage = imgVal.to_string();
	}
	auto readRawStr = [&](const char* key, std::wstring& target, size_t maxLen) {
		sciter::value v = m.get_item(key);
		if (!v.is_undefined() && !v.is_null()) {
			target = v.to_string();
			if (maxLen > 0 && target.length() > maxLen)
				target.resize(maxLen);
		}
	};
	setSpoofDeviceNameEnabled = getBoolField("spoofDeviceNameEnabled", setSpoofDeviceNameEnabled);
	readRawStr("spoofDeviceName", setSpoofDeviceName, 31);
	setSpoofUserNameEnabled = getBoolField("spoofUserNameEnabled", setSpoofUserNameEnabled);
	readRawStr("spoofUserName", setSpoofUserName, 63);
	setSpoofMacEnabled = getBoolField("spoofMacEnabled", setSpoofMacEnabled);
	readRawStr("spoofMac", setSpoofMac, 31);
	setHideAppList = getBoolField("hideAppList", setHideAppList);
	setHideWebList = getBoolField("hideWebList", setHideWebList);
	setAllowControl = getBoolField("allowControl", setAllowControl);
	setAutoIncludeFullWindow = getBoolField("autoIncludeFullWindow", setAutoIncludeFullWindow);
	setAutoForceKill = getBoolField("autoForceKill", setAutoForceKill);
	setDoNotShowVirusWindow = getBoolField("doNotShowVirusWindow", setDoNotShowVirusWindow);
	setForceDisableWatchDog = getBoolField("forceDisableWatchDog", setForceDisableWatchDog);

	bool newTopMost = getBoolField("topMost", setTopMost);
	if (newTopMost != setTopMost) {
		ApplyTopMost(newTopMost);
	}
	bool newNoTray = getBoolField("doNotShowTrayIcon", setDoNotShowTrayIcon);
	bool trayChanged = (newNoTray != setDoNotShowTrayIcon);
	setDoNotShowTrayIcon = newNoTray;
	setForceInstallInCurrentDir = getBoolField("forceInstallInCurrentDir", setForceInstallInCurrentDir);
	setInjectMasterHelper = getBoolField("injectMasterHelper", setInjectMasterHelper);
	setInjectProcHelper64 = getBoolField("injectProcHelper64", setInjectProcHelper64);

	if (!SysHlp::Is64BitOS()) {
		setDisableDriver = getBoolField("disableDriver", setDisableDriver);
		setSelfProtect = getBoolField("selfProtect", setSelfProtect);
	}

	int ck = getIntField("ckInterval", setCkInterval);
	if (ck < 1000 || ck > 10000) ck = 3100;
	setCkInterval = ck;

	int hkFull = getIntField("hotKeyFakeFull", setHotKeyFakeFull);
	int hkShow = getIntField("hotKeyShowHide", setHotKeyShowHide);
	bool hotkeyChanged = (hkFull != setHotKeyFakeFull || hkShow != setHotKeyShowHide);
	setHotKeyFakeFull = hkFull;
	setHotKeyShowHide = hkShow;

	setKillProcess = getStrField("killProcess", setKillProcess.c_str());
	setInjectMode = getStrField("injectMode", setInjectMode.c_str());

	SaveSettings();
	if (hotkeyChanged) {
		RegisterAppHotkeys();
	}
	if (trayChanged) {
		ApplyTrayIconVisibility(!setDoNotShowTrayIcon);
	}
	bool silent = getBoolField("silent", false);
	if (!setAllowMonitor && setFakeMonitor && (setFakeMonitorImage.empty() || !Path::Exists(setFakeMonitorImage.c_str()))) {
		ShowFastTip(L"已保存，但未选择有效的伪造图片路径（将暂不输出画面）");
	}
	else if (!silent) {
		ShowFastTip(L"设置已保存并即时生效");
	}
	return sciter::value(true);
}

sciter::value MainWindow::apiResetDefaultSettings()
{
	ResetSettings();
	RegisterAppHotkeys();
	ShowFastTip(L"已恢复默认设置");
	return apiGetAllSettings();
}

// ---------- Window Commands / Lifecycle ----------

void MainWindow::OnWmCommand(WPARAM wParam)
{
	switch (wParam)
	{
	case IDM_SHOWMAIN: {
		if (IsWindowVisible(_hWnd)) {
			ShowWindow(_hWnd, SW_HIDE);
		}
		else {
			ShowWindow(_hWnd, SW_SHOW);
			SetWindowPos(_hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
		}
		break;
	}
	case IDM_EXIT: {
		if (currentControlled) {
			sciter::dom::element(get_root()).call_function("showExitMessage");
			if (!IsWindowVisible(_hWnd)) SendMessage(_hWnd, WM_COMMAND, IDM_SHOWMAIN, NULL);
		}
		else Close();
		break;
	}
	case IDM_HELP: ShowHelp(); break;
	default: break;
	}
}
BOOL MainWindow::OnWmCreate()
{
	typedef BOOL(WINAPI* fnChangeWindowMessageFilterEx)(HWND, UINT, DWORD, PCHANGEFILTERSTRUCT);
	HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
	if (hUser32 && hWndMain) {
		auto pFilterEx = (fnChangeWindowMessageFilterEx)GetProcAddress(hUser32, "ChangeWindowMessageFilterEx");
		if (pFilterEx) {
			pFilterEx(hWndMain, WM_COPYDATA, MSGFLT_ALLOW, NULL);
		}
	}
	return TRUE;
}
void MainWindow::OnWmDestroy()
{
	if (!isUserCancel && currentControlled)
		SysHlp::RunApplicationPriviledge(currentApp->GetFullPath(), L"-r1");

	SaveSettingsOnQuit();

	CloseHelp();
	if (currentScanIPWindow) {
		currentScanIPWindow->Close();
		delete currentScanIPWindow;
		currentScanIPWindow = nullptr;
	}

	if (trayCreated)
		Shell_NotifyIcon(NIM_DELETE, &nid);

	UnregisterHotKey(_hWnd, hotkeyShowHide);
	UnregisterHotKey(_hWnd, hotkeySwFull);

	SetWindowLong(_hWnd, GWL_USERDATA, 0);

	PostQuitMessage(0);

	_hWnd = NULL;
}
void MainWindow::OnWmHotKey(WPARAM wParam)
{
	if (wParam == hotkeyShowHide) {
		if (IsWindowVisible(_hWnd)) {
			if (currentScanIPWindow)
				SendMessage(currentScanIPWindow->get_hwnd(), WM_MY_FORCE_HIDE, 0, 0);
			if (currentHelpWindow)
				SendMessage(currentHelpWindow->get_hwnd(), WM_MY_FORCE_HIDE, 0, 0);
		}
		SendMessage(_hWnd, WM_COMMAND, IDM_SHOWMAIN, NULL);
	}
	if (wParam == hotkeySwFull) {
		if (!currentWorker->SwitchFakeFull())
			ShowTrayBaloonTip(L"jiyu byebye 提示", L"您已退出假装全屏模式");
	}
}
void MainWindow::OnWmTimer(WPARAM wParam)
{
	if (wParam == TIMER_AOP) {
		SetWindowPos(_hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
	}
	if (wParam == TIMER_RB_DELAY) {
		KillTimer(_hWnd, TIMER_RB_DELAY);
		currentLogger->Log(L"Send main path message ");
		currentWorker->RunOperation(TrainerWorkerOp1);
	}
	if (wParam == TIMER_HIDE_DELAY) {
		KillTimer(_hWnd, TIMER_HIDE_DELAY);
		SendMessage(_hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL);
	}
	if (wParam == TIMER_AUTO_SHUT) {
		autoShutSec--;
		if (domComplete) {
			sciter::dom::element(get_root()).call_function("onShutdownTick", sciter::value(autoShutSec > 0 ? autoShutSec : 0));
		}
		if (autoShutSec < 0) {
			currentLogger->LogInfo(L"Achieve shutdown time");
			KillTimer(_hWnd, TIMER_AUTO_SHUT);
			autoShutSec = 0;
			OnRunCmd(L"sss");
		}
	}
}
void MainWindow::OnWmUser(WPARAM wParam, LPARAM lParam)
{
	if (lParam == WM_LBUTTONDBLCLK)
		SendMessage(_hWnd, WM_COMMAND, IDM_SHOWMAIN, lParam);
	if (lParam == WM_RBUTTONDOWN)
	{
		POINT pt;
		GetCursorPos(&pt);
		SetForegroundWindow(_hWnd);
		TrackPopupMenu(hMenuTray, TPM_RIGHTBUTTON, pt.x - 177, pt.y, NULL, _hWnd, NULL);
	}
}
void MainWindow::OnRunCmd(LPCWSTR cmd)
{
	wstring cmdx(cmd);
	if (cmdx == L"") ShowFastTip(L"请输入命令！");
	else {
		bool succ = true;
		vector<wstring> cmds;
		SplitString(cmdx, cmds, L" ");
		int len = cmds.size();
		wstring cmd = (cmds)[0];
		if (cmd == L"killst") {
			if (currentWorker->Kill())
				currentLogger->Log(L"已成功结束极域进程");
		}
		else if (cmd == L"rerunst") {
			if (currentWorker->Rerun())
				currentLogger->Log(L"已成功运行极域进程");
		}
		else if (cmd == L"kill") {
			if (len >= 2) {
				bool force = false;
				if (len >= 3) force = ((cmds)[2] == L"true");
				currentWorker->KillProcess(_wtoi((cmds)[1].c_str()), force);
			}
			else currentLogger->LogError(L"缺少参数 (pid)");
		}
		else if (cmd == L"findps") {
			if (len >= 2) {
				DWORD pid = 0;
				LPCWSTR procName = (cmds)[1].c_str();
				if (currentWorker->FindProcess(procName, &pid)) currentLogger->LogInfo(L"进程名为：%s 的第一个进程 PID 为：%d", procName, pid);
				else currentLogger->LogWarn(L"未找到进程：%s", procName);
			}
			else currentLogger->LogError(L"缺少参数 (processName)");
		}
		else if (cmd == L"ss") {
			currentWorker->RunOperation(TrainerWorkerOpVirusBoom);
			currentLogger->Log(L"已发送 ss 命令");
		}
		else if (cmd == L"sss") {
			currentWorker->RunOperation(TrainerWorkerOpVirusQuit);
			ExitWindowsEx(EWX_SHUTDOWN | EWX_FORCE, 0);
			SendMessage(_hWnd, WM_COMMAND, IDM_EXIT, NULL);
		}
		else if (cmd == L"ssr") {
			currentWorker->RunOperation(TrainerWorkerOpVirusQuit);
			ExitWindowsEx(EWX_REBOOT | EWX_FORCE, 0);
			SendMessage(_hWnd, WM_COMMAND, IDM_EXIT, NULL);
		}
		else if (cmd == L"sst") {
			if (len >= 2) {
				LPCWSTR str = (cmds)[1].c_str();
				if (StrEqual(str, L"-c")) {
					KillTimer(_hWnd, TIMER_AUTO_SHUT);
					autoShutSec = 0;
					if (domComplete) sciter::dom::element(get_root()).call_function("onShutdownTick", sciter::value(0));
					currentLogger->Log(L"关机已取消");
				}
				else {
					autoShutSec = _wtoi(str);
					SetTimer(_hWnd, TIMER_AUTO_SHUT, 1000, NULL);
					if (domComplete) sciter::dom::element(get_root()).call_function("onShutdownTick", sciter::value(autoShutSec));
					currentLogger->Log(L"预定将在 %d 秒后关机，输入 sst -c 取消关机", autoShutSec);
				}
			}
			else {
				currentLogger->Log(L"预定将在 %d 秒后关机，输入 sst -c 取消关机", autoShutSec);
			}
		}
		else if (cmd == L"ssss") currentApp->RunOperation(AppOperationKShutdown);
		else if (cmd == L"sssr") currentApp->RunOperation(AppOperationKReboot);
		else if (cmd == L"ckend") {
			currentWorker->RunOperation(TrainerWorkerOpVirusQuit);
			currentLogger->Log(L"已与极域分离");
		}
		else if (cmd == L"unloaddrv") {
			currentApp->RunOperation(AppOperationUnLoadDriver);
		}
		else if (cmd == L"floaddrv") {
			currentApp->RunOperation(AppOperationForceLoadDriver);
		}
		else if (cmd == L"fuljydrv") {
			currentWorker->RunOperation(TrainerWorkerOp4);
			currentLogger->LogWarn2(L"此操作过于危险，已经弃用");
		}
		else if (cmd == L"inspector") sciter::dom::element(get_root()).call_function("runInspector");
		else if (cmd == L"whereisi") {
			currentLogger->Log(L"本程序路径是：%s", currentApp->GetFullPath());
		}
		else if (cmd == L"jypasswd") {
			LPCWSTR passwd;
			int res = MessageBox(_hWnd, L"您是否希望使用解密模式读取极域密码？\n选择 [是]  使用解密模式读取极域密码，适用于极域6.0版本\n选择 [否]  则直接读取极域注册表密码，适用于极域老版本", L"jiyu byebye - 提示", MB_ICONASTERISK | MB_YESNOCANCEL);
			if (res == IDYES) passwd = (LPCWSTR)currentWorker->RunOperation(TrainerWorkerOp3);
			else if (res == IDNO) passwd = (LPCWSTR)currentWorker->RunOperation(TrainerWorkerOp2);
			else return;
			if (passwd) {
				if (StrEmepty(passwd)) {
					MessageBox(_hWnd, L"已成功读取极域密码，密码为空。", L"jiyu byebye - 提示", MB_ICONINFORMATION);
				}
				else {
					FAST_STR_BINDER(str, L"已成功读取极域密码，\n密码是：%s", 128, passwd);
					MessageBox(_hWnd, str, L"jiyu byebye - 提示", MB_ICONINFORMATION);
				}
			}
			else MessageBox(_hWnd, L"极域电子教室密码读取失败！或许你可以用 mythware_super_password 试试", L"jiyu byebye - 提示", MB_ICONEXCLAMATION);
		}
		else if (cmd == L"attack") {
			currentLogger->LogInfo(L"请直接使用左侧「局域网测控」面板发送指令");
		}
		else if (cmd == L"unload_netfilter") {
			apiUnloadNetFilter();
		}
		else if (cmd == L"uj") {
			if (currentWorker) {
				currentWorker->RunOperation(TrainerWorkerOpVirusBoom);
				currentWorker->RunOperation(TrainerWorkerOpForceUnLoadVirus);
			}
		}
#if _DEBUG
		else if (cmd == L"test") currentLogger->Log(L"测试命令，无功能");
		else if (cmd == L"test2") currentWorker->SendMessageToVirus(L"test2:f");
		else if (cmd == L"test3") MessageBox(hWndMain, L"MessageBox", L"test3", 0);
#endif
		else if (cmd == L"version") {
			currentLogger->Log(L"当前版本是：%hs", CURRENT_VERSION);
		}
		else if (cmd == L"config") {
			ShowMoreSettings(_hWnd);
		}
		else if (cmd == L"crash") {
			currentLogger->Log(L"测试崩溃功能");
			currentApp->RunOperation(AppOperation3);
		}
		else if (cmd == L"exit" || cmd == L"quit") {
			currentWorker->RunOperation(TrainerWorkerOpVirusQuit);
			SendMessage(hWndMain, WM_COMMAND, IDM_EXIT, NULL);
		}
		else if (cmd == L"hide") { ShowWindow(hWndMain, SW_HIDE); }
		else {
			succ = false;
			ShowFastMessage(L"未知命令", L"请检查命令拼写，或点击右侧快捷命令卡片执行。");
		}
		if (succ && input_cmd.is_valid()) input_cmd.set_value(sciter::value(L""));
	}
}
void MainWindow::OnFirstShow()
{
	hotkeyShowHide = GlobalAddAtom(L"HotKeyShowHide");
	hotkeySwFull = GlobalAddAtom(L"HotKeySwFull");
	RegisterAppHotkeys();

	WM_TASKBARCREATED = RegisterWindowMessage(TEXT("TaskbarCreated"));
	CreateTrayIcon(_hWnd);
	hMenuTray = LoadMenu(currentApp->GetInstance(), MAKEINTRESOURCE(IDR_MAINMENU));
	hMenuTray = GetSubMenu(hMenuTray, 0);

	HBITMAP hIconExit = LoadBitmap(currentApp->GetInstance(), MAKEINTRESOURCE(IDB_CLOSE));
	HBITMAP hIconHelp = LoadBitmap(currentApp->GetInstance(), MAKEINTRESOURCE(IDB_HELP));

	SetMenuItemBitmaps(hMenuTray, IDM_EXIT, MF_BITMAP, hIconExit, hIconExit);
	SetMenuItemBitmaps(hMenuTray, IDM_HELP, MF_BITMAP, hIconHelp, hIconHelp);

	currentWorker->Init();
	currentWorker->Start();

	if (currentApp->IsCommandExists(L"r1")) {
		currentLogger->LogInfo(L"Reboot mode 1");
		ShowFastMessage(L"刚才进程意外退出", L"极域可能试图结束本进程，或是其他软件（比如任务管理器）结束了本进程，为了安全，我们已经重启了软件进程，您如果要退出本软件的话，请手动点击托盘图标>退出软件。");
	}
	else if (currentApp->IsCommandExists(L"r2")) {
		currentLogger->LogInfo(L"Reboot mode 2");
		ShowFastTip(L"刚才意外与病毒失去联系，现已杀死极域并重启软件主进程");
	}
	else if (currentApp->IsCommandExists(L"r3")) {
		currentLogger->LogInfo(L"Reboot mode 3");
		ShowFastTip(L"软件已重启");
	}

	currentLogger->LogInfo(L"控制器已启动");

	if (currentApp->GetAppIsHiddenMode()) {
		hideTipShowed = true;
		SetTimer(_hWnd, TIMER_HIDE_DELAY, 400, NULL);
	}
}

bool MainWindow::on_event(HELEMENT he, HELEMENT target, BEHAVIOR_EVENTS type, UINT_PTR reason)
{
	sciter::dom::element ele(he);
	if (type == HYPERLINK_CLICK)
	{
		sciter::string id = ele.get_attribute("id");
		if (id == L"link_log") {
			sciter::dom::element(get_root()).call_function("switchPage", sciter::value(L"console"));
			return true;
		}
		else if (id == L"btn_about" || id == L"link_help") {
			ShowHelp();
			return true;
		}
		else if (id == L"link_exit") {
			SendMessage(_hWnd, WM_COMMAND, IDM_EXIT, NULL);
			return true;
		}
	}
	return false;
}

void MainWindow::PushStudentInfoToUi(bool running, LPCWSTR fullPath, DWORD pid)
{
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("onStudentMainUpdate",
		sciter::value(running),
		sciter::value(fullPath ? fullPath : L""),
		sciter::value((int)pid));
}

void MainWindow::PushStateToUi(TrainerStatus status, LPCWSTR textMain, LPCWSTR textMore)
{
	if (!domComplete) return;
	const wchar_t* stateKey = L"not_found";
	int protectStat = 0;
	switch (status)
	{
	case TrainerWorkerCallback::TrainerStatusNotFound: stateKey = L"not_found"; protectStat = 0; break;
	case TrainerWorkerCallback::TrainerStatusNotRunning: stateKey = L"not_run"; protectStat = 0; break;
	case TrainerWorkerCallback::TrainerStatusUnknowProblem: stateKey = L"warn"; protectStat = 1; break;
	case TrainerWorkerCallback::TrainerStatusControllFailed: stateKey = L"failed"; protectStat = 1; break;
	case TrainerWorkerCallback::TrainerStatusControlled: stateKey = L"controlled"; protectStat = 2; break;
	case TrainerWorkerCallback::TrainerStatusControlledAndUnLocked: stateKey = L"unlocked"; protectStat = 2; break;
	case TrainerWorkerCallback::TrainerStatusStopped: stateKey = L"stopped"; protectStat = 1; break;
	default: break;
	}
	sciter::value argv[5] = {
		sciter::value(stateKey),
		sciter::value(textMain ? textMain : L""),
		sciter::value(textMore ? textMore : L""),
		sciter::value(protectStat),
		sciter::value(currentWorker ? currentWorker->Running() : false)
	};
	sciter::dom::element(get_root()).call_function("onStateUpdate", 5, argv);
}

void MainWindow::OnUpdateStudentMainInfo(bool running, LPCWSTR fullPath, DWORD pid, bool byuser)
{
	hasCachedStudentInfo = true;
	cachedStudentRunning = running;
	cachedStudentPath = fullPath ? fullPath : L"";
	cachedStudentPid = pid;

	PushStudentInfoToUi(running, fullPath, pid);
}
void MainWindow::OnUpdateState(TrainerStatus status, LPCWSTR textMain, LPCWSTR textMore)
{
	currentStatus = status;
	currentControlled = (currentStatus == TrainerStatus::TrainerStatusControlled || currentStatus == TrainerStatus::TrainerStatusControlledAndUnLocked);

	hasCachedState = true;
	cachedStatus = status;
	cachedTextMain = textMain ? textMain : L"";
	cachedTextMore = textMore ? textMore : L"";

	PushStateToUi(status, textMain, textMore);
}
void MainWindow::OnResolveBlackScreenWindow()
{
	if (!domComplete) return;
	ShowFastTip(L"已关闭极域的黑屏窗口，您可以继续您的工作了！");
}
void MainWindow::OnBeforeSendStartConf()
{
	SetTimer(_hWnd, TIMER_RB_DELAY, 1500, NULL);
}
void MainWindow::OnSimpleMessageCallback(LPCWSTR text)
{
	if (!domComplete) return;
	ShowFastTip(text);
}
void MainWindow::OnAllowGbTop() {
	setAllowGbTop = true;
	LoadSettingsToUi();
	SaveSettings();
}
void MainWindow::OnShowHelp()
{
	ShowHelp();
}
void MainWindow::OnSwitchLockStatus(bool locked)
{
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("onLockStatusChanged", sciter::value(locked));
}
void MainWindow::PushConnInfoToUi()
{
	if (!domComplete) return;
	sciter::value argv[7] = {
		sciter::value(cachedTeacherIp.c_str()),
		sciter::value(cachedDisplayName.c_str()),
		sciter::value(cachedConnLocked),
		sciter::value(cachedConnMonMode.c_str()),
		sciter::value(cachedConnCtrlAllowed),
		sciter::value(cachedConnHideApps),
		sciter::value(cachedConnHideWebs)
	};
	sciter::dom::element(get_root()).call_function("onJiYuConnUpdate", 7, argv);
}
void MainWindow::PushRadarEventToUi(LPCWSTR eventType, LPCWSTR detail)
{
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("onRadarEvent",
		sciter::value(eventType ? eventType : L""),
		sciter::value(detail ? detail : L""));
}
void MainWindow::OnRadarEvent(LPCWSTR eventType, LPCWSTR detail)
{
	if (domComplete) {
		PushRadarEventToUi(eventType, detail);
	}
	else {
		if (pendingRadarEvents.size() >= 64) pendingRadarEvents.erase(pendingRadarEvents.begin());
		pendingRadarEvents.push_back({ eventType ? eventType : L"", detail ? detail : L"" });
	}
}
void MainWindow::OnUpdateJiYuConnInfo(LPCWSTR teacherIp, LPCWSTR displayName, bool locked, LPCWSTR monMode, bool controlAllowed, bool hideApps, bool hideWebs)
{
	hasCachedConnInfo = true;
	cachedTeacherIp = teacherIp ? teacherIp : L"-";
	cachedDisplayName = displayName ? displayName : L"-";
	cachedConnLocked = locked;
	cachedConnMonMode = monMode ? monMode : L"allow";
	cachedConnCtrlAllowed = controlAllowed;
	cachedConnHideApps = hideApps;
	cachedConnHideWebs = hideWebs;
	PushConnInfoToUi();
}

void MainWindow::ShowHelp()
{
	if (currentHelpWindow == nullptr)
		currentHelpWindow = new HelpWindow(_hWnd);
	else
		currentHelpWindow->Show();
}
void MainWindow::CloseHelp()
{
	if (currentHelpWindow != nullptr) {
		currentHelpWindow->Close();
		delete currentHelpWindow;
		currentHelpWindow = nullptr;
	}
}

void MainWindow::ShowFastTip(LPCWSTR text)
{
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("showFastTip", sciter::value(text ? text : L""));
}
void MainWindow::CloseFastTip()
{
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("closeFastTip");
}
void MainWindow::ShowFastMessage(LPCWSTR title, LPCWSTR text)
{
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("showCommonMessage",
		sciter::value(title ? title : L""),
		sciter::value(text ? text : L""));
}
void MainWindow::CloseCmdsTip() {
	if (!domComplete) return;
	sciter::dom::element(get_root()).call_function("close_cmds_tip");
}

void MainWindow::LoadSettings()
{
	SettingHlp* settings = currentApp->GetSettings();
	setTopMost = settings->GetSettingBool(L"TopMost", false);
	setAutoIncludeFullWindow = settings->GetSettingBool(L"AutoIncludeFullWindow", false);
	setAllowAllRunOp = settings->GetSettingBool(L"AllowAllRunOp", false);
	setAutoForceKill = settings->GetSettingBool(L"AutoForceKill", false);
	setAllowMonitor = settings->GetSettingBool(L"AllowMonitor", true);
	setFakeMonitor = settings->GetSettingBool(L"FakeMonitor", false);
	setFakeMonitorImage = settings->GetSettingStr(L"FakeMonitorImage", L"", MAX_PATH);
	setFakeMonitorImage.resize(wcslen(setFakeMonitorImage.c_str()));
	setSpoofDeviceNameEnabled = settings->GetSettingBool(L"SpoofDeviceNameEnabled", false);
	setSpoofDeviceName = settings->GetSettingStr(L"SpoofDeviceName", L"", 64);
	setSpoofDeviceName.resize(wcslen(setSpoofDeviceName.c_str()));
	setSpoofUserNameEnabled = settings->GetSettingBool(L"SpoofUserNameEnabled", false);
	setSpoofUserName = settings->GetSettingStr(L"SpoofUserName", L"", 64);
	setSpoofUserName.resize(wcslen(setSpoofUserName.c_str()));
	setSpoofMacEnabled = settings->GetSettingBool(L"SpoofMacEnabled", false);
	setSpoofMac = settings->GetSettingStr(L"SpoofMac", L"", 32);
	setSpoofMac.resize(wcslen(setSpoofMac.c_str()));
	setHideAppList = settings->GetSettingBool(L"HideAppList", false);
	setHideWebList = settings->GetSettingBool(L"HideWebList", false);
	setAllowControl = settings->GetSettingBool(L"AllowControl", false);
	setAllowGbTop = settings->GetSettingBool(L"AllowGbTop", false);
	setProhibitKillProcess = settings->GetSettingBool(L"ProhibitKillProcess", true);
	setProhibitCloseWindow = settings->GetSettingBool(L"ProhibitCloseWindow", true);
	setBandAllRunOp = settings->GetSettingBool(L"BandAllRunOp", false);
	setDoNotShowTrayIcon = settings->GetSettingBool(L"DoNotShowTrayIcon", false);
	setDisableDriver = settings->GetSettingBool(L"DisableDriver", false);
	setSelfProtect = settings->GetSettingBool(L"SelfProtect", true);
	setDoNotShowVirusWindow = settings->GetSettingBool(L"DoNotShowVirusWindow", true);
	setForceInstallInCurrentDir = settings->GetSettingBool(L"ForceInstallInCurrentDir",
		settings->GetSettingBool(L"ForceInstallInCurrentDri", false));
	setForceDisableWatchDog = settings->GetSettingBool(L"ForceDisableWatchDog", false);
	setInjectMasterHelper = settings->GetSettingBool(L"InjectMasterHelper", false);
	setInjectProcHelper64 = settings->GetSettingBool(L"InjectProcHelper64", false);

	setCkInterval = settings->GetSettingInt(L"CKInterval", 3100);
	if (setCkInterval < 1000 || setCkInterval > 10000) setCkInterval = 3100;

	setHotKeyFakeFull = settings->GetSettingInt(L"HotKeyFakeFull", 1606);
	setHotKeyShowHide = settings->GetSettingInt(L"HotKeyShowHide", 1604);

	std::wstring* kp = settings->GetSettingStrPtr(L"KillProcess", L"NtTerminateProcess");
	if (kp) { setKillProcess = *kp; FreeStringPtr(kp); }
	std::wstring* im = settings->GetSettingStrPtr(L"InjectMode", L"RemoteThread");
	if (im) { setInjectMode = *im; FreeStringPtr(im); }
}
void MainWindow::LoadSettingsToUi()
{
	ApplyTopMost(setTopMost);
	if (domComplete) {
		sciter::dom::element(get_root()).call_function("applySettingsFromHost", apiGetAllSettings());
	}
}
void MainWindow::SaveSettings()
{
	SettingHlp* settings = currentApp->GetSettings();
	settings->SetSettingBool(L"TopMost", setTopMost);
	settings->SetSettingBool(L"AutoIncludeFullWindow", setAutoIncludeFullWindow);
	settings->SetSettingBool(L"AllowAllRunOp", setAllowAllRunOp);
	settings->SetSettingBool(L"BandAllRunOp", setBandAllRunOp);
	settings->SetSettingBool(L"ProhibitCloseWindow", setProhibitCloseWindow);
	settings->SetSettingBool(L"ProhibitKillProcess", setProhibitKillProcess);
	settings->SetSettingBool(L"AutoForceKill", setAutoForceKill);
	settings->SetSettingBool(L"AllowControl", setAllowControl);
	settings->SetSettingBool(L"AllowMonitor", setAllowMonitor);
	settings->SetSettingBool(L"FakeMonitor", setFakeMonitor);
	settings->SetSettingStr(L"FakeMonitorImage", setFakeMonitorImage.c_str());
	settings->SetSettingBool(L"SpoofDeviceNameEnabled", setSpoofDeviceNameEnabled);
	settings->SetSettingStr(L"SpoofDeviceName", setSpoofDeviceName.c_str());
	settings->SetSettingBool(L"SpoofUserNameEnabled", setSpoofUserNameEnabled);
	settings->SetSettingStr(L"SpoofUserName", setSpoofUserName.c_str());
	settings->SetSettingBool(L"SpoofMacEnabled", setSpoofMacEnabled);
	settings->SetSettingStr(L"SpoofMac", setSpoofMac.c_str());
	settings->SetSettingBool(L"HideAppList", setHideAppList);
	settings->SetSettingBool(L"HideWebList", setHideWebList);
	settings->SetSettingBool(L"AllowGbTop", setAllowGbTop);
	settings->SetSettingBool(L"DoNotShowTrayIcon", setDoNotShowTrayIcon);
	settings->SetSettingBool(L"DoNotShowVirusWindow", setDoNotShowVirusWindow);
	settings->SetSettingBool(L"ForceInstallInCurrentDir", setForceInstallInCurrentDir);
	settings->SetSettingBool(L"ForceInstallInCurrentDri", setForceInstallInCurrentDir);
	settings->SetSettingBool(L"ForceDisableWatchDog", setForceDisableWatchDog);
	settings->SetSettingBool(L"InjectMasterHelper", setInjectMasterHelper);
	settings->SetSettingBool(L"InjectProcHelper64", setInjectProcHelper64);

	if (!SysHlp::Is64BitOS()) {
		settings->SetSettingBool(L"DisableDriver", setDisableDriver);
		settings->SetSettingBool(L"SelfProtect", setSelfProtect);
	}

	settings->SetSettingInt(L"CKInterval", setCkInterval);
	settings->SetSettingInt(L"HotKeyFakeFull", setHotKeyFakeFull);
	settings->SetSettingInt(L"HotKeyShowHide", setHotKeyShowHide);
	settings->SetSettingStr(L"KillProcess", setKillProcess.c_str());
	settings->SetSettingStr(L"InjectMode", setInjectMode.c_str());

	if (currentWorker)
		currentWorker->InitSettings();
}
void MainWindow::SaveSettingsOnQuit()
{
	SettingHlp* settings = currentApp->GetSettings();
	settings->SetSettingBool(L"TopMost", setTopMost);
	settings->SetSettingBool(L"AllowGbTop", setAllowGbTop);
}
void MainWindow::ResetSettings()
{
	setAutoIncludeFullWindow = false;
	setAllowAllRunOp = false;
	setAutoForceKill = false;
	setAllowControl = false;
	setAllowMonitor = true;
	setFakeMonitor = false;
	setFakeMonitorImage.clear();
	setSpoofDeviceNameEnabled = false;
	setSpoofDeviceName.clear();
	setSpoofUserNameEnabled = false;
	setSpoofUserName.clear();
	setSpoofMacEnabled = false;
	setSpoofMac.clear();
	setHideAppList = false;
	setHideWebList = false;
	setAllowGbTop = false;
	setProhibitKillProcess = true;
	setProhibitCloseWindow = true;
	setBandAllRunOp = false;
	setDoNotShowTrayIcon = false;
	setDoNotShowVirusWindow = true;
	setForceInstallInCurrentDir = false;
	setForceDisableWatchDog = false;
	setInjectMasterHelper = false;
	setInjectProcHelper64 = false;
	setDisableDriver = false;
	setSelfProtect = true;
	setCkInterval = 3100;
	setHotKeyFakeFull = 1606;
	setHotKeyShowHide = 1604;
	setKillProcess = L"NtTerminateProcess";
	setInjectMode = L"RemoteThread";

	LoadSettingsToUi();
	SaveSettings();
}

void MainWindow::LogCallBack(const wchar_t* str, LogLevel level, LPARAM lParam)
{
	MainWindow* self = (MainWindow*)lParam;
	if (self && self->domComplete) self->WriteLogItem(str, level);
	else if (self) self->currentLogger->WritePendingLog(str, level);
}
void MainWindow::WriteLogItem(const wchar_t* str, LogLevel level)
{
	if (!status_area.is_valid()) return;
	sciter::dom::element newEle = status_area.create("div", str);
	switch (level)
	{
	case LogLevelText: newEle.set_attribute("class", L"log-line log-text"); break;
	case LogLevelInfo: newEle.set_attribute("class", L"log-line log-info"); break;
	case LogLevelWarn: newEle.set_attribute("class", L"log-line log-warn"); break;
	case LogLevelError: newEle.set_attribute("class", L"log-line log-error"); break;
	}
	status_area.append(newEle);
	newEle.scroll_to_view();
}
void MainWindow::WritePendingLogs() {
	currentLogger->ResentNotCaputureLog();
}

int MainWindow::RunLoop()
{
	if (!isValid())
		return -1;

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0) && isValid())
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return msg.lParam;
}
void MainWindow::Close()
{
	DestroyWindow(_hWnd);
}

//Tray

void MainWindow::ApplyTrayIconVisibility(bool show)
{
	if (show) {
		if (!trayCreated && _hWnd) {
			CreateTrayIcon(_hWnd);
		}
	}
	else {
		if (trayCreated) {
			Shell_NotifyIcon(NIM_DELETE, &nid);
			trayCreated = false;
		}
	}
}
void MainWindow::CreateTrayIcon(HWND hDlg) {
	if (setDoNotShowTrayIcon)
		return;

	memset(&nid, 0, sizeof(nid));
	nid.cbSize = sizeof(nid);
	nid.hWnd = hDlg;
	nid.uID = 0;
	nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_INFO | NIF_TIP;
	nid.uCallbackMessage = WM_USER;
	HICON hTraySmall = (HICON)LoadImage(currentApp->GetInstance(), MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
	HICON hTrayLarge = (HICON)LoadImage(currentApp->GetInstance(), MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
	nid.hIcon = hTraySmall ? hTraySmall : LoadIcon(currentApp->GetInstance(), MAKEINTRESOURCE(IDI_APP));
	nid.hBalloonIcon = hTrayLarge ? hTrayLarge : nid.hIcon;
	lstrcpy(nid.szTip, L"jiyu byebye");
	Shell_NotifyIcon(NIM_ADD, &nid);
	trayCreated = true;
}
void MainWindow::ShowTrayBaloonTip(const wchar_t* title, const wchar_t* text) {
	if (setDoNotShowTrayIcon || !trayCreated)
		return;

	nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_INFO | NIF_TIP;
	lstrcpy(nid.szInfo, text);
	nid.dwInfoFlags = nid.hBalloonIcon ? (NIIF_USER | NIIF_LARGE_ICON) : NIIF_NONE;
	lstrcpy(nid.szInfoTitle, title);
	Shell_NotifyIcon(NIM_MODIFY, &nid);
}

LRESULT CALLBACK MainWindow::wndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	BOOL handled = FALSE;
	LRESULT lr = SciterProcND(hWnd, message, wParam, lParam, &handled);
	if (handled)
		return lr;

	MainWindow* self = NULL;

	switch (message)
	{
	case WM_CREATE: {
		hWndMain = hWnd;
		self = (MainWindow*)lParam;

		RECT rect; GetWindowRect(hWnd, &rect);
		rect.left = (screenWidth - (rect.right - rect.left)) / 2;
		rect.top = (screenHeight - (rect.bottom - rect.top)) / 2 - 40;
		SetWindowPos(hWnd, HWND_TOP, rect.left, rect.top, 0, 0, SWP_NOSIZE);
		SetForegroundWindow(hWnd);

		return self->OnWmCreate();
	}
	case WM_COMMAND: self = ptr(hWnd); self->OnWmCommand(wParam); break;
	case WM_COPYDATA: {
		self = ptr(hWnd);
		PCOPYDATASTRUCT pCopyDataStruct = (PCOPYDATASTRUCT)lParam;
		if (pCopyDataStruct->cbData > 0 && pCopyDataStruct->lpData)
		{
			WCHAR recvData[512] = { 0 };
			wcsncpy_s(recvData, 512, (WCHAR*)pCopyDataStruct->lpData, _TRUNCATE);
			if (self->currentWorker) self->currentWorker->HandleMessageFromVirus(recvData);
		}
		break;
	}
	case WM_SHOWWINDOW: {
		self = ptr(hWnd);
		if (wParam)
		{
			sciter::dom::element root(self->get_root());
			root.call_function("showWindow");

			if (self->_firstShow)
			{
				self->OnFirstShow();
				self->_firstShow = false;
			}
		}
		break;
	}
	case WM_SYSCOMMAND: {
		self = ptr(hWnd);
		switch (wParam)
		{
		case SC_RESTORE: ShowWindow(hWnd, SW_RESTORE); SetForegroundWindow(hWnd); return TRUE;
		case SC_MINIMIZE: ShowWindow(hWnd, SW_MINIMIZE); return TRUE;
		case SC_CLOSE: {
			ShowWindow(hWnd, SW_HIDE);
			if (!self->setTopMost) SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
			if (!self->hideTipShowed) {
				self->ShowTrayBaloonTip(L"jiyu byebye 提示", L"窗口隐藏到此处了，双击这里显示主界面");
				self->hideTipShowed = true;
			}
			return TRUE;
		}
		default: return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;
	}
	case WM_HOTKEY: self = ptr(hWnd); self->OnWmHotKey(wParam); break;
	case WM_DESTROY: self = ptr(hWnd); self->OnWmDestroy(); break;
	case WM_TIMER: self = ptr(hWnd); self->OnWmTimer(wParam); break;
	case WM_USER: self = ptr(hWnd); self->OnWmUser(wParam, lParam); break;
	case WM_MY_GET_SM_TICP_PORT_FINISH: {
		self = ptr(hWnd);
		if (self->domComplete) {
			int portRes = 0;
			const wchar_t* msg = L"";
			if (wParam == NOT_FOUND_JY_PORT) msg = L"未找到极域 PID，请确定极域已运行";
			else if (wParam == FAILED_FOUND_JY_PORT) msg = L"获取本机 TCP 端口表失败";
			else portRes = (int)wParam;
			sciter::dom::element(self->get_root()).call_function("onUdpPortDetected", sciter::value(portRes), sciter::value(msg));
		}
		break;
	}
	case WM_MY_SEND_ADD_RESULT: {
		self = ptr(hWnd);
		auto* str = (std::wstring*)wParam;
		if (str) {
			if (self->domComplete) {
				sciter::dom::element(self->get_root()).call_function("onUdpSendResult", sciter::value(str->c_str()));
			}
			delete str;
		}
		break;
	}
	case WM_MY_WND_CLOSE: {
		self = ptr(hWnd);
		void* wnd = (void*)wParam;
		if (wnd == static_cast<CommonWindow*>(self->currentHelpWindow)) {
			self->currentHelpWindow->Release();
			self->currentHelpWindow = nullptr;
		}
		if (wnd == static_cast<CommonWindow*>(self->currentScanIPWindow)) {
			self->currentScanIPWindow->Release();
			self->currentScanIPWindow = nullptr;
		}
		break;
	}
	case WM_QUERYENDSESSION: {
		DestroyWindow(hWnd);
		break;
	}
	case WM_DISPLAYCHANGE: {
		self = ptr(hWnd);
		screenWidth = GetSystemMetrics(SM_CXSCREEN);
		screenHeight = GetSystemMetrics(SM_CYSCREEN);
		if (self->currentWorker) self->currentWorker->UpdateScreenSize();
		break;
	}
	case WM_CLOSE: return TRUE;
	}
	return DefWindowProc(hWnd, message, wParam, lParam);
}
