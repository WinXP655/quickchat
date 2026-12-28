// Module: Shared Utilities (utilities.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

// ======= 1. Headers =======
#include "quickchat.h"

// ======= 2. Application utilities =======
void EnableVisualStyles(void) {
	INITCOMMONCONTROLSEX icex;
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&icex);
}

void GetLocalComputerName(void) {
	DWORD size = sizeof(computer_name) / sizeof(wchar_t);
	GetComputerNameW(computer_name, &size);
}

void ShowError(const wchar_t* msg, DWORD err) {
	wchar_t buffer[256];
	if (!msg) msg = L"Unknown error";

	int result = swprintf(buffer, sizeof(buffer) / sizeof(wchar_t), L"%ls. Error: %lu.", msg, err);
	if (result < 0) wcscpy(buffer, L"An error occurred.");

	MessageBoxW(NULL, buffer, L"QuickChat", MB_OK | MB_ICONERROR);
}

// ======= 3. Network Utilities =======
BOOL GetDefaultIP(wchar_t *ip_buffer, size_t size) {
	SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s == INVALID_SOCKET) return FALSE;

	struct sockaddr_in remote = {0};
	remote.sin_family = AF_INET;
	remote.sin_port = htons(53);
	remote.sin_addr.s_addr = inet_addr("8.8.8.8");

	if (connect(s, (struct sockaddr*)&remote, sizeof(remote)) != 0) {
		closesocket(s);
		return FALSE;
	}

	struct sockaddr_in local;
	int len = sizeof(local);
	if (getsockname(s, (struct sockaddr*)&local, &len) != 0) {
		closesocket(s);
		return FALSE;
	}

	char ip_utf8[16];
	strncpy(ip_utf8, inet_ntoa(local.sin_addr), 15);
	ip_utf8[15] = '\0';

	int wchars_to_write = (size > 16) ? 16 : (int)size;
	MultiByteToWideChar(CP_UTF8, 0, ip_utf8, -1, ip_buffer, wchars_to_write);

	closesocket(s);
	return TRUE;
}

// ======= 4. Application cleanup =======
void CleanupAndExit(void) {
	static volatile LONG already_exiting = 0;
	if (InterlockedExchange(&already_exiting, 1)) return;

	Disconnect();

	SaveSettings();
	CloseLog();
	CleanupGdiResources();
	WSACleanup();

	PostQuitMessage(0);
}