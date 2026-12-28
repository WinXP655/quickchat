// QuickChat by WinXP655.
// Repository: https://github.com/WinXP655/quickchat.
// Distributed under MIT License.

#ifndef QUICKCHAT_H
#define QUICKCHAT_H

// ======= 1. Headers =======
#define _WIN32_WINNT 0x0600

#include <winsock2.h>
#include <windows.h>

#include <commctrl.h>
#include <process.h>
#include <shellapi.h>
#include <stdio.h>
#include <time.h>
#include <wchar.h>

// ======= 2. Defines and Types=======
// ----- Limits -----
#define BUFFER_SIZE 4096
#define HANDSHAKE_LENGTH 128
#define THREAD_WAIT_MS 5000

// ----- Files -----
#define CHATLOG_FILE L"chatlog.txt"
#define CRASHLOG_FILE L"crashlog.txt"
#define INI_FILE L"quickchat.ini"

// ----- Network -----
#define PORT_XOR 65501
#define PORT_PLAIN 65502
#define NET_TIMEOUT_SEC  5
#define NET_TIMEOUT_USEC 0

// ----- Protocol -----
#define QC_LABEL "QC:"
#define QC_PING "QCPING"
#define QC_PONG "QCPONG"
#define QCERR_EMPTY "QCERR: No data"
#define QCERR_LARGE "QCERR: Packet is too large"
#define QCERR_HANDSHK "QCERR: Invalid handshake"

// ----- Sounds -----
typedef enum {
    SOUND_MSG,
    SOUND_JOIN,
    SOUND_LEAVE
} Sound;

// ----- Window Messages -----
#define WM_APP_ADDMSG (WM_APP + 1)
#define WM_APP_DISABLE (WM_APP + 2)
#define WM_APP_FLASH (WM_APP + 3)

// ----- Control IDs -----
#define IDC_IP 1001
#define ID_EDIT 101
#define ID_SEND 102
#define ID_MSG_DISPLAY 103

// ----- Menu: Connection -----
#define IDM_COMPUTER_INFO 2001
#define IDM_PING 2002
#define IDM_SAVE 2003
#define IDM_LEAVE 2004
#define IDM_EXIT 2005

// ----- Menu: View -----
#define IDM_ALWAYS_ON_TOP 2101
#define IDM_CLEAR_CHAT 2102

// ----- Menu: Options -----
#define IDM_FLASH_TOGGLE 2201
#define IDM_SOUND_TOGGLE 2202
#define IDM_RESET_SETTINGS 2203
#define IDM_CONFIRM_TOGGLE 2204

// ----- Menu: Help -----
#define IDM_ABOUT 2301

// ======= 3. Global variables =======
// ----- Flags -----
extern BOOL is_server;
extern BOOL xor_enabled;
extern BOOL logging_enabled;
extern BOOL sound_enabled;
extern BOOL flash_enabled;
extern BOOL always_on_top;
extern BOOL confirm_enabled;

// ----- Network -----
extern SOCKET client_socket;
extern HANDLE hReceiveThread;
extern wchar_t local_ip[16];
extern wchar_t remote_ip[16];
extern wchar_t remote_name[64];
extern wchar_t computer_name[64];

// ----- Logging -----
extern HANDLE chat_log;

// ----- User Interface -----
extern int window_x;
extern int window_y;
extern int window_width;
extern int window_height;
extern HWND hWndGlobal;
extern HWND hHostInfoDlg;
extern HWND hEdit;
extern HWND hSendBtn;
extern HWND hMsgDisplay;
extern WNDPROC oldEditProc;
extern WNDPROC oldDisplayProc;
extern HFONT hFontBold;
extern HFONT hFont;
extern HINSTANCE hInstGlobal;

// ----- Thread sync -----
extern volatile LONG is_running;

// ======= 4. Prototypes =======
// ----- Infrastructure -----
void LogMessage(const wchar_t* message);
void CloseLog(void);

// ----- Settings -----
void LoadSettings(void);
void SaveSettings(void);
void ResetSettings(HWND hWnd);

// ----- Utilities -----
void EnableVisualStyles(void);
void GetLocalComputerName(void);
void ShowError(const wchar_t* msg, DWORD err);
BOOL GetDefaultIP(wchar_t* ip_buffer, size_t size);

// ----- Network: Core -----
void CleanupAndExit(void);
void Disconnect(void);
void SendCurrentMessage(void);
void SendPing(void);
BOOL InitializeNetwork(BOOL server_mode, HINSTANCE hInstance, int nCmdShow);

// ----- User Interface: UI Proxy -----
void UIAddMessage(const wchar_t* msg);
void UIDisableControls(void);
void UIFlash(void);

// ----- User Interface: Window -----
void ShowMainWindow(HINSTANCE hInstance, int nCmdShow);
void CleanupGdiResources(void);
void AddMessage(const wchar_t* msg);
void DisableChatControls(BOOL disable);
void FlashMessageWindow(HWND hWnd);
void PlayNotifySound(int sound);

// ----- User Interface: Dialogs -----
DWORD WINAPI ShowServerIPMessage(LPVOID lpParam);
INT_PTR CALLBACK ModeSelectProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK ConnectDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ----- Files -----
void SaveChatToFile(HWND hWnd);
void ProcessDroppedFile(HWND hWnd, HDROP hDrop);

#endif // QUICKCHAT_H