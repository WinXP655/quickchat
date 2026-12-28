// Module: Settings (settings.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

// ======= 1. Headers =======
#include "quickchat.h"

// ======= 2. Global variables =======
// ----- Flags -----
BOOL xor_enabled = TRUE;
BOOL logging_enabled = FALSE;
BOOL sound_enabled = TRUE;
BOOL flash_enabled = TRUE;
BOOL always_on_top = FALSE;
BOOL confirm_enabled = TRUE;

// ----- Network -----
wchar_t remote_ip[16] = L"";

// ----- User Interface -----
int window_x = CW_USEDEFAULT;
int window_y = CW_USEDEFAULT;
int window_width = 600;
int window_height = 395;

// ======= 3. Prototypes ========
static char* ReadIniValue(const char* buffer, const char* key, char* out_value, size_t out_size);

// ======= 4. IP validation =======
BOOL IsValidIP(const wchar_t* ip) {
	int octets[4];
	wchar_t tail = 0;

	int parsed = swscanf(ip, L"%d.%d.%d.%d%lc", &octets[0], &octets[1], &octets[2], &octets[3], &tail);
	if (parsed != 4) return FALSE;

	for (int i = 0; i < 4; i++) {
		if (octets[i] < 0 || octets[i] > 255) return FALSE;
	}

	return TRUE;
}

// ======= 5. Settings management =======
void LoadSettings(void) {
	HANDLE hSettingsFile = CreateFileW(INI_FILE, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hSettingsFile != INVALID_HANDLE_VALUE) {
		char buffer[512];
		DWORD bytes_read;

		if (ReadFile(hSettingsFile, buffer, sizeof(buffer) - 1, &bytes_read, NULL) && bytes_read > 0) {
			buffer[bytes_read] = '\0';
			char val[64];

			if (ReadIniValue(buffer, "always_on_top", val, sizeof(val))) always_on_top = (val[0] == '1');
			if (ReadIniValue(buffer, "flash", val, sizeof(val))) flash_enabled = (val[0] == '1');

			if (ReadIniValue(buffer, "last_ip", val, sizeof(val))) {
				wchar_t last_ip[16];

				int converted = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, val, -1, last_ip, sizeof(last_ip) / sizeof(wchar_t));
				if (converted > 0 && IsValidIP(last_ip)) {
					wcscpy(remote_ip, last_ip);
				}
			}

			if (ReadIniValue(buffer, "leave_confirm", val, sizeof(val))) confirm_enabled = (val[0] == '1');
			if (ReadIniValue(buffer, "logging", val, sizeof(val))) logging_enabled = (val[0] == '1');
			if (ReadIniValue(buffer, "sound", val, sizeof(val))) sound_enabled = (val[0] == '1');

			if (ReadIniValue(buffer, "window_width", val, sizeof(val))) {
				int width = atoi(val);
				if (width >= 320 && width <= 7680) window_width = width;
			}

			if (ReadIniValue(buffer, "window_height", val, sizeof(val))) {
				int height = atoi(val);
				if (height >= 200 && height <= 4320) window_height = height;
			}

			if (ReadIniValue(buffer, "window_x", val, sizeof(val))) {
				int x = atoi(val);
				if (x >= -7680 && x <= 7680) window_x = x;
			}

			if (ReadIniValue(buffer, "window_y", val, sizeof(val))) {
				int y = atoi(val);
				if (y >= -4320 && y <= 4320) window_y = y;
			}

			if (ReadIniValue(buffer, "xor", val, sizeof(val))) xor_enabled = (val[0] == '1');
		}

		CloseHandle(hSettingsFile);
	}
}

void SaveSettings(void) {
	HANDLE hSettingsFile = CreateFileW(INI_FILE, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hSettingsFile != INVALID_HANDLE_VALUE) {
		char ip_addr[16] = "127.0.0.1";
		if (!WideCharToMultiByte(CP_UTF8, 0, remote_ip, -1, ip_addr, sizeof(ip_addr), NULL, NULL)) {
			ip_addr[0] = '\0';
		}

		char buffer[256];
		int len = snprintf(buffer, sizeof(buffer),
			"[QuickChat]\r\n"
			"always_on_top=%d\r\n"
			"flash=%d\r\n"
			"last_ip=%s\r\n"
			"leave_confirm=%d\r\n"
			"logging=%d\r\n"
			"sound=%d\r\n"
			"window_x=%d\r\n"
			"window_y=%d\r\n"
			"window_width=%d\r\n"
			"window_height=%d\r\n"
			"xor=%d\r\n",
			always_on_top ? 1 : 0,
			flash_enabled ? 1 : 0,
			ip_addr,
			confirm_enabled ? 1 : 0,
			logging_enabled ? 1 : 0,
			sound_enabled ? 1 : 0,
			window_x,
			window_y,
			window_width,
			window_height,
			xor_enabled ? 1 : 0
		);

		if (len > 0 && len < (int)sizeof(buffer)) {
			DWORD bytes_written;
			if (!WriteFile(hSettingsFile, buffer, len, &bytes_written, NULL)) {
				DWORD err = GetLastError();

				wchar_t cfgsave_err[128];
				swprintf(cfgsave_err, sizeof(cfgsave_err) / sizeof(wchar_t), L"Failed to save settings. Error: %lu", err);
				MessageBoxW(NULL, cfgsave_err, L"QuickChat", MB_OK | MB_ICONWARNING);
			}
		}

		CloseHandle(hSettingsFile);
	}
}

void ResetSettings(HWND hWnd) {
	int result = MessageBoxW(hWnd, L"Are you sure you want to reset all settings?", L"QuickChat", MB_YESNO | MB_ICONWARNING);

	if (result == IDYES) {
		DeleteFileW(INI_FILE);

		xor_enabled = TRUE;
		logging_enabled = FALSE;
		sound_enabled = TRUE;
		flash_enabled = TRUE;
		always_on_top = FALSE;
		confirm_enabled = TRUE;

		window_x = CW_USEDEFAULT;
		window_y = CW_USEDEFAULT;
		window_width = 600;
		window_height = 395;

		CheckMenuItem(GetMenu(hWnd), IDM_ALWAYS_ON_TOP, MF_BYCOMMAND | MF_UNCHECKED);
		CheckMenuItem(GetMenu(hWnd), IDM_FLASH_TOGGLE, MF_BYCOMMAND | MF_CHECKED);
		CheckMenuItem(GetMenu(hWnd), IDM_SOUND_TOGGLE, MF_BYCOMMAND | MF_CHECKED);
		CheckMenuItem(GetMenu(hWnd), IDM_CONFIRM_TOGGLE, MF_BYCOMMAND | MF_CHECKED);

		SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

		AddMessage(L"[INFO]: Settings have been reset to default values.");
	}
}

// ======= 6. INI parsing =======
static const char* SkipLine(const char* p) {
	while (*p && *p != '\n') p++;
	return (*p == '\n') ? p + 1 : p;
}

static char* ReadIniValue(const char* buffer, const char* key, char* out_value, size_t out_size) {
	if (!buffer || !key || !out_value || out_size == 0) return NULL;

	const char* p = buffer;
	size_t key_len = strlen(key);

	while (*p) {
		if (*p == '\r' || *p == '\n' || *p == ';' || *p == '#' || *p == '[') {
			p = SkipLine(p);
			continue;
		}

		const char* eq = strchr(p, '=');
		if (!eq || eq == p) {
			p = SkipLine(p);
			continue;
		}

		const char* key_start = p;
		const char* key_end = eq - 1;
		while (key_end > key_start && (*key_end == ' ' || *key_end == '\t')) key_end--;

		size_t found_key_len = key_end - key_start + 1;
		if (found_key_len == key_len && strncmp(key_start, key, key_len) == 0) {
			const char* val_start = eq + 1;
			while (*val_start == ' ' || *val_start == '\t') val_start++;

			size_t val_strlen = strcspn(val_start, "\r\n");

			const char* val_end = val_start + val_strlen;
			while (val_end > val_start && (*(val_end - 1) == ' ' || *(val_end - 1) == '\t')) {
				val_end--;
			}

			size_t val_len = val_end - val_start;
			if (val_len >= out_size) val_len = out_size - 1;

			memcpy(out_value, val_start, val_len);
			out_value[val_len] = '\0';
			return out_value;
		}

		p = SkipLine(eq);
	}

	return NULL;
}