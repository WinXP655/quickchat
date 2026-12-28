# QuickChat Documentation
This document covers how QuickChat is organized, how its main parts work together and how networking, threading and cleanup are handled.\
*For user-facing features, build instructions, and release history, see README.md.*

## Repository Structure
The project uses flat source layout. Most source files are kept in the project root, while resources and development tools have their own directories.

### 1. Source Code
- `main.c`: Starts the application, initializes logging and handles unhandled exceptions.
- `settings.c`: Loads, saves and resets application settings. Also handles INI file parsing.
- `utilities.c`: Contains shared helper functions and application cleanup.
- `network.c`: Handles sockets, connections, incoming messages and the network protocol.
- `interface.c`: Creates the main window, dialogs, menus and controls. Also handles fonts, sounds and communication between the network and UI threads.
- `file.c`: Handles chat export and files dropped onto the application.
- `quickchat.h`: Shared definitions, global variable declarations and public function prototypes.
- `debug.c / debug.h`: Debugging tools and diagnostic functions.
- `key.h`: Generated XOR key used by network.c.

### 2. Resources
The `resources/` directory contains the Windows resource scripts and files used by the application.

- `*.rc`: Dialog definitions and other Windows resources.
- `quickchat.manifest`: Configures DPI awareness and Common Controls v6.
- `icon.ico`: Application icon.
- `join.wav, leave.wav, newmsg.wav`: Notification sounds. These files are loaded externally and must be placed next to the executable.
- `readme.txt`: A copy of the user-facing readme included in the distribution package.

Resource scripts are compiled with MinGW `windres` and linked into the executable.

### 3. Build and Tooling
- `build.bat`: Handles Release, Debug and MinBuild builds, as well as cleaning and packaging.
- `tools/7z.exe`: Used to create ZIP packages.
- `tools/keygen.py` / `keygen_fixed.py`: Generate the XOR key. The `_fixed` version also supports using a custom key.

---

## Project Structure
The code is split into modules, each responsible for an exact part of the application. This keeps unrelated functionality separate and makes individual parts easier to maintain.

Global variables are defined in the modules that own them and declared as `extern` in `quickchat.h` when other modules need access. Public functions are declared in the shared header, while internal helpers stay private to their source files.

## Threading and Synchronization Model
QuickChat uses two main threads: the UI thread and a separate thread for receiving network data.

### 1. UI Thread / Main
The main thread owns all window handles, including `hWndGlobal`, `hEdit` and other controls. It also runs the Windows message loop through `GetMessageW()` and `DispatchMessageW()`.

All operations involving UI controls must happen on this thread. The receive thread communicates with it through the UI Proxy instead of accessing controls directly.

### 2. Receive Thread / Network
The receive thread is created with `_beginthreadex()` and runs `ReceiveMessages()`. It receives network data using `recv()` and accumulates it in an internal message buffer until a complete packet is received.

The socket has a `SO_RCVTIMEO` timeout of 5 seconds. This limits how long the thread can remain blocked in `recv()` and helps keep shutdown predictable.

The thread periodically checks `is_running` using `InterlockedCompareExchange()` to determine whether it should continue running.

### 3. UI Proxy
When a network event needs to update the interface, the receive thread sends a custom Windows message to the UI thread using `PostMessage()`.

The messages currently used are:
- `WM_APP_ADDMSG`
- `WM_APP_DISABLE`
- `WM_APP_FLASH`

Some messages carry dynamically allocated data. Ownership of that memory passes to the UI thread, which processes the data and frees it after use.

This keeps all UI operations on the thread that owns the windows.

## Network Protocol (QC/QCS)
QuickChat uses TCP for communication. Network data can optionally be obfuscated with XOR.

- Ports: 65501 for XOR and 65502 for plain.
- Encoding: Text data is encoded as UTF-8.
- Packet Format: Each packet ends with a NUL byte (`0x00`), which marks the end of the packet.
- Handshake: After connect, the client sends `QC:<ComputerName>\0` encoded as UTF-8. The host checks the `QC:` prefix and packet size before replying with its own computer name.
- XOR key: The key is included through `key.h`. During use, it is copied to stack memory and wiped with `SecureZeroMemory()` after use.

### 1. Packet Framing and Buffering

TCP sends data as a continuous stream of bytes. It does not keep track of individual messages, so a single packet may arrive in several `recv()` calls, or several packets may arrive together.

QuickChat handles this by adding a NUL byte (`0x00`) to the end of every regular message. The receiving side collects incoming data until it finds this delimiter, then processes the complete message. Any remaining data is kept in the buffer until the next message is ready.

This ensures that regular messages are handled correctly regardless of how TCP splits or combines the data.

**Packet framing is only used for regular messages.** It is not applied to protocol signals such as handshakes, PING, PONG and error responses. These are treated as individual protocol packets and use byte escaping instead of NUL-delimited framing.

### 2. Byte Escaping
Since `0x00` marks the end of a packet, it cannot appear unescaped inside the packet data. The same applies to the escape byte (`0xFE`), which is used to distinguish escaped values.

QuickChat uses the following replacements:

| Original byte | Encoded bytes |
|---|---|
| `0x00` | `0xFE 0x01` |
| `0xFE` | `0xFE 0x02` |

All other bytes are left unchanged.

When a packet is received, these replacements are reversed before the data is processed. Invalid or incomplete escape sequences are rejected.

### 3. XOR Processing
When XOR is enabled, packet data is obfuscated before being sent. Escaping is performed afterwards so that the packet delimiter remains distinguishable from the actual payload.

The sending process works as follows:

1. Convert the message to UTF-8.
2. Apply XOR to the packet data.
3. Escape reserved bytes.
4. Append the NUL delimiter.
5. Send the packet.

The receiving side performs these steps in reverse:

1. Read data until the NUL delimiter is found.
2. Decode escaped bytes.
3. Apply XOR to restore the original data.
4. Process the decoded packet.

The delimiter is never included in XOR processing. Each packet is also processed independently, with the XOR key starting from the beginning for every new packet.

### 4. Ping Packet
QuickChat also has a small PING/PONG mechanism for checking whether the remote side is responding.

- PING: `QCPING` is sent to the remote computer.
- PONG: The remote side replies with `QCPONG`.
- Framing: Both packets use the same NUL-terminated framing as other packets.
- XOR: Both packets follow the XOR setting of the active connection.
- Handling: These packets are handled internally. They never appear in the chat window or chat logs.
- Response: Receiving `QCPONG` confirms that the remote application received and processed the request.

### Legacy Protocol Compatibility
Versions released on 5 December 2026 and earlier are not compatible with the current protocol.

Older versions did not use packet framing. Instead, they relied on each `send()` call being received as a single `recv()` call. TCP does not guarantee this, so messages could be split or combined during transmission.

This was a limitation in the original protocol design and could cause incoming data to be interpreted incorrectly. The current protocol fixes this by adding packet delimiters, byte escaping and receive-side buffering.

Because the old and new versions handle network data differently, they cannot communicate with each other. Both computers must run a version that supports the current protocol. Supporting older versions would require changes to their networking code.

## Shutdown and Cleanup Sequence
QuickChat handles leaving a chat and closing the application as two separate operations. This allows users to disconnect without having to close the main window.

### 1. Leave Chat
`Disconnect()` handles disconnecting from an active chat while keeping the application running.

When leaving a chat, QuickChat:

1. Sends a disconnect message to the remote computer.
2. Sets `is_running` to `0` to stop the receive thread.
3. Calls `shutdown()` to interrupt any ongoing socket activity.
4. Waits for the receive thread to finish.
5. Closes the receive thread handle.
6. Closes the socket once the receive thread has exited.
7. Disables chat controls and drag-and-drop, then resets the connection state.

The main window stays open, and application settings, logs and other resources remain available. The user can still access the rest of the application.

### 2. Exit Application
`CleanupAndExit()` handles closing QuickChat completely.

Before starting cleanup, it uses `already_exiting` to prevent the process from running more than once. It then disconnects from the remote computer if a connection is still active.

Once the connection and receive thread have been shut down, QuickChat saves its settings, closes the logs, cleans up WinSock and releases GDI resources. Finally, `PostQuitMessage()` ends the main message loop and allows the application to exit.

Keeping these operations separate ensures that leaving a chat does not release resources needed by the rest of the application.

## Security and Resilience
A few checks are in place to catch invalid input and avoid common problems:
- Handshake Validation: Empty, oversized or invalid handshake packets are rejected.
- Packet Validation: Invalid escape sequences and oversized packets are rejected.
- Crash Handling: `CrashHandler()` is registered through `SetUnhandledExceptionFilter()`. It records the exception code and address in `crashlog.txt`.
- Settings: The INI file stores the last remote IP, XOR and logging preferences, as well as the window position and size.
- Input Limits: The message edit control is limited to 4095 characters. The application uses an 8192-character Unicode buffer for message handling.
- Obfuscation: XOR only obfuscates network data. It is not encryption and should not be treated as a security mechanism.

## Debug Infrastructure
Debug functionality lives in `debug.c` and enabled only in the Debug build. Release builds keep the required public functions as inactive stubs.

The current diagnostic commands are:
- Internal Variables (Ctrl+Shift+D): Displays global variables and internal application state.
- Process Info (Ctrl+Shift+P): Shows the process ID, executable path, memory usage, thread and handle counts, GDI/USER object counts and process architecture.
- Crash Trigger (Ctrl+Shift+C): Intentionally triggers an access violation to test crash handling.
- Environment Info (Ctrl+Shift+E): Shows Windows version, system architecture, system root, username, current directory and system locale.

## Build Configurations
QuickChat has three build configurations. They use the same source modules but differ in compiler settings and included resources.

### **Release**
The regular build intended for distribution.
- Optimized for size using `-Os`, function/data sections and linker garbage collection.
- Debug functionality is inactive.
- Unused sections and debug information are stripped.
- Uses the Windows GUI subsystem.

### **Debug**
Used during development and troubleshooting.
- Includes application-specific diagnostics and debug commands.
- Provides process information and crash testing.
- Links PSAPI for process memory information.
- Uses the same Windows GUI subsystem as Release.

### **MinBuild**
A smaller build mainly intended for testing.
- Uses the same source modules as Release and Debug.
- Includes only the core application resources.
- Leaves out non-essential dialogs and resources, including About and Computer Info.
- Retains the main application functionality.

## Build Script
`build.bat` handles the main build tasks: compiling the source files, processing resources, generating the XOR key, creating packages and cleaning up build files. It also supports several command-line options that can be used together where applicable.

### Command-Line Options
- `/rekey` - Removes the existing `key.h` so a new XOR key is generated during the build.
- `/pack` - Creates a ZIP package after a successful Release build.
- `/debug` - Builds the Debug version with internal diagnostics enabled.
- `/minbuild` - Builds MinBuild with only the core application resources.
- `/clean` - Removes build artifacts, including executables, resource object files, packages and `key.h`.
- `/cleanall` - Performs a full cleanup, removing both build artifacts and runtime files. Be careful when using this one.
- `/help` - Displays the available command-line options.

Options are case-insensitive and can be entered in any order.

### Option Combinations and Restrictions
Some options can be combined, while others have certain restrictions:
- `/rekey /pack`: Generates a new XOR key, builds Release and creates a ZIP package.
- `/minbuild /rekey`: Generates a new key and builds MinBuild.
- `/minbuild /pack`: MinBuild does not support packaging, so `/pack` is ignored with a warning.
- `/debug /pack`: Debug builds skip packaging.
- `/debug /minbuild`: Not supported. The scripts exits with an error.
- `/cleanall`: Removes both build artifacts and runtime files. Cannot be combined with `/clean`.

Cleanup operations take priority over build operations. For example, `/clean /rekey` only performs cleanup and does not generate a new key.

### Build Process
The build steps vary depending on the selected configuration.

**Release and Debug:**
1. Check for previous build artifacts.
2. Ask for confirmation if any are found.
3. Generate `key.h` if it doesn't exist, unless `/rekey` was specified.
4. Compile Windows resources using `windres`.
5. Compile and link all C source modules.
6. In Release, optionally create a ZIP package and calculate its SHA256 hash. Without `/pack`, the hash is calculated for the executable instead.
7. Debug skips packaging and hash calculation.

**MinBuild:**
1. Generate `key.h` if it doesn't exist.
2. Compile only the core resources.
3. Compile and link the same C source modules used by other configurations.

MinBuild skips the previous-artifact confirmation, packaging and hash calculation.

### Output Files
- Release: `quickchat.exe`
- Debug: `quickchat_debug.exe`
- MinBuild: `quickchat_minbuild.exe`
- Release with `/pack`: `QuickChat.zip`

If `QuickChat.zip` already exists, the script tries to rename it before creating a new package.

### Cleanup
The script separates build artifacts from files created while using QuickChat.

Build artifacts include:
- Compiled resource object files (`.o`).
- Generated executables.
- `QuickChat.zip`.
- `key.h`.

Runtime files include:
- `chatlog.txt`
- `crashlog.txt`
- `quickchat.ini`
- Exported chat files matching `Chat-*.txt`

`/clean` removes build artifacts, including the generated XOR key, unless `/nocleankey` is specified.\
`/cleanall` also removes runtime files. This includes saved settings, logs and exported conversations, so keep that in mind before using it.

### XOR Key Generation
If `key.h` is missing, the build script generates it automatically using `tools/keygen.py`. The generator creates a random 32-byte key.

The `/rekey` option removes the existing key so a new one can be generated during the build. If no key file exists, the script prints a warning and continues with key generation.

When XOR is enabled, both computers must use the same key to communicate. Builds with different XOR keys are incompatible with each other.

You can also generate a custom key manually using `tools/keygen_fixed.py`.

### Custom Key Generation
`tools/keygen_fixed.py` allows you to create `key.h` from a manually provided hexadecimal key instead of generating a random one.

Run it from the project root:\
`python tools/keygen_fixed.py <hex_key>`

Sample of command:\
`python tools/keygen_fixed.py 00112233445566778899aabbccddeeff`

The key must be provided as a hexadecimal string:
- Only characters `0-9`, `a-f` and `A-F` are accepted.
- Each byte must be represented by exactly two hexadecimal digits.
- The total number of characters must be even.
- Spaces and newline characters are ignored by the script.

The script converts the input into bytes and writes them to `key.h` as a C array. It also updates `KEY_LEN` to match the supplied key length.

> *Important:* Unlike `keygen.py`, this script does not generate a random key or enforce a fixed key length. The resulting key length depends entirely on the input.

Running the script overwrites the existing `key.h`. Make sure to use the same key on both computers when XOR is enabled, otherwise they won't be able to communicate.

### Customizing the Build
The build script can be adjusted as the project changes:

- Source Files: Update the `SOURCES` variable when adding or removing C modules.
- Resources: Update `RESOURCE_OBJECTS` and `MINBUILD_OBJECTS` when adding or removing resource scripts.
- Compiler Settings: Modify the compiler and linker flags to change optimization, architecture or subsystem settings.
- Build Tools: Update tool paths and executable names in the Tools configuration section.

When making changes, keep the different build configurations in sync. For example, new resources may need to be added to both the full and MinBuild resource lists.

## Architectural Limitations
There are a few limitations worth keeping in mind:

- Single Connection: QuickChat supports 1:1 communication only. There is no multi-client server or group chat support.
- No Authentication: Connections do not use passwords or a separate authentication mechanism.
- No Encryption: XOR provides basic obfuscation, not cryptographic protection.
- Protocol Compatibility: Both peers must use compatible protocol implementations. Changes to packet framing, escaping or XOR handling can make different versions incompatible. Version from 5 December 2026 and older do not support framing, so these versions can't connect to newer hosts.