// Module: Network (network.c)
// Part of QuickChat: https://github.com/WinXP655/quickchat

// ======= 1. Headers =======
#include "quickchat.h"
#include "key.h"
#include <string.h>

// ======= 2. Global variables =======
// ----- Flags -----
BOOL is_server = FALSE;

// ----- Network -----
SOCKET client_socket = INVALID_SOCKET;
HANDLE hReceiveThread = NULL;
wchar_t local_ip[16] = L"";
wchar_t remote_name[64] = L"";
wchar_t computer_name[64] = L"";

// ----- Thread sync -----
volatile LONG is_running = TRUE;

// ======= 3. Prototypes =======
static void SendLeaveMessage(void);
static BOOL StartServer(HINSTANCE hInstance, int nCmdShow);
static BOOL StartClient(HINSTANCE hInstance, int nCmdShow);
static unsigned int __stdcall ReceiveMessages(void*);
static void ProcessIncomingMessage(char* buffer, int bytes);

// ======= 4. Low-level network =======
static void XorObf(unsigned char *data, int len) {
	if (!xor_enabled) return;

	unsigned char k[KEY_LEN];
	memcpy(k, key, KEY_LEN);

	for (int i = 0; i < len; i++) data[i] ^= k[i % KEY_LEN];

	SecureZeroMemory(k, KEY_LEN);
}

// ======= 5. Byte escaping / unescaping =======
static int ByteEscape(const unsigned char* input, int input_len, unsigned char* output, int output_size) {
	if (input == NULL || output == NULL || input_len < 0 || output_size < 0) {
		return -1;
	}

	int out = 0;

	for (int i = 0; i < input_len; i++) {
		unsigned char byte = input[i];

		if (byte == 0x00 || byte == 0xFE) {
			if (out + 2 > output_size) return -1;
			output[out++] = 0xFE;
			output[out++] = (byte == 0x00) ? 0x01 : 0x02;
		} else {
			if (out + 1 > output_size) return -1;
			output[out++] = byte;
		}
	}

	return out;
}

static int ByteUnescape(const unsigned char* input, int input_len, unsigned char* output, int output_size) {
	if (input == NULL || output == NULL || input_len < 0 || output_size < 0) {
		return -1;
	}

	int out = 0;

	for (int i = 0; i < input_len; i++) {
		unsigned char byte = input[i];

		if (byte == 0xFE) {
			if (i + 1 >= input_len) return -1;
			unsigned char next = input[++i];

			if (next == 0x01) {
				byte = 0x00;
			} else if (next == 0x02) {
				byte = 0xFE;
			} else {
				return -1;
			}
		}

		if (out >= output_size) return -1;
		output[out++] = byte;
	}

	return out;
}

// ======= 6. Connection management =======
void Disconnect(void) {
	SendLeaveMessage();
	InterlockedExchange(&is_running, 0);

	if (client_socket != INVALID_SOCKET) {
		shutdown(client_socket, SD_BOTH);
	}

	if (hReceiveThread != NULL) {
		DWORD result = WaitForSingleObject(hReceiveThread, THREAD_WAIT_MS);

		if (result == WAIT_OBJECT_0) {
			CloseHandle(hReceiveThread);
			hReceiveThread = NULL;
		} else {
			LogMessage(L"[ERROR]: Receive thread did not terminate in time.");
			return;
		}
	}

	if (client_socket != INVALID_SOCKET) {
		closesocket(client_socket);
		client_socket = INVALID_SOCKET;
	}

	UIDisableControls();
}

static void SendLeaveMessage(void) {
	if (!is_running || client_socket == INVALID_SOCKET) return;

	wchar_t leave_msg[128];
	swprintf(leave_msg, sizeof(leave_msg) / sizeof(wchar_t), L"[DISCONNECT]: %ls left the chat.", computer_name);
	UIAddMessage(leave_msg);
	if (is_server) LogMessage(leave_msg);

	char encbuf[384];
	unsigned char escaped[sizeof(encbuf) * 2];

	int msg_len = WideCharToMultiByte(CP_UTF8, 0, leave_msg, -1, encbuf, sizeof(encbuf), NULL, NULL);
	if (msg_len <= 0) return;

	int payload_len = msg_len - 1;
	XorObf((unsigned char*)encbuf, payload_len);

	int escaped_len = ByteEscape((unsigned char*)encbuf, payload_len, escaped, sizeof(escaped) - 1);
	if (escaped_len < 0) {
		LogMessage(L"[ERROR]: Failed to encode leave message.");
		return;
	}
	escaped[escaped_len++] = 0x00;

	int total_sent = 0;
	while (total_sent < escaped_len) {
		int sent = send(client_socket, (const char*)escaped + total_sent, escaped_len - total_sent, 0);

		if (sent == SOCKET_ERROR || sent == 0) {
			LogMessage(L"[ERROR]: Failed to send leave message.");
			break;
		}

		total_sent += sent;
	}
}

void SendCurrentMessage(void) {
	if (!is_running || client_socket == INVALID_SOCKET) return;

	int msglen = GetWindowTextLengthW(hEdit);
	int maxallowed = (BUFFER_SIZE - 1) - (int)wcslen(computer_name) - 8;

	if (msglen > maxallowed) {
		wchar_t toolong_err[128] = L"[ERROR]: Message is too long to send.";
		AddMessage(toolong_err);
		if (is_server) LogMessage(toolong_err);
		return;
	}

	wchar_t buffer[BUFFER_SIZE];
	int text_len = GetWindowTextW(hEdit, buffer, BUFFER_SIZE - 1);
	buffer[text_len] = L'\0';

	wchar_t* start = buffer;
	while (*start == L' ' || *start == L'\t' || *start == L'\r' || *start == L'\n') start++;

	int len = wcslen(start);
	if (len > 0) {
		wchar_t* end = start + len - 1;
		while (end >= start && (*end == L' ' || *end == L'\t' || *end == L'\r' || *end == L'\n')) {
			*end = L'\0';
			end--;
			len--;
		}
	}

	if (len > 0) {
		wchar_t full_msg[BUFFER_SIZE + 128];
		swprintf(full_msg, sizeof(full_msg) / sizeof(wchar_t), L"[%ls]: %ls", computer_name, start);

		char encbuf[BUFFER_SIZE + 128];
		int msg_len = WideCharToMultiByte(CP_UTF8, 0, full_msg, -1, encbuf, sizeof(encbuf), NULL, NULL);

		if (msg_len > 1) {
			AddMessage(full_msg);
			if (is_server) LogMessage(full_msg);

			int payload_len = msg_len - 1;
			XorObf((unsigned char*)encbuf, payload_len);

			unsigned char escaped[(BUFFER_SIZE + 128) * 2];
			int escaped_len = ByteEscape((unsigned char*)encbuf, payload_len, escaped, sizeof(escaped) - 1);
			if (escaped_len < 0) {
				UIAddMessage(L"[ERROR]: Failed to encode message.");
				return;
			}
			escaped[escaped_len++] = 0x00;

			int total_sent = 0;
			while (total_sent < escaped_len) {
				int sent = send(client_socket, (const char*)escaped + total_sent, escaped_len - total_sent, 0);

				if (sent == SOCKET_ERROR || sent == 0) {
					int error_code = WSAGetLastError();
					const wchar_t* error_desc = L"Unknown socket error";

					switch(error_code) {
						case WSAECONNRESET:  error_desc = L"Connection was reset by peer"; break;
						case WSAENOTCONN: error_desc = L"Socket is not connected"; break;
						case WSAETIMEDOUT: error_desc = L"Connection timed out"; break;
						case WSAECONNABORTED: error_desc = L"Connection was aborted"; break;
						default: error_desc = L"An unknown error has happened"; break;
					}

					wchar_t send_err[128];
					swprintf(send_err, sizeof(send_err) / sizeof(wchar_t), L"[ERROR]: Failed to send message. Error: %ls (WSA error: %d).", error_desc, error_code);
					AddMessage(send_err);
					if (is_server) LogMessage(send_err);
					break;
				}

				total_sent += sent;
			}
		}
	}

	SetWindowTextW(hEdit, L"");
}

BOOL InitializeNetwork(BOOL server_mode, HINSTANCE hInstance, int nCmdShow) {
	GetLocalComputerName();

	WSADATA wsa;
	if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
		ShowError(L"WSAStartup failed", WSAGetLastError());
		return FALSE;
	}

	BOOL result = server_mode ? StartServer(hInstance, nCmdShow) : StartClient(hInstance, nCmdShow);

	if (!result) {
		WSACleanup();
		return FALSE;
	}

	unsigned int threadID;
	hReceiveThread = (HANDLE)_beginthreadex(NULL, 0, ReceiveMessages, NULL, 0, &threadID);
	if (hReceiveThread == NULL) {
		ShowError(L"Failed to start receive thread", GetLastError());
		CleanupAndExit();
		return FALSE;
	}

	return TRUE;
}

static BOOL StartServer(HINSTANCE hInstance, int nCmdShow) {
	SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == INVALID_SOCKET) {
		ShowError(L"Failed to create socket", WSAGetLastError());
		return FALSE;
	}

	int active_port = xor_enabled ? PORT_XOR : PORT_PLAIN;
	struct sockaddr_in server_addr = {0};
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = INADDR_ANY;
	server_addr.sin_port = htons(active_port);

	if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
		DWORD err = WSAGetLastError();
		if (err == WSAEADDRINUSE) {
			MessageBoxW(NULL, L"Port is already in use. Another QuickChat host may be running.", L"QuickChat", MB_OK | MB_ICONWARNING);
		} else {
			ShowError(L"Bind failed", err);
		}
		closesocket(server_fd);
		return FALSE;
	}

	if (!GetDefaultIP(local_ip, sizeof(local_ip) / sizeof(wchar_t))) {
		wcscpy(local_ip, L"<No LAN route>");
		LogMessage(L"[WARNING]: Could not detect LAN IP; using placeholder.");
	}

	wchar_t bind_msg[160];
	const wchar_t* mode_str = xor_enabled ? L"QC with XOR" : L"QC";
	swprintf(bind_msg, sizeof(bind_msg) / sizeof(wchar_t), L"Host started: %ls on address %ls port %d.", mode_str, local_ip, active_port);
	LogMessage(bind_msg);

	if (listen(server_fd, 1) == SOCKET_ERROR) {
		closesocket(server_fd);
		return FALSE;
	}

	HANDLE hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ShowServerIPMessage, NULL, 0, NULL);
	if (hThread) CloseHandle(hThread);

	while (1) {
		struct sockaddr_in client_addr;
		int addr_len = sizeof(client_addr);

		SOCKET temp_client = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
		if (temp_client == INVALID_SOCKET) {
			DWORD err = WSAGetLastError();
			if (err == WSAEINTR || err == WSAENOTSOCK) break;
			Sleep(100);
			continue;
		}

		struct timeval tv;
		tv.tv_sec = NET_TIMEOUT_SEC;
		tv.tv_usec = NET_TIMEOUT_USEC;
		setsockopt(temp_client, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(tv));

		char hs_wire[HANDSHAKE_LENGTH * 2];
		char hs[HANDSHAKE_LENGTH];

		int recv_len = recv(temp_client, hs_wire, sizeof(hs_wire), 0);

		if (recv_len <= 0) {
			LogMessage(L"[SECURITY]: Empty or timed-out handshake. Connection closed.");
			if (!xor_enabled) send(temp_client, QCERR_EMPTY, sizeof(QCERR_EMPTY), 0);
			closesocket(temp_client);
			continue;
		}

		int i = 0;
		while (i < recv_len && hs_wire[i] != '\0') i++;

		if (i == recv_len || i == 0) {
			LogMessage(L"[SECURITY]: Invalid handshake terminator. Connection closed.");
			closesocket(temp_client);
			continue;
		}

		if (i >= HANDSHAKE_LENGTH) {
			LogMessage(L"[SECURITY]: Handshake packet is too large. Connection closed.");
			if (!xor_enabled) send(temp_client, QCERR_LARGE, sizeof(QCERR_LARGE), 0);
			closesocket(temp_client);
			continue;
		}

		int decoded_len = ByteUnescape((unsigned char*)hs_wire, i, (unsigned char*)hs, sizeof(hs) - 1);

		if (decoded_len < 0) {
			LogMessage(L"[SECURITY]: Invalid handshake encoding. Connection closed.");
			closesocket(temp_client);
			continue;
		}

		XorObf((unsigned char*)hs, decoded_len);
		hs[decoded_len] = '\0';

		if (strncmp((char*)hs, QC_LABEL, strlen(QC_LABEL)) != 0) {
			LogMessage(L"[SECURITY]: Invalid handshake. Connection closed.");
			if (!xor_enabled) send(temp_client, QCERR_HANDSHK, sizeof(QCERR_HANDSHK), 0);
			closesocket(temp_client);
			continue;
		}

		const char* name_ptr = (char*)hs + strlen(QC_LABEL);
		if (*name_ptr == '\0') {
   			LogMessage(L"[SECURITY]: Empty name in handshake. Connection closed.");
   			if (!xor_enabled) send(temp_client, QCERR_HANDSHK, sizeof(QCERR_HANDSHK), 0);
   			closesocket(temp_client);
  			continue;
		}

		client_socket = temp_client;

		char ip_utf8[16];
		strncpy(ip_utf8, inet_ntoa(client_addr.sin_addr), 15);
		ip_utf8[15] = '\0';
		MultiByteToWideChar(CP_UTF8, 0, ip_utf8, -1, remote_ip, sizeof(remote_ip) / sizeof(wchar_t));

		int wlen = MultiByteToWideChar(CP_UTF8, 0, name_ptr, -1, remote_name, sizeof(remote_name) / sizeof(wchar_t));
		if (wlen <= 0 || remote_name[0] == L'\0') {
			wcscpy(remote_name, L"<Unknown>");
			LogMessage(L"[SECURITY]: Invalid peer name. Using placeholder.");
		}
		break;
	}

	closesocket(server_fd);

	char hs_reply[HANDSHAKE_LENGTH];
	strcpy(hs_reply, QC_LABEL);

	int pos = strlen(QC_LABEL);
	WideCharToMultiByte(CP_UTF8, 0, computer_name, -1, hs_reply + pos, sizeof(hs_reply) - pos, NULL, NULL);

	int hs_r_len = strlen(hs_reply);
	XorObf((unsigned char*)hs_reply, hs_r_len);

	unsigned char hs_reply_escaped[HANDSHAKE_LENGTH * 2];
	int escaped_len = ByteEscape((unsigned char*)hs_reply, hs_r_len, hs_reply_escaped, sizeof(hs_reply_escaped) - 1);
	if (escaped_len < 0) {
		closesocket(client_socket);
		client_socket = INVALID_SOCKET;
		return FALSE;
	}
	hs_reply_escaped[escaped_len++] = '\0';

	int sent = send(client_socket, (char*)hs_reply_escaped, escaped_len, 0);
	if (sent != escaped_len) {
		LogMessage(L"[ERROR]: Failed to send handshake. Length mismatch between sent data and escaped.");
		closesocket(client_socket);
		client_socket = INVALID_SOCKET;
		return FALSE;
	}

	if (hHostInfoDlg) {
		PostMessageW(hHostInfoDlg, WM_CLOSE, 0, 0);
		hHostInfoDlg = NULL;
	}

	ShowMainWindow(hInstance, nCmdShow);

	wchar_t join_msg[128];
	swprintf(join_msg, sizeof(join_msg) / sizeof(wchar_t), L"[CONNECT]: %ls connected from %ls.", remote_name, remote_ip);
	AddMessage(join_msg);
	LogMessage(join_msg);

	return TRUE;
}

static BOOL StartClient(HINSTANCE hInstance, int nCmdShow) {
	client_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (client_socket == INVALID_SOCKET) {
		ShowError(L"Failed to create socket", WSAGetLastError());
		return FALSE;
	}

	struct timeval timeout;
	timeout.tv_sec = NET_TIMEOUT_SEC;
	timeout.tv_usec = NET_TIMEOUT_USEC;
	setsockopt(client_socket, SOL_SOCKET, SO_SNDTIMEO, (char*)&timeout, sizeof(timeout));

	int active_port = xor_enabled ? PORT_XOR : PORT_PLAIN;
	struct sockaddr_in server_addr = {0};
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(active_port);

	char remote_ip_utf8[16];
	WideCharToMultiByte(CP_UTF8, 0, remote_ip, -1, remote_ip_utf8, sizeof(remote_ip_utf8), NULL, NULL);
	server_addr.sin_addr.s_addr = inet_addr(remote_ip_utf8);

	if (connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
		int err = WSAGetLastError();
		switch (err) {
			case WSAETIMEDOUT:
				MessageBoxW(NULL, L"Connection timed out.", L"QuickChat", MB_OK | MB_ICONERROR);
				break;
			case WSAECONNREFUSED:
				MessageBoxW(NULL, L"Connection refused.", L"QuickChat", MB_OK | MB_ICONERROR);
				break;
			default:
				ShowError(L"Connection failed", err);
		}
		closesocket(client_socket);
		return FALSE;
	}

	timeout.tv_sec = NET_TIMEOUT_SEC;
	setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

	struct sockaddr_in server_info;
	int len = sizeof(server_info);
	if (getsockname(client_socket, (struct sockaddr*)&server_info, &len) != 0) {
		wcscpy(local_ip, L"<Unknown>");
	} else {
		char* ip_str = inet_ntoa(server_info.sin_addr);
		if (ip_str) {
			MultiByteToWideChar(CP_UTF8, 0, ip_str, -1, local_ip, sizeof(local_ip) / sizeof(wchar_t));
		} else {
			wcscpy(local_ip, L"<Unknown>");
		}
	}

	char hs[HANDSHAKE_LENGTH];
	strcpy(hs, QC_LABEL);

	int pos = strlen(QC_LABEL);
	WideCharToMultiByte(CP_UTF8, 0, computer_name, -1, hs + pos, sizeof(hs) - pos, NULL, NULL);

	int hs_len = strlen(hs);
	XorObf((unsigned char*)hs, hs_len);
	
	unsigned char hs_escaped[HANDSHAKE_LENGTH * 2];
	int escaped_len = ByteEscape((unsigned char*)hs, hs_len, hs_escaped, sizeof(hs_escaped) - 1);
	if (escaped_len < 0) {
		closesocket(client_socket);
		return FALSE;
	}
	hs_escaped[escaped_len++] = 0x00;

	int sent = send(client_socket, (char*)hs_escaped, escaped_len, 0);
	if (sent != escaped_len) {
		ShowError(L"Failed to send handshake", WSAGetLastError());
		closesocket(client_socket);
		client_socket = INVALID_SOCKET;
		return FALSE;
	}

	char hs_reply_wire[HANDSHAKE_LENGTH * 2];
	unsigned char hs_reply[HANDSHAKE_LENGTH];

	int recv_len = recv(client_socket, hs_reply_wire, sizeof(hs_reply_wire), 0);
	if (recv_len <= 0) {
		ShowError(L"Failed to receive peer handshake", WSAGetLastError());
		closesocket(client_socket);
		return FALSE;
	}

	int i;
	for (i = 0; i < recv_len && hs_reply_wire[i] != 0x00; i++);

	if (i == recv_len) {
		ShowError(L"Failed to receive peer handshake", WSAGetLastError());
		closesocket(client_socket);
		return FALSE;
	}

	int decoded_len = ByteUnescape((unsigned char*)hs_reply_wire, i, (unsigned char*)hs_reply, sizeof(hs_reply) - 1);
	if (decoded_len < 0) {
		MessageBoxW(NULL, L"Invalid handshake encoding.", L"QuickChat", MB_OK | MB_ICONERROR);
		closesocket(client_socket);
		return FALSE;
	}

	XorObf((unsigned char*)hs_reply, decoded_len);
	hs_reply[decoded_len] = '\0';

	if (strncmp((const char*)hs_reply, QC_LABEL, strlen(QC_LABEL)) != 0) {
		MessageBoxW(NULL, L"Invalid handshake from remote host.", L"QuickChat", MB_OK | MB_ICONERROR);
		closesocket(client_socket);
		return FALSE;
	}

	const char* name_ptr = (char*)hs_reply + strlen(QC_LABEL);
	int name_len = MultiByteToWideChar(CP_UTF8, 0, name_ptr, -1, remote_name, sizeof(remote_name) / sizeof(wchar_t));
	if (name_len <= 0 || remote_name[0] == L'\0') wcscpy(remote_name, L"<Unknown>");

	ShowMainWindow(hInstance, nCmdShow);

	wchar_t join_msg[128];
	swprintf(join_msg, sizeof(join_msg) / sizeof(wchar_t), L"[CONNECT]: Connected to %ls at %ls.", remote_name, remote_ip);
	AddMessage(join_msg);

	return TRUE;
}

// ======= 7. Message processing =======
static unsigned int __stdcall ReceiveMessages(void*) {
	char buffer[BUFFER_SIZE];
	char message_buffer[BUFFER_SIZE];

	int message_len = 0;
	int overflow = 0;

	while (InterlockedCompareExchange(&is_running, 1, 1) != 0) {
		int bytes = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);

		if (bytes == SOCKET_ERROR) {
			int err_code = WSAGetLastError();
			if (err_code == WSAETIMEDOUT) continue;

			wchar_t connlost_err[128];
			swprintf(connlost_err, sizeof(connlost_err) / sizeof(wchar_t), L"[ERROR]: Connection with remote computer lost. Error: %d.", err_code);
			UIAddMessage(connlost_err);
			if (is_server) LogMessage(connlost_err);

			UIDisableControls();
			InterlockedExchange(&is_running, 0);
			break;
		}

		if (bytes == 0) {
			wchar_t close_msg[128] = L"[DISCONNECT]: Remote computer has closed the connection.";
			UIAddMessage(close_msg);
			if (is_server) LogMessage(close_msg);

			UIDisableControls();
			InterlockedExchange(&is_running, 0);
			break;
		}

		for (int i = 0; i < bytes; i++) {
			if (buffer[i] == '\0') {
				if (!overflow && message_len > 0) {
					ProcessIncomingMessage(message_buffer, message_len);
				}

				message_len = 0;
				overflow = 0;
			} else if (!overflow) {
				if (message_len < BUFFER_SIZE - 1) {
					message_buffer[message_len++] = buffer[i];
				} else {
					message_len = 0;
					overflow = 1;

					wchar_t error_msg[128] = L"[ERROR]: Incoming message is too large.";
					UIAddMessage(error_msg);
					if (is_server) LogMessage(error_msg);
				}
			}
		}
	}

	return 0;
}

void SendPing(void) {
	if (!is_running || client_socket == INVALID_SOCKET) {
		UIAddMessage(L"[ERROR]: Remote computer is not connected.");
		return;
	}

	char ping_msg[] = QC_PING;
	int len = sizeof(ping_msg) - 1;

	XorObf((unsigned char*)ping_msg, len);

	unsigned char ping_escaped[sizeof(ping_msg) * 2];
	int escaped_len = ByteEscape((unsigned char*)ping_msg, len, ping_escaped, sizeof(ping_escaped) - 1);
	if (escaped_len < 0) {
		UIAddMessage(L"[ERROR]: Failed to encode PING packet.");
		return;
	}
	ping_escaped[escaped_len++] = '\0';

	if (send(client_socket, (char*)ping_escaped, escaped_len, 0) != escaped_len) {
		UIAddMessage(L"[ERROR]: Failed to send PING packet.");
	}
}

static void ProcessIncomingMessage(char* buffer, int bytes) {
	unsigned char decoded[BUFFER_SIZE];
	int decoded_len = ByteUnescape((unsigned char*)buffer, bytes, decoded, sizeof(decoded) - 1);

	if (decoded_len < 0) {
		UIAddMessage(L"[ERROR]: Invalid incoming packet.");
		return;
	}

	XorObf(decoded, decoded_len);
	decoded[decoded_len] = '\0';
	memcpy(buffer, decoded, decoded_len + 1);

	if (strcmp(buffer, QC_PING) == 0) {
		char pong_msg[] = QC_PONG;
		int len = sizeof(pong_msg) - 1;

		XorObf((unsigned char*)pong_msg, len);

		unsigned char escaped[sizeof(pong_msg) * 2];
		int escaped_len = ByteEscape((unsigned char*)pong_msg, len, escaped, sizeof(escaped) - 1);
		if (escaped_len < 0) {
			UIAddMessage(L"[ERROR]: Failed to encode PONG.");
			return;
		}
		escaped[escaped_len++] = '\0';

		if (send(client_socket, (const char*)escaped, escaped_len, 0) != escaped_len) {
			UIAddMessage(L"[ERROR]: Failed to send PING response.");
		}

		return;
	}

	if (strcmp(buffer, QC_PONG) == 0) {
  		UIAddMessage(L"[INFO]: Remote computer responded successfully.");
   		return;
	}

	UIFlash();

	if (memcmp(buffer, "[DISCONNECT]", 12) == 0 && decoded_len >= 12) {
		UIDisableControls();
		PlayNotifySound(SOUND_LEAVE);
	} else {
		PlayNotifySound(SOUND_MSG);
	}

	wchar_t wide_buffer[BUFFER_SIZE];
	if (MultiByteToWideChar(CP_UTF8, 0, buffer, -1, wide_buffer, BUFFER_SIZE) <= 0) return;

	UIAddMessage(wide_buffer);
	if (is_server) LogMessage(wide_buffer);
}