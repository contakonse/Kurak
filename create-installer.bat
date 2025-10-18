@echo off
setlocal enabledelayedexpansion

echo ========================================
echo Kurak - Steam Bootstrapper Installer Creator
echo ========================================
echo.

REM Check if Inno Setup is installed
set INNO_SETUP_PATH=""
for /f "tokens=*" %%i in ('where /r "C:\Program Files*" iscc.exe') do (
    set INNO_SETUP_PATH=%%i
    goto :inno_found
)

echo ERROR: Inno Setup not found.
echo Please install Inno Setup from https://jrsoftware.org/isinfo.php
echo and ensure iscc.exe is in your PATH or install it to the default location.
pause
exit /b 1

:inno_found
echo ✓ Inno Setup found at: %INNO_SETUP_PATH%

REM Check if build output exists
if not exist "bin\Release\KurakGUI\Kurak.exe" (
    echo ERROR: Build output not found.
    echo Please run build.bat first to build the application.
    pause
    exit /b 1
)

REM Create installer script
echo Creating installer script...
(
echo [Setup]
echo AppName=Kurak - Steam Bootstrapper
echo AppVersion=1.0.0
echo AppPublisher=Kurak Team
echo AppPublisherURL=https://github.com/kurak-team/kurak
echo AppSupportURL=https://github.com/kurak-team/kurak/issues
echo AppUpdatesURL=https://github.com/kurak-team/kurak/releases
echo DefaultDirName={autopf}\Kurak
echo DefaultGroupName=Kurak
echo AllowNoIcons=yes
echo LicenseFile=LICENSE.txt
echo OutputDir=installer
echo OutputBaseFilename=Kurak-Setup-v1.0.0
echo Compression=lzma
echo SolidCompression=yes
echo WizardStyle=modern
echo PrivilegesRequired=admin
echo MinVersion=10.0
echo ArchitecturesAllowed=x64
echo ArchitecturesInstallIn64BitMode=x64
echo.
echo [Languages]
echo Name: "english"; MessagesFile: "compiler:Default.isl"
echo.
echo [Tasks]
echo Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
echo Name: "startmenuicon"; Description: "Create Start Menu shortcut"; GroupDescription: "{cm:AdditionalIcons}"; Flags: checkedonce
echo Name: "autostart"; Description: "Start Kurak with Windows"; GroupDescription: "Startup Options"; Flags: unchecked
echo.
echo [Files]
echo Source: "bin\Release\KurakGUI\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
echo Source: "bin\Release\KurakBackend\*"; DestDir: "{app}\Backend"; Flags: ignoreversion recursesubdirs createallsubdirs
echo Source: "bin\Release\KurakSystem\*"; DestDir: "{app}\System"; Flags: ignoreversion recursesubdirs createallsubdirs
echo Source: "bin\Release\config\*"; DestDir: "{app}\config"; Flags: ignoreversion recursesubdirs createallsubdirs
echo Source: "bin\Release\Assets\*"; DestDir: "{app}\Assets"; Flags: ignoreversion recursesubdirs createallsubdirs
echo Source: "README.md"; DestDir: "{app}"; Flags: ignoreversion
echo Source: "LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
echo.
echo [Icons]
echo Name: "{group}\Kurak - Steam Bootstrapper"; Filename: "{app}\Kurak.exe"; WorkingDir: "{app}"
echo Name: "{group}\Kurak Settings"; Filename: "{app}\Kurak.exe"; Parameters: "--settings"; WorkingDir: "{app}"
echo Name: "{group}\Uninstall Kurak"; Filename: "{uninstallexe}"
echo Name: "{autodesktop}\Kurak - Steam Bootstrapper"; Filename: "{app}\Kurak.exe"; WorkingDir: "{app}"; Tasks: desktopicon
echo.
echo [Run]
echo Filename: "{app}\Kurak.exe"; Description: "{cm:LaunchProgram,Kurak - Steam Bootstrapper}"; Flags: nowait postinstall skipifsilent
echo.
echo [UninstallDelete]
echo Type: filesandordirs; Name: "{app}\logs"
echo Type: filesandordirs; Name: "{app}\cache"
echo.
echo [Code]
echo function InitializeSetup(): Boolean;
echo begin
echo   Result := True;
echo   if not IsAdminLoggedOn then begin
echo     MsgBox('This application requires administrator privileges to install.', mbError, MB_OK);
echo     Result := False;
echo   end;
echo end;
echo.
echo function ShouldSkipPage(PageID: Integer): Boolean;
echo begin
echo   Result := False;
echo   if PageID = wpSelectTasks then begin
echo     Result := WizardSilent;
echo   end;
echo end;
) > installer-script.iss

REM Create LICENSE.txt if it doesn't exist
if not exist "LICENSE.txt" (
    echo Creating LICENSE.txt...
    (
    echo MIT License
    echo.
    echo Copyright ^(c^) 2024 Kurak Team
    echo.
    echo Permission is hereby granted, free of charge, to any person obtaining a copy
    echo of this software and associated documentation files ^(the "Software"^), to deal
    echo in the Software without restriction, including without limitation the rights
    echo to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    echo copies of the Software, and to permit persons to whom the Software is
    echo furnished to do so, subject to the following conditions:
    echo.
    echo The above copyright notice and this permission notice shall be included in all
    echo copies or substantial portions of the Software.
    echo.
    echo THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    echo IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    echo FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    echo AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    echo LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    echo OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    echo SOFTWARE.
    ) > LICENSE.txt
)

REM Create installer directory
if not exist "installer" mkdir "installer"

REM Run Inno Setup compiler
echo Building installer...
"%INNO_SETUP_PATH%" installer-script.iss

if errorlevel 1 (
    echo ERROR: Installer creation failed
    pause
    exit /b 1
)

REM Clean up
del installer-script.iss

echo.
echo ========================================
echo Installer created successfully!
echo ========================================
echo.
echo Installer location: installer\Kurak-Setup-v1.0.0.exe
echo.
echo The installer includes:
echo - Kurak application files
echo - Configuration files and profiles
echo - Desktop and Start Menu shortcuts
echo - Uninstaller
echo.
pause
