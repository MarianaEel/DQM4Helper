# Exercise the exact resolver in the built launcher without a Steam installation.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Add-Type -AssemblyName System.Windows.Forms
$asm=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes((Join-Path $root '原野手记.exe')))
$type=$asm.GetType('Journal',$true)
$find=$type.GetMethod('Candidates',[Reflection.BindingFlags]'NonPublic,Static')
$load=$type.GetMethod('ReadArt',[Reflection.BindingFlags]'NonPublic,Static')
$resource=$type.GetMethod('Embedded',[Reflection.BindingFlags]'NonPublic,Static')
$pic=$resource.Invoke($null,[string[]]@('journal.meadow.png'))
if(!$pic -or $pic.Width -lt 848){throw 'Missing bundled fallback'}
$pic.Dispose()
$cache=Join-Path $root ('build\art-'+[guid]::NewGuid().ToString('N'))
$folder=Join-Path $cache ('3681610\'+('a'*40))
[void][IO.Directory]::CreateDirectory($folder)
$valid=Join-Path $folder 'library_hero.jpg'
$old=Join-Path $cache '3681610_logo.png'
$bad=Join-Path $cache '3681610_library_hero.jpg'
try{
    if($find.Invoke($null,[string[]]@($cache,'logo.png')) | Where-Object {Test-Path -LiteralPath $_}){throw 'False match'}
    $image=[Drawing.Bitmap]::new(120,40)
    $image.Save($valid,[Drawing.Imaging.ImageFormat]::Jpeg)
    $image.Save($old,[Drawing.Imaging.ImageFormat]::Png)
    $image.Dispose()
    [IO.File]::WriteAllText($bad,'Not a valid jpg even though the file is nonempty.')
    [IO.File]::SetLastWriteTimeUtc($bad,[datetime]::UtcNow.AddMinutes(5))
    if($null -ne $load.Invoke($null,[string[]]@($bad))){throw 'Invalid image accepted'}
    foreach($name in 'library_hero.jpg','logo.png'){
        $found=$false
        foreach($path in $find.Invoke($null,[string[]]@($cache,$name))){
            $pic=$load.Invoke($null,[string[]]@($path))
            if(!$pic){continue}
            $found=$pic.Width -eq 120 -and $pic.Height -eq 40
            $pic.Dispose()
            break
        }
        if(!$found){throw "Failed to resolve $name"}
    }
    Write-Output 'Artwork OK: bundled fallback, empty cache, hashed cache, legacy logo and corrupt newer file'
}finally{
    foreach($file in $valid,$old,$bad){[IO.File]::Delete($file)}
    [IO.Directory]::Delete($folder)
    [IO.Directory]::Delete((Split-Path -Parent $folder))
    [IO.Directory]::Delete($cache)
}
