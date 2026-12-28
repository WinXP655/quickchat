// Module: Core (main.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

// ======= 1. Headers =======
#include "quickchat.h"

// ======= 2. Global variables =======
HINSTANCE hInstGlobal = NULL;
HANDLE chat_log = NULL;

// ======= 3. Prototypes =======
static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ExceptionInfo);
static BOOL InitializeLog(HANDLE hLogFile);

// ======= 4. Entry point =======
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
	(void)hPrevInstance;
	(void)lpCmdLine;

	hInstGlobal = hInstance;

	SetUnhandledExceptionFilter(CrashHandler);
	EnableVisualStyles();
	LoadSettings();

	INT_PTR mode_result = DialogBoxParamW(hInstance, MAKEINTRESOURCEW(2), NULL, ModeSelectProc, 0);
	if (mode_result == -1 || mode_result == 0) {
		MessageBoxW(NULL, L"Could not load initial dialog.", L"QuickChat", MB_OK | MB_ICONERROR);
		return 0;
	}
	if (mode_result != IDOK) return 0;

	if (is_server && logging_enabled) {
		HANDLE hLogFile = CreateFileW(CHATLOG_FILE, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hLogFile != INVALID_HANDLE_VALUE) {
			if (!InitializeLog(hLogFile)) {
				ShowError(L"Failed to write log header", GetLastError());
				CloseHandle(hLogFile);
				logging_enabled = FALSE;
			} else {
				chat_log = hLogFile;
			}
		} else {
			ShowError(L"Failed to open log file", GetLastError());
			logging_enabled = FALSE;
		}
	}

	if (!is_server) {
		INT_PTR dlg = DialogBoxParamW(hInstance, MAKEINTRESOURCEW(1), NULL, ConnectDialogProc, 0);
		if (dlg < 0) {
			MessageBoxW(NULL, L"Could not load connection dialog.", L"QuickChat", MB_OK | MB_ICONERROR);
			return 0;
		}
		if (dlg != IDOK) return 0;
	}

	if (!InitializeNetwork(is_server, hInstance, nCmdShow)) return 0;
	PlayNotifySound(SOUND_JOIN);

	MSG msg;
	while (GetMessageW(&msg, NULL, 0, 0)) {
		if (!IsDialogMessageW(hWndGlobal, &msg)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return msg.wParam;
}

// ======= 5. Crash handler =======
static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ExceptionInfo) {
	DWORD code = 0;
	void* address = NULL;

	if (ExceptionInfo && ExceptionInfo->ExceptionRecord) {
		code = ExceptionInfo->ExceptionRecord->ExceptionCode;
		address = ExceptionInfo->ExceptionRecord->ExceptionAddress;
	}

	wchar_t crash_msg[128];
	swprintf(crash_msg, sizeof(crash_msg) / sizeof(wchar_t),
		L"A critical error has occurred.\n"
		L"Error code: 0x%08lX\n"
		L"Address: %p\n\n"
		L"Click OK to exit QuickChat",
		code, address);
	MessageBoxW(NULL, crash_msg, L"QuickChat", MB_OK | MB_ICONERROR);

	HANDLE hCrashLog = CreateFileW(CRASHLOG_FILE, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hCrashLog != INVALID_HANDLE_VALUE) {
		time_t current = time(NULL);
		struct tm time_info;
		char timestamp[32] = "Unknown time";

		if (localtime_s(&time_info, &current) == 0) {
			strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &time_info);
		}

		wchar_t buffer[128];
		int len = swprintf(buffer, sizeof(buffer) / sizeof(wchar_t),
			L"--- Crash Report ---\r\n"
			L"Time: %hs\r\n"
			L"Error code: 0x%08lX\r\n"
			L"Address: %p\r\n",
			timestamp, code, address);

		if (len > 0 && (wchar_t)len < (int)sizeof(buffer) / sizeof(wchar_t)) {
			char utf8_buffer[256];

			int utf8_len = WideCharToMultiByte(CP_UTF8, 0, buffer, len, utf8_buffer, sizeof(utf8_buffer), NULL, NULL);
			if (utf8_len > 0) {
				DWORD bytes_written;
				if (!WriteFile(hCrashLog, utf8_buffer, utf8_len, &bytes_written, NULL)) {
					DWORD err = GetLastError();

					wchar_t crashlog_err[128];
					swprintf(crashlog_err, sizeof(crashlog_err) / sizeof(wchar_t), L"Failed to write crash log. Error: %lu\nCrash log was not saved.", err);
					MessageBox(NULL, crashlog_err, L"QuickChat", MB_OK | MB_ICONERROR);
				}
			}
		}

		CloseHandle(hCrashLog);
	}

	return EXCEPTION_EXECUTE_HANDLER;
}

// ======= 6. Logging =======
static BOOL InitializeLog(HANDLE hLogFile) {
	if (hLogFile == INVALID_HANDLE_VALUE) return FALSE;

	SetFilePointer(hLogFile, 0, NULL, FILE_END);

	time_t now = time(NULL);
	struct tm *t = localtime(&now);

	wchar_t header[128];
	wcsftime(header, sizeof(header) / sizeof(wchar_t), L"\r\n========== New session started at %H:%M:%S %d/%m/%Y ==========\r\n", t);

	char utf8_buffer[256];
	int utf8_len = WideCharToMultiByte(CP_UTF8, 0, header, -1, utf8_buffer, sizeof(utf8_buffer), NULL, NULL);
	if (utf8_len <= 0) return FALSE;

	DWORD bytes_written;
	return WriteFile(hLogFile, utf8_buffer, utf8_len - 1, &bytes_written, NULL);
}

void LogMessage(const wchar_t* message) {
	if (!logging_enabled) return;
	if (chat_log == NULL) return;

	SYSTEMTIME st;
	GetLocalTime(&st);

	char timestamp[32];
	snprintf(timestamp, sizeof(timestamp),
		"%04d-%02d-%02d %02d:%02d:%02d.%03d",
		st.wYear, st.wMonth, st.wDay,
		st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

	char msg_utf8[4096];
	int utf8_len = WideCharToMultiByte(CP_UTF8, 0, message, -1, msg_utf8, sizeof(msg_utf8), NULL, NULL);
	if (utf8_len <= 0) return;

	char buffer[8192];
	int len = snprintf(buffer, sizeof(buffer), "[%s] %s\r\n", timestamp, msg_utf8);
	if (len <= 0 || len >= (int)sizeof(buffer)) return;

	DWORD bytes_written;
	if (!WriteFile(chat_log, buffer, len, &bytes_written, NULL) || bytes_written != (DWORD)len) {
		DWORD err = GetLastError();

		wchar_t err_msg[128];
		swprintf(err_msg, sizeof(err_msg) / sizeof(wchar_t), L"[ERROR]: Failed to write to log. Error: %lu. Logging will be disabled for this session.", err);
		if (hWndGlobal) {
			AddMessage(err_msg);
		} else {
			MessageBoxW(NULL, err_msg, L"QuickChat", MB_OK | MB_ICONERROR);
		}

		logging_enabled = FALSE;
		CloseHandle(chat_log);
		chat_log = NULL;
		return;
	}

	FlushFileBuffers(chat_log);
}

void CloseLog(void) {
	if (chat_log == NULL || chat_log == INVALID_HANDLE_VALUE) return;

	time_t now = time(NULL);
	struct tm *t = localtime(&now);

	wchar_t timestamp[32];
	wcsftime(timestamp, sizeof(timestamp) / sizeof(wchar_t), L"%H:%M:%S %d/%m/%Y", t);

	wchar_t wbuffer[128];
	swprintf(wbuffer, sizeof(wbuffer) / sizeof(wchar_t), L"========== Session ended at %ls ==========\r\n", timestamp);

	char utf8_buffer[256];
	int utf8_len = WideCharToMultiByte(CP_UTF8, 0, wbuffer, -1, utf8_buffer, sizeof(utf8_buffer), NULL, NULL);
	if (utf8_len > 0) {
		DWORD bytes_written;
		WriteFile(chat_log, utf8_buffer, utf8_len - 1, &bytes_written, NULL);
	}

	FlushFileBuffers(chat_log);
	CloseHandle(chat_log);
	chat_log = NULL;
}