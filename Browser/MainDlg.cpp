#include "stdafx.h"
#include <memory>
#include "include/base/cef_logging.h"
#include "include/cef_command_line.h"
#include "include/cef_sandbox_win.h"
#include "ClientAppBrowser.h"
#include "ClientAppRenderer.h"
#include "MessageLoop.h"
#include "MainContext.h"
#include "BrowserDlgManager.h"
#include "ClientRunner.h"
#include "ClientSwitches.h"
#include <windows.h>
#include <objbase.h>
using namespace Browser;

int APIENTRY _tWinMain(HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPTSTR    lpCmdLine,
	int       nCmdShow)
{
	// Enable early logging support (required before CEF is used).
	cef::logging::ScopedEarlySupport scoped_logging({});

	int result = 0;
	HRESULT Hr = ::CoInitialize(NULL);
	if(FAILED(Hr)) return 0;

	DuiLib::CPaintManagerUI::SetInstance(hInstance);
	DuiLib::CPaintManagerUI::SetResourceType(DuiLib::UILIB_ZIPRESOURCE);
	DuiLib::CPaintManagerUI::SetResourcePath(DuiLib::CPaintManagerUI::GetInstancePath());
	DuiLib::CPaintManagerUI::SetResourceZip(MAKEINTRESOURCE(IDR_ZIPRES), _T("ZIPRES"));

	CefMainArgs main_args(hInstance);
	CefSettings settings;
	void* sandbox_info = nullptr;
#ifdef CEF_USE_SANDBOX
	CefScopedSandboxInfo scoped_sandbox;
	sandbox_info = scoped_sandbox.sandbox_info();
#else
	settings.no_sandbox = true;
#endif

	// Parse command-line arguments.
	CefRefPtr<CefCommandLine> command_line = CefCommandLine::CreateCommandLine();
	command_line->InitFromString(::GetCommandLineW());
#ifdef _DEBUG
	OutputDebugStringW(::GetCommandLineW());
#endif

	CefRefPtr<CefApp> app;
	if (ClientApp::IsBrowser(command_line))
		app = new ClientAppBrowser();
	else if (ClientApp::IsRenderer(command_line))
		app = new ClientAppRenderer();
	else
		app = new ClientAppOther();

	// Execute the secondary process, if any.
	int exit_code = CefExecuteProcess(main_args, app, sandbox_info);
	if (exit_code >= 0)
		return exit_code;

	// Create the main context object.
	std::unique_ptr<MainContext> context(new MainContext(command_line, true));

	// Populate the settings based on command line arguments.
	context->PopulateSettings(&settings);

	WCHAR szBuffer[MAX_PATH];
	::ZeroMemory(&szBuffer, sizeof(szBuffer));
	GetTempPathW(MAX_PATH, szBuffer);
	std::wstring sBuffer = szBuffer;
	sBuffer += L"Browser";
	CefString(&settings.cache_path).FromWString(sBuffer);

	CefString(&settings.locale).FromASCII("zh-CN");

#ifndef _DEBUG
	settings.log_severity = LOGSEVERITY_DISABLE;
#endif

	CefRect rect = CefRect();
	std::string url, width, height;
	url = command_line->GetSwitchValue(Switches::kUrl);
	width = command_line->GetSwitchValue("width");
	height = command_line->GetSwitchValue("height");
	if (url.empty()){
		url = "http://www.baidu.com";
		// Set the main URL.
		command_line->AppendSwitchWithValue(Switches::kUrl, url);
	}
	if (width.empty()){
		rect.width = 1024;
	}else{
		rect.width = atoi(width.c_str());
	}
	if (height.empty()){
		rect.height = 700;
	}else{
		rect.height = atoi(height.c_str());
	}

	// Initialize CEF.
	context->Initialize(main_args, settings, app, sandbox_info);

	// Create the first window.
	CefRefPtr<BrowserDlg> pDlg = context->GetBrowserDlgManager()->CreateBrowserDlg(
		NULL,
		true,		// Show controls.
		rect,		// Use default system size.
		url);		// Use default URL.

	if (pDlg.get()) {
		pDlg->CenterWindow();
	}

	CefRunMessageLoop();

	// Shut down CEF.
	context->Shutdown();

	// Release objects
	context.reset();

	DuiLib::CPaintManagerUI::Term();

	::CoUninitialize();
	return result;
}
