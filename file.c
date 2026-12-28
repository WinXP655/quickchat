// Module: File Operations (file.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

// ======= 1. Headers =======
#include "quickchat.h"

// ======= 2. Prototypes =======
static BOOL IsValidTextExtension(const wchar_t* path);
static wchar_t* ReadTextFileContent(const wchar_t* path, HWND hWnd, int max_chars);
static void InsertTextIntoEdit(const wchar_t* text);

// ======= 3. Chat saving =======
void SaveChatToFile(HWND hWnd) {
	wchar_t filename[MAX_PATH];

	SYSTEMTIME st;
	GetLocalTime(&st);

	swprintf(filename, MAX_PATH, L"Chat-%04d%02d%02d-%02d%02d%02d-%03d.txt", 
			 st.wYear, st.wMonth, st.wDay, 
			 st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

	int len = GetWindowTextLengthW(hMsgDisplay);
	wchar_t *chat_text = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
	if (!chat_text) {
		MessageBoxW(hWnd, L"Failed to save chat history: Out of memory.", L"QuickChat", MB_OK | MB_ICONERROR);
		return;
	}

	GetWindowTextW(hMsgDisplay, chat_text, len + 1);

	HANDLE hFile = CreateFileW(filename, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile != INVALID_HANDLE_VALUE) {
		int utf8_len = WideCharToMultiByte(CP_UTF8, 0, chat_text, -1, NULL, 0, NULL, NULL);
		
		if (utf8_len > 0) {
			char *utf8 = (char*)malloc(utf8_len);
			if (utf8) {
				WideCharToMultiByte(CP_UTF8, 0, chat_text, -1, utf8, utf8_len, NULL, NULL);

				DWORD bytes_written;
				if (WriteFile(hFile, utf8, utf8_len - 1, &bytes_written, NULL) && bytes_written == (DWORD)(utf8_len - 1)) {
					wchar_t save_msg[128];
					swprintf(save_msg, sizeof(save_msg) / sizeof(wchar_t), L"[INFO]: Chat saved to %ls.", filename);
					AddMessage(save_msg);
				} else {
					ShowError(L"Failed to save chat history", GetLastError());
				}

				free(utf8);
			} else {
				MessageBoxW(hWnd, L"Failed to save chat history: Out of memory.", L"QuickChat", MB_OK | MB_ICONERROR);
			}
		}

		CloseHandle(hFile);
	} else {
		ShowError(L"Failed to open file for saving chat history", GetLastError());
	}

	free(chat_text);
}

// ======= 4. Drag-and-Drop =======
void ProcessDroppedFile(HWND hWnd, HDROP hDrop) {
	UINT fileCount = DragQueryFileW(hDrop, 0xFFFFFFFF, NULL, 0);
	if (fileCount > 1) {
		MessageBoxW(hWnd, L"Only one file can be dropped at a time.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return;
	}

	wchar_t path[MAX_PATH];
	if (DragQueryFileW(hDrop, 0, path, MAX_PATH) == 0) return;

	if (!IsValidTextExtension(path)) {
		MessageBoxW(hWnd, L"Format not supported.\nSupported extensions: .txt, .log, .md, .c, .cpp, .h, .hpp, .py, .js, .sh, .bat, .cmd, .ps1, .json, .xml, .yaml, .yml, .ini", L"QuickChat", MB_OK | MB_ICONWARNING);
		return;
	}

	if (GetWindowTextLengthW(hEdit) > 0) {
		if (MessageBoxW(hWnd, L"The current text will be replaced. Do you want to continue?", L"QuickChat", MB_YESNO | MB_ICONQUESTION) != IDYES) {
			return;
		}
	}

	int max_len = (BUFFER_SIZE - 1) - (int)wcslen(computer_name) - 8;

	wchar_t *content = ReadTextFileContent(path, hWnd, max_len);
	if (!content) return;

	InsertTextIntoEdit(content);
	free(content);
}

static BOOL IsValidTextExtension(const wchar_t *path) {
	const wchar_t *ext = wcsrchr(path, L'.');
	if (!ext) return FALSE;

	wchar_t ext_lower[16];
	wcsncpy(ext_lower, ext, 15);
	ext_lower[15] = L'\0';
	for (int i = 0; ext_lower[i]; i++) {
		ext_lower[i] = towlower(ext_lower[i]);
	}

	static const wchar_t* valid_exts[] = {
		L".txt", L".log", L".md",
		L".c", L".cpp", L".h", L".hpp",
		L".py", L".js", L".sh", L".bat", L".cmd", L".ps1",
		L".json", L".xml", L".yaml", L".yml", L".ini",
		NULL
	};

	for (int i = 0; valid_exts[i] != NULL; i++) {
		if (wcscmp(ext_lower, valid_exts[i]) == 0) {
			return TRUE;
		}
	}

	return FALSE;
}

static wchar_t* ReadTextFileContent(const wchar_t *path, HWND hWnd, int max_chars) {
	HANDLE hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		DWORD err = GetLastError();
		wchar_t error_msg[512];

		if (err == ERROR_SHARING_VIOLATION) {
			swprintf(error_msg, sizeof(error_msg) / sizeof(wchar_t), L"Cannot open this file because it is being used by another process.");
		} else {
			swprintf(error_msg, sizeof(error_msg) / sizeof(wchar_t), L"Cannot open this file. Error: %lu.", err);
		}

		MessageBoxW(hWnd, error_msg, L"QuickChat", MB_OK | MB_ICONERROR);
		return NULL;
	}

	SetLastError(0);
	DWORD size = GetFileSize(hFile, NULL);

	if (size == INVALID_FILE_SIZE) {
		CloseHandle(hFile);
		ShowError(L"Failed to get file size.", GetLastError());
		return NULL;
	}

	if (size == 0) {
		CloseHandle(hFile);
		MessageBoxW(hWnd, L"Empty files cannot be dropped.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return NULL;
	}

	if (max_chars <= 0) {
		CloseHandle(hFile);
		return NULL;
	}

	ULONGLONG max_file_size = (ULONGLONG)max_chars * 4 + 3;

	if ((ULONGLONG)size > max_file_size) {
		CloseHandle(hFile);
		MessageBoxW(hWnd, L"File is too large for message field.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return NULL;
	}

	char *ansi = (char*)malloc(size + 1);
	if (!ansi) {
		CloseHandle(hFile);
		MessageBoxW(hWnd, L"Failed to read file: Out of memory.", L"QuickChat", MB_OK | MB_ICONERROR);
		return NULL;
	}

	DWORD read;
	if (!ReadFile(hFile, ansi, size, &read, NULL) || read != size) {
		free(ansi);
		CloseHandle(hFile);
		wchar_t error_msg[512];
		swprintf(error_msg, sizeof(error_msg) / sizeof(wchar_t), L"Failed to read file. Error: %d.", GetLastError());
		MessageBoxW(hWnd, error_msg, L"QuickChat", MB_OK | MB_ICONERROR);
		return NULL;
	}

	ansi[read] = '\0';
	CloseHandle(hFile);

	int bom_offset = 0;
	if (read >= 3 && (unsigned char)ansi[0] == 0xEF && (unsigned char)ansi[1] == 0xBB && (unsigned char)ansi[2] == 0xBF) {
		bom_offset = 3;
	}

	UINT cp = CP_UTF8;
	int offset = bom_offset;
	int wide_len = MultiByteToWideChar(CP_UTF8, 0, ansi + bom_offset, -1, NULL, 0);

	if (wide_len <= 0) {
		cp = CP_ACP;
		offset = 0;
		wide_len = MultiByteToWideChar(cp, 0, ansi, -1, NULL, 0);

		if (wide_len <= 0) {
			free(ansi);
			MessageBoxW(hWnd, L"Failed to decode the file.", L"QuickChat", MB_OK | MB_ICONWARNING);
			return NULL;
		}
	}

	wchar_t *wide = (wchar_t*)malloc(wide_len * sizeof(wchar_t));
	if (!wide) {
		free(ansi);
		MessageBoxW(hWnd, L"Failed to read file: Out of memory.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return NULL;
	}

	MultiByteToWideChar(cp, 0, ansi + offset, -1, wide, wide_len);
	free(ansi);

	return wide;
}

static void InsertTextIntoEdit(const wchar_t *text) {
	SetWindowTextW(hEdit, text);

	int len = GetWindowTextLengthW(hEdit);
	SendMessageW(hEdit, EM_SETSEL, len, len);
	SetFocus(hEdit);
}