// Run with OfflineWindows.ps1, which stages an empty local profile and both
// shipping executables. Exercise the actual buttons and context-menu handler.
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

static class OfflineWindows {
    const BindingFlags Private=BindingFlags.NonPublic|BindingFlags.Instance;
    static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
    static readonly string Overlay=Path.Combine(Root,@"build\DQM4-Overlay.exe");
    static readonly Type Journal=Assembly.LoadFrom(Path.Combine(Root,"原野手记.exe")).GetType("Journal",true);
    static readonly EventWaitHandle Wake=new EventWaitHandle(false,EventResetMode.AutoReset);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string cls,string name);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr hwnd,uint msg,IntPtr wp,IntPtr lp);
    static IntPtr Book {get{return FindWindow("DQM4Control","DQM4 原野助手");}}
    static IntPtr Tree {get{return FindWindow("DQM4TrailDesk",null);}}
    static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
    static T Get<T>(Form f,string name){return (T)Journal.GetField(name,Private).GetValue(f);}
    static void Set(Form f,string name,object value){Journal.GetField(name,Private).SetValue(f,value);}
    static void Until(Func<bool> done,string what){
        var time=Stopwatch.StartNew();
        do{
            Application.DoEvents();
            if(done())return;
            Thread.Sleep(15);
        }while(time.ElapsedMilliseconds<15000);
        throw new TimeoutException(what);
    }
    static Form Home(){
        var f=(Form)Activator.CreateInstance(Journal,Private,null,new object[]{Wake,"--preview-fallback"},null);
        Get<System.Windows.Forms.Timer>(f,"poll").Stop();
        Get<CheckBox>(f,"closeToTray").Checked=true;
        // Also release our child if a check fails before normal shutdown.
        f.Disposed+=delegate{
            var stop=Get<EventWaitHandle>(f,"bookExit");
            if(stop!=null)stop.Set();
        };
        f.Opacity=0;f.ShowInTaskbar=false;f.Show();
        Application.DoEvents();
        return f;
    }
    static ToolStripItem ExitItem(Form f){
        var menu=Get<NotifyIcon>(f,"tray").ContextMenuStrip;
        typeof(ContextMenuStrip).GetMethod("OnOpening",Private).Invoke(menu,new object[]{new CancelEventArgs()});
        return menu.Items[1];
    }
    static void Open(Form f,string label){
        foreach(Control c in f.Controls)if(c is Button && c.Text==label){
            Check(c.Enabled && c.Visible,label+" unavailable");
            ((Button)c).PerformClick();
            Check(Get<bool>(f,"busy"),label+" did not start");
            return;
        }
        throw new Exception(label+" missing");
    }
    static Process VisibleChild(bool tree){
        Until(()=>Book!=IntPtr.Zero && IsWindowVisible(tree?Tree:Book),"opening "+(tree?"tree":"journal"));
        uint pid,owner;
        GetWindowThreadProcessId(Book,out pid);
        GetWindowThreadProcessId(tree?Tree:Book,out owner);
        var p=Process.GetProcessById((int)pid);
        Check(owner==pid && String.Equals(p.MainModule.FileName,Overlay,StringComparison.OrdinalIgnoreCase),
              "refusing to interact with an unrelated helper");
        // GetProcessById opens a transient handle. Keep an owned handle
        // while the child is alive so .NET Framework can read its exit code.
        Check(p.Handle!=IntPtr.Zero,"offline child process handle");
        Check(!IsWindowVisible(tree?Book:Tree),"two offline windows visible");
        return p;
    }
    static void Exit(Form f){
        var item=ExitItem(f);
        Check(item.Enabled,"exit disabled");
        bool offline=Get<bool>(f,"busy");
        Check(item.Text.Contains("离线窗口")==offline,"exit caption does not match scope");
        item.PerformClick();
        if(offline)Check(!ExitItem(f).Enabled,"second exit before cleanup");
        Until(()=>f.IsDisposed,"launcher did not exit");
        Check(Book==IntPtr.Zero && Tree==IntPtr.Zero,"leftover window");
    }
    static void Gate(){
        using(var f=Home()){
            var stale=ExitItem(f);
            Check(stale.Enabled,"idle exit disabled");
            Set(f,"busy",true);
            foreach(var task in new[]{"Run","Connect","Install","Remove","Check","Book"}){
                Set(f,"mode",task);
                stale.PerformClick();
                Check(!f.IsDisposed && !ExitItem(f).Enabled,"unsafe exit during "+task);
            }
            Set(f,"busy",false);
            foreach(var state in new[]{"playing","updatingApp"}){
                Set(f,state,true);Check(!ExitItem(f).Enabled,"unsafe exit during "+state);Set(f,state,false);
            }
            Exit(f);
        }
        Console.WriteLine("PASS idle exit, protected operations and stale menu");
    }
    static void CloseAndReopen(){
        using(var f=Home()){
            Open(f,"我的队伍");
            using(var p=VisibleChild(true)){
                Check(PostMessage(Tree,0x10,IntPtr.Zero,IntPtr.Zero),"WM_CLOSE");
                Until(()=>{Check(!IsWindowVisible(Book),"unexpected dex after X");return !Get<bool>(f,"busy");},"tree close");
                Check(p.HasExited && p.ExitCode==0 && !f.IsDisposed && f.Visible,"tree X closed the launcher");
            }
            Open(f,"图鉴大全");
            using(var p=VisibleChild(false)){
                Open(f,"我的队伍");
                Until(()=>IsWindowVisible(Tree) && !IsWindowVisible(Book),"journal to tree");
                Check(PostMessage(Tree,0x104,(IntPtr)0x79,IntPtr.Zero),"F10");
                Until(()=>!Get<bool>(f,"busy"),"F10 did not close the session");
                Check(p.HasExited && p.ExitCode==0 && !f.IsDisposed,"F10 closed the launcher");
            }
            Exit(f);
        }
        Console.WriteLine("PASS X, reopen, journal to tree, F10");
    }
    static void Tray(){
        using(var f=Home()){Open(f,"我的队伍");Exit(f);}
        Console.WriteLine("PASS tray exit during startup");
        foreach(string label in new[]{"我的队伍","培养计划","图鉴大全","小徽章探索"}){
            using(var f=Home()){
                Open(f,label);
                using(var p=VisibleChild(label=="我的队伍" || label=="培养计划")){
                    f.Close();
                    Check(!f.IsDisposed && !f.Visible && !p.HasExited,"launcher X did not minimize");
                    Exit(f);
                    Check(p.HasExited && p.ExitCode==0,"offline process left behind");
                }
            }
            Console.WriteLine("PASS tray exit from "+label);
        }
    }
    static void LineupSummary(){
        string build=Path.Combine(Root,"build");
        File.WriteAllText(Path.Combine(build,"profile.ini"),"DQM4-profile-v2 slot 1");
        File.WriteAllText(Path.Combine(build,"ranch-1.txt"),"DQM4-26482399 2026 12 31 1 0 1\n10263 3 1\nUNITS 1\nUNIT 12 10263 1 1 16 3 50 \"\" 1 \"吐息至尊\" 100\n");
        File.WriteAllText(Path.Combine(build,"lineup-slot1.txt"),"LINEUP2 1\n12 10263 1 0 0 8 \"\" 10320 1 160 \"灼热之焰\" 0 10320 0 0 1 \"吐息至尊\" 0\n");
        using(var f=Home()){
            var status=Get<Label>(f,"summary").Text;
            Check(status.Contains("主力 1 名") && status.Contains("培养计划 1 项") && status.Contains("已同步 1 只"),"save summary");
            Exit(f);
        }
        Console.WriteLine("PASS active lineup and training plan counts");
    }
    [STAThread] static int Main(){
        try{
            Check(File.Exists(Path.Combine(Root,"isolated-test")),"run OfflineWindows.ps1");
            Environment.SetEnvironmentVariable("LOCALAPPDATA",Path.Combine(Root,"local"));
            Console.OutputEncoding=System.Text.Encoding.UTF8;
            Application.EnableVisualStyles();
            Check(Book==IntPtr.Zero && Tree==IntPtr.Zero,"close the existing helper first");
            Gate();CloseAndReopen();Tray();LineupSummary();
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
        finally{Wake.Dispose();}
    }
}
