$ErrorActionPreference='Stop'
$src=$PSScriptRoot
$b='G:\Codex\Builds\PidgePublic'
$env:TEMP=$env:TMP='G:\Codex\Temp\Pidge'
$dk='C:\devkitPro'
$c='G:\Codex\Cache\PocketV3'
$p='G:\Codex\Builds\PocketV3'
$env:Path="$dk\devkitPPC\bin;$dk\devkitARM\bin;$dk\tools\bin;$c\bt\bannertool-1.2.3-windows;$c\makerom;$env:Path"
Set-Location $src
python art.py $b


Set-Location $b
New-Item -ItemType Directory -Force romfs|Out-Null
Copy-Item "$src\ds.png" romfs
$flags=@('-O2',"-I$b","-I$src","-I$c\mbedtls-3.6.8\include",'-DMBEDTLS_USER_CONFIG_FILE="tls_config.h"','-ffunction-sections','-fdata-sections','-Wl,--gc-sections',"$src\main.c","$src\cJSON.c")
python "$src\wii\card_art.py" $b
if($LASTEXITCODE){throw "Card art failed"}
python "$src\wii\build_k380.py"
if($LASTEXITCODE){throw 'Bluetooth build failed'}
powerpc-eabi-gcc @flags -Ibt380 "-I$dk\libogc\include\bte" "-I$dk\libogc\include\ogc\machine" pidge_hci.c pidge_net.c "-I$dk\libogc\include\ogc" -DHW_RVL -DGEKKO -mrvl -mcpu=750 -meabi -mhard-float -I"$dk\libogc\include" -L"$dk\libogc\lib\wii" "$p\wii\tls\libutc.a" -lasnd -lwiikeyboard -lfat -lwiiuse -lbte -logc -lm -o wii.elf
if(!$LASTEXITCODE){elf2dol wii.elf boot.dol}else{throw 'Wii failed'}
if($LASTEXITCODE){throw "elf2dol"}
