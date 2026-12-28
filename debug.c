// Module: Debug Menu (debug.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

#include "debug.h"

void ShowDebugInfo(void) {
#ifdef _DEBUG
	wchar_t buffer[2048] = L"";
	int pos = 0;
	int n;

#define APPEND(...) \
	do { \
		n = swprintf(buffer + pos, sizeof(buffer) / sizeof(wchar_t) - pos, __VA_ARGS__); \
		if (n < 0) goto done; \
		pos += n; \
	} while (0)

	APPEND(L"is_running: %ld\n", is_running);
	APPEND(L"is_server: %d\n", is_server);
	APPEND(L"computer_name: %ls\n", computer_name);
	APPEND(L"local_ip: %ls\n", local_ip);
	APPEND(L"remote_ip: %ls\n", remote_ip);
	APPEND(L"remote_name: %ls\n", remote_name);
	APPEND(L"xor_enabled: %d\n", xor_enabled);
	APPEND(L"logging_enabled: %d\n", logging_enabled);
	APPEND(L"sound_enabled: %d\n", sound_enabled);
	APPEND(L"flash_enabled: %d\n", flash_enabled);
	APPEND(L"always_on_top: %d\n", always_on_top);
	APPEND(L"confirm_enabled: %d\n", confirm_enabled);
	APPEND(L"window_x: %d\n", window_x);
	APPEND(L"window_y: %d\n", window_y);
	APPEND(L"window_width: %d\n", window_width);
	APPEND(L"window_height: %d\n", window_height);

done:
	MessageBoxW(NULL, buffer, L"QuickChat - Internal Variables", MB_OK | MB_ICONINFORMATION);

#undef APPEND
#endif
}

#ifdef _DEBUG

static DWORD GetProcessThreadCount(DWORD process_id) {
	HANDLE hSnapshot;
	THREADENTRY32 te;
	DWORD count = 0;

	hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (hSnapshot == INVALID_HANDLE_VALUE) return 0;

	ZeroMemory(&te, sizeof(te));
	te.dwSize = sizeof(te);

	if (Thread32First(hSnapshot, &te)) {
		do {
			if (te.th32OwnerProcessID == process_id) count++;
		} while (Thread32Next(hSnapshot, &te));
	}

	CloseHandle(hSnapshot);
	return count;
}

void ShowEnvironmentInfo(void) {
#ifdef _DEBUG
	wchar_t buffer[2048] = L"";
	wchar_t version[64] = L"Unknown";
	wchar_t architecture[32] = L"Unknown";
	wchar_t windows_dir[MAX_PATH] = L"Unknown";
	wchar_t username[256] = L"Unknown";
	wchar_t current_dir[MAX_PATH] = L"Unknown";
	wchar_t locale[LOCALE_NAME_MAX_LENGTH] = L"Unknown";

	OSVERSIONINFOW osvi;
	SYSTEM_INFO system_info;
	HMODULE hNtdll;
	LONG (WINAPI *RtlGetVersion)(OSVERSIONINFOW*);
	int pos = 0;
	int n;

#define APPEND(...) \
	do { \
		n = swprintf(buffer + pos, sizeof(buffer) / sizeof(wchar_t) - pos, __VA_ARGS__); \
		if (n < 0) goto done; \
		pos += n; \
	} while (0)

	ZeroMemory(&osvi, sizeof(osvi));
	osvi.dwOSVersionInfoSize = sizeof(osvi);

	hNtdll = GetModuleHandleW(L"ntdll.dll");

	if (hNtdll) {
		RtlGetVersion = (LONG (WINAPI*)(OSVERSIONINFOW*)) GetProcAddress(hNtdll, "RtlGetVersion");

		if (RtlGetVersion && RtlGetVersion(&osvi) == 0) {
			swprintf(version, sizeof(version) / sizeof(wchar_t), L"%lu.%lu (Build %lu)",
				osvi.dwMajorVersion, osvi.dwMinorVersion, osvi.dwBuildNumber);
		}
	}

	GetNativeSystemInfo(&system_info);

	switch (system_info.wProcessorArchitecture) {
		case PROCESSOR_ARCHITECTURE_AMD64:
			wcscpy(architecture, L"x64");
			break;

		case PROCESSOR_ARCHITECTURE_INTEL:
			wcscpy(architecture, L"x86");
			break;

		case PROCESSOR_ARCHITECTURE_ARM:
			wcscpy(architecture, L"ARM");
			break;

#ifdef PROCESSOR_ARCHITECTURE_ARM64
		case PROCESSOR_ARCHITECTURE_ARM64:
			wcscpy(architecture, L"ARM64");
			break;
#endif
	}

	GetWindowsDirectoryW(windows_dir, MAX_PATH);
	GetEnvironmentVariableW(L"USERNAME", username, 256);
	GetCurrentDirectoryW(MAX_PATH, current_dir);

	GetLocaleInfoW(LOCALE_SYSTEM_DEFAULT, LOCALE_SNAME, locale, LOCALE_NAME_MAX_LENGTH);

	APPEND(L"WINDOWS\n");
	APPEND(L"Version: %ls\n", version);
	APPEND(L"Architecture: %ls\n", architecture);
	APPEND(L"Windows directory: %ls\n", windows_dir);

	APPEND(L"\nUSER\n");
	APPEND(L"Username: %ls\n", username);

	APPEND(L"\nENVIRONMENT\n");
	APPEND(L"Current directory: %ls\n", current_dir);
	APPEND(L"System locale: %ls\n", locale);

done:
	MessageBoxW(NULL, buffer, L"QuickChat - Environment Info", MB_OK | MB_ICONINFORMATION);

#undef APPEND
#endif
}

void ShowProcessInfo(HWND hWnd) {
	(void)hWnd;

#ifdef _DEBUG
	HANDLE hProcess = GetCurrentProcess();
	DWORD process_id = GetCurrentProcessId();
	DWORD thread_count = GetProcessThreadCount(process_id);
	DWORD handle_count = 0;
	DWORD gdi_count;
	DWORD user_count;

	wchar_t image_path[MAX_PATH] = L"Unknown";
	wchar_t buffer[4096] = L"";
	wchar_t architecture[64] = L"Unknown";

	PROCESS_MEMORY_COUNTERS_EX pmc;
	SYSTEM_INFO system_info;

	int pos = 0;

#define APPEND(...) \
	do { \
		int n = swprintf(buffer + pos, sizeof(buffer) / sizeof(wchar_t) - pos, __VA_ARGS__); \
		if (n < 0) goto done; \
		pos += n; \
	} while (0)

	GetModuleFileNameW(NULL, image_path, MAX_PATH);
	GetNativeSystemInfo(&system_info);

	if (sizeof(void*) == 8) {
		wcscpy(architecture, L"x64");
	} else {
		wcscpy(architecture, L"x86");
	}

	ZeroMemory(&pmc, sizeof(pmc));
	pmc.cb = sizeof(pmc);

	GetProcessHandleCount(hProcess, &handle_count);

	gdi_count = GetGuiResources(hProcess, GR_GDIOBJECTS);
	user_count = GetGuiResources(hProcess, GR_USEROBJECTS);

	APPEND(L"IMAGE\n%ls\n\n", image_path);

	APPEND(L"PROCESS\n");
	APPEND(L"PID: %lu\n", process_id);
	APPEND(L"Architecture: %ls\n", architecture);
	APPEND(L"Threads: %lu\n", thread_count);
	APPEND(L"Handles: %lu\n", handle_count);

	APPEND(L"\nMEMORY\n");

	if (GetProcessMemoryInfo( hProcess, (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
		APPEND(L"Working Set: %llu KB\n", (unsigned long long)pmc.WorkingSetSize / 1024ULL);
		APPEND(L"Peak Working Set: %llu KB\n", (unsigned long long)pmc.PeakWorkingSetSize / 1024ULL);
		APPEND(L"Private Usage: %llu KB\n",(unsigned long long)pmc.PrivateUsage / 1024ULL);
		APPEND(L"Page Faults: %lu\n", pmc.PageFaultCount);
	} else {
		APPEND(L"Memory information unavailable\n");
	}

	APPEND(L"\nRESOURCES\n");
	APPEND(L"GDI Objects: %lu\n", gdi_count);
	APPEND(L"USER Objects: %lu\n", user_count);

	MessageBoxW(hWnd, buffer, L"QuickChat - Process Info", MB_OK | MB_ICONINFORMATION);

done:
	MessageBoxW(hWnd, buffer, L"QuickChat - Process Info", MB_OK | MB_ICONINFORMATION);

#undef APPEND
#endif
}

#endif

void TriggerCrash(void) {
#ifdef _DEBUG
	*(volatile int*)0 = 0;
#endif
}