# <img width="48" height="48" alt="icon-48x48x32" src="https://github.com/user-attachments/assets/9e3ee00a-aaf8-4c38-b40f-438c3bb999c9" /> QuickChat
QuickChat is a lightweight LAN messenger written in pure C using the Win32 API.

It lets two computers exchange messages over a local network without accounts, installation or an external server. Just run the application, connect and chat.

It supports Windows Vista and newer, including Windows 10 and 11.

<img width="586" height="388" alt="image" src="https://github.com/user-attachments/assets/680decdf-96c4-4b41-a108-f02bb84a15b8" />

## Features
1. Portable: No installer or registry changes required.
2. Unicode Support: Works with different languages and special characters.
3. QC (QuickChat) Protocol: Custom TCP-based protocol with packet framing, buffering and optional XOR obfuscation.
4. Logging: Save chat messages and session events locally. Disabled by default.
5. Drag-and-Drop: Drop compatible text files into the application to insert their contents.
6. Small Size: The Release executable is approximately 150 KB.
7. Keyboard Shortcuts: Fast navigation and input control (Esc to clear, Shift+Enter for new lines,︅ etc.).

## Project Status
QuickChat is actively maintained. Development is now focused mainly on bug fixes, reliability and security.

No major features are currently planned.

## Requirements
- Operating System: Windows Vista or newer.
- Network: Both computers must be connected to the same network.
- Connection: The host must be reachable by the client.

## How to Use

### 1. Hosting a Chat
1. Start QuickChat.
2. Select Host in the startup dialog.
3. Enable XOR Obfuscation and/or Logging if needed.
4. Share your displayed IP address with the other person.

### 2. Joining a Chat
1. Start QuickChat.
2. Select Join.
3. Enter the host's IP address.
4. Click Connect.

Both computers must use the same XOR setting and compatible XOR keys. Otherwise, they won't be able to communicate.

> *Note:* Messages are exchanged directly between the two computers. No external messaging server or cloud service is used. Logs and saved chat history remain local.

## Logging and Data Storage
Logging is disabled by default.

- Host: When enabled, chat messages and timestamps are written to a local log file.
- Client: You can manually save the current chat history.

Settings, logs and exported conversations are stored locally. QuickChat does not upload chat history to any cloud service.\
Disabling logging prevents automatic session logging, but does not prevent manually saving conversations.

## Use Cases
- Home Networks: Exchange messages between personal computers without relying on external messaging services.
- Small Offices and Workspaces: Communicate between computers on the same local network without setting up a dedicated messaging server.
- Temporary LAN Sessions: Start a quick conversation without creating accounts or configuring an external service.

---

## Building from source
Want to modify QuickChat or build it yourself? The source code and build tools are included in the repository.

### Looking for minimal core?
If you need a lightweight TCP foundation or want to define your own communication protocol, check out [MicroChat](https://github.com/WinXP655/microchat).

QuickChat is a complete messaging application with its own protocol and features. MicroChat takes a different approach, providing a minimal TCP framework without imposing an application-level protocol or packet framing.

### Requirements
- MinGW: GCC and `windres`.
- Python: Required for XOR key generation.
- Windows: Required to run the build script (7/10/11 recommended).

Make sure `gcc`, `windres` and `python` are available in your system `PATH`.

### Included tools
- `tools/7z.exe`: Used for creating ZIP distribution packages.⁡
- `tools/keygen.py`: Generates a random XOR key for each build.‍
- `tools/keygen_fixed.py`: Allows you to generate a specific XOR key for compatibility.⁪
- `build.bat`: The main build script handling compilation,︌ cleaning, and packaging.

### Build Types
The build script supports three configurations:

- Release: Optimized build intended for regular use and distribution. Includes all resources and icons.
- Debug: Development build with internal debugging tools and diagnostics.‍
- MinBuild: Minimal resource build for quick testing.⁠ Uses the same source modules but excludes non-essential resources like "About" dialogs.

For technical details about each configuration, see DOCS.md.

### Steps
1. Clone or download the repository
2. Open a command prompt in the project folder.
3. (Optional) If you want to use a custom/official key, read the *Custom Key Generation* section in DOCS.md.
4. Run `build.bat` with the desired options.

| Command | Description |
|---|---|
| `build.bat` | Build Release. |
| `build.bat /pack` | Build Release and create a ZIP package. |
| `build.bat /rekey` | Generate a new XOR key before building. |
| `build.bat /rekey /pack` | Generate a new key and create a ZIP package. |
| `build.bat /debug` | Build Debug. |
| `build.bat /minbuild` | Build MinBuild. |
| `build.bat /minbuild /rekey` | Build MinBuild with a new XOR key. |
| `build.bat /clean` | Remove build artifacts. |
| `build.bat /cleanall` | Remove build artifacts and runtime files. |
| `build.bat /help` | Display available options. |

The build script may ask for confirmation if previous build artifacts are present.

### Protocol
QuickChat uses a custom TCP-based protocol on ports 65501 (with XOR) and 65502 (plain).

- Handshake: The client sends `QC:<ComputerName>\0`, and the host replies with `QC:<HostName>\0`.
- User Messages: Each user-message packet uses a NUL terminator (`0x00`). The receiver uses buffering to handle fragmented or combined TCP data.
- Byte Escaping: Reserved bytes are escaped to prevent conflicts with the packet delimiter.
- Control Messages: Protocol messages, such as handshake, errors and ping, use separate handling with bounded message formats.
- Obfuscation: When XOR is enabled, packet data, including the handshake, is obfuscated before being sent. Both computers must use the same XOR key.

XOR is only a basic obfuscation method and does not provide encryption or secure authentication.

### Legacy Protocol Compatibility
Versions released on December 5, 2026, and earlier are not compatible with the current protocol.

Those versions did not implement packet framing and relied on TCP preserving message boundaries, which it does not guarantee. This could cause messages to be split, combined or interpreted incorrectly.

The current protocol introduces explicit packet delimiters, byte escaping and receive-side buffering to address this limitation.

Older versions cannot communicate with the current version without changes to their networking implementation. Both computers must use versions that support the current protocol.

For detailed protocol internals, see DOCS.md.

## Documentation
- DOCS.md: Architecture, threading, networking, cleanup and debugging.
- CHANGELOG.md: Release history and changes.

## Credits
QuickChat uses [7-Zip](https://www.7-zip.org/) for packaging.  
The included `7z.exe` is distributed under the applicable GNU LGPL license terms.

---

For questions or feedback, you can contact me on Discord: `@pcsettings`.