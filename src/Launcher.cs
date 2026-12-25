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
    readonly Button play,book,check,clean,shortcut,cacheArt;
    readonly Label status,summary,module;
    readonly Button install,connect,watch;
    readonly EventWaitHandle playRequest=new EventWaitHandle(false,EventResetMode.AutoReset,@"Local\DQM4.Journal.Run");
    readonly EventWaitHandle bookRequest=new EventWaitHandle(false,EventResetMode.AutoReset,@"Local\DQM4.Journal.Book");
    bool resident,watching,quit,missing;
    bool NeedsSetup {get{return !resident || missing;}}
    void Guide(){
        if(busy)return;
        play.Text=missing?"重新安装插件":resident?"启动游戏与助手":"安装游戏插件";
        connect.Text=missing?"检查环境":resident?"连接游戏":"临时启动";
        AcceptButton=maintenance || NeedsSetup?null:play;
        module.Text=missing?"插件文件缺失":resident?(watching?"自动连接已开启":"已安装游戏插件"):"未安装游戏插件";
        module.ForeColor=NeedsSetup?Gold:Color.FromArgb(121,223,194);
        Invalidate(true);
    }
    void ConfirmInstall(){
        if(busy)return;
        if(GameId()!=0){Problem("请先保存并完全退出游戏，再安装插件。安装后需要重新启动游戏。");return;}
        string message="仅限单机。安装后，直接从 Steam 启动游戏也能加载原野助手。\r\n\r\n"+
            "游戏 Win64 目录会放置 winhttp.dll，可在「插件管理」中随时更新或卸载。\r\n\r\n"+
            "只想试一次？取消后选择「临时启动」。";
        if(MessageBox.Show(this,message,missing?"重新安装插件":resident?"更新游戏插件":"安装游戏插件",MessageBoxButtons.OKCancel,
            MessageBoxIcon.Information,MessageBoxDefaultButton.Button2)==DialogResult.OK)Begin("Install");
    }
    void Secondary(){
        if(missing){Begin("Check");return;}
        if(resident){Begin("Connect");return;}
        if(GameId()!=0){Problem("临时启动需要先退出游戏。请保存并退出后重试。");return;}
        Begin("Run");
    }
    int ticks,lastPid;
    volatile Process desktop;
    bool switching;
    static int GameId(){
        int id=0;
        foreach(var p in Process.GetProcessesByName("DragonQuestMonsters4-Win64-Shipping"))using(p){id=p.Id;}
        return id;
    }
    void RefreshHome(){
        try{
            string file=At(@"build\session-owner.txt");
            string mark=File.Exists(file)?File.ReadAllText(file).Trim():"";
            resident=mark.EndsWith("|resident");
            missing=resident && !File.Exists(mark.Split('|')[0]);
            Guide();
            install.Text=resident?"更新插件":"安装插件";
            if(!resident)watching=false;
            Invalidate();
            watch.Enabled=!busy;
            watch.Text=watching?"关闭自动连接":"开启自动连接";
            watch.ForeColor=resident?Paper:Soft;
            string goals=At(@"build\targets.txt"),skillGoals=At(@"build\skills.txt"),stock=At(@"build\ranch.txt");
            int n=File.Exists(goals)?File.ReadAllLines(goals).Length:0;
            if(File.Exists(skillGoals))foreach(string sl in File.ReadAllLines(skillGoals))if(sl.StartsWith("SKILL "))n++;
            string progress="牧场等待首次同步";
            if(File.Exists(stock)){
                string[] rows=File.ReadAllLines(stock);
                int caught=0,known=0,total;
                if(rows.Length>1 && rows[0].StartsWith("DQM4-26482399 ") && rows[0].Split(' ').Length==7 && Int32.TryParse(rows[0].Split(' ')[6],out total) && total==rows.Length-1){
                    for(int i=1;i<rows.Length;i++){
                        string[] parts=rows[i].Split(' ');
                        if(parts.Length!=3 || parts[1]=="0")continue;
                        known++;if(parts[1]=="3")caught++;
                    }
                    progress="快照已收集 "+caught+" 种    /    已核对 "+known+" 种";
                }else progress="等待更新牧场快照";
            }
            summary.Text="愿望 "+n+" 项     /     "+progress;
        }catch(IOException){summary.Text="正在更新本地记录…";}
        catch(UnauthorizedAccessException){summary.Text="无法读取本地记录";}
    }
    void Watch(){
        if(!watching && !resident){status.ForeColor=Gold;status.Text="请先安装游戏插件，才能在从 Steam 启动游戏时自动连接。";return;}
        if(!watching && missing){Problem("插件文件缺失，请先点击「更新插件」。");return;}
        watching=!watching;lastPid=0;RefreshHome();
        tray.Visible=watching;
        status.Text=watching?"托盘值守中。现在可以直接从 Steam 启动游戏。":"已关闭自动连接。仍可手动连接游戏。";
        if(watching)Hide();
    }
    void TickHome(){
        if(wake.WaitOne(0))Restore();
        if(playRequest.WaitOne(0)){if(!busy)Begin(GameId()!=0?"Connect":"Run");else Restore();}
        if(bookRequest.WaitOne(0)){if(!busy)Begin("Book");else Restore();}
        if(!watching || ++ticks%5!=0)return;
        if(busy){
            var view=desktop;
            if(mode=="Book" && view!=null && !switching && GameId()!=0){
                try{switching=view.CloseMainWindow();}catch(InvalidOperationException){}
            }
            return;
        }
        int pid=GameId();
        if(pid==0)lastPid=0;
        else if(pid!=lastPid){lastPid=pid;Begin("Connect");}
    }
    void OpenPage(int page){
        if(playing){
            EventWaitHandle ev;
            if(EventWaitHandle.TryOpenExisting(@"Local\DQM4.Journal.Menu",out ev)){
                using(ev){ev.Set();}
            }else Problem("助手未就绪。请进入原野后按 F10。");
            return;
        }
        Begin("Book",page);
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
        ActionButton("显示设置",590,12,105,36,"settings",delegate{OpenPage(8);});
        updateBtn=ActionButton("检查更新",479,12,105,36,"update",delegate{OnUpdateClick();});
        manage=ActionButton("插件管理",701,12,105,36,"manage",delegate{SetPage(!maintenance);});
        ActionButton("最小化",813,12,36,36,"min",delegate{WindowState=FormWindowState.Minimized;});
        ActionButton("关闭",852,12,36,36,"close",delegate{Close();});
        play=ActionButton("启动游戏与助手",53,251,189,48,"play",delegate{
            if(busy){if(canCancel)CancelWait();else if(playing)Hide();return;}
            if(NeedsSetup){ConfirmInstall();return;}
            Begin(GameId()!=0?"Connect":"Run");
        });
        connect=ActionButton("连接游戏",252,251,115,48,"link",delegate{Secondary();});
        AcceptButton=play;
        status=Caption("仅限单机使用。进入原野后按 F10 打开菜单。",43,558,688,46,14,Soft,false);
        status.ForeColorChanged+=delegate{Invalidate(new Rectangle(24,570,15,22));};
        summary=Caption("",506,346,366,36,14,Soft,false);
        summary.TextAlign=ContentAlignment.MiddleRight;
        book=ActionButton("怪物图鉴",26,395,160,141,"dex",delegate{OpenPage(3);});
        ActionButton("配种路线",198,395,160,141,"route",delegate{OpenPage(6);});
        ActionButton("愿望单",370,395,160,141,"wish",delegate{OpenPage(5);});
        ActionButton("我的牧场",542,395,160,141,"farm",delegate{OpenPage(2);});
        ActionButton("小徽章",714,395,160,141,"medal",delegate{OpenPage(7);});
        module=Caption("",738,563,134,36,14,Gold,true);
        module.TextAlign=ContentAlignment.MiddleRight;
        install=ActionButton("安装插件",52,189,180,45,"install",delegate{
            ConfirmInstall();
        });
        check=ActionButton("检查环境",246,189,180,45,"check",delegate{Begin("Check");});
        clean=ActionButton("卸载插件",440,189,180,45,"clean",delegate{
            if(MessageBox.Show(this,"确认卸载当前目录管理的游戏插件？愿望、图鉴和牧场记录会保留。","卸载插件",MessageBoxButtons.OKCancel)==DialogResult.OK)Begin("Remove");
        });
        cacheArt=ActionButton("缓存怪物头像",634,189,214,45,"cache",delegate{StartPortraitCache();});
        watch=ActionButton("开启自动连接",52,333,215,44,"watch",delegate{Watch();});
        shortcut=ActionButton("创建桌面快捷方式",52,464,215,44,"shortcut",delegate{MakeShortcut();});
        SetPage(initial=="--preview-mod");
        RefreshHome();
        if(NeedsSetup)status.Text=missing?"插件文件缺失，请退出游戏后点击「更新插件」。":"仅限单机。临时启动会在游戏退出后自动清理插件；离线图鉴无需安装。";
        tray.Icon=Icon;tray.Text="原野手记";tray.DoubleClick+=delegate{Restore();};
        var menu=new ContextMenuStrip();
        menu.Items.Add("查看助手状态",null,delegate{Restore();});
        menu.Items.Add("退出托盘",null,delegate{if(busy){Restore();return;}quit=true;Close();});
        tray.ContextMenuStrip=menu;
        poll.Interval=300;poll.Tick+=delegate{TickHome();};poll.Start();
        FormClosing+=delegate(object sender,FormClosingEventArgs e){
            if((busy || watching) && !quit && e.CloseReason==CloseReason.UserClosing){
                e.Cancel=true;tray.Visible=true;Hide();
            }
        };
        FormClosed+=delegate{poll.Stop();tray.Visible=false;tray.Dispose();playRequest.Dispose();bookRequest.Dispose();};
        Shown+=delegate{
            if(initial=="--play" || initial=="--book"){quick=true;Begin(initial=="--play"?(GameId()!=0?"Connect":"Run"):"Book");}
            else if(!initial.StartsWith("--preview")){MaybePromptPortraits();CheckUpdateAsync(true);}
        };
    }
    void Restore(){Show();WindowState=FormWindowState.Normal;Activate();}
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
        if(!view){p.EnvironmentVariables.Remove("PSModulePath");p.RedirectStandardOutput=true;p.RedirectStandardError=true;p.StandardOutputEncoding=Encoding.UTF8;p.StandardErrorEncoding=Encoding.UTF8;}
        return p;
    }
    void Begin(string task,int page=3){
        if(busy)return;
        if(task=="Run" || task=="Connect")SetPage(false);
        busy=true;tray.Text="原野手记";mode=task;ticket=Guid.NewGuid().ToString("N");
        foreach(Control c in Controls)if(c is Tile && !((Tile)c).system)c.Enabled=false;
        status.ForeColor=Soft;status.Text=task=="Book"?"正在打开图鉴…":task=="Remove"?"正在核对模块归属…":"正在检查 Steam 和游戏版本…";
        AcceptButton=null;
        if(task=="Connect"){lastPid=GameId();}
        if(task=="Install")play.Text="正在检查…";
        if(task=="Run"){play.Enabled=canCancel=true;play.Text="取消启动";}
        if(task=="Book"){status.Text="手记已打开。回到手记按 F10 关闭，即可启动游戏。";tray.Text="原野手记 · 离线图鉴";tray.Visible=true;}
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
                        desktop=p;p.WaitForExit();desktop=null;if(p.ExitCode!=0)error="图鉴未能打开。请确认没有其他助手正在运行。";
                    }
                }
            }catch(Exception ex){error=ex.Message;}
            try{File.Delete(At(@"build\cancel-"+token));}catch(IOException){}catch(UnauthorizedAccessException){}
            BeginInvoke((Action)(()=>End(last,error)));
        });
    }
    void Stage(string stage){
        if(stage=="steam" || stage=="manual"){
            status.Text=stage=="manual"?"请在 3 分钟内从 Steam 手动启动 DQM4。":"等待游戏窗口…  请确认 Steam 已登录。";
            play.Text="取消等待";
        }else if(stage=="playing" || stage=="lost"){
            playing=true;book.Enabled=stage=="playing";lastPid=GameId();canCancel=false;play.Enabled=true;play.Text="收起到托盘";tray.Visible=true;
            status.Text=stage=="playing"?"游戏已启动。进入原野后按 F10 打开菜单。":"助手已退出。请正常退出游戏。";
            tray.Text=stage=="playing"?"原野手记 · 游戏运行中":"原野手记 · 等待游戏退出";
            if(stage=="lost")Restore();
        }
    }
    void End(string last,string error){
        AcceptButton=maintenance?null:play;busy=false;playing=false;canCancel=false;tray.Visible=false;play.Text="启动游戏与助手";
        foreach(Control c in Controls)if(c is Button)c.Enabled=true;
        if(cachingPortraits && cacheArt!=null)cacheArt.Enabled=false;
        RefreshHome();tray.Visible=watching;
        bool handoff=switching;switching=false;
        if(handoff && error==null && watching && GameId()!=0){lastPid=GameId();Begin("Connect");return;}
        if(error!=null){quick=false;Problem(error);return;}
        if(last=="finished" && watching){status.Text="游戏已退出。正在等待下次启动。";tray.Text="原野手记 · 等待游戏";Hide();return;}
        if(quick && (last=="finished" || mode=="Book")){Close();return;}
        status.ForeColor=Gold;
        switch(last){
        case "finished":status.Text="游戏已退出。可继续查看图鉴或重新启动游戏。";break;
        case "installed":SetPage(false);status.Text="插件已安装/更新。可直接启动，或在「插件管理」开启自动连接。";break;
        case "missing":status.Text="插件文件缺失。请退出游戏后点击「更新插件」。";break;
        case "ready":status.Text=NeedsSetup?"版本检查通过。可安装游戏插件，或选择临时启动。":"版本检查通过，可启动游戏或连接已运行的游戏。";break;
        case "legacy":status.Text="检测到旧版插件。完全退出游戏后，请点击「更新插件」或「卸载插件」。";break;
        case "clean":status.Text="清理完成。愿望清单和本地图鉴已保留。";break;
        case "cancelled":status.Text="已取消等待。若 Steam 仍启动游戏，请先退出再重试。";break;
        default:status.Text="图鉴已关闭，现在可以启动游戏。";break;
        }
        quick=false;Restore();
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
                            window.resident=false;window.missing=false;window.Guide();
                            if(window.play.Text!="安装游戏插件" || window.connect.Text!="临时启动" || window.AcceptButton!=null)return 23;
                            window.resident=true;window.missing=true;window.Guide();
                            if(window.play.Text!="重新安装插件" || window.connect.Text!="检查环境")return 24;
                            window.missing=false;window.Guide();
                            if(window.connect.Text!="连接游戏" || window.AcceptButton!=window.play)return 25;
                            window.status.Text="安装完成。可直接启动，或在「插件管理」开启托盘自动连接。";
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
