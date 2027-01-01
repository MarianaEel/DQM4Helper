# Run against the compiled launcher in an isolated folder. Never start a real launcher or game.
param([string]$Package)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Add-Type -AssemblyName System.Windows.Forms,System.IO.Compression,System.IO.Compression.FileSystem
[void][Reflection.Assembly]::Load([IO.File]::ReadAllBytes((Join-Path $root '原野手记.exe')))
$files=Get-Content -Encoding UTF8 -LiteralPath (Join-Path $root 'tools/package-files.txt')
$dir=Join-Path $root ('build\update-test-'+[guid]::NewGuid().ToString('N'))
$dst=Join-Path $dir "test [old] '版本"
$zip=Join-Path $dir 'update.zip'
function Write-Fixture([string[]]$names){
    $archive=[IO.Compression.ZipFile]::Open($zip,'Create')
    try{
        foreach($name in $names){
            $w=[IO.StreamWriter]::new($archive.CreateEntry($name).Open())
            try{$w.Write('new')}finally{$w.Dispose()}
        }
    }finally{$archive.Dispose()}
    return (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
}
function Test-Rejected([scriptblock]$operation){
    try{& $operation}catch{return}
    throw 'Invalid update accepted'
}
function Test-File([string]$name,[string]$value){
    if([IO.File]::ReadAllText((Join-Path $dst $name)) -cne $value){throw "Wrong content: $name"}
}
function Test-Original {
    Test-File '原野手记.exe' 'old'
    Test-File 'build/skills.txt' 'user'
    Test-File 'build/reserves.txt' 'user'
    Test-File 'build/profile.ini' 'user'
    Test-File 'build/profile-1.txt' 'user'
    Test-File 'build/save-0123456789abcdef.txt' 'user'
    Test-File 'build/ranch-save-0123456789abcdef.txt' 'snapshot'
    Test-File 'build/explore-0123456789abcdef.txt' 'places'
    foreach($item in $plans){Test-File $item 'plan'}
    Test-File 'build/field/THIRD_PARTY_LICENSES.txt' 'old'
    if([IO.File]::Exists((Join-Path $dst 'README.md'))){throw 'Partial install'}
    if([IO.Directory]::GetDirectories($dst,'.update-*').Length){throw 'Stale transaction'}
}
try{
    [void][IO.Directory]::CreateDirectory((Join-Path $dst 'build/field'))
    foreach($file in '原野手记.exe','build/field/THIRD_PARTY_LICENSES.txt'){
        [IO.File]::WriteAllText((Join-Path $dst $file),'old')
    }
    [IO.File]::WriteAllText((Join-Path $dst 'build/skills.txt'),'user')
    [IO.File]::WriteAllText((Join-Path $dst 'build/reserves.txt'),'user')
    [IO.File]::WriteAllText((Join-Path $dst 'build/profile.ini'),'user')
    [IO.File]::WriteAllText((Join-Path $dst 'build/profile-1.txt'),'user')
    [IO.File]::WriteAllText((Join-Path $dst 'build/save-0123456789abcdef.txt'),'user')
    [IO.File]::WriteAllText((Join-Path $dst 'build/ranch-save-0123456789abcdef.txt'),'snapshot')
    [IO.File]::WriteAllText((Join-Path $dst 'build/explore-0123456789abcdef.txt'),'places')
    $plans='build/trail-0123456789abcdef.txt','build/trail-slot1.txt','build/training-0123456789abcdef.txt','build/training-slot1.txt'
    $plans+='build/team-0123456789abcdef.txt','build/team-slot1.txt'
    $plans+='build/team-build-0123456789abcdef.txt','build/team-build-slot1.txt'
    foreach($item in $plans){[IO.File]::WriteAllText((Join-Path $dst $item),'plan')}
    $preferences='build/start-minimized.flag','build/close-to-tray.flag','build/follow-steam.flag'
    foreach($pref in $preferences){[IO.File]::WriteAllText((Join-Path $dst $pref),'1')}
    $version=[UpdatePackage]::Version
    $metadata=(Get-Item -LiteralPath (Join-Path $root '原野手记.exe')).VersionInfo
    if($metadata.ProductVersion -cne $version -or $metadata.FileVersion -ne ($version.Substring(1)+'.0')){throw 'Launcher version mismatch'}
    $name=[UpdatePackage]::ZipName($version)
    Test-Rejected { [UpdatePackage]::ZipName('v1.0.0/other') }
    foreach($bad in @(@($files[0]),($files+'../outside'),($files+'build/skills.txt'),($files+'build/reserves.txt'),($files+'build/profile.ini'),($files+'build/profile-1.txt'),($files+$files[0]))){
        $hash=Write-Fixture $bad
        Test-Rejected { [UpdatePackage]::Verify($zip,$hash) }
        [IO.File]::Delete($zip)
    }
    $hash=Write-Fixture $files
    if([UpdatePackage]::ParseChecksum("$hash  $name",$version) -ne $hash){throw 'Checksum parser'}
    Test-Rejected { [UpdatePackage]::ParseChecksum("$hash  other.zip",$version) }
    Test-Rejected { [UpdatePackage]::ParseChecksum('bad',$version) }
    Test-Rejected { [UpdatePackage]::Install($dst,$zip,('0'*64),$null) }
    Test-Original
    [UpdatePackage]::Verify($zip,$hash)
    $lock=[IO.File]::Open((Join-Path $dst $files[-1]),'Open','Read','None')
    try{Test-Rejected { [UpdatePackage]::Install($dst,$zip,$hash,$null) }}finally{$lock.Dispose()}
    Test-Original
    $script:restarted=$false
    Test-Rejected { [UpdatePackage]::Install($dst,$zip,$hash,[Action]{
        $script:restarted=$true
        throw 'restart failed'
    }) }
    if(!$script:restarted){throw 'Update did not reach restart'}
    Test-Original
    [UpdatePackage]::Install($dst,$zip,$hash,$null)
    foreach($file in $files){Test-File $file 'new'}
    Test-File 'build/skills.txt' 'user'
    Test-File 'build/reserves.txt' 'user'
    Test-File 'build/profile.ini' 'user'
    Test-File 'build/profile-1.txt' 'user'
    Test-File 'build/save-0123456789abcdef.txt' 'user'
    Test-File 'build/ranch-save-0123456789abcdef.txt' 'snapshot'
    Test-File 'build/explore-0123456789abcdef.txt' 'places'
    foreach($item in $plans){Test-File $item 'plan'}
    foreach($pref in $preferences){Test-File $pref '1'}
    if($Package){
        $path=(Resolve-Path -LiteralPath $Package).Path
        if([IO.Path]::GetFileName($path) -cne $name){throw 'Launcher and release versions differ'}
        $digest=[UpdatePackage]::ParseChecksum([IO.File]::ReadAllText($path+'.sha256'),$version)
        [UpdatePackage]::Verify($path,$digest)
        [UpdatePackage]::Install($dst,$path,$digest,$null)
        Test-File 'build/skills.txt' 'user'
        Test-File 'build/reserves.txt' 'user'
        Test-File 'build/profile.ini' 'user'
        Test-File 'build/save-0123456789abcdef.txt' 'user'
        Test-File 'build/ranch-save-0123456789abcdef.txt' 'snapshot'
        foreach($item in $plans){Test-File $item 'plan'}
        foreach($pref in $preferences){Test-File $pref '1'}
        foreach($file in '原野手记.exe','data/skill_sources.tsv','data/ability_effects.tsv','build/DQM4-Overlay.exe'){
            if((Get-FileHash -LiteralPath (Join-Path $dst $file)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $root $file)).Hash){
                throw "Installed file differs: $file"
            }
        }
        Write-Output "Release $name verified and installed in isolation"
    }
    Write-Output "Updater $version OK: manifest, checksum, locked file, restart rollback, install and user data"
}finally{
    if([IO.Directory]::Exists($dir)){[IO.Directory]::Delete($dir,$true)}
}
