@echo off
setlocal enabledelayedexpansion

:: Config: Flags
set REKEY=0
set PACK=0
set MINBUILD=0
set CLEAN=0
set CLEANALL=0
set HELP=0
set NOCLEANKEY=0
set DEBUG=0
set PREVBLD=0

:parse_args
if "%1"=="" goto :done_parse
if /i "%1"=="/rekey" set REKEY=1
if /i "%1"=="/pack" set PACK=1
if /i "%1"=="/minbuild" set MINBUILD=1
if /i "%1"=="/clean" set CLEAN=1
if /i "%1"=="/cleanall" set CLEANALL=1
if /i "%1"=="/help" set HELP=1
if /i "%1"=="/nocleankey" set NOCLEANKEY=1
if /i "%1"=="/debug" set DEBUG=1

if /i not "%1"=="/rekey" if /i not "%1"=="/pack" if /i not "%1"=="/minbuild" if /i not "%1"=="/clean" if /i not "%1"=="/cleanall" if /i not "%1"=="/help" if /i not "%1"=="/nocleankey" if /i not "%1"=="/debug" (
	echo [ERROR] Unknown option: %1.
	exit /b 1
)

shift
goto :parse_args
:done_parse

if %HELP%==1 (
	echo QuickChat Build Environment
	echo.
	echo build.bat [options]
	echo.
	echo Options:
	echo   /clean	  Delete build artifacts.
	echo   /cleanall   Delete build artifacts and runtime files.
	echo   /debug	  Build Debug version.
	echo   /help	   Show this help.
	echo   /minbuild   Minimal build with only core resources.
	echo   /pack	   Create compressed package.
	echo   /rekey	  Regenerate XOR key ^(key.h^).
	goto :end
)

if "%DEBUG%"=="1" if "%MINBUILD%"=="1" (
	echo [ERROR] /debug cannot be used with /minbuild.
	exit /b 1
)

if %CLEAN%==1 if %CLEANALL%==1 (
	echo [ERROR] /clean and /cleanall cannot be used together.
	exit /b 1
)

echo Build parameters: Clean=%CLEAN% CleanAll=%CLEANALL% Debug=%DEBUG% MinBuild=%MINBUILD% Pack=%PACK% ReKey=%REKEY%

:: Config: Tools
set CC=gcc
set WINDRES=windres
set WINDRES_TARGET=--target=pe-i386 -c 65001
set KEYGEN=tools\keygen.py
set ZIP=tools\7z.exe

:: Config: Shared flags
set ARCH_FLAGS=-m32 -municode
set COMMON_LIBS=-lcomctl32 -lgdi32 -lshell32 -lwinmm -lws2_32
set DEBUG_LIBS=-lpsapi
set COMMON_WARN=-Wall -Wextra

:: Config: Release flags
set CFLAGS_FULL=-Os -s -ffunction-sections -fdata-sections -fno-strict-aliasing -mwindows -Wl,--gc-sections -Wl,--subsystem,windows:6.0
set CFLAGS_DEBUG=-g -O0 -D_DEBUG -mwindows -Wl,--subsystem,windows:6.0

:: Config: Sources
set SOURCES=main.c settings.c utilities.c network.c interface.c file.c debug.c
set "OLD_CD=%CD%"

:: Config: Resources
set RESOURCE_DIR=resources
set RESOURCE_OBJECTS=start.o servconn.o hostinfo.o about.o compinfo.o resources.o
set MINBUILD_OBJECTS=start.o servconn.o hostinfo.o

:: Config: Cleanup
set BUILD_ARTIFACTS=about.o compinfo.o hostinfo.o resources.o servconn.o start.o quickchat.exe quickchat_debug.exe quickchat_minbuild.exe QuickChat.zip QuickChat_*.zip
set RUNTIME_ARTIFACTS=chatlog.txt crashlog.txt quickchat.ini Chat-*.txt
set PACKAGE_DIR=_package

:: ======= 1. Cleanup =======
if %CLEANALL%==1 set CLEAN=1

if %CLEAN%==1 (
	echo Cleaning build artifacts...
	for %%F in (%BUILD_ARTIFACTS%) do (
		if exist "%%F" del /f /q "%%F" >nul 2>&1
	)

	if exist "%PACKAGE_DIR%" rmdir /s /q "%PACKAGE_DIR%"

	if %CLEANALL%==1 (
		echo Cleaning runtime artifacts...
		for %%F in (%RUNTIME_ARTIFACTS%) do (
			if exist "%%F" del /f /q "%%F" >nul 2>&1
		)
		echo [OK] Full cleanup completed.
	) else (
		echo [OK] Build artifacts cleaned.
	)

	goto :end
)

:: ======= 2. ReKey =======
if %REKEY%==1 (
	echo Rekeying: removing old key.h...
	if exist key.h (
		del key.h
	) else (
		echo [WARN] No key file found. Rekeying skipped.
	)
)

:: ======= 3. MinBuild =======
if %MINBUILD%==1 (
	echo Build type: MinBuild.
	echo.

	if !PACK!==1 (
		echo [WARN] /pack is not compatible with /minbuild. Ignoring /pack.
		set PACK=0
	)

	if not exist key.h (
		python %KEYGEN% 32
		if errorlevel 1 goto :build_failed
		if not exist key.h goto :build_failed
	)

	%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\start.rc -o start.o || goto :build_failed
	%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\servconn.rc -o servconn.o || goto :build_failed
	%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\hostinfo.rc -o hostinfo.o || goto :build_failed

	%CC% %SOURCES% %MINBUILD_OBJECTS% -o quickchat_minbuild.exe %ARCH_FLAGS% %COMMON_LIBS% %COMMON_WARN% || goto :build_failed
	echo [OK] Minimal build successful: quickchat_minbuild.exe
	goto :end
)

:: ======= 4. Release / Debug =======
if %DEBUG%==1 (
	echo Build type: Debug.
) else (
	echo Build type: Release.
)
echo.

for %%F in (%BUILD_ARTIFACTS%) do (
	if exist "%%F" set PREVBLD=1
)

if !PREVBLD!==1 (
	echo [WARN] Previous build files detected.
	set /p CONFIRM="Continue build? [Y/N]: "

	if /i not "!CONFIRM!"=="Y" (
		echo [INFO] Build cancelled by user.
		goto :end
	)
	echo.
)

if not exist key.h (
	echo Generating key.h...
	python %KEYGEN% 32 || goto :build_failed
	if not exist key.h goto :build_failed
	echo [OK] Key generated.
) else (
	echo [OK] key.h exists, skipping generation ^(use build /rekey to generate new^).
)

echo Building dialogs...
%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\start.rc -o start.o || goto :build_failed
%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\servconn.rc -o servconn.o || goto :build_failed
%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\hostinfo.rc -o hostinfo.o || goto :build_failed
%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\about.rc -o about.o || goto :build_failed
%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\compinfo.rc -o compinfo.o || goto :build_failed
echo [OK] Dialogs compiled.

echo Building resources...
%WINDRES% %WINDRES_TARGET% -I %RESOURCE_DIR% %RESOURCE_DIR%\resources.rc -o resources.o || goto :build_failed
echo [OK] Resources compiled.

echo Building QuickChat...
if "%DEBUG%"=="1" (
	%CC% %SOURCES% %RESOURCE_OBJECTS% -o quickchat_debug.exe %ARCH_FLAGS% %COMMON_LIBS% %DEBUG_LIBS% %COMMON_WARN% %CFLAGS_DEBUG% || goto :build_failed
	echo [OK] Debug build successful: quickchat_debug.exe
) else (
	%CC% %SOURCES% %RESOURCE_OBJECTS% -o quickchat.exe %ARCH_FLAGS% %COMMON_LIBS% %COMMON_WARN% %CFLAGS_FULL% || goto :build_failed
	echo [OK] Release build successful: quickchat.exe
)

if "%DEBUG%"=="1" (
	echo [INFO] Skipping package creation for Debug build.
	goto :build_success
)

if %PACK%==1 (
	echo Packing final package...

	if exist QuickChat.zip ren QuickChat.zip QuickChat_%random%.zip >nul 2>&1

	if exist "%PACKAGE_DIR%" rmdir /s /q "%PACKAGE_DIR%"
	mkdir "%PACKAGE_DIR%" || goto :build_failed

	echo Copying package files...
	copy /y quickchat.exe "%PACKAGE_DIR%\" >nul || goto :build_failed
	copy /y "%RESOURCE_DIR%\readme.txt" "%PACKAGE_DIR%\" >nul || goto :build_failed
	copy /y "%RESOURCE_DIR%\join.wav" "%PACKAGE_DIR%\" >nul || goto :build_failed
	copy /y "%RESOURCE_DIR%\leave.wav" "%PACKAGE_DIR%\" >nul || goto :build_failed
	copy /y "%RESOURCE_DIR%\newmsg.wav" "%PACKAGE_DIR%\" >nul || goto :build_failed

	echo Creating archive...
	"%ZIP%" a -tzip -y QuickChat.zip .\%PACKAGE_DIR%\* >nul
	if errorlevel 1 goto :build_failed

	rmdir /s /q "%PACKAGE_DIR%"

	echo [OK] Package created: QuickChat.zip
	certutil -hashfile QuickChat.zip SHA256
	goto :build_success
) else (
	echo [INFO] Skipping pack ^(use build /pack to create archive^)
	certutil -hashfile QuickChat.exe SHA256
	goto :build_success
)

:build_failed
echo [ERROR] Build failed.
endlocal
exit /b 1

:build_success
echo [OK] Build successful.
endlocal
exit /b 0

:end
endlocal
exit /b 0