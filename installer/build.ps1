$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$refs = @('/r:System.dll','/r:System.Core.dll','/r:System.Drawing.dll','/r:System.Windows.Forms.dll','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll','/r:System.Web.Extensions.dll')
New-Item -ItemType Directory -Force -Path bin | Out-Null
& $csc /nologo /codepage:65001 /optimize+ /target:winexe /platform:anycpu /out:bin/Jerzy-MPC-Installer.exe @refs /resource:Remote.sh,Jerzy.Remote.sh Installer.cs InstallerCore.cs StorageManager.cs ManagerForm.cs SshRemote.cs
if ($LASTEXITCODE -ne 0) { throw 'Application compilation failed' }
& $csc /nologo /codepage:65001 /target:exe /main:Jerzy.Tests /out:bin/Tests.exe @refs /resource:Remote.sh,Jerzy.Remote.sh Installer.cs InstallerCore.cs StorageManager.cs ManagerForm.cs SshRemote.cs Tests.cs
if ($LASTEXITCODE -ne 0) { throw 'Test compilation failed' }
& .\bin\Tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
