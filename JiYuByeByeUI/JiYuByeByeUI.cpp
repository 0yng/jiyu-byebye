// JiYuByeByeUI.cpp : 定义 DLL 应用程序的导出函数。
//

#include "stdafx.h"
#include "MainWindow.h"
#include "ConfigWindow.h"
#include "BugReportWindow.h"
#include "../JiYuByeBye/AppPublic.h"
#include "../JiYuByeBye/JiYuByeBye.h"
#include "JiYuByeByeUI.h"

MainWindow *currentMainWindow = nullptr;
extern JTApp * currentApp;

int JiYuByeByeUIRunMain()
{
	SciterSetOption(NULL, SCITER_SET_SCRIPT_RUNTIME_FEATURES, ALLOW_FILE_IO | ALLOW_SOCKET_IO | ALLOW_EVAL | ALLOW_SYSINFO);
#if _DEBUG
	SciterSetOption(NULL, SCITER_SET_DEBUG_MODE, TRUE);
#endif
	SciterClassName();

	currentMainWindow = new MainWindow();
	int result = currentMainWindow->RunLoop();
	delete currentMainWindow;
	return result;
}
int JiYuByeByeUIRunConfig()
{
	ShowMoreSettings(GetDesktopWindow());
	return 0;
}
int JiYuByeByeUIRunBugReport()
{
	ShowBugReportWindow();
	return 0;
}

UIEXPORT_CFUNC(int) JiYuByeByeUICommonEntry(int i)
{
	SetUnhandledExceptionFilter(AppUnhandledExceptionFilter);
	switch (i)
	{
	case 0: return JiYuByeByeUIRunMain();
	case 2: return JiYuByeByeUIRunConfig();
	case 3: return JiYuByeByeUIRunBugReport();
	case 4: currentApp->RunOperation(AppOperation3);  return 0;
	default: return 0;
	}
}
