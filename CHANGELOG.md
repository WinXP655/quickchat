## Public Releases

**QuickChat (Current, 28 December 2026)**:\
COMPATIBILITY WARNING: Previous QuickChat versions are incompatible with this release when connecting to its host.\
Both peers must use the same protocol version to establish a connection.
- Removed unneeded IsValidTargetIP function.
- Fixed overflow in remote_name inside StartClient.
- Added UTF-8 conversion in CrashHandler.
- Added checking for write result when saving settings.
- Added Esc shortcut to clear message input.
- Made settings file global (last IP, XOR, logging, window size, window pos) instead UI-only.
- Added keyboard shortcuts to readme.
- Optimized memory allocation when handling drag-and-drop.
- Added check of WriteFile when writing crash log.
- Improved connection dialog structure and command handling.
- Reduced the maximum handshake length from 160 to 128 chars.
- Restored ping protocol command.
- Separated codebase to modules.
- Added debug module.
- Reworked and cleaned up README and DOCS for consistency, readability and better structure.
- Separated Leave Chat and Exit QuickChat.
- Added packet framing.
- Added check for partial write in LogMessage.
- Added dynamic length calculation for protocol errors.
- Changed XOR key.

Build script updates:
- Unified error handling.
- Separated full clean and build clean.
- Added confirmation before compiling with artifacts present.
- Hash calculation and pack is skipped for Debug build.
- Cleaned up gitignore.
- Removed the /nocleankey argument; key.h is now preserved during cleanup.
- Package files now created in separate directory "_package".

**QuickChat (5 December 2026)**:
- Fixed metrics in CreateAppControls to fit new window size and metrics.
- Fixed Shift+Enter was falsely suppresed, not allowing to insert new line.
- Fixed not exiting on error in keygen_fixed.
- Added backupping old key in keygen.
- Changed XOR key.

Build script updates:
- Removed unused error handling code.
- Added check for unknown args.

**QuickChat (30 November 2026)**:
- Improved crash handler safety.
- Replaced random with secrets in key generator.
- Restored SecureZeroMemory in XorObf.
- Replaced PowerShell with CertUtil for calculating hash.

**QuickChat (26 November 2026)**:
- Updated readme.
- Replaced removing with renaming when building with /pack.

**QuickChat (22 November 2026)**:
- Added automatic saving and clearing chat history after 30000 symbols.
- Fixed race condition in GetDefaultIP.
- Changed SaveChatToFile timestamp from seconds to milliseconds precision to prevent overwriting old chats.

Build script updates:
- Removed dublicate resources compilation.
- Removed redunant cleanup of runtime artifacts.

**QuickChat (15 November 2026)**:
- Added internals documentation.
- Reduced buffer sizes. MinGW is counting in characters, not bytes, so buffers was oversized.
- Replaced WSAAddressToStringW with inet_ntoa.
- Replaced SecureZeroMemory with memset with no compiler optimization.
- Added MessageBox fallback in LogMessage when no UI present at moment.

**QuickChat (11 November 2026)**:
- Fixed build script not setting subsystem version to 6.0 (Vista).
- Removed commented out double check for is_running.

**QuickChat (6 November 2026)**:
- Removed static style from TrimIncompleteUTF8.
- Added WaitForSingleObject for receive thread in CleanupAndExit. Fix was ported from MicroChat.
- Removed unneeded is_running double check in ReceiveMessages.
- Restored IDC_IP macro.

**QuickChat (1 November 2026)**:
- Added check for exception info in CrashHandler.
- Replaced Windows 2000 requirement to Windows Vista in readme file.
- Added check for UTF-8 conversion in LogMessage.
- Fixed playing default beep while using Ctrl+A.

Build script updates:
- Removed unused Debug flag from build script.
- Added warning when /pack used with /minbuild.

**QuickChat (24 October 2026)**:
- Changed strings a bit.
- Removed legacy MinBuild connection dialog.
- Replaced magic numbers with defines.
- Added converting to UTF-8 to crash handler.
- Removed unnecessary malloc in InitializeLog.
- Enlarged logging buffer.
- Removed separate socket for UDP hack.
- Replaced memset in XOR obfuscation with SecureZeroMemory.
- Removed redundant buffer copies and memcpy in SendLeaveMessage and SendCurrentMessage.
- Removed redunant WSACleanup calls in StartServer.
- Replaced snprintf with strcpy for protocol label to avoid unnecessary format parsing.
- Extracted UTF-8 truncation into separate TrimIncompleteUTF8.
- Replaced hardcoded window size with DEFAULT_WIN_WIDTH and DEFAULT_WIN_HEIGHT macros.
- Restricted WM_COMMAND to handle only menu IDs to prevent false triggers.
- Fixed CheckMenuItem calls to use the correct submenu handles.
- Simplified leave confirmation logic in HandleMenuCommand.
- Fixed EditProc to properly ignore Enter in the read-only message display.
- Simplified WM_CHAR handling in EditProc.
- Refactored ModeSelectProc command handling to use switch and explicit BN_CLICKED checks.
- Extracted IP validation from ConnectDialogProc into a separate ValidateAndSetIP.
- Fixed hHostInfoDlg not being reset to NULL when the dialog is closed.
- Replaced swprintf for errors with ShowError in SaveChatToFile.
- Simplified condition checks in ProcessDroppedFile.
- Replaced long list of compare with static array in IsValidTextExtension.
- Removed rarely used extensions from supported for drop: css, htm, html, toml, cfg, conf.
- Added spacing for readability in ReadTextFileContent.

Build script updates:
- Added showing hash for executable when no /pack key specified.
- Resources file (version info, manifest, icon) now compiled as Unicode.
- Renamed MinBuild to quickchat_minbuild.exe to prevent overwriting.
- /rekey flag now compatible with MinBuild.
- Added section markers.

**QuickChat (22 October 2026)**:
- Removed unused main_window_ready flag.
- Replaced MessageBox call with AddMessage in SaveChatToFile, ResetSettings.
- Changed "Out of memory" error texts.
- Replaced direct compare of is_running with InterlockedCompareExchange.
- Fixed UTF-8 to ANSI fallback.
- Added checking for name length for title bar display.
- Replaced MessageBox call in LogMessage with AddMessage.
- Added closing host IP thread handle.
- Replaced 127.0.0.1 with \<No LAN route\> when UDP method failed.
- Added \<Unknown\> name replacement when failed to decode remote name.

Build script updates:
- Separated build and runtime artifacts.
- Unified MinBuild and Release style.
- Shortened build script.
- Added showing build type.

**QuickChat (17 October 2026)**:
- Removed unused GetTickCount64 (was breaking XP/2000 IAT compatibility).
- Added ResetSettings resetting confirmation toggle.
- Rearranged functions by domain.
- Replaced ExitProcess on malloc failure with returning NULL/FALSE.
- Added ANSI fallback when a dropped file can't be read as UTF-8.
- Replaced direct is_running access with InterlockedExchange / InterlockedCompareExchange.
- Added WaitForSingleObject for recv thread (non-blocking for UI).
  Note: reverted to just CloseHandle - still causes deadlock.
- Moved CleanupGdiResources to CleanupAndExit instead of WM_CLOSE.
- Added check for trailing characters after IP address in connection dialog.
- Added check of GetDefaultIP result.
- Enlarged SendLeaveMessage buffer to 2048 bytes.
- Removed main_window_ready from StartClient and StartServer.
- Removed drain-cycle from SendCurrentMessage.
- Added more WideCharToMultiByte and malloc checks.
- Fixed UTF-8 truncation on multibyte boundaries.
- Moved closesocket after WaitForSingleObject (thread-safe socket close).
- Replaced direct network-to-UI calls with window message proxy.
- Replaced "msg length > buffer" with "msg length >= buffer".
- Fixed double CleanupAndExit call.
- Removed unused stdbool.h header.
- Removed 3-attempt error counter in LogMessage.
- Removed unused hWnd parameter from SendCurrentMessage and HandleSendCommand.
- Removed unused _endthread and arg from ReceiveMessages.
- Marked proxy functions as static (internal to quickchat.c).
- Cleaned up unused prototypes.
- Disabled strict aliasing.
- Replaced log write error with MessageBox.

Build script updates:
1. Added check of /clean before running /nocleankey.
2. Added centralized list of build artifacts, compiler, libs, parameters, etc.
3. Added delayed expansion of variables.
4. Added loading PowerShell without profile.

**QuickChat (11 October 2026)**:
- Changed Send button text size to 9pt.
- Separated sendling leave message to separate function.
- Added arrow cursor over disabled controls.

**QuickChat (9 October 2026)**:
- Removed return call in AddMessage, which prevented displaying truncated message.
- Removed unused logging for failure of adding message to history.
- Added showing exact characters count to too long message log entry.
- Fixed characters count in empty handshake and too large packet errors.

**QuickChat (3 October 2026)**:
- Fixed oldEditProc in EditProc().
- Added missing return; to HandleMenuCommand() -> IDM_LEAVE.
- Added cleaning oldDisplayProc.
- Added loop exit in accept error loop.
- Added a 100ms timeout before trying accept again in StartServer().
- Added proper closing of hReceiveThread.
- Fixed wcscpy in StartClient() without size check.
- Fixed client-side peer_ip contained IP:port.
- Fixed CloseLog to check for chat_log handle.
- Removed recursive call in AddMessage().
- Fixed security of ReadIniValue().
- Fixed overshadowing/leaking of receive thread handle.
- Added _WIN32_WINNT define to start of file.
- Added check of disable flag of DisableChatControls() to SendMessageW().
- Added truncating long message instead preventing showing.
- Added checking getsockname() result in StartClient().
- Added resizing controls in ResizeMainWindow() on high DPI.
- Added showing local name and IP address in computer info dialog.
- Added explicit whcar.h header for wide functions.
- Removed dublicating prototype of Disconnect().
- Replaced strncmp in ProcessIncomingMessage() to memcmp.

**QuickChat (29 September 2026)**:
- Fixed client connection dialog a bit.
- Added handling Tab key as changing control.
- Added blocking WM_CHAR (insert character) for Tab and Enter in message edit.
- Added closing host information dialog automatically after connect.
- Minor changes to icon.

**QuickChat (21 September 2026)**:\
WARNING: Windows 2000/XP is no longer supported by newer versions.
Minimal version is Windows Vista.

- Removed unused code.
- Replaced FILE* with HANDLE for chat log handle.
- Added and updated QC (plaintext) error messages:\
  QCERR: No data\
  QCERR: Packet is too large\
  QCERR: Invalid handshake
- Removed QC protocol warning.
- Removed unneeded comments.
- Enhanced handshake memory safety - size check, replaced invalid handshake message with generic.
- Remove protocol from title.
- Fixed 0xC0000005 on host exit.
- Fixed logging and writing settings.
- Moved log initialization to separate function.
- Moved settings file parser to separate function.
- Replaced C functions with WinAPI functions.
- Replaced core dialogs with modern: Initial/Mode, About, Computer Info, Host IP Dialog. 
- Replaced QCS with XOR.
- Optimized build script.
- Changed minimal version to Windows Vista (6.0).
- Removed host IP check for 0.0.0.0, 127.0.0.1.
- Removed WinSock, file system error codes, Quirks, High DPI from readme.txt.
- Added DPI awareness to manifest.
- Unified all fonts to Tahoma.
- Added leave chat confimation toggle (now it can be disabled).
- Replaced full disable of message edit to setting read-only.
- Removed Clear Chat hotkey and added confirmation (better safety).
- Replaced all malloc with ExitProcess(1).
- Moved to separate function and optimized font creation.
- Moved controls creation to separate function.
- Moved window resizing to separate function.
- Moved Send command and menu commands handler to separate function.
- Removed error messages from GetDefaultIP.
- Changed XOR key.

**QuickChat (5 September 2026)**:
- Removed Close Connection.
- Removed ping.
- Changed order of initial initialization: Exception Filter, Local Computer Name, Settings, Visual Styles.
- Removed commented out code for UTF-8 BOM marker in saved chat file.
- Removed comments from Reset Settings function (they are redunant in this case).
- Made QC (plain text) protocol error message more generic "QCERR: Malformed packet" instead "QCERR: Invalid handshake".
- Moved logging leave message before send in disconnect function.
- Added optimization flags: -Os -ffunction-sections -fdata-sections.
- Moved chat log filename to #define (static data).
- Removed more unneeded comments.
- Enlarge dbuffer size for loading settings from 128 bytes (64 chars) to 512 bytes (256 chars) for 1 line.
- Renamed crash.txt to crashlog.txt for single style with chatlog.txt.
- Replaced _wfopen with CreateFileW.
- Added check for 0.0.0.0 and 127.0.0.1.

**QuickChat (27 August 2026)**:
- Grouped helper functions into categories.
- Moved large functions from WndMain to separate categories.
- Added error response to QC (plain text) protocol.
- Added "Reset Settings" option.
- Made some code a bit ungrouped (structure "timeout").
- Added custom exception handler.
- Renamed some variables to readable names (mostly settings related).
- Removed not needed comments.
- Shortened some extra comments.
- Added "void" arg to functions which do not accept args.
- Removed unused IsWindow call from AddMessage.
- Added user key generator - keygen_fixed.py.
- Fixed Always on Top setting entry was ignored when loading settings.
- Grouped function prototypes into categories.
- Relaced some fixed values with "sizeof(buffer) / sizeof(wchar_t)".\
This may be last update. Project may be frozen in future.

**QuickChat (18 August 2026)**:
- Added key combinations using different method.\
  Ctrl+Shift+Delete - Close Connection\
  Ctrl+L - Clear Chat\
  (works only in message edit. Win32, thanks for making global shortcuts absolute hell to override)
- Changed error messages text a bit. (primarily ReadTextFileContent)
- Added error code in ReadTextFileContent if failed to read or open file.
- Made settings entries more consistent in style.
- Added confirmation of text replace.
- Moved file processing to separate functions instead WndProc.
- Added special case for sharing violation in ReadTextFileContent.
- Added "log not opened" and "write fail" handling to logging.
- Fixed build script when displaying text in braces by using escape character.\
  ^(Text^)

**QuickChat (14 August 2026)**:
- New sounds.
  Created using Audacity and 2-3 tones.
- Slightly updated icon.
- Added drag-and-drop text files to message edit.
  It extracts file contents and write contents to edit field.\
  Limitations:
  1. 4096 characters
  2. Only .txt, .log, .md, .c, .cpp, .h, .hpp, .py, .js, .sh, .bat, .cmd, .ps1,
          .json, .xml, .yaml, .yml, .toml, .ini, .cfg, .conf, .css, .html, .htm
  3. Files locked by other apps cannot be opened.
- Added disabling controls when connection lost happens.
- Added saving chat history to file.
- Fixed detecting previous build files in build system.
- Renamed left.wav to leave.wav.
- Added disabling drag-and-drop after disconnect.
- Removed unused "[DISCONNECTED]" string.
- Added logging host IP when logging enabled.
- Added showing error code in log open fail.\
  Now it does not break Common Controls v6.
- Minimum Windows subsystem changed from 4.0 (9x/NT4) to 5.0 (2000).
- Added saving settings to quickchat.ini.
- Rename variables.
- Added readme to package.
- Updated XOR key.

**QuickChat (7 August 2026)**:
- Removed playing leave sound on side, which click Leave Chat.\
  Now leave sound plays only on remote side.
- Added DPI-aware fonts.
- More detailed comments.
- Fix typos.
- Added IP syntax check.
- Added moving text cursor to the end of message before sending.
- "Could not load connection dialog" now triggered when DialogBoxParamW have any negative value (-1, -2 and etc).
- Make some parts of code more readable.
- Fixed "Connection lost" showing buffer address instead error code.
- Replace sounds with custom.

**QuickChat (26 July 2026)**:
- Added /clean, /minbuild, /help to build system.
- Removed unused versioninfo.txt.
- Added separate connection dialog for minbuild type.
- Added compile date to About dialog.
- Added .gitignore.\
(mostly build system update, with some small UI update)

**QuickChat (16 July 2026)**:
- QuickChat became open-source.
- XOR is generated seprately.
- Better build system.
- Added 7z.exe to build package.

**QuickChat (12 July 2026)**:\
Windows 9x (98, ME) support is discontinued since this version. Minimal version is Windows 2000.

- First public release.
- Final code refactor.
- Renamed variables to a single style.
- Removed Windows 9x compatibility code.
- Simplified XOR - single array instead 4, wiping using memset.
- Replaced all ANSI functions with Unicode. - done
- Removed legacy gethostbyname fallback.
- isRunning now bool instead int.
- Removed dublicating code.
- Removed unused arg hWndGlobal.
- Renamed chatlog.log to chatlog.txt.
- Buffer is 8192 characters because of Unicode.

## Internal History (Pre-Public)
These versions were never publicly released. They are listed here for historical context only.\
No binaries or source code are available for these versions.

**QuickChat (30 June 2026)**:
- General code readability and structure refactor (naming, function order, warning icons).
- Error handling: added length checks for send/display, active connection check before close.
- Merged sound functions into PlayNotifySound(sound_type).
- Fixed: Computer Info IP (role-based), menu toggle states, message logging order.
- Cleaned globals: removed dead g_hInstance, explicit NULL init for UI handles.
- Threading: replaced _beginthread with _beginthreadex; ReceiveMessages now __stdcall, proper thread termination in CleanupAndExit.
- Updated XOR key and buffer limit now uses BUFFER_SIZE - 1.\
Note: This is last version for Windows 9x

**QuickChat (27 June 2026)**:
- Removed log write error code (breaks Common Controls v6).

**QuickChat (25 June 2026)**:
- Reverted to 17 June 2026 code base.
- Added check for non-reachable IP addresses.
- Restored error code displaying when failed to start logging.
- Added WM_SETFOCUS to set focus on Message Edit regardless of previously selected control.

**QuickChat (22 June 2026)**:
- Added error code displaying when failed to start logging.
- Added new key combinations: Ctrl+W - Terminate Connection, Ctrl+L - Clear Chat.
- Tab key now switch control instead adds Tab as character.
- Added key combinations to menu items text.
- Changed ReceiveMessages thread to __stdcall.
- Common Controls v6 broken again (I hate this thing).

**QuickChat (17 June 2026)**:
- Fixed Common Controls v6 specifically for Windows XP (added comctl32.dll dependency, used InitCommonControlsEx).
- Fixed Windows 9x compatibility (dummy thread ID, platform ID check).
- Small client dialog refactor.
- Made Send button font smaller.

**QuickChat (15 June 2026)**:
- Replaced explicit A (GetComputerNameA, MessageBoxA) variations to generic (GetComputerName, MessageBox).
- Removed unused pragma comments (compiler ignores them because of -Wunknown-pragmas).
- Replaced some %d with %ld.
- Cast unused parameters into void (lpCmdLine, hWnd in some cases, lpParam, hPrevInstance).
- Replaced some %lu with %u.
- Version Info metadata converted from UTF-8 to ANSI.
- Removed unused "void* arg" from ReceiveMessages.
- Removed unused "HWND hWnd" from CleanupAndExit.

**QuickChat (29 May 2026)**:
- Removed text output for Sound, Window Flashing, Always On Top, Ping (except response).
- Remove WSAEWOULDBLOCK and WSAESHUTDOWN from errors list.
- Remove "Remote computer not connected" logging from Ping Remote.

**QuickChat (25 May 2026)**:
- Fixed typo MicroChat -> QuickChat in receive thread error handling.

**QuickChat (14 May 2026)**:
- Removed unused global flag.
- Added special error text for port in use error.
- Removed unused condition "if (!g_manual_disconnect) ...".

**QuickChat (2 May 2026)**:
- Removed that annoying dot in end of error texts.
- Added showing user message before send.

**QuickChat (27 April 2026)**:
- Changed getsockname after connect comment.

**QuickChat (21 April 2026)**:
- Turned InitializeNetwork from void to bool.
- Added error handling message boxes in GetDefaultIP.
- Added error handling when main window failed to create.
- Added error handling when subclass failed.
- ExitProcess replaced with returning false.
- Added error handling when message receive thread failed to start.
- Added error handling when InitializeNetwork returned false.

**QuickChat (24 March 2026 19:44)**:
- Added skipping leave confirmation when no active connection.
- Added send error code to readable text.

**QuickChat (24 March 2026 18:03)**:
- Restored getsockname after connect (known problem of Weak Host Model on pre-Vista systems).
- Remove unused "if (g_xor_enabled) ..." from ReceiveMessages.

**QuickChat (24 March 2026 15:32)**:
- Removed old 49152 port mentioning.
- Removed width and height from globals (unused).
- Removed unused hStatusBar.
- Removed unused margin value from resizing logic.
- Removed dead code.
- Removed getsockname after connect.
- Added 5 second timeout on client side.

**QuickChat (18 February 2026)**:
- Added handler when failed to load a connection dialog.
- General compacting code (compressing several lines of same function into single without losing readability where possible).
- Receive thread now shows exact error instead generic connection lose.
- Added logging server bind.

**QuickChat (8 February 2026)**:
- Added custom handler for Ctrl+A.
- Updated "copyright" from 2025 to 2026.
- Now Send also set focus back to message edit.
- Ping changed to QCPING/QCPONG.
- P2PMSGR easter egg removed.
- Server now logs all pings.

**QuickChat (7 February 2026)**:
- Added custom ping command to QC/QCS protocol: PING/PONG.
- Added cleanup after exit to prevent GDI leak.
- Title bar now have icon.

**QuickChat (31 January 2026)**:
- Source code have funny comment:
```
// Rust devs, if you are reading this,
// try not to have a panic attack rewriting this :D
```

- Always On Top, Sound and Window Flashing changed to menu checkboxes.
- Removed all comments and code cleanup.

**QuickChat (30 January 2026 13:26)**:
- Clear Chat is back.
- Added Always-On-Top.
- Menu items are ungrouped to 4 menus - Connection, View, Options, Help.
- Removed "You're not connected to server" in Computer Info (it's now indicated in a field "Connected: Yes/No").

**QuickChat (30 January 2026 12:42)**:
- Added Computer Info.

**QuickChat (29 January 2026)**:
- Added pragma comments for ws2_32, winmm and gdi32.
- Added window flash toggle.
- Added P2P Messenger related easter egg when computer name is set to P2PMSGR.
- Window flashing is back.
- Changed QC (plaintext) warning text.
- Mixed XOR arrays order.

**QuickChat (23 January 2026)**:
- Added sound toggle.
- Added separator between sound toggle, leave chat and about.

**QuickChat (21 January 2026)**:
- QC and QCS got its protocol marker - QC:PCNAME\0.
- XOR encryption became a bit more complex: 4 arrays x 8 bytes.
- Timeout increased from 1 second to 5 seconds.
- Blacklist replaced with whitelist.

**QuickChat (20 January 2026)**:
- sprintf replaced with snprintf.
- strcpy replaced with strncpy.
- Added check for recv length.
- Messages longer than 4095 no longer displayed.
- Dynamic buffer for computer name replaced with static 256 bytes buffer.
- Almost all buffers became 256 bytes.
- Mostly security update.

**QuickChat (19 January 2026)**:
- Added prototype of status bar.
- Limited message edit to 4095 characters to fit buffer size.
- Leave Session renamed to Leave Chat.
- Make code style more unified.
- Removed sending newline separately.

**QuickChat (7 January 2026)**:
- Moved protocol ports. QCS: 65501, QC: 65502.
- Server IP dialog now DWORD WINAPI instead VOID.
- Removed Restart Session support for CleanupAndExit.
- Dublicating code of graceful leave moved to separate function.
- Terminate Connection renamed to Close Connection.
- Added a large black list for filters (SMTP, Telnet, SSH and etc).
- Fixed logging back to milliseconds.

**QuickChat (6 January 2026 22:43)**:
- Now XOR encrypted and Plain text are in separate ports. QCS (QuickChat Secure): 49152, QC (QuickChat): 49153.
- Now QC/QCS protocol shown in title bar.
- Added logging IP and port bind.

## QuickChat Legacy Family
**QuickChat (6 January 2026 21:10)**:
- XOR crypt became optional (enabled by default).
- Connect confirmation replaced with QC/QCS protocol select (ports wasn't separated at this moment).
- Added protocol info to server IP dialog.

**QuickChat (6 January 2026 16:27)**:
- Accidentally reverted back to seconds precision.
- Removed buffering (broke XOR).

**QuickChat (29 December 2026 13:40)**:
- Logging now happens with milliseconds precision.

**QuickChat (29 December 2025 12:31)**:
- Added message buffering.

**QuickChat (26 December 2025)**:
- Added confirmation message box before client connection.
- End Session renamed to Leave Session.
- Added XOR key wiping.
- Added filtering for "PUT /" and ClientHello.

**QuickChat (17 December 2025)**:
- Added Terminate Connection option. Available only for server (send TCP disconnect without leave message).
- Logging became optional and disabled by default.
- Added chat controls disable function.

**QuickChat (16 December 2025)**:
- Message buffer extended to 4096 chars.
- XOR key moved to code stack.
- Added leave message encryption.
- Added ExitProcess when network error occurs (bind, listen, connect error and etc).
- "Connection with server or client" replaced with neutral "Connection with remote computer lost".

**QuickChat (18 November 2025)**:
- Added XOR crypt with 16 byte key (quite funny was that key was put into global storage).
- XOR is mandatory.
- XOR was added only for incoming and outcomong connections, but leave message turned into garbage (forgot to add XOR to leave message, fixed later).

**QuickChat (8 November 2025 12:42)**:
- Removed Save Chat and Clear Chat leftover.
- Combined some multiline functions into a single line.

**QuickChat (3 November 2025 15:27)**:
- WinChat renamed to QuickChat (permanent name).
- Added window resizing.
- Send Message now again Enter.

**WinChat (3 November 2025 15:09)**:
- Removed single instance mutex leftover.
- system.wav reference completely removed.
- Restored Tahoma and Lucida Console fonts.
- Made main window slightly smaller by height.
- Removed SYSTEM user. Now system messages sent with tags depending on contents.

**WinChat (3 November 14:29)**:
- Changed port to 49152.
- Removed users list and related functionality.
- Removed single instance mutex.
- Removed Restart Session.
- Removed remaining comments.
- GetDefaultIP simplified:\
  getsockname + inet_ntoa replaced with just getsockname.
- Grouped all menu items into a single dropdown menu "Menu".
- Menu reduced to just End Session and About.
- Removed private IP validation.
- Compacted interface layout.
- Removed Save Chat.
- Changed Send Message to Shift+Enter.
- Renamed WinP2P System back to SYSTEM.
- ShowErrorMessage completely deleted, its code integrated directly.
- Added discarding empty connections.
- Removed window flashing.
BUG: Common Controls v6 manifest crashes any future versions. Affected: only Windows XP.

**WinP2P (15 September 2025)**:
- Removed unused pragma comments for ws2_32 and winmm.
- Removed unused "char msg[256]".
- Removed 0x00-0x1F range filtering.

Extra info
1. Recovered from archives.
2. Uses Windows 7 sounds
3. Uses Chat2 name in connection dialog title.
4. No app icon (do not exists in saved assets).

**WinP2P (9 September 2025)**:
- Removed unused pragma comments for user32 and advapi32.
- Title now shows remote computer name instead local computer.
- Removed leftover commented code for custom colors.

**WinP2P (3 September 2025)**:
- Added single instance mutex.
- Removed annoying message boxes before client and server start.
- Renamed SYSTEM to WinP2P System.
- Added error handler when send failed.
- Fixed HTTP filter characters count.
- Removed error.wav leftovers.
- Added send error handling.
- Added window synchronization to allow window be fully initialized.
- Added logging error when failed to add message to history.

**WinP2P (14 August 2025 18:52)**:
- Rewritten GetDefaultIP to XP-compatible code (originally was Vista and higher).
- Added error handling in GetDefaultIP.
- Replaced inet_ntop with inet_ntoa for pre-Vista compatibility in GetDefaultIP
- GetDefaultIP now runs WSACleanup before returning false.
- Added message boxes before starting server and client (quite annoying).
- GetDefaultIP is now actually used.
- Moved GUI call from WinMain to InitializeNetwork.
- Added better message trim method - removing tabs, caret, newline, space.
- Replaced SetWindowText with SetWindowTextA.

**WinP2P (14 August 2025 17:50)**:
- Added GetDefaultIP function (UDP socket method, not used yet).

**WinP2P (14 August 2025 16:05)**:
- Removed unused g_connectionAccepted.
- Removed dead code.
- Removed tray notification support (buggy).
- Removed Edit menu leftovers.
- Removed window synchronization code in server IP dialog.
- Removed APIPA (169.254.x.x) support.
- Removed unsafe method for ending dialog (dialog will stay after connection, can be closed manually).

**WinP2P (14 August 2025 14:34)**:
- Added tray notification support prototype.
- Removed forced custom colors.

**WinP2P (13 April 2025)**:
- Added window synchronization.
- Added alternative logic for forced custom colors - color only message history instead every list and edit.
- Removed remaining comments.
- Added ending server IP dialog using unsafe method.

**WinP2P (9 August 2025)**:
- Changed port from 8888 to 50000.
- Removed Edit menu and Help Contents leftovers.
- Removed IDI_APPICON and its reference.
- Added ShowErrorMessage function. First implementation of basic error handling.
- Added IP address check (restricted to only private IP).
- Replaced 127.0.0.1 connection dialog placeholder with 0.0.0.0.
- Added "WinP2P" to some message box titles.
- Added deleting user from users list on leave.
- Fixed inconsistent user and system message styling.
- Switched to WinSock 2.0.
- Added filtering control characters.

**WinP2P (1 July 2025)**:
- Removed duplicating End Session menu item.
- Removed comments.
- Replaced fonts with MS Shell Dlg.
- Removed Help Contents menu (but leftover code still present).
- Removed system.wav and error.wav sounds and their references.
- Added IDI_APPICON (window icon).

**WinP2P (11 June 2025)**:
- Added Edit and Help Contents menu.
- Initial dialog text shortened.
- Removed incoming/outcoming connection warning dialog.
- Removed more comments.
- Added HTTP filtering.
- Removed installer package (exists only as portable).
- Icon reverted to Windows XP style.
- Removed unneeded DestroyWindow call in WM_CLOSE.

Older history here: https://github.com/WinXP655/p2pmsgr
