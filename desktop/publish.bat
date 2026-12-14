@echo off
rem Builds RackWatch.exe into the "publish" folder.
rem That folder runs on any Windows 10/11 PC: .NET and the Windows App SDK are inside it.
cd /d "%~dp0"

rem The same .NET version as RackWatch.csproj: .NET 10 when "dotnet --version" starts with "10.", otherwise .NET 9
set TFM=net9.0-windows10.0.19041.0
for /f %%v in ('dotnet --version') do set SDK=%%v
if "%SDK:~0,3%"=="10." set TFM=net10.0-windows10.0.19041.0

dotnet publish RackWatch.csproj -f %TFM% -c Release -p:RuntimeIdentifierOverride=win-x64 -p:WindowsPackageType=None -p:WindowsAppSDKSelfContained=true -p:SelfContained=true -o publish
pause
