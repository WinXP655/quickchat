# QuickChat - Minimalistic LAN Messenger

QuickChat is a minimalistic LAN messenger, written in pure C with the Win32 API.
Does not require installation and works on any version starting from Windows Vista up to 11.

Based on MicroChat Framework (https://github.com/WinXP655/microchat).

- Features
1. Portable - just 1 .exe file
2. Unicode Support - any languages, any symbols.
3. QC (QuickChat) protocol with optional XOR.
4. Logging - save chat history and events. Only for host, disabled by default.
5. Tiny Size - just 142 KB.
6. Extracting text from text files by just drag-and-drop.

- Keyboard Shortcuts
Enter - Send message
Shift+Enter - Insert a new line
Ctrl+A - Select all in the input field.
Esc - Clear the message input
Tab - Go to the next control
Shift+Tab - Go to the previous control

- Requirements
OS - Windows Vista and newer.

- How to use

Host:
  1. Run QuickChat.
  2. In the startup dialog, click Host.
  3. Configure options: check XOR Obfuscation and/or Enable Logging if needed.
  4. Share the displayed IP address with peers (must be on the same network).

Client:
  1. Run QuickChat.
  2. In the startup dialog, click Join.
  3. Enter the Host IP address in the connection window and click Connect.
  4. Verify protocol settings (XOR must match the host's configuration).

- Logging
Logging is disabled by default and can be enabled only host side.

It logs:
  1. Session start and end.
  2. User messages with timestamps.
  3. System messages and events.
  4. Where server set port binding.
  5. Who connected (computer name and LAN IP).

For client, there is an option to manually save chat history:
 - Connection
 - Save Chat

Everything stored locally.

- Changelog
Read CHANGELOG.md in the official repository.

---

Enjoy! If you have questions, write me to my Discord - @pcsettings