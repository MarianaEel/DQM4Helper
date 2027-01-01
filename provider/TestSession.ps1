param([ValidateSet('Check','Run','Remove','Test','Install','Connect')][string]$Mode='Check',[switch]$Launcher,[guid]$Ticket=[guid]::Empty)
$ErrorActionPreference='Stop'
if($Launcher){
    [Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
    if($Ticket -eq [guid]::Empty){throw '缺少启动会话编号。'}
}
trap {
    if($Launcher){[Console]::WriteLine('!ERROR '+$_.Exception.Message);exit 1}
    break
}
function Publish-DqmStage([string]$Stage){
    if($Launcher){[Console]::WriteLine('!STAGE '+$Stage)}
}
$root=Split-Path -Parent $PSScriptRoot
$cancel=Join-Path $root ('build\cancel-'+$Ticket.ToString('N'))
function Test-DqmCancel {
    return $Launcher -and (Test-Path -LiteralPath $cancel -PathType Leaf)
}
function Find-DqmSteamApps {
    # Use an explicit library if supplied. Otherwise check Steam's own library list.
    if($env:DQM4_STEAMAPPS){return [IO.Path]::GetFullPath($env:DQM4_STEAMAPPS)}
    $homePath=Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Valve\Steam' -Name SteamPath -ErrorAction SilentlyContinue
    if($homePath){
        $folders=Join-Path $homePath 'steamapps\libraryfolders.vdf'
        $libraries=@($homePath)
        if(Test-Path -LiteralPath $folders -PathType Leaf){
            foreach($line in Get-Content -LiteralPath $folders -Encoding UTF8){
                if($line -match '^\s*"path"\s+"([^"]+)"'){
                    $libraries+=$Matches[1].Replace('\\','\')
                }
            }
        }
        foreach($library in $libraries){
            if($library -notmatch '^[A-Za-z]:[\\/]'){continue}
            $apps=[IO.Path]::GetFullPath((Join-Path $library 'steamapps'))
            if(Test-Path -LiteralPath (Join-Path $apps 'appmanifest_3681610.acf') -PathType Leaf){return $apps}
        }
    }
    throw '未找到 Steam 游戏库。请确认已通过 Steam 安装 DQM4，或设置环境变量 DQM4_STEAMAPPS 指向包含 appmanifest_3681610.acf 的 steamapps 目录。'
}
$steam=if($Mode -eq 'Test'){$root}else{Find-DqmSteamApps}
$game=Join-Path $steam 'common\DRAGON QUEST MONSTERS ４\DragonQuestMonsters4\Binaries\Win64'
$exe=Join-Path $game 'DragonQuestMonsters4-Win64-Shipping.exe'
$file=Join-Path $game 'winhttp.dll'
$module=Join-Path $root 'build\field\winhttp.dll'
$digest='16EF87C36C8943FA03770B26061FB391C0D37A6A59ACD04677D8A2CE4B1A1FCF'
$previousDigests=@('D5D0CE8BCA5FA4CAF855FD1061622143C22185CA1F51F3E92149D539B747B1FB','6D60C2D4181B207BD7A1C78590A45FA2D8B6D1DB57DB19B9B037A3C4942E83C3','AA98F125F4DBC2429CF751C51A2B54B3962F497F0525D62F809C000C80976E3D','F458D80E8BAFD8350B23D4FED6D96D5923F7FA5BA3495E0B3F1CA3BBA27332D0','12552CE1B72ECC34B94346DC69C5D10C31DD2D0FF18D4121BCBF0DCBB074900D','C70F5118DA04071967578D5AE7EBC863EBE14AC635899E61DB17FC343A8B0949','13D2E728E5B2EFB2523BDE0F56787F596FAF7C98012B8E1C72CEC5797236CCA2','BFEE93C9CAA074DDE8DC63801FF492E9E8239F63819877398FA6A59CC2C02483','A59EB6B53D39D411ECEF6CD208D649052511D2B701F79A5F0F5450B60DC84D98','0295D19A5824A922F191541C31D0DD1440100504E5E70882D94C925A29444232','D39285A4622FEE528AB4AA88107ECF0306A4AF0B4AF7EF98D85053ED64C92695','E2978CBBAE8D9A5EFBE769693B9F04ADD99346E1F4BA5BA63CE2EB4F39BE7FC1','7F9398605CFA3D690AF587BD381BE01C97DA0073847F596B9E7309BEBB38BA9C','E2EB4681CABE6B6A58B17D4B6874F3F815C9BA643C49984B41FAEA88C991E831','6E59D1CFB34E4375C9B2BFBA39286BBB8517204D1502753513DE974AC439B3B1','A62EAB78A47E9F60682F6DA955FF7C1FF90161B3EDDEBC6E4AE372153C40EEF0','7DDA9ECC15E647F33ADEB699A56DC9A272C14076255D877ED12980BC88829F67','DA0426FCBDCF4CCBD874110C40726B34B371857A76C7896E1A4C14B03E4E5A83','8793BCFA455B8F55429DA347E2003C74CEB8DB74BD6540F7932181EB4CA77A73','AA5418369A8279A1AB5A3A520511F478CA1913602E9DE75A5CD6A9C29439F7BB','F8C3209A8DCAC09BE1B057FB8B29F29E45EDD9EEA2797FBDD69E12F5A3C4F8D0','654CC259658EE36CCD124A64962A0D4F3281671483D75AE769DB41537715111E')
$owner=Join-Path $root 'build\session-owner.txt'
function Get-DqmGame {
    Get-Process -Name 'DragonQuestMonsters4*' -ErrorAction SilentlyContinue
}
function Test-DqmOwner {
    param([switch]$Previous)
    if(!(Test-Path -LiteralPath $owner -PathType Leaf)){return $false}
    $record=(Get-Content -LiteralPath $owner -Encoding UTF8 -Raw).Trim()
    if($record.EndsWith('|resident')){$record=$record.Substring(0,$record.Length-9)}
    $expected=$digest
    if($Previous -or $Mode -eq 'Remove'){
        foreach($old in $previousDigests){if($record -eq "$file|$old"){$expected=$old}}
        $prefix="$file|"
        if($expected -eq $digest -and $record.StartsWith($prefix)){
            $recorded=$record.Substring($prefix.Length)
            if($recorded -match '^[A-F0-9]{64}$'){$expected=$recorded}
        }
    }
    if($record -ne "$file|$expected"){return $false}
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){return $false}
    if((Get-Item -LiteralPath $file).Attributes -band [IO.FileAttributes]::ReparsePoint){return $false}
    return (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -eq $expected
}
function Test-DqmResident {
    return (Test-Path -LiteralPath $owner -PathType Leaf) -and (Get-Content -LiteralPath $owner -Encoding UTF8 -Raw).Trim() -eq "$file|$digest|resident"
}
function Install-DqmResident {
    if(Get-DqmGame){throw '请先完全退出游戏，再安装或修复。'}
    if((Test-Path -LiteralPath $file) -and !(Test-DqmOwner) -and (Test-DqmOwner -Previous)){
        Remove-Item -LiteralPath $file
    }
    Add-DqmTest
    Set-Content -LiteralPath $owner -Value "$file|$digest|resident" -Encoding UTF8
    if(!(Test-DqmOwner) -or !(Test-DqmResident)){throw '常驻安装检查失败。'}
}
function Close-DqmSession {
    if(Test-DqmOwner){
        if(!(Test-DqmResident)){Remove-DqmTest}
    }elseif(Test-Path -LiteralPath $file){throw '未确认文件归属，已保留同名文件。请检查游戏目录。'}
}
function Remove-DqmTest {
    if(!(Test-Path -LiteralPath $file)){
        if(Test-DqmResident){Remove-Item -LiteralPath $owner}
        Write-Host '未安装测试模块。';return
    }
    if(!(Test-DqmOwner)){throw '未确认文件归属，已保留原文件。'}
    if(Get-DqmGame){throw '请完全退出游戏，再运行移除工具。'}
    Remove-Item -LiteralPath $file
    Remove-Item -LiteralPath $owner
    Write-Host '已移除本次测试模块。置顶目标和测试记录已保留。' -ForegroundColor Green
}
function Add-DqmTest {
    if((Get-FileHash -LiteralPath $module -Algorithm SHA256).Hash -ne $digest){throw '测试模块校验失败。'}
    if(Test-Path -LiteralPath $file){
        if(Test-DqmOwner){return}
        throw '检测到其他同名文件，已停止，未覆盖任何内容。'
    }
    [IO.File]::Copy($module,$file,$false)
    Set-Content -LiteralPath $owner -Value "$file|$digest" -Encoding UTF8
    if(!(Test-DqmOwner)){throw '安装校验失败，请检查测试模块。'}
}
if($Mode -eq 'Remove'){Remove-DqmTest;Publish-DqmStage 'clean';return}
if($Mode -eq 'Test'){
    $folder=Join-Path $root ('build\test-'+[guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $folder | Out-Null
    $file=Join-Path $folder 'DRAGON QUEST MONSTERS ４.bin'
    $owner=Join-Path $folder 'test.txt'
    Add-DqmTest
    if(!(Test-DqmOwner)){throw '模拟部署失败。'}
    Remove-DqmTest
    if(Test-Path -LiteralPath $file){throw '模拟清理失败。'}
    Install-DqmResident
    # .NET and PowerShell 7 also create UTF-8 markers without a BOM.
    # The launcher runs Windows PowerShell 5.1, whose default is the ANSI code page.
    [IO.File]::WriteAllText($owner,"$file|$digest|resident",[Text.UTF8Encoding]::new($false))
    if(!(Test-DqmOwner) -or !(Test-DqmResident)){throw '无法识别无 BOM 的 UTF-8 常驻安装记录。'}
    Close-DqmSession
    if(!(Test-DqmOwner) -or !(Test-DqmResident)){throw '常驻模块被误清理。'}
    Remove-Item -LiteralPath $file
    Install-DqmResident
    if(!(Test-DqmOwner)){throw '修复失败。'}
    Remove-DqmTest
    Set-Content -LiteralPath $file -Value 'previous-ci-build'
    $oldHash=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
    Set-Content -LiteralPath $owner -Value "$file|$oldHash|resident" -Encoding UTF8
    if((Test-DqmOwner) -or !(Test-DqmOwner -Previous)){throw '上版模块识别失败。'}
    Install-DqmResident
    if(!(Test-DqmOwner) -or !(Test-DqmResident)){throw '上版常驻升级失败。'}
    Remove-DqmTest
    Set-Content -LiteralPath $file -Value 'existing'
    $blocked=$false
    try{Add-DqmTest}catch{$blocked=$true}
    if(!$blocked -or (Get-Content -LiteralPath $file) -ne 'existing'){throw '冲突检测失败。'}
    Set-Content -LiteralPath $owner -Value "$file|$('0'*64)|resident" -Encoding UTF8
    if((Test-DqmOwner) -or (Test-DqmOwner -Previous)){throw '第三方同名文件误判。'}
    Remove-Item -LiteralPath $owner
    Remove-Item -LiteralPath $file
    if($Launcher){
        $cancel=Join-Path $folder 'cancel'
        if(Test-DqmCancel){throw '意外取消。'}
        [IO.File]::WriteAllText($cancel,'cancel')
        if(!(Test-DqmCancel)){throw '未收到取消请求。'}
        [IO.File]::Delete($cancel)
    }
    [IO.Directory]::Delete($folder,$false)
    Publish-DqmStage 'tested'
    Write-Host '隔离目录安装、清理、拒绝覆盖测试通过。'
    return
}
Publish-DqmStage 'check'
if($Mode -eq 'Run'){
    if(Get-DqmGame){throw '游戏已运行。请先保存并退出游戏，再从这里启动。'}
    if(Get-Process -Name 'DQM4-Overlay','DQM4-Feed' -ErrorAction SilentlyContinue){throw '请先关闭已打开的图鉴或助手。'}
    foreach($path in @('build\DQM4-Overlay.exe','data\species.tsv','data\recipes.tsv','data\stats.tsv','data\locations.tsv')){
        if(!(Test-Path -LiteralPath (Join-Path $root $path) -PathType Leaf)){throw "缺少 $path，请完整解压助手。"}
    }
}
Write-Host 'DQM4 Companion  |  Steam 单机测试' -ForegroundColor Cyan
& (Join-Path $root 'build\DQM4-Check.exe') $steam
if($LASTEXITCODE -ne 0){throw 'Steam 版本不匹配，暂停测试。'}
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne 'F9D52327658BADC373E139184B62E754379DE220B23F5DC63F2576F56A115A31'){
    throw '游戏程序已变化，请勿继续使用此测试版。'
}
if((Get-FileHash -LiteralPath $module -Algorithm SHA256).Hash -ne $digest){throw '提供端校验失败。'}
if((Test-Path -LiteralPath $file) -and !(Test-DqmOwner)){
    if(Test-DqmOwner -Previous){
        if($Mode -eq 'Install'){
            Write-Host '检测到本项目上版常驻模块，将在安装时自动替换为新版。' -ForegroundColor Cyan
        }else{
            Write-Host '检测到本项目上版模块。请保存后正常退出游戏，并在「设置」中选择「更新插件」或「卸载插件」。' -ForegroundColor Yellow
            if($Mode -eq 'Check'){Publish-DqmStage 'legacy';return}
            throw '旧模块尚未清理，未覆盖。'
        }
    }else{
        throw '游戏目录已有其他同名文件，已停止。'
    }
}
Write-Host '本机版本及模块文件检查通过。' -ForegroundColor Green
if($Mode -eq 'Check'){
    if((Test-DqmResident) -and !(Test-Path -LiteralPath $file)){Publish-DqmStage 'missing';return}
    Publish-DqmStage 'ready';return
}
if($Mode -eq 'Install'){
    Install-DqmResident
    Publish-DqmStage 'installed';return
}
if($Mode -eq 'Connect'){
    if(!(Test-DqmOwner)){throw '游戏未加载本目录管理的模块。请退出游戏后安装常驻模块。'}
    $running=Get-Process -Name 'DragonQuestMonsters4-Win64-Shipping' -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $exe} | Select-Object -First 1
    if(!$running){throw '请先用 Steam 启动游戏，进入标题界面后再连接。'}
    if(Get-Process -Name 'DQM4-Overlay' -ErrorAction SilentlyContinue){throw '已有助手或图鉴运行，请先关闭。'}
    $view=Start-Process -FilePath (Join-Path $root 'build\DQM4-Overlay.exe') -ArgumentList @('--attach',$running.Id) -WindowStyle Hidden -PassThru
    if($view.WaitForExit(400)){throw '助手未能启动，请重试。'}
    Publish-DqmStage 'playing'
    $view.WaitForExit()
    if(!$running.WaitForExit(500)){throw '助手已退出，点击「连接游戏」可重新打开。'}
    Publish-DqmStage 'finished';return
}
if((Test-DqmResident) -and !(Test-Path -LiteralPath $file)){throw '插件文件缺失，请在首页点「修复游戏插件」。'}
if(Get-DqmGame){throw '请先完全退出游戏。'}
if(Get-Process -Name 'DQM4-Overlay','DQM4-Feed' -ErrorAction SilentlyContinue){throw '请先关闭其他回放与助手窗口。'}
if(!$Launcher){
    Write-Host '仅限单机。游戏目录将临时添加测试模块，可能不兼容。退出后会自动清理。'
    if((Read-Host '按回车继续，输入其他内容取消') -ne ''){return}
}
if(Test-DqmCancel){Publish-DqmStage 'cancelled';return}
$client=$null
try {
    Add-DqmTest
    $client=Start-Process -FilePath (Join-Path $root 'build\DQM4-Overlay.exe') -WindowStyle Hidden -PassThru
    if($client.WaitForExit(400)){throw '助手启动失败。请检查是否已打开离线图鉴。'}
    if(Test-DqmCancel){Publish-DqmStage 'cancelled';return}
    Publish-DqmStage 'steam'
    try{Start-Process 'steam://rungameid/3681610'}catch{Publish-DqmStage 'manual'}
    $limit=(Get-Date).AddMinutes(3)
    while(!(Get-Process -Name 'DragonQuestMonsters4-Win64-Shipping' -ErrorAction SilentlyContinue)){
        if((Test-DqmCancel) -and !(Get-DqmGame)){Publish-DqmStage 'cancelled';return}
        if($client.HasExited){throw '助手提前退出，请重新启动。'}
        if((Get-Date) -ge $limit){throw '等待游戏超时。请检查 Steam 登录状态后重试。'}
        Start-Sleep -Milliseconds 400
    }
    Publish-DqmStage 'playing'
    Write-Host '进入原野后按 F10 打开菜单。'
    $interrupted=$false
    while(Get-DqmGame){
        if(!$interrupted -and $client.HasExited){
            Publish-DqmStage 'lost'
            $interrupted=$true
        }
        Start-Sleep -Seconds 1
    }
}finally{
    if($client -and !$client.HasExited){$client.Kill();[void]$client.WaitForExit(3000)}
    if(!(Get-DqmGame)){
        Close-DqmSession
    }else{throw '游戏仍在运行，保留模块。退出后请使用「清理模块」。'}
}
Publish-DqmStage 'finished'
