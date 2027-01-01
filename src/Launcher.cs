using System;
using System.IO;
using System.Text;
using System.Drawing;
using System.Diagnostics;
using System.Threading;
using System.Windows.Forms;
using System.Drawing.Drawing2D;
using System.Runtime.InteropServices;

sealed partial class Journal : Form {
    static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
    static readonly Color Ink=Color.FromArgb(16,22,34), PanelInk=Color.FromArgb(29,39,56),
        Gold=Color.FromArgb(255,206,130),Soft=Color.FromArgb(184,188,206),Paper=Color.FromArgb(247,247,250);
    static string At(string path){return Path.Combine(Root,path);}
    readonly Button play,book,check,clean,temporary,shortcut,cacheArt,install,displaySettings,explore;
    readonly Label status,summary,module;
    readonly CheckBox minimizeOnStart,closeToTray,followSteam;
    CheckBox Preference(string title,string flag,int x,int y,int width){
        string path=At(@"build\"+flag+".flag");
        var box=new PreferenceBox{
            Text=title,Checked=File.Exists(path),Bounds=new Rectangle(x,y,width,32),
            Font=Face(15,false),ForeColor=Paper,BackColor=PanelInk,
            Cursor=Cursors.Hand,UseVisualStyleBackColor=false
        };
        box.Click+=delegate{
            try{
                if(box.Checked){
                    Directory.CreateDirectory(At("build"));
                    File.WriteAllText(path,"1");
                }else File.Delete(path);
            }catch(IOException){PreferenceFailed(box,path);return;}
            catch(UnauthorizedAccessException){PreferenceFailed(box,path);return;}
            if(box==followSteam)lastPid=0;
            status.ForeColor=Soft;
            status.Text=box==minimizeOnStart?(box.Checked?"下次启动手记时会最小化到任务栏。":"下次启动手记时会显示首页。"):
                box==closeToTray?(box.Checked?"双击托盘图标可展开手记。右键「退出手记」会一并关闭离线窗口。":"手记空闲时，关闭窗口即可退出。"):
                box.Checked?"手记运行时，从 Steam 启动游戏也能用原野助手。":"以后从 Steam 启动游戏，可在首页点「连接游戏」。";
        };
        Controls.Add(box);
        return box;
    }
    void PreferenceFailed(CheckBox box,string path){
        box.Checked=File.Exists(path);
        Problem("设置未保存，请检查手记目录的写入权限。");
    }
    readonly EventWaitHandle playRequest=new EventWaitHandle(false,EventResetMode.AutoReset,@"Local\DQM4.Journal.Run");
    readonly EventWaitHandle bookRequest=new EventWaitHandle(false,EventResetMode.AutoReset,@"Local\DQM4.Journal.Book");
    bool resident,quit,missing,gameRunning;
    bool NeedsSetup {get{return !resident || missing;}}
    bool FollowGame {get{return !NeedsSetup && followSteam.Checked && !quick;}}
    bool Browsing {get{return !closingBook && ((mode=="Book" && busy) || playing);}}
    // The offline book may be showing the journal, the tree or a nested tool.
    // Give only the process we launched a signal, including during startup.
    EventWaitHandle bookExit;
    bool closingBook;
    static string BookExitName(string token){return @"Local\DQM4.Journal.Book.Exit."+token;}
    bool CanExitFromTray {get{return !updatingApp && !closingBook && !playing &&
        (!busy || (mode=="Book" && bookExit!=null));}}
    void ExitFromTray(){
        // The operation may have changed while the context menu was open.
        if(!CanExitFromTray)return;
        if(!busy){quit=true;Close();return;}
        closingBook=true;
        bookExit.Set();
        status.Text="正在关闭离线窗口并退出手记…";
        SetActions();
    }
    void Guide(){
        if(!busy){
            play.Text=missing?"修复游戏插件":!resident?"安装游戏插件":gameRunning?"连接游戏":"启动游戏与助手";
            AcceptButton=maintenance || NeedsSetup?null:play;
        }
        module.Text=missing?"插件文件缺失":resident?"已安装游戏插件":"未安装游戏插件";
        module.ForeColor=NeedsSetup?Gold:Color.FromArgb(121,223,194);
        install.Text=missing?"修复插件":resident?"更新插件":"安装插件";
        if(explore!=null)explore.Text=playing?"附近与探索":"小徽章探索";
        SetActions();
        Invalidate(true);
    }
    void SetActions(){
        bool idle=!busy && !updatingApp;
        foreach(Control c in Controls){
            Tile tile=c as Tile;
            if(tile!=null && !tile.system)
                tile.Enabled=idle || (!updatingApp && Browsing && (tile.navigation || tile==manage || tile==displaySettings));
        }
        minimizeOnStart.Enabled=closeToTray.Enabled=!updatingApp;
        followSteam.Enabled=!NeedsSetup && !updatingApp;
        temporary.Visible=!maintenance && !resident && !gameRunning && !busy;
        play.Enabled=idle?(!gameRunning || !NeedsSetup):!updatingApp && (canCancel || playing);
        clean.Visible=maintenance && resident;
        clean.Enabled=idle && resident && !gameRunning;
        shortcut.Enabled=idle && !missing;
        updateBtn.Enabled=idle && !checkingUpdate;
        install.Enabled=idle && !gameRunning;
        cacheArt.Enabled=idle && !cachingPortraits;
        updateBtn.Visible=maintenance || hasUpdate;
    }
    void ConfirmInstall(){
        if(busy)return;
        if(GameId()!=0){Problem("请先保存并完全退出游戏，再安装插件。安装后需要重新启动游戏。");return;}
        string message=(missing?"确认修复游戏插件吗？":resident?"确认用手记附带的版本更新游戏插件吗？":"要安装游戏插件吗？")+
            "\r\n\r\n仅限单机使用。手记会在游戏 Win64 目录中放置 winhttp.dll，可在「设置」中卸载。"+
            (resident?"":"\r\n\r\n只想试一次？取消后在首页选择「临时启动」。");
        if(MessageBox.Show(this,message,missing?"修复游戏插件":resident?"更新游戏插件":"安装游戏插件",MessageBoxButtons.OKCancel,
            MessageBoxIcon.Information,MessageBoxDefaultButton.Button2)==DialogResult.OK)Begin("Install");
    }
    void StartGame(bool direct){
        gameRunning=GameId()!=0;
        if(missing && direct){Problem("插件文件缺失，请先在首页修复游戏插件。");return;}
        if(NeedsSetup && gameRunning){
            Guide();Problem("请先退出游戏，再安装插件或临时启动。");return;
        }
        if(!direct && NeedsSetup){ConfirmInstall();return;}
        Begin(gameRunning?"Connect":"Run");
    }
    int ticks,lastPid;
    static int GameId(){
        int id=0;
        foreach(var p in Process.GetProcessesByName("DragonQuestMonsters4-Win64-Shipping"))using(p){id=p.Id;}
        return id;
    }
    static long StockMinute(string file){
        if(!File.Exists(file))return 0;
        using(var stream=new StreamReader(file)){
            string[] parts=(stream.ReadLine()??"").Split(' ');
            int y,m,d,h,min,n;
            if(parts.Length!=7 || parts[0]!="DQM4-26482399" || !Int32.TryParse(parts[1],out y) ||
                !Int32.TryParse(parts[2],out m) || !Int32.TryParse(parts[3],out d) ||
                !Int32.TryParse(parts[4],out h) || !Int32.TryParse(parts[5],out min) ||
                !Int32.TryParse(parts[6],out n) || n<1 || y<2020 || y>9999 || m<1 || m>12 ||
                d<1 || d>31 || h<0 || h>23 || min<0 || min>59)return 0;
            return (((y*100L+m)*100+d)*100+h)*100+min;
        }
    }
    static string StockPath(string local,string shared){
        string profile=Path.Combine(local,"profile.ini"),active=Path.Combine(shared,"profile.ini");
        string[] pf=File.Exists(profile)?File.ReadAllText(profile).Trim().Split(' '):new string[0];
        string[] remote=File.Exists(active)?File.ReadAllText(active).Trim().Split(' '):new string[0];
        bool manual=pf.Length>=2 && (pf[0]=="DQM4-profile-v1" || (pf[0]=="DQM4-profile-v2" && pf[1]=="slot"));
        string hash=AutoHash(remote);
        if(hash==null || (manual && File.GetLastWriteTimeUtc(profile)>File.GetLastWriteTimeUtc(active))){
            hash=AutoHash(pf);
            if(hash==null){
                int i=pf.Length>0 && pf[0]=="DQM4-profile-v1"?1:2;
                string slot=manual && pf.Length>i?pf[i]:"";
                return Path.Combine(local,slot=="1" || slot=="2" || slot=="3"?"ranch-"+slot+".txt":"ranch.txt");
            }
        }
        string name="ranch-save-"+hash+".txt";
        string here=Path.Combine(local,name),there=Path.Combine(shared,name);
        long a=StockMinute(here),b=StockMinute(there);
        if(a!=b)return a>b?here:there;
        return File.GetLastWriteTimeUtc(here)>File.GetLastWriteTimeUtc(there)?here:there;
    }
    static string AutoHash(string[] fields){
        ulong id;
        return fields.Length>=3 && fields[0]=="DQM4-profile-v2" && fields[1]=="auto" && fields[2].Length==16 &&
            UInt64.TryParse(fields[2],System.Globalization.NumberStyles.AllowHexSpecifier,null,out id) && id!=0?fields[2]:null;
    }
    static string LineupCaption(string stock){
        // Inventory can come from the shared cache. Plans always belong to
        // this installation and the exact active save (including manual slots).
        string file=Path.GetFileNameWithoutExtension(stock),key;
        if(file.StartsWith("ranch-save-"))key=file.Substring("ranch-save-".Length);
        else if(file.StartsWith("ranch-"))key="slot"+file.Substring("ranch-".Length);
        else return "";
        string path=At(@"build\lineup-"+key+".txt");
        if(!File.Exists(path) || new FileInfo(path).Length>131072)return "";
        string[] rows=File.ReadAllLines(path);
        if(rows.Length<2 || rows.Length>5)return "";
        string[] header=rows[0].Split(' ');
        int count,plans=0;
        if(header.Length!=2 || (header[0]!="LINEUP1" && header[0]!="LINEUP2") ||
           !Int32.TryParse(header[1],out count) || count!=rows.Length-1)return "";
        for(int i=1;i<rows.Length;i++){
            string[] slot=rows[i].Split(' ');
            int kind;
            if(slot.Length<6 || !Int32.TryParse(slot[5],out kind))return "";
            if(kind>0)plans++;
        }
        return "主力 "+count+" 名     /     培养计划 "+plans+" 项";
    }
    void RefreshHome(){
        try{
            string file=At(@"build\session-owner.txt");
            string mark=File.Exists(file)?File.ReadAllText(file).Trim():"";
            resident=mark.EndsWith("|resident");
            missing=resident && !File.Exists(mark.Split('|')[0]);
            gameRunning=GameId()!=0;
            Guide();
            string stock=StockPath(At("build"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"DQM4Helper","Ranch"));
            string progress="牧场等待首次同步";
            if(File.Exists(stock)){
                string[] rows=File.ReadAllLines(stock);
                int caught=0,known=0,total=0,units=0;
                if(rows.Length>1 && rows[0].StartsWith("DQM4-26482399 ") && rows[0].Split(' ').Length==7 && Int32.TryParse(rows[0].Split(' ')[6],out total) && total>=1 && total<=rows.Length-1){
                    for(int i=1;i<=total;i++){
                        string[] parts=rows[i].Split(' ');
                        if(parts.Length!=3 || parts[1]=="0")continue;
                        known++;if(parts[1]=="3")caught++;
                    }
                    if(rows.Length>total+1 && rows[total+1].StartsWith("UNITS ")){
                        Int32.TryParse(rows[total+1].Substring(6).Trim(),out units);
                    }
                    string statusLine=LineupCaption(stock);
                    if(statusLine=="")statusLine="快照已收集 "+caught+" 种";
                    progress=statusLine+"     /     "+(units>0?"已同步 "+units+" 只":"已核对 "+known+" 种");
                }else progress="等待更新牧场快照";
            }
            summary.Text=progress;
        }catch(IOException){summary.Text="正在更新本地记录…";}
        catch(UnauthorizedAccessException){summary.Text="无法读取本地记录";}
    }
    void TickHome(){
        if(updatingApp || closingBook)return;
        if(wake.WaitOne(0))Restore();
        if(playRequest.WaitOne(0)){if(!busy)StartGame(true);else Restore();}
        if(bookRequest.WaitOne(0)){if(!busy || Browsing)OpenPage(Page.Monsters);else Restore();}
        if(++ticks%5!=0 || (busy && !Browsing) || playing)return;
        int pid=GameId();
        if(gameRunning!=(pid!=0)){
            gameRunning=pid!=0;Guide();
        }
        if(pid==0)lastPid=0;
        // Leave an open guide untouched. Connect once the player closes it.
        if(!FollowGame || pid==0 || pid==lastPid || busy || ModalWindowOpen())return;
        lastPid=pid;
        Begin("Connect");
    }
    bool ModalWindowOpen(){return !IsWindowEnabled(Handle);}
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr hwnd);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string cls,string title);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    [DllImport("user32.dll")] static extern bool AllowSetForegroundWindow(uint pid);
    const uint OpenPageMessage=0x8000+41; // Controls::openPageMessage
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr hwnd,uint msg,IntPtr page,IntPtr unused);
    // Values match hud::Controls and --book.
    enum Page { Explore=2, Monsters=3, Skills=4, Wishes=5, Routes=6, Medals=7, Display=8, Tree=11, TreeRanch=12, TreeTeam=13, Lineup=14, Plans=15 }
    void OpenPage(Page page){
        if(!busy){Begin("Book",(int)page);return;}
        if(!Browsing)return;
        IntPtr target=FindWindow("DQM4Control","DQM4 原野助手");
        uint pid;
        if(target!=IntPtr.Zero && GetWindowThreadProcessId(target,out pid)!=0){
            foreach(var process in Process.GetProcessesByName("DQM4-Overlay"))using(process){
                if(process.Id!=pid)continue;
                AllowSetForegroundWindow(pid);
                if(PostMessage(target,OpenPageMessage,(IntPtr)(int)page,IntPtr.Zero))return;
            }
        }
        status.Text="手记正在打开，请稍后再试。";
    }
    readonly NotifyIcon tray=new NotifyIcon();
    readonly System.Windows.Forms.Timer poll=new System.Windows.Forms.Timer();
    readonly EventWaitHandle wake;
    bool busy,playing,quick,canCancel;
    string ticket,mode;
    static Font Face(int size,bool bold){return new Font("Microsoft YaHei UI",size,bold?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel);}
    Label Caption(string str,int x,int y,int w,int h,int size,Color ink,bool bold){
        var l=new Label{Text=str,ForeColor=ink,BackColor=Color.Transparent,Font=Face(size,bold),
            Bounds=new Rectangle(x,y,w,h),TextAlign=ContentAlignment.MiddleLeft,UseMnemonic=false};
        Controls.Add(l);return l;
    }
    Journal(EventWaitHandle request,string initial){
        wake=request;Text="DQM4  ·  原野手记";BackColor=Ink;AutoScaleMode=AutoScaleMode.None;
        FormBorderStyle=FormBorderStyle.None;MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;
        ClientSize=new Size(900,612);DoubleBuffered=true;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        LoadArt(initial=="--preview-fallback");
        updateBtn=ActionButton("检查手记更新",548,12,146,36,"update",delegate{OnUpdateClick();});
        manage=ActionButton("设置",701,12,105,36,"manage",delegate{SetPage(!maintenance);});
        ActionButton("最小化",813,12,36,36,"min",delegate{WindowState=FormWindowState.Minimized;});
        ActionButton("关闭",852,12,36,36,"close",delegate{Close();});
        play=ActionButton("启动游戏与助手",53,251,189,48,"play",delegate{
            if(busy){if(canCancel)CancelWait();else if(playing)Hide();return;}
            StartGame(false);
        });
        temporary=ActionButton("临时启动",252,251,115,48,"link",delegate{StartGame(true);});
        status=Caption("仅限单机使用。进入原野后按 F10 打开菜单。",43,558,688,46,14,Soft,false);
        status.ForeColorChanged+=delegate{Invalidate(new Rectangle(24,570,15,22));};
        summary=Caption("",506,346,366,36,14,Soft,false);
        summary.TextAlign=ContentAlignment.MiddleRight;
        ActionButton("我的队伍",26,395,202,141,"party",delegate{OpenPage(Page.Lineup);});
        ActionButton("培养计划",241,395,202,141,"wish",delegate{OpenPage(Page.Plans);});
        book=ActionButton("图鉴大全",456,395,202,141,"dex",delegate{OpenPage(Page.Monsters);});
        explore=ActionButton("小徽章探索",671,395,202,141,"medal",delegate{OpenPage(playing?Page.Explore:Page.Medals);});
        module=Caption("",738,563,134,36,14,Gold,true);
        module.TextAlign=ContentAlignment.MiddleRight;
        minimizeOnStart=Preference("启动时最小化到任务栏","start-minimized",51,117,246);
        closeToTray=Preference("关闭窗口时收起到托盘","close-to-tray",327,117,255);
        shortcut=ActionButton("创建桌面快捷方式",613,112,233,42,"shortcut",delegate{MakeShortcut();});
        followSteam=Preference("从 Steam 启动游戏时，自动打开助手","follow-steam",51,268,324);
        install=ActionButton("安装插件",51,321,176,44,"install",delegate{ConfirmInstall();});
        check=ActionButton("检查游戏环境",243,321,176,44,"check",delegate{Begin("Check");});
        clean=ActionButton("卸载插件",670,321,176,44,"clean",delegate{
            if(MessageBox.Show(this,"卸载后，愿望单、图鉴和牧场记录都会保留。确定卸载游戏插件吗？","卸载游戏插件",MessageBoxButtons.OKCancel,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.OK)Begin("Remove");
        });
        cacheArt=ActionButton("缓存怪物头像",51,460,183,44,"cache",delegate{StartPortraitCache();});
        displaySettings=ActionButton("原野显示设置",463,460,177,44,"display",delegate{OpenPage(Page.Display);});
        SetPage(initial=="--preview-mod");
        RefreshHome();
        if(NeedsSetup)status.Text=missing?"请退出游戏，在首页点「修复游戏插件」。":"离线查图鉴无需安装插件。临时启动会在游戏退出后自动清理插件。";
        tray.Icon=Icon;tray.Text="原野手记";
        tray.DoubleClick+=delegate{Restore();};
        tray.MouseClick+=delegate(object sender,MouseEventArgs e){if(e.Button==MouseButtons.Left)Restore();};
        var menu=new ContextMenuStrip();
        var open=menu.Items.Add("打开原野手记",null,delegate{Restore();});
        var exit=menu.Items.Add("退出手记",null,delegate{ExitFromTray();});
        menu.Opening+=delegate{
            open.Enabled=!closingBook;
            exit.Enabled=CanExitFromTray;
            exit.Text=closingBook?"正在退出手记…":bookExit!=null?"退出手记（含离线窗口）":"退出手记";
        };
        tray.ContextMenuStrip=menu;
        tray.Visible=!initial.StartsWith("--preview");
        poll.Interval=300;poll.Tick+=delegate{TickHome();};poll.Start();
        FormClosing+=delegate(object sender,FormClosingEventArgs e){
            if(updatingApp && !quit && e.CloseReason==CloseReason.UserClosing){e.Cancel=true;return;}
            if((busy || (closeToTray.Checked && !quick)) && !quit && e.CloseReason==CloseReason.UserClosing){
                e.Cancel=true;tray.Visible=true;Hide();
            }
        };
        FormClosed+=delegate{
            poll.Stop();tray.Visible=false;tray.Dispose();playRequest.Dispose();bookRequest.Dispose();
            if(bookExit!=null){bookExit.Dispose();bookExit=null;}
        };
        if(initial=="" && minimizeOnStart.Checked)WindowState=FormWindowState.Minimized;
        Shown+=delegate{
            if(initial=="--play" || initial=="--book"){quick=true;if(initial=="--play")StartGame(true);else Begin("Book");}
            else if(!initial.StartsWith("--preview")){
                if(WindowState==FormWindowState.Minimized)Resize+=PromptOnRestore;
                else MaybePromptPortraits();
                CheckUpdateAsync(true);
            }
        };
    }
    void PromptOnRestore(object sender,EventArgs e){
        if(WindowState!=FormWindowState.Normal || !Visible)return;
        Resize-=PromptOnRestore;
        BeginInvoke((Action)MaybePromptPortraits);
    }
    void Restore(){
        if(closingBook)return;
        Show();WindowState=FormWindowState.Normal;Activate();
    }
    void MakeShortcut(){
        try {
            string path=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),"DQM4 原野直启.lnk");
            if(File.Exists(path)){status.Text="桌面已有同名快捷方式，已保留原文件。";return;}
            dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
            dynamic link=shell.CreateShortcut(path);
            link.TargetPath=Application.ExecutablePath;link.Arguments="--play";link.WorkingDirectory=Root;
            link.Description="DQM4 单机游戏与原野助手";link.Save();
            status.Text="已创建「DQM4 原野直启」。双击即可启动游戏与助手。";
        }catch(Exception ex){Problem(ex.Message);}
    }
    void Problem(string reason){status.ForeColor=Color.FromArgb(255,166,142);status.Text=reason;Restore();}
    void CancelWait(){
        try{File.WriteAllText(At("build\\cancel-"+ticket),"cancel");canCancel=false;play.Enabled=false;
            status.Text="正在取消等待并核对模块。已发给 Steam 的启动请求可能仍会执行。";}
        catch(Exception ex){Problem(ex.Message);}
    }
    static ProcessStartInfo Command(string task,string token,int page=3){
        bool view=task=="Book";
        string program=view?At(@"build\DQM4-Overlay.exe"):Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe");
        string args=view?"--book "+page:"-NoLogo -NoProfile -NonInteractive -File \""+At(@"provider\TestSession.ps1")+"\" -Mode "+task+" -Launcher -Ticket "+token;
        var p=new ProcessStartInfo(program,args){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=Root};
        // Only pass the resolved path to our own child process, never persist the image.
        p.EnvironmentVariables.Remove("DQM4_LOCAL_HERO");
        if(heroPath!=null)p.EnvironmentVariables["DQM4_LOCAL_HERO"]=heroPath;
        p.EnvironmentVariables.Remove("DQM4_BOOK_EXIT");
        if(view && token.Length!=0)p.EnvironmentVariables["DQM4_BOOK_EXIT"]=BookExitName(token);
        if(!view){p.EnvironmentVariables.Remove("PSModulePath");p.RedirectStandardOutput=true;p.RedirectStandardError=true;p.StandardOutputEncoding=Encoding.UTF8;p.StandardErrorEncoding=Encoding.UTF8;}
        return p;
    }
    void Begin(string task,int page=3){
        if(busy || updatingApp)return;
        ticket=Guid.NewGuid().ToString("N");
        if(task=="Book"){
            try{bookExit=new EventWaitHandle(false,EventResetMode.ManualReset,BookExitName(ticket));}
            catch(IOException ex){Problem(ex.Message);return;}
            catch(UnauthorizedAccessException ex){Problem(ex.Message);return;}
        }
        if(task=="Run" || task=="Connect")SetPage(false);
        busy=true;tray.Text="原野手记";mode=task;
        SetActions();
        status.ForeColor=Soft;status.Text=task=="Book"?"正在打开离线手记…":task=="Remove"?"正在核对模块归属…":"正在检查 Steam 和游戏版本…";
        AcceptButton=null;
        if(task=="Connect"){lastPid=GameId();play.Text="正在连接游戏…";}
        if(task=="Install")play.Text="正在检查…";
        if(task=="Run"){play.Enabled=canCancel=true;play.Text="取消启动";}
        if(task=="Book"){
            status.Text=FollowGame?"按 F10 关闭离线窗口。若游戏已启动，手记会接着打开助手。":"按 F10 关闭离线窗口后，就能启动游戏。";
            tray.Text="原野手记 · 离线手记";
        }
        string token=ticket;
        System.Threading.Tasks.Task.Run(delegate{
            string error=null,last="";
            try{
                using(var p=Process.Start(Command(task,token,page))){
                    if(task!="Book"){
                        var stderr=p.StandardError.ReadToEndAsync();
                        string line;
                        while((line=p.StandardOutput.ReadLine())!=null){
                            if(line.StartsWith("!ERROR "))error=line.Substring(7);
                            if(line.StartsWith("!STAGE ")){
                                last=line.Substring(7);var stage=last;
                                BeginInvoke((Action)(()=>Stage(stage)));
                            }
                        }
                        p.WaitForExit();
                        if(p.ExitCode!=0 && error==null)error=String.IsNullOrWhiteSpace(stderr.Result)?"助手启动异常，请检查安装目录。":stderr.Result.Trim();
                    }else{
                        p.WaitForExit();
                        if(p.ExitCode==8)error="已有助手正在运行。请先关闭离线窗口，或在游戏中按 F10。";
                        else if(p.ExitCode==2)error="离线手记未能打开，请检查手记目录下的 data 文件夹。";
                        else if(p.ExitCode!=0)error="离线窗口打开失败，请重试。错误码 "+p.ExitCode+"。";
                    }
                }
            }catch(Exception ex){error=ex.Message;}
            try{File.Delete(At(@"build\cancel-"+token));}catch(IOException){}catch(UnauthorizedAccessException){}
            try{BeginInvoke((Action)(()=>End(last,error)));}catch(InvalidOperationException){/* Windows is closing. */}
        });
    }
    void Stage(string stage){
        if(stage=="steam" || stage=="manual"){
            status.Text=stage=="manual"?"请在 3 分钟内从 Steam 手动启动 DQM4。":"等待游戏窗口…  请确认 Steam 已登录。";
            play.Text="取消等待";
        }else if(stage=="playing" || stage=="lost"){
            playing=stage=="playing";gameRunning=true;lastPid=GameId();canCancel=false;
            play.Text=playing?"收起到托盘":"等待游戏退出";Guide();tray.Visible=true;
            status.Text=stage=="playing"?"游戏已启动。进入原野后按 F10 打开菜单。":"助手已退出。请正常退出游戏。";
            tray.Text=stage=="playing"?"原野手记 · 游戏运行中":"原野手记 · 等待游戏退出";
            if(stage=="lost")Restore();
        }
    }
    void End(string last,string error){
        busy=false;playing=false;canCancel=false;
        if(bookExit!=null){bookExit.Dispose();bookExit=null;}
        // WaitForExit has completed. Never restore the home form or run Steam
        // auto-connect between a tray exit request and the last window closing.
        if(closingBook){quit=true;Close();return;}
        bool keepHidden=!Visible && closeToTray.Checked;
        tray.Text="原野手记";
        RefreshHome();
        if(error!=null){quick=false;Problem(error);return;}
        if(quick && (last=="finished" || mode=="Book")){Close();return;}
        status.ForeColor=Gold;
        switch(last){
        case "finished":status.Text="游戏已退出。可继续查看图鉴或重新启动游戏。";break;
        case "installed":status.Text="游戏插件已安装，可以启动游戏了。";break;
        case "missing":status.Text="插件文件缺失。请退出游戏后点击「修复插件」。";break;
        case "ready":status.Text=NeedsSetup?"版本检查通过。可安装游戏插件，或选择临时启动。":"版本检查通过，可启动游戏或连接已运行的游戏。";break;
        case "legacy":status.Text="检测到旧版插件。完全退出游戏后，请点击「更新插件」或「卸载插件」。";break;
        case "clean":status.Text="清理完成。愿望清单和本地图鉴已保留。";break;
        case "cancelled":status.Text="已取消等待。若 Steam 仍启动游戏，请先退出再重试。";break;
        default:status.Text=gameRunning?"游戏正在运行。进入原野后按 F10 打开菜单。":"离线窗口已关闭。";break;
        }
        quick=false;
        if(!keepHidden && !Visible)Restore();
    }
    [STAThread] static int Main(string[] args){
        string initial=args.Length==0?"":args[0];
        if(initial=="--verify" || initial=="--test-session"){
            bool test=initial=="--test-session";
            using(var p=Process.Start(Command(test?"Test":"Check",Guid.NewGuid().ToString("N")))){
                var err=p.StandardError.ReadToEndAsync();
                var output=p.StandardOutput.ReadToEnd();p.WaitForExit();
                return p.ExitCode==0 && output.Contains(test?"!STAGE tested":"!STAGE ready") && String.IsNullOrWhiteSpace(err.Result)?0:1;
            }
        }
        bool first;
        using(var ev=new EventWaitHandle(false,EventResetMode.AutoReset,@"Local\DQM4.Journal.Launcher",out first)){
            if(!first && !initial.StartsWith("--preview")){
                EventWaitHandle request;
                if((initial=="--play" || initial=="--book") && EventWaitHandle.TryOpenExisting(initial=="--play"?@"Local\DQM4.Journal.Run":@"Local\DQM4.Journal.Book",out request)){
                    using(request){request.Set();}
                }else ev.Set();
                return 0;
            }
            Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
            using(var window=new Journal(ev,initial)){
                if(initial=="--preview" || initial=="--preview-mod" || initial=="--preview-guide" || initial=="--preview-fallback"){
                    window.FormBorderStyle=FormBorderStyle.None;
                    window.ClientSize=new Size(900,612);
                    using(var bmp=new Bitmap(900,612)){
                        window.Opacity=0;window.ShowInTaskbar=false;window.Show();
                        if((initial=="--preview" || initial=="--preview-fallback") && !window.VerifyHome())return 22;
                        if(initial=="--preview-guide"){
                            window.gameRunning=false;window.resident=false;window.missing=false;window.Guide();
                            if(window.play.Text!="安装游戏插件" || window.temporary.Text!="临时启动" || window.AcceptButton!=null)return 23;
                            window.resident=true;window.missing=true;window.Guide();
                            if(window.play.Text!="修复游戏插件" || window.temporary.Visible)return 24;
                            window.missing=false;window.Guide();
                            if(window.temporary.Visible || window.AcceptButton!=window.play)return 25;
                            window.status.Text="游戏插件已安装，可以启动游戏了。";
                        }
                        window.DrawToBitmap(bmp,window.ClientRectangle);
                        bmp.Save(At(initial=="--preview-fallback"?@"build\launcher-fallback.png":initial=="--preview"?@"build\launcher.png":initial=="--preview-guide"?@"build\installed-demo.png":@"build\plugins.png"),System.Drawing.Imaging.ImageFormat.Png);
                    }
                    return 0;
                }
                Application.Run(window);
            }
        }
        return 0;
    }
}
