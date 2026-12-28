$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$refs = @('/r:System.dll','/r:System.Core.dll','/r:System.Drawing.dll','/r:System.Windows.Forms.dll','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll')
New-Item -ItemType Directory -Force -Path bin | Out-Null
& $csc /nologo /codepage:65001 /optimize+ /target:winexe /platform:x64 /out:bin/Jerzy-MPC-Transfer.exe @refs TransferCore.cs FileManager.cs
if ($LASTEXITCODE -ne 0) { throw 'Application compilation failed' }
& $csc /nologo /codepage:65001 /target:exe /out:bin/Tests.exe @refs TransferCore.cs Tests.cs
if ($LASTEXITCODE -ne 0) { throw 'Test compilation failed' }
& .\bin\Tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
Copy-Item README.txt bin\README.txt
Compress-Archive -Path bin\Jerzy-MPC-Transfer.exe,bin\README.txt -DestinationPath bin\Jerzy-MPC-Transfer-0.5.0.zip -Force
