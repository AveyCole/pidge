$ErrorActionPreference='Stop'
$dest=Join-Path $PSScriptRoot 'pidge-public.key'
if(Test-Path -LiteralPath $dest){throw 'A device key already exists. Keep it to retain your login.'}
$rng=[Security.Cryptography.RandomNumberGenerator]::Create()
try{
 $raw=New-Object byte[] 96
 $rng.GetBytes($raw)
 $token=[BitConverter]::ToString($raw,0,32).Replace('-','').ToLowerInvariant()
 $f=[IO.File]::Open($dest,[IO.FileMode]::CreateNew)
 try{$f.Write([Text.Encoding]::ASCII.GetBytes($token),0,64);$f.Write($raw,32,64)}finally{$f.Dispose()}
}finally{$rng.Dispose()}
Write-Host 'Keep pidge-public.key private. Place it at the root of the SD card.'