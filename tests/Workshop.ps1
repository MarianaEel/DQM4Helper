# Run after build.cmd workshop. Only the temporary fixture is opened.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$stage = Join-Path $root ('build\team-window-' + [Guid]::NewGuid().ToString('N'))
$work = Join-Path $stage 'build'
New-Item -ItemType Directory -Path $work -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $root '配队助手.exe') -Destination $stage
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination $stage -Recurse
$overlay = Join-Path $root 'build\DQM4-Overlay.exe'
if(Test-Path -LiteralPath $overlay){Copy-Item -LiteralPath $overlay -Destination $work}
$stock = Join-Path $work 'ranch-1.txt'
$profile = Join-Path $work 'profile.ini'
$target = Join-Path $work 'team-build-slot1.txt'
$lineup = Join-Path $work 'lineup-slot1.txt'
$trail = Join-Path $work 'trail-slot1.txt'
$copy = Join-Path $work 'team-workshop\trail-slot1.txt'
$utf8 = New-Object System.Text.UTF8Encoding($false)
[IO.File]::WriteAllText($profile, "DQM4-profile-v2 slot 1", $utf8)
$sample = @'
DQM4-26482399 2026 12 31 1 0 2
10006 3 1
10263 3 1
UNITS 2
UNIT 11 10006 1 1 18 2 30 "" 1 "大力士" 0
UNIT 12 10263 1 1 16 3 50 "" 1 "气息" 3
'@
[IO.File]::WriteAllText($stock, $sample, $utf8)
$route = "TRAIL2 3 1 0 0 0 0" + [Environment]::NewLine + @'
10029 -1 0 "配种" "" 1 "攻击力提升３" 0
10132 0 0 "使用牧场个体" "" 1 "攻击力提升３" 0
10208 0 0 "使用牧场个体" "" 0 0
'@
[IO.File]::WriteAllText($trail,$route,$utf8)
Add-Type -TypeDefinition @'
using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;
public static class TeamWindowTest {
    [DllImport("user32")] static extern bool SetProcessDPIAware();
    static TeamWindowTest(){SetProcessDPIAware();}
    [DllImport("user32", CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string name, string caption);
    [DllImport("user32", CharSet=CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr parent,IntPtr previous,string name,string caption);
    [DllImport("user32")] static extern bool IsWindowVisible(IntPtr view);
    [DllImport("user32", EntryPoint="SendMessageTimeoutW",CharSet=CharSet.Unicode)] static extern IntPtr SendText(IntPtr handle,int msg,IntPtr wp,string text,int flags,int timeout,out IntPtr result);
    [DllImport("user32")] static extern uint GetWindowThreadProcessId(IntPtr handle, out uint pid);
    [DllImport("user32")] static extern bool GetClientRect(IntPtr handle, out Rect rect);
    [DllImport("user32")] static extern uint GetDpiForWindow(IntPtr handle);
    [DllImport("user32")] static extern IntPtr SendMessageTimeout(IntPtr handle, int msg, IntPtr wp, IntPtr lp,
        int flags, int timeout, out IntPtr result);
    [StructLayout(LayoutKind.Sequential)] struct Rect { public int x,y,w,h; }
    public static IntPtr Wait(Process p,string windowClass) {
        for(int i=0;i<120;i++){
            if(p.HasExited)throw new Exception("Exited before opening " + p.ExitCode);
            IntPtr view=FindWindow(windowClass, null);
            uint id;
            if(view!=IntPtr.Zero && GetWindowThreadProcessId(view,out id)!=0 && id==p.Id){
                // The overlay uses the console subsystem. A synchronous paint also works there.
                Send(view,15,0,0);
                return view;
            }
            Thread.Sleep(100);
        }
        throw new Exception("Workshop missing");
    }
    public static void Send(IntPtr view,int msg,int wp,int lp){
        IntPtr result;
        if(SendMessageTimeout(view,msg,(IntPtr)wp,(IntPtr)lp,2,8000,out result)==IntPtr.Zero)
            throw new Exception("Workshop message timed out");
    }
    public static void Click(IntPtr view,int x,int y){
        Rect r;
        if(!GetClientRect(view,out r))throw new Exception("Client rect missing");
        double z=Math.Min(GetDpiForWindow(view)/96.0, Math.Min(r.w/1024.0,r.h/600.0));
        int px=(int)((x<0?r.w:0)+x*z),py=(int)((y<0?r.h:0)+y*z);
        Console.WriteLine("Workshop {0} x {1}, scale {2} click {3} {4}",r.w,r.h,z,px,py);
        int pos=px+(py<<16);
        Send(view,0x201,1,pos); Send(view,0x202,0,pos); Send(view,15,0,0);
    }
    public static bool Exists(){return FindWindow("DQM4WorkshopDesk",null)!=IntPtr.Zero;}
    public static void Search(IntPtr view,string query){
        IntPtr field=IntPtr.Zero,result;
        while((field=FindWindowEx(view,field,"Edit",null))!=IntPtr.Zero)if(IsWindowVisible(field)){
            if(SendText(field,12,IntPtr.Zero,query,2,8000,out result)==IntPtr.Zero)throw new Exception("Search timed out");
            Send(view,15,0,0);return;
        }
        throw new Exception("Plan search not shown");
    }
    public static void Journal(IntPtr view,int x,int y){
        Rect r;
        if(!GetClientRect(view,out r))throw new Exception("Client rect missing");
        double z=Math.Min(GetDpiForWindow(view)/96.0,Math.Min(r.w/1024.0,r.h/600.0));
        int pad=Math.Max(24,((int)(r.w/z)-1230)/2);
        Click(view,x<0?x-pad:x+pad,y);
    }
}
'@
if([TeamWindowTest]::Exists()){throw 'A workshop is already open.'}
$previousExit = $env:DQM4_BOOK_EXIT
$previousLocal = $env:LOCALAPPDATA
$env:LOCALAPPDATA = Join-Path $stage 'local'
try {
    foreach ($pass in 1,2,3,4,5) {
        $env:DQM4_BOOK_EXIT = 'Local\DQM4.WorkshopTest.' + [Guid]::NewGuid().ToString('N')
        $signal = [Threading.EventWaitHandle]::new($false,[Threading.EventResetMode]::ManualReset,$env:DQM4_BOOK_EXIT)
        $child = $null
        $peer = $null
        try {
            $launch = @{}
            if($pass -eq 3){$launch.ArgumentList = '--tree'}
            if($pass -eq 4){
                $sample = $sample.Replace('"气息" 3','"吐息至尊" 100')
                [IO.File]::WriteAllText($stock,$sample,$utf8)
            }
            $child = Start-Process -FilePath (Join-Path $stage '配队助手.exe') -WorkingDirectory $stage -WindowStyle Hidden -PassThru @launch
            $desk = [TeamWindowTest]::Wait($child,'DQM4WorkshopDesk')
            if($pass -lt 3){
                if(Test-Path -LiteralPath (Join-Path $work 'lineup-slot1.txt')){throw 'Implicit lineup import'}
                [TeamWindowTest]::Journal($desk,-146,-28)
            }
            if($pass -eq 1) {
                if(Test-Path -LiteralPath $target){throw 'Implicit save'}
                # Start both windows with no target. A cancel action in the
                # other process only exists after its timer sees the save.
                if(Test-Path -LiteralPath (Join-Path $work 'DQM4-Overlay.exe')){
                    $peer = Start-Process -FilePath (Join-Path $work 'DQM4-Overlay.exe') -ArgumentList '--party' -WorkingDirectory $stage -WindowStyle Hidden -PassThru
                    $peerDesk = [TeamWindowTest]::Wait($peer,'DQM4TrailDesk')
                }
                [TeamWindowTest]::Click($desk,-90,-33)
                if(!(Test-Path -LiteralPath $target)){throw 'Target not written'}
                $saved = [IO.File]::ReadAllText($target)
                if(!$saved.StartsWith('DQM4-TEAM-1 1')){throw 'Unexpected target'}
                if($peer){
                    $timer = [Diagnostics.Stopwatch]::StartNew()
                    do {
                        Start-Sleep -Milliseconds 250
                        [TeamWindowTest]::Click($peerDesk,104,-88)
                        $cancelled = [IO.File]::ReadAllText($target).StartsWith('DQM4-TEAM-1 0')
                    } while(!$cancelled -and $timer.ElapsedMilliseconds -lt 8000)
                    if(!$cancelled){throw 'The open journal missed the workshop save'}
                    [TeamWindowTest]::Click($peerDesk,104,-88)
                    if([IO.File]::ReadAllText($target) -cne $saved){throw 'Peer undo failed'}
                    Write-Output 'PASS workshop to open journal: live target refresh, cancel and undo'
                }
                $sample = $sample.Replace('"大力士" 0','"大力士" 3')
                [IO.File]::WriteAllText($stock,$sample,$utf8)
                [TeamWindowTest]::Send($desk,0x100,0x74,0)
                [TeamWindowTest]::Send($desk,15,0,0)
            } elseif($pass -eq 2) {
                # On restart, the saved target can be cancelled and restored.
                [TeamWindowTest]::Click($desk,104,-88)
                if(![IO.File]::ReadAllText($target).StartsWith('DQM4-TEAM-1 0')){throw 'Saved target not restored'}
                [TeamWindowTest]::Click($desk,104,-88)
            } elseif($pass -eq 4) {
                [TeamWindowTest]::Journal($desk,-85,98)
                $import = [IO.File]::ReadAllText($lineup)
                if(!$import.StartsWith('LINEUP2 2') -or !$import.Contains('12 10263 1 ')){throw 'Party was not imported'}
                [TeamWindowTest]::Journal($desk,-139,245)
                [TeamWindowTest]::Journal($desk,65,-87)
                [TeamWindowTest]::Search($desk,'烈焰怪')
                [TeamWindowTest]::Journal($desk,126,221)
                [TeamWindowTest]::Journal($desk,-81,-87)
                if([IO.File]::ReadAllText($lineup) -cne $import){throw 'Main member used without consent'}
                [TeamWindowTest]::Journal($desk,-100,413)
                $approved = [IO.File]::ReadAllText($lineup)
                if(!$approved.Contains('10320 1 160 "灼热之焰"') -or !$approved.Contains('吐息至尊')){throw 'Missing approved transfer'}
                $sample = $sample.Replace('12 10263 1 1','12 10263 3 1')
                [IO.File]::WriteAllText($stock,$sample,$utf8)
                [TeamWindowTest]::Send($desk,0x100,0x74,0)
                [TeamWindowTest]::Send($desk,15,0,0)
                if([IO.File]::ReadAllText($lineup) -cne $approved){throw 'Trainees changed the saved party'}
            } elseif($pass -eq 5) {
                [TeamWindowTest]::Journal($desk,325,29)
                [TeamWindowTest]::Journal($desk,-52,218)
                [TeamWindowTest]::Journal($desk,-89,413)
                if([IO.File]::ReadAllText($lineup) -cne $import){throw 'Plan removal changed the main party'}
                Write-Output 'PASS lineup import, Chinese search, confirmation, roster refresh, reopen, removal'
            } else {
                [TeamWindowTest]::Send($desk,0x100,0x74,0)
                [TeamWindowTest]::Send($desk,15,0,0)
            }
            if([IO.File]::ReadAllText($trail) -cne $route -or [IO.File]::ReadAllText($copy) -cne $route){
                throw 'The pinned tree was not preserved'
            }
            if([IO.File]::ReadAllText($target) -cne $saved){throw 'Unexpected change to the team'}
            if([IO.File]::ReadAllText($stock) -cne $sample -or [IO.File]::ReadAllText($profile) -cne 'DQM4-profile-v2 slot 1'){
                throw 'Snapshot or profile was modified'
            }
        } finally {
            $null = $signal.Set()
            if($child -and !$child.WaitForExit(10000)){throw 'Workshop did not exit'}
            if($peer -and (!$peer.WaitForExit(10000) -or $peer.ExitCode -ne 0)){throw 'Journal did not exit normally'}
            $signal.Dispose()
        }
        if($child.ExitCode -ne 0){throw "Abnormal exit $($child.ExitCode)"}
    }
    Write-Output 'PASS standalone workshop launch, explicit save, F5, restart, cancel, undo and pinned tree preview'
} finally {
    $env:DQM4_BOOK_EXIT = $previousExit
    $env:LOCALAPPDATA = $previousLocal
}
