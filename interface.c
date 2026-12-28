// Module: User Inteface (interface.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

// ======= 1. Headers =======
#include "quickchat.h"
#ifdef _DEBUG
#include "debug.h"
#endif

// ======= 2. Global variables =======
// ----- User Interface -----
HWND hWndGlobal = NULL;
HWND hHostInfoDlg = NULL;
HWND hEdit = NULL;
HWND hSendBtn = NULL;
HWND hMsgDisplay = NULL;
WNDPROC oldEditProc = NULL;
WNDPROC oldDisplayProc = NULL;
HFONT hFontBold = NULL;
HFONT hFont = NULL;

// ======= 3. Prototypes =======
static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static void CreateAppMenu(HWND hWnd);
static void CreateAppFonts(HWND hWnd);
static void CreateAppControls(HWND hWnd);
static void ResizeMainWindow(HWND hWnd, int width, int height);
static void HandleSendCommand(void);
static void HandleMenuCommand(HWND hWnd, int id);
static LRESULT CALLBACK EditProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
static INT_PTR CALLBACK HostInfoProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static INT_PTR CALLBACK AboutDialogProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static INT_PTR CALLBACK ComputerInfoProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ======= 4. UI Proxy =======
void UIAddMessage(const wchar_t* msg) {
	if (!hWndGlobal || !msg) return;
	wchar_t* copy = _wcsdup(msg);
	if (!copy) return;
	if (!PostMessageW(hWndGlobal, WM_APP_ADDMSG, 0, (LPARAM)copy)) free(copy);
}

void UIDisableControls(void) {
	if (hWndGlobal) PostMessageW(hWndGlobal, WM_APP_DISABLE, 0, 0);
}

void UIFlash(void) {
	if (hWndGlobal) PostMessageW(hWndGlobal, WM_APP_FLASH, 0, 0);
}

// ======= 5. Main window =======
void ShowMainWindow(HINSTANCE hInstance, int nCmdShow) {
	WNDCLASSW wc = {0};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"QuickChatWndClass";
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
	wc.hIcon = LoadIconW(hInstance, L"ICON");
	wc.hCursor = LoadCursorW(NULL, IDC_ARROW);

	if (!RegisterClassW(&wc)) {
		MessageBoxW(NULL, L"Failed to register window class.", L"QuickChat", MB_OK | MB_ICONERROR);
		return;
	}

	wchar_t title[128];
	if (remote_name[0] != L'\0') {
		swprintf(title, sizeof(title) / sizeof(wchar_t), L"QuickChat - %ls", remote_name);
	} else {
		wcscpy(title, L"QuickChat - <No name>");
	}

	HDC hdc = GetDC(NULL);
	int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
	ReleaseDC(NULL, hdc);

	int x = window_x == CW_USEDEFAULT ? CW_USEDEFAULT : MulDiv(window_x, dpi, 96);
	int y = window_y == CW_USEDEFAULT ? CW_USEDEFAULT : MulDiv(window_y, dpi, 96);
	int width = MulDiv(window_width, dpi, 96);
	int height = MulDiv(window_height, dpi, 96);

	HWND hWnd = CreateWindowW(L"QuickChatWndClass", title,
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_THICKFRAME | WS_MAXIMIZEBOX,
		x, y, width, height,
		NULL, NULL, hInstance, NULL);

	if (!hWnd) {
		MessageBoxW(NULL, L"Failed to create main window.", L"QuickChat", MB_OK | MB_ICONERROR);
		return;
	}

	hWndGlobal = hWnd;
	CreateAppMenu(hWnd);
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE:
			CreateAppFonts(hWnd);
			CreateAppControls(hWnd);
			return 0;

		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == ID_SEND) {
				HandleSendCommand();
			} else if (id >= 2000 && id < 3000) {
				HandleMenuCommand(hWnd, id);
			}
			return 0;
		}

		case WM_CLOSE:
			HandleMenuCommand(hWnd, IDM_EXIT);
			return 0;

		case WM_DESTROY:
			CleanupAndExit();
			return 0;

		case WM_SIZE:
			ResizeMainWindow(hWnd, LOWORD(lParam), HIWORD(lParam));
			return 0;
		
		case WM_MOVE: {
			RECT rect;

			if (GetWindowRect(hWnd, &rect)) {
				HDC hdc = GetDC(hWnd);
				int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
				ReleaseDC(hWnd, hdc);

				window_x = MulDiv(rect.left, 96, dpi);
				window_y = MulDiv(rect.top, 96, dpi);
			}
			break;
		}

		case WM_SETFOCUS:
			SetFocus(hEdit);
			break;

		case WM_DROPFILES: {
			HDROP hDrop = (HDROP)wParam;
			ProcessDroppedFile(hWnd, hDrop);
			DragFinish(hDrop);
			return 0;
		}

		case WM_APP_ADDMSG: {
			wchar_t* msg = (wchar_t*)lParam;
			if (msg) {
				AddMessage(msg);
				free(msg);
			}
			return 0;
		}

		case WM_APP_DISABLE:
			DisableChatControls(TRUE);
			DragAcceptFiles(hWnd, FALSE);
			return 0;

		case WM_APP_FLASH:
			FlashMessageWindow(hWnd);
			return 0;
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static void CreateAppMenu(HWND hWnd) {
	HMENU hMenu = CreateMenu();

	HMENU hConn = CreatePopupMenu();
	AppendMenuW(hConn, MF_STRING, IDM_COMPUTER_INFO, L"Computer Info");
	AppendMenuW(hConn, MF_STRING, IDM_PING, L"Ping Remote");
	AppendMenuW(hConn, MF_SEPARATOR, 0, NULL);
	AppendMenuW(hConn, MF_STRING, IDM_SAVE, L"Save Chat");
	AppendMenuW(hConn, MF_STRING, IDM_LEAVE, L"Leave Chat");
	AppendMenuW(hConn, MF_STRING, IDM_EXIT, L"Exit QuickChat");
	AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hConn, L"Connection");

	HMENU hView = CreatePopupMenu();
	AppendMenuW(hView, MF_STRING | MF_UNCHECKED, IDM_ALWAYS_ON_TOP, L"Always On Top");
	AppendMenuW(hView, MF_STRING, IDM_CLEAR_CHAT, L"Clear Chat");
	AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hView, L"View");

	HMENU hOpts = CreatePopupMenu();
	AppendMenuW(hOpts, MF_STRING | MF_UNCHECKED, IDM_CONFIRM_TOGGLE, L"Leave Confirmation");
	AppendMenuW(hOpts, MF_STRING | MF_UNCHECKED, IDM_SOUND_TOGGLE, L"Sound");
	AppendMenuW(hOpts, MF_STRING | MF_UNCHECKED, IDM_FLASH_TOGGLE, L"Window Flash");
	AppendMenuW(hOpts, MF_SEPARATOR, 0, NULL);
	AppendMenuW(hOpts, MF_STRING, IDM_RESET_SETTINGS, L"Reset Settings");
	AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hOpts, L"Options");

	HMENU hHelp = CreatePopupMenu();
	AppendMenuW(hHelp, MF_STRING, IDM_ABOUT, L"About");
	AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hHelp, L"Help");

	SetMenu(hWnd, hMenu);

	CheckMenuItem(hView, IDM_ALWAYS_ON_TOP, MF_BYCOMMAND | (always_on_top ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hOpts, IDM_CONFIRM_TOGGLE, MF_BYCOMMAND | (confirm_enabled ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hOpts, IDM_SOUND_TOGGLE, MF_BYCOMMAND | (sound_enabled ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hOpts, IDM_FLASH_TOGGLE, MF_BYCOMMAND | (flash_enabled ? MF_CHECKED : MF_UNCHECKED));
}

static void CreateAppFonts(HWND hWnd) {
	HDC hdc = GetDC(hWnd);
	int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
	ReleaseDC(hWnd, hdc);

	LOGFONTW lf = {0};

	lf.lfHeight = -MulDiv(9, dpi, 72);
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfQuality = DEFAULT_QUALITY;
	lf.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
	wcscpy(lf.lfFaceName, L"Tahoma");

	lf.lfWeight = FW_NORMAL;
	hFont = CreateFontIndirectW(&lf);

	lf.lfWeight = FW_BOLD;
	hFontBold = CreateFontIndirectW(&lf);
}

static void CreateAppControls(HWND hWnd) {
	hMsgDisplay = CreateWindowW(L"EDIT", L"", 
		WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | WS_VSCROLL | 
		ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
		0, 0, 584, 290, hWnd, (HMENU)ID_MSG_DISPLAY, NULL, NULL);

	hEdit = CreateWindowW(L"EDIT", L"", 
		WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | WS_VSCROLL | 
		ES_MULTILINE | ES_WANTRETURN | ES_NOHIDESEL,
		0, 290, 499, 46, hWnd, (HMENU)ID_EDIT, NULL, NULL);

	hSendBtn = CreateWindowW(L"BUTTON", L"Send", 
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
		499, 290, 85, 46, hWnd, (HMENU)ID_SEND, NULL, NULL);

	SetWindowPos(hWnd, always_on_top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

	SendMessageW(hMsgDisplay, WM_SETFONT, (WPARAM)hFont, TRUE);
	SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
	SendMessageW(hSendBtn, WM_SETFONT, (WPARAM)hFontBold, TRUE);

	SendMessageW(hEdit, EM_SETLIMITTEXT, BUFFER_SIZE - 1, 0);

	oldEditProc = (WNDPROC)SetWindowLongPtrW(hEdit, GWLP_WNDPROC, (LONG_PTR)EditProc);
	oldDisplayProc = (WNDPROC)SetWindowLongPtrW(hMsgDisplay, GWLP_WNDPROC, (LONG_PTR)EditProc);

	DragAcceptFiles(hWnd, TRUE);
}

static void ResizeMainWindow(HWND hWnd, int width, int height) {
	if (!hMsgDisplay || !hEdit || !hSendBtn) return;

	HDC hdc = GetDC(hWnd);
	int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
	ReleaseDC(hWnd, hdc);

	const int base_edit_height = 46;
	const int base_send_width = 85;

	int edit_height = MulDiv(base_edit_height, dpi, 96);
	int send_width = MulDiv(base_send_width, dpi, 96);

	if (edit_height < 20) edit_height = 20;
	if (send_width < 40) send_width = 40;

	SetWindowPos(hMsgDisplay, NULL, 0, 0, width, height - edit_height, SWP_NOZORDER);
	SetWindowPos(hEdit, NULL, 0, height - edit_height, width - send_width, edit_height, SWP_NOZORDER);
	SetWindowPos(hSendBtn, NULL, width - send_width, height - edit_height, send_width, edit_height, SWP_NOZORDER);

	RECT rect;
	if (GetWindowRect(hWnd, &rect)) {
   		window_width = MulDiv(rect.right - rect.left, 96, dpi);
  		window_height = MulDiv(rect.bottom - rect.top, 96, dpi);
	}
}

void CleanupGdiResources(void) {
	if (oldEditProc) SetWindowLongPtrW(hEdit, GWLP_WNDPROC, (LONG_PTR)oldEditProc);
	if (oldDisplayProc) SetWindowLongPtrW(hMsgDisplay, GWLP_WNDPROC, (LONG_PTR)oldDisplayProc);

	if (hFont) {
		DeleteObject(hFont);
		hFont = NULL;
	}

	if (hFontBold) {
		DeleteObject(hFontBold);
		hFontBold = NULL;
	}
}

static void HandleSendCommand(void) {
	int text_len = GetWindowTextLengthW(hEdit);
	SendMessageW(hEdit, EM_SETSEL, text_len, text_len);
	SendCurrentMessage();

	SetFocus(hEdit);
}

static void HandleMenuCommand(HWND hWnd, int id) {
	switch (id) {
		case IDM_COMPUTER_INFO:
			DialogBoxParamW(hInstGlobal, MAKEINTRESOURCEW(4), hWnd, ComputerInfoProc, 0);
			break;

		case IDM_PING:
			SendPing();
			break;

		case IDM_SAVE:
			SaveChatToFile(hWnd);
			break;

		case IDM_LEAVE:
			if (!is_running) {
				AddMessage(L"[ERROR]: You are not connected to the chat.");
				return;
			}

			if (MessageBoxW(hWnd, L"Leave current chat?", L"QuickChat", MB_ICONQUESTION | MB_YESNO) == IDYES) {
				Disconnect();
			}
			break;
		
		case IDM_EXIT:
			if (!is_running) {
				CleanupAndExit();
				return;
			}

			if (!confirm_enabled || MessageBoxW(hWnd, L"Exit QuickChat?", L"QuickChat", MB_ICONQUESTION | MB_YESNO) == IDYES) {
				CleanupAndExit();
			}
			break;
		
		case IDM_ALWAYS_ON_TOP: {
			always_on_top = !always_on_top;
			SetWindowPos(hWnd, always_on_top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
			CheckMenuItem(GetMenu(hWnd), IDM_ALWAYS_ON_TOP, MF_BYCOMMAND | (always_on_top ? MF_CHECKED : MF_UNCHECKED));
			break;
		}

		case IDM_CLEAR_CHAT:
			if (MessageBoxW(hWnd, L"Clear chat window? This action cannot be undone.", L"QuickChat", MB_ICONQUESTION | MB_YESNO) == IDYES) {
				SetWindowTextW(hMsgDisplay, L"");
			}
			break;
		
		case IDM_CONFIRM_TOGGLE: {
			confirm_enabled = !confirm_enabled;
			CheckMenuItem(GetMenu(hWnd), IDM_CONFIRM_TOGGLE, MF_BYCOMMAND | (confirm_enabled ? MF_CHECKED : MF_UNCHECKED));
			break;
		}

		case IDM_SOUND_TOGGLE: {
			sound_enabled = !sound_enabled;
			CheckMenuItem(GetMenu(hWnd), IDM_SOUND_TOGGLE, MF_BYCOMMAND | (sound_enabled ? MF_CHECKED : MF_UNCHECKED));
			break;
		}

		case IDM_FLASH_TOGGLE: {
			flash_enabled = !flash_enabled;
			CheckMenuItem(GetMenu(hWnd), IDM_FLASH_TOGGLE, MF_BYCOMMAND | (flash_enabled ? MF_CHECKED : MF_UNCHECKED));
			break;
		}

		case IDM_RESET_SETTINGS:
			ResetSettings(hWnd);
			break;

		case IDM_ABOUT:
			DialogBoxParamW(hInstGlobal, MAKEINTRESOURCEW(3), hWnd, AboutDialogProc, 0);
			break;

	}
}

static LRESULT CALLBACK EditProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	WNDPROC oldProc = (hWnd == hEdit) ? oldEditProc : oldDisplayProc;

	if (uMsg == WM_CHAR) {
		if (wParam == 1 && (GetKeyState(VK_CONTROL) & 0x8000)) {
			return 0;
		}

		if (wParam == VK_TAB) {
			return 0;
		}

		if (wParam == VK_RETURN) {
			if (hWnd == hEdit && (GetKeyState(VK_SHIFT) & 0x8000)) {
				return CallWindowProcW(oldProc, hWnd, uMsg, wParam, lParam);
			}
			return 0;
		}
	}
	
	if (uMsg == WM_GETDLGCODE) {
		return DLGC_WANTCHARS | DLGC_WANTARROWS | DLGC_WANTMESSAGE;
	}

	if (uMsg == WM_KEYDOWN) {
		if (wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) {
			SendMessageW(hWnd, EM_SETSEL, 0, -1);
			return 0;
		}

		if (wParam == VK_TAB) {
			HWND hNext = GetNextDlgTabItem(GetParent(hWnd), hWnd, GetKeyState(VK_SHIFT) & 0x8000);
			if (hNext) SetFocus(hNext);
			return 0;
		}

		if (wParam == VK_ESCAPE) {
			if (hWnd == hEdit) {
				SetWindowTextW(hEdit, L"");
				return 0;
			}
			return CallWindowProcW(oldProc, hWnd, uMsg, wParam, lParam);
		}

		if (wParam == VK_RETURN) {
			if (hWnd == hEdit) {
				if (GetAsyncKeyState(VK_SHIFT) & 0x8000) {
					return CallWindowProcW(oldProc, hWnd, uMsg, wParam, lParam);
				} else {
					PostMessage(GetParent(hWnd), WM_COMMAND, MAKEWPARAM(ID_SEND, 0), 0);
					return 0;
				}
			}
			return 0;
		}

		#ifdef _DEBUG
		if (hWnd == hEdit && (GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000)) {
 		  	switch (wParam) {
  			 	case 'D':
  					ShowDebugInfo();
  					return 0;

  				case 'C':
  					TriggerCrash();
  				 	return 0;

  				case 'E':
  					ShowEnvironmentInfo();
  					return 0;
				
				case 'P':
  					ShowProcessInfo(hWnd);
  					return 0;
  			}
		}
		#endif
	}

	return CallWindowProcW(oldProc, hWnd, uMsg, wParam, lParam);
}

void AddMessage(const wchar_t* msg) {
	if (!hMsgDisplay || !msg || !*msg) return;

	const int MAX_HISTORY_LEN = 30000;
	int current_len = GetWindowTextLengthW(hMsgDisplay);
	int msg_len = wcslen(msg);

	if (current_len + msg_len + 2 > MAX_HISTORY_LEN) {
		SaveChatToFile(hWndGlobal); 
		SetWindowTextW(hMsgDisplay, L"");

		const wchar_t* warn_msg = L"[WARNING]: Chat history limit reached. Previous messages saved to file and cleared.";
		SendMessageW(hMsgDisplay, EM_SETSEL, 0, 0);
		SendMessageW(hMsgDisplay, EM_REPLACESEL, FALSE, (LPARAM)warn_msg);

		current_len = GetWindowTextLengthW(hMsgDisplay);
	}

	wchar_t truncated[BUFFER_SIZE];
	const wchar_t* to_display = msg;

	if (wcslen(msg) >= BUFFER_SIZE) {
		wcsncpy(truncated, msg, BUFFER_SIZE - 20);
		truncated[BUFFER_SIZE - 20] = L'\0';
		wcscat(truncated, L"... [truncated]");
		to_display = truncated;

		wchar_t log_msg[128];
		swprintf(log_msg, sizeof(log_msg) / sizeof(wchar_t), L"[WARNING] Message is too long (%zu chars), truncated to %d chars.", wcslen(msg), BUFFER_SIZE - 1);
		if (is_server) LogMessage(log_msg);
	}

	int len = GetWindowTextLengthW(hMsgDisplay);
	SendMessageW(hMsgDisplay, EM_SETSEL, len, len);
	if (len > 0) SendMessageW(hMsgDisplay, EM_REPLACESEL, FALSE, (LPARAM)L"\r\n");

	SendMessageW(hMsgDisplay, EM_REPLACESEL, FALSE, (LPARAM)to_display);
	SendMessageW(hMsgDisplay, WM_VSCROLL, SB_BOTTOM, 0);
}

void DisableChatControls(BOOL disable) {
	SendMessageW(hEdit, EM_SETREADONLY, disable, 0);
	EnableWindow(hSendBtn, !disable);
}

void FlashMessageWindow(HWND hWnd) {
	if (!flash_enabled) return;

	FLASHWINFO fi;
	fi.cbSize = sizeof(FLASHWINFO);
	fi.hwnd = hWnd;
	fi.dwFlags = FLASHW_ALL | FLASHW_TIMERNOFG;
	fi.uCount = 3;
	fi.dwTimeout = 0;

	FlashWindowEx(&fi);
}

void PlayNotifySound(int sound) {
	if (!sound_enabled) return;

	const wchar_t* filename = NULL;

	switch (sound) {
		case SOUND_JOIN:
			filename = L"join.wav";
			break;

		case SOUND_LEAVE:
			filename = L"leave.wav";
			break;

		case SOUND_MSG:
			filename = L"newmsg.wav";
			break;

		default:
			return;
	}

	PlaySoundW(filename, NULL, SND_FILENAME | SND_ASYNC);
}

// ======= 6. Dialogs =======
DWORD WINAPI ShowServerIPMessage(LPVOID lpParam) {
	(void)lpParam;
	DialogBoxParamW(hInstGlobal, MAKEINTRESOURCEW(5), NULL, HostInfoProc, 0);
	return 0;
}

INT_PTR CALLBACK ModeSelectProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	(void)lParam;

	switch (msg) {
		case WM_INITDIALOG:
			CheckDlgButton(hWnd, 201, xor_enabled ? BST_CHECKED : BST_UNCHECKED);
			CheckDlgButton(hWnd, 202, logging_enabled ? BST_CHECKED : BST_UNCHECKED);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case 101:
					is_server = TRUE;
					EndDialog(hWnd, IDOK);
					return TRUE;

				case 102:
					is_server = FALSE;
					EndDialog(hWnd, IDOK);
					return TRUE;

				case 103:
				case IDCANCEL:
					EndDialog(hWnd, IDCANCEL);
					return TRUE;

				case 201:
					if (HIWORD(wParam) == BN_CLICKED) {
						xor_enabled = (IsDlgButtonChecked(hWnd, 201) == BST_CHECKED);
					}
					break;

				case 202:
					if (HIWORD(wParam) == BN_CLICKED) {
						logging_enabled = (IsDlgButtonChecked(hWnd, 202) == BST_CHECKED);
					}
					break;
			}
			break;

		case WM_CLOSE:
			EndDialog(hWnd, IDCANCEL);
			return TRUE;
	}
	return FALSE;
}

static BOOL ValidateAndSetIP(HWND hWnd) {
	wchar_t ip[16];
	GetDlgItemTextW(hWnd, IDC_IP, ip, sizeof(ip) / sizeof(wchar_t));

	wchar_t* p = ip;
	while (*p == L' ') p++;

	int len = wcslen(p);
	while (len > 0 && p[len - 1] == L' ') {
		p[len - 1] = L'\0';
		len--;
	}

	if (wcslen(p) == 0) {
		MessageBoxW(hWnd, L"Host IP is required for connection.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return FALSE;
	}

	int octets[4];
	wchar_t tail = 0;
	int parsed = swscanf(p, L"%d.%d.%d.%d%lc", &octets[0], &octets[1], &octets[2], &octets[3], &tail);
	
	if (parsed != 4) {
		MessageBoxW(hWnd, L"Invalid IP address format.\nExample: 192.168.1.100 or 10.0.0.1.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return FALSE;
	}

	for (int i = 0; i < 4; i++) {
		if (octets[i] < 0 || octets[i] > 255) {
			MessageBoxW(hWnd, L"Invalid IP address.\nExample: 192.168.1.100 or 10.0.0.1.", L"QuickChat", MB_OK | MB_ICONWARNING);
			return FALSE;
		}
	}

	if (octets[0] == 0 || octets[0] >= 224 || octets[3] == 0 || octets[3] == 255) {
		MessageBoxW(hWnd, L"This IP address is valid, but cannot be used for connection.", L"QuickChat", MB_OK | MB_ICONWARNING);
		return FALSE;
	}

	wcscpy(remote_ip, p);
	return TRUE;
}

INT_PTR CALLBACK ConnectDialogProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	(void)lParam;

	switch (msg) {
		case WM_INITDIALOG:
			if (remote_ip[0] == L'\0') wcscpy(remote_ip, L"127.0.0.1");
			SetDlgItemTextW(hWnd, IDC_IP, remote_ip);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case IDOK:
					if (!ValidateAndSetIP(hWnd)) {
						SetFocus(GetDlgItem(hWnd, IDC_IP));
						return TRUE;
					}

					EndDialog(hWnd, IDOK);
					return TRUE;
				
				case IDCANCEL:
					EndDialog(hWnd, IDCANCEL);
					return TRUE;
			}
			return TRUE;
	}
	return FALSE;
}

static INT_PTR CALLBACK HostInfoProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	(void)lParam;

	switch (msg) {
		case WM_INITDIALOG:
			hHostInfoDlg = hWnd;
			SetDlgItemTextW(hWnd, 301, local_ip);
			SetDlgItemTextW(hWnd, 302, xor_enabled ? L"Yes" : L"No");
			return TRUE;

		case WM_COMMAND:
			if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
				hHostInfoDlg = NULL;
				EndDialog(hWnd, LOWORD(wParam));
				return TRUE;
			}
			break;

		case WM_CLOSE:
			hHostInfoDlg = NULL;
			EndDialog(hWnd, IDCANCEL);
			return TRUE;
	}
	return FALSE;
}

static INT_PTR CALLBACK AboutDialogProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	(void)lParam;
	
	switch (msg) {
		case WM_INITDIALOG: {
			wchar_t version[32];
			swprintf(version, sizeof(version) / sizeof(wchar_t), L"QuickChat (%hs)", __DATE__);
			SetDlgItemTextW(hWnd, 301, version);
			return TRUE;
		}

		case WM_COMMAND:
			if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
				EndDialog(hWnd, LOWORD(wParam));
				return TRUE;
			}
			break;

		case WM_CLOSE:
			EndDialog(hWnd, IDCANCEL);
			return TRUE;
	}
	return FALSE;
}

static INT_PTR CALLBACK ComputerInfoProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	(void)lParam;

	switch (msg) {
		case WM_INITDIALOG: {
			SetDlgItemTextW(hWnd, 105, computer_name);
			SetDlgItemTextW(hWnd, 106, local_ip);

			const wchar_t* remote_name_display = (remote_name[0] != L'\0') ? remote_name : L"N/A";
			SetDlgItemTextW(hWnd, 101, remote_name_display);

			SetDlgItemTextW(hWnd, 102, remote_ip);
			SetDlgItemTextW(hWnd, 103, xor_enabled ? L"Yes" : L"No");
			SetDlgItemTextW(hWnd, 104, is_running ? L"Yes" : L"No");

			return TRUE;
		}

		case WM_COMMAND:
			if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
				EndDialog(hWnd, LOWORD(wParam));
				return TRUE;
			}
			break;

		case WM_CLOSE:
			EndDialog(hWnd, IDCANCEL);
			return TRUE;
	}
	return FALSE;
}