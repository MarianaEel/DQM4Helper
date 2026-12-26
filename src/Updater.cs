using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Net;
using System.Text;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

sealed partial class Journal {
    const string CurrentVersion=UpdatePackage.Version;
    const string RepoPrefix="https://github.com/MarianaEel/DQM4Helper/";
    const string ReleaseApi="https://api.github.com/repos/MarianaEel/DQM4Helper/releases/latest";

    Button updateBtn;
    bool checkingUpdate,updatingApp,hasUpdate;
    string latestTag,latestNotes,latestZipUrl,latestHtmlUrl;

    static string PackageUrl(string tag){
        return RepoPrefix+"releases/download/"+tag+"/"+UpdatePackage.ZipName(tag);
    }

    static bool IsNewer(string candidate,string current){
        Version a,b;
        return candidate.StartsWith("v",StringComparison.Ordinal) &&
            Version.TryParse(candidate.Substring(1),out a) && Version.TryParse(current.Substring(1),out b) && a>b;
    }

    void OnUpdateClick(){
        if(updatingApp || busy)return;
        if(hasUpdate)PromptAndApplyUpdate();
        else CheckUpdateAsync(false);
    }

    void CheckUpdateAsync(bool silent){
        if(checkingUpdate || updatingApp)return;
        checkingUpdate=true;
        updateBtn.Enabled=false;
        if(!hasUpdate)updateBtn.Text="检查中…";
        if(!silent){
            status.ForeColor=Soft;
            status.Text="正在检查 GitHub 最新版本（当前 "+CurrentVersion+"）…";
        }
        Task.Run(delegate{
            string tag=null,notes=null,zipUrl=null,htmlUrl=null,err=null;
            try{
                ServicePointManager.SecurityProtocol=(SecurityProtocolType)3072 | SecurityProtocolType.Tls12;
                var req=(HttpWebRequest)WebRequest.Create(ReleaseApi);
                req.Method="GET";
                req.UserAgent="DQM4Helper/"+CurrentVersion;
                req.Accept="application/vnd.github+json";
                req.Timeout=7000;
                req.ReadWriteTimeout=7000;
                using(var resp=(HttpWebResponse)req.GetResponse())
                using(var reader=new StreamReader(resp.GetResponseStream(),Encoding.UTF8)){
                    string json=reader.ReadToEnd();
                    var ser=new JavaScriptSerializer();
                    var obj=ser.Deserialize<Dictionary<string,object>>(json);
                    if(obj!=null){
                        object v;
                        if(obj.TryGetValue("tag_name",out v) && v!=null)tag=v.ToString().Trim();
                        if(obj.TryGetValue("body",out v) && v!=null)notes=v.ToString().Trim();
                        if(obj.TryGetValue("html_url",out v) && v!=null)htmlUrl=v.ToString().Trim();
                        if(!string.IsNullOrEmpty(tag)){
                            var expected=PackageUrl(tag);
                            bool zip=false,checksum=false;
                            if(obj.TryGetValue("assets",out v) && v is System.Collections.IEnumerable){
                                foreach(var item in (System.Collections.IEnumerable)v){
                                    var asset=item as Dictionary<string,object>;
                                    object url;
                                    if(asset==null || !asset.TryGetValue("browser_download_url",out url))continue;
                                    zip|=expected.Equals(url);
                                    checksum|=(expected+".sha256").Equals(url);
                                }
                            }
                            if(zip && checksum)zipUrl=expected;
                        }
                    }
                }
            }catch(Exception ex){
                err=ex.Message;
            }
            if(string.IsNullOrEmpty(tag)){
                // Fallback to web /releases/latest 302 redirect (immune to GitHub REST API rate limits on shared proxies)
                try{
                    ServicePointManager.SecurityProtocol=(SecurityProtocolType)3072 | SecurityProtocolType.Tls12;
                    var req=(HttpWebRequest)WebRequest.Create(RepoPrefix+"releases/latest");
                    req.Method="GET";
                    req.UserAgent="DQM4Helper/"+CurrentVersion;
                    req.AllowAutoRedirect=false;
                    req.Timeout=7000;
                    req.ReadWriteTimeout=7000;
                    using(var resp=(HttpWebResponse)req.GetResponse()){
                        string loc=resp.Headers["Location"];
                        if(!string.IsNullOrEmpty(loc) && loc.StartsWith(RepoPrefix+"releases/tag/",StringComparison.OrdinalIgnoreCase)){
                            string t=loc.Substring((RepoPrefix+"releases/tag/").TrimEnd('/').Length+1).Trim('/');
                            if(t.StartsWith("v",StringComparison.OrdinalIgnoreCase) && t.Length>=4){
                                zipUrl=PackageUrl(t);
                                tag=t;
                                htmlUrl=loc;
                                err=null;
                            }
                        }
                    }
                }catch(Exception ex2){
                    if(err==null)err=ex2.Message;
                }
            }
            if(IsDisposed)return;
            try{
                BeginInvoke((Action)delegate{
                    checkingUpdate=false;
                    updateBtn.Enabled=!busy && !updatingApp;
                    if(err!=null || string.IsNullOrEmpty(tag)){
                        if(updateBtn!=null)updateBtn.Text=hasUpdate?"新版 "+latestTag:"检查手记更新";
                        if(!silent){
                            status.ForeColor=Gold;
                            status.Text="检查更新失败（无法连接 GitHub），可稍后重试。";
                        }
                        return;
                    }
                    if(IsNewer(tag,CurrentVersion)){
                        hasUpdate=true;
                        updateBtn.Visible=true;
                        latestTag=tag;
                        latestNotes=notes??"";
                        latestZipUrl=zipUrl;
                        latestHtmlUrl=(!string.IsNullOrEmpty(htmlUrl) && htmlUrl.StartsWith(RepoPrefix,StringComparison.OrdinalIgnoreCase))
                            ?htmlUrl:RepoPrefix+"releases/latest";
                        if(updateBtn!=null){updateBtn.Text="新版 "+tag;updateBtn.Invalidate();}
                        status.ForeColor=Gold;
                        status.Text="发现新版本 "+tag+"（当前 "+CurrentVersion+"），点击顶部「新版 "+tag+"」查看更新内容。";
                        if(!silent)PromptAndApplyUpdate();
                    }else{
                        hasUpdate=false;
                        updateBtn.Visible=maintenance;
                        if(updateBtn!=null)updateBtn.Text="检查手记更新";
                        if(!silent){
                            status.ForeColor=Color.FromArgb(121,223,194);
                            status.Text="当前已是最新版本（"+CurrentVersion+"）。";
                        }
                    }
                });
            }catch(InvalidOperationException){}
        });
    }

    void PromptAndApplyUpdate(){
        if(!hasUpdate || updatingApp || busy)return;
        string summaryNotes=latestNotes??"";
        if(summaryNotes.Length>360)summaryNotes=summaryNotes.Substring(0,360)+"…";
        if(string.IsNullOrWhiteSpace(summaryNotes))summaryNotes="包含最新功能优化与问题修复。";
        if(string.IsNullOrEmpty(latestZipUrl)){
            string msg="发现新版本 "+latestTag+"（当前 "+CurrentVersion+"）\r\n\r\n"+summaryNotes+"\r\n\r\n是否打开 GitHub 发布页面下载？";
            if(MessageBox.Show(this,msg,"发现新版本",MessageBoxButtons.YesNo,MessageBoxIcon.Information)==DialogResult.Yes){
                try{Process.Start(new ProcessStartInfo(latestHtmlUrl){UseShellExecute=true});}catch(Exception){}
            }
            return;
        }
        string text="发现新版本 "+latestTag+"（当前 "+CurrentVersion+"）\r\n\r\n"+summaryNotes+"\r\n\r\n"+
            "选择「是」将自动下载并更新（自动保留愿望单、设置和头像缓存）；\r\n选择「否」打开 GitHub 页面手动下载。";
        var choice=MessageBox.Show(this,text,"发现新版本 "+latestTag,MessageBoxButtons.YesNoCancel,MessageBoxIcon.Information,MessageBoxDefaultButton.Button1);
        if(choice==DialogResult.No){
            try{Process.Start(new ProcessStartInfo(latestHtmlUrl){UseShellExecute=true});}catch(Exception){}
            return;
        }
        if(choice!=DialogResult.Yes)return;
        if(busy || cachingPortraits){Problem("请等待当前操作完成后再更新。");return;}
        if(GameId()!=0){
            Problem("请先保存并完全退出游戏，再执行自动更新（避免游戏插件文件被占用）。");
            return;
        }
        StartAutoUpdate(latestZipUrl,latestTag);
    }

    void StartAutoUpdate(string zipUrl,string tag){
        updatingApp=true;
        SetActions();
        status.ForeColor=Gold;
        status.Text="正在下载 "+tag+" 更新包…";
        if(updateBtn!=null)updateBtn.Text="更新中…";
        string appRoot=Root;
        int selfPid=Process.GetCurrentProcess().Id;

        Task.Run(delegate{
            string tempDir=Path.Combine(Path.GetTempPath(),"DQM4Helper_update_"+Guid.NewGuid().ToString("N"));
            string zipPath=Path.Combine(tempDir,"update.zip");
            try{
                Directory.CreateDirectory(tempDir);
                ServicePointManager.SecurityProtocol=(SecurityProtocolType)3072 | SecurityProtocolType.Tls12;
                if(zipUrl!=PackageUrl(tag))throw new InvalidDataException("下载地址与版本不符。");
                var checksum=(HttpWebRequest)WebRequest.Create(zipUrl+".sha256");
                checksum.UserAgent="DQM4Helper/"+CurrentVersion;
                checksum.Timeout=checksum.ReadWriteTimeout=15000;
                string digest;
                using(var resp=checksum.GetResponse())
                using(var reader=new StreamReader(resp.GetResponseStream(),Encoding.ASCII)){
                    var buf=new char[256];
                    int count=reader.ReadBlock(buf,0,buf.Length);
                    digest=UpdatePackage.ParseChecksum(new string(buf,0,count),tag);
                }
                var req=(HttpWebRequest)WebRequest.Create(zipUrl);
                req.UserAgent="DQM4Helper/"+CurrentVersion;
                req.Timeout=20000;
                req.ReadWriteTimeout=30000;
                using(var resp=(HttpWebResponse)req.GetResponse())
                using(var input=resp.GetResponseStream())
                using(var output=File.Create(zipPath)){
                    long total=resp.ContentLength,read=0;
                    var buf=new byte[32768];
                    int n,lastPct=-1;
                    while((n=input.Read(buf,0,buf.Length))>0){
                        if(read+n>UpdatePackage.MaxDownload)throw new InvalidDataException("更新包过大。");
                        output.Write(buf,0,n);
                        read+=n;
                        if(total>0){
                            int pct=(int)(read*100/total);
                            if(pct!=lastPct && (pct%5==0 || pct==100)){
                                lastPct=pct;
                                try{BeginInvoke((Action)(()=>{status.Text="正在下载 "+tag+" 更新包… "+pct+"%";}));}catch(InvalidOperationException){}
                            }
                        }
                    }
                }
                BeginInvoke((Action)(()=>{status.Text="正在检查 SHA-256 和更新包文件清单…";}));
                UpdatePackage.Verify(zipPath,digest);
                // Fixed command, with paths and metadata passed as data, never as script text.
                const string command=
                    "$ErrorActionPreference='Stop';"+
                    "Add-Type -AssemblyName System.Windows.Forms,System.IO.Compression;"+
                    "[void][Reflection.Assembly]::Load([IO.File]::ReadAllBytes($env:DQM_UPDATE_EXE));"+
                    "$ready=[Threading.EventWaitHandle]::OpenExisting($env:DQM_UPDATE_READY);"+
                    "[void]$ready.Set();$ready.Dispose();"+
                    "[UpdatePackage]::RunWorker($env:DQM_UPDATE_ROOT,$env:DQM_UPDATE_ZIP,$env:DQM_UPDATE_HASH,[int]$env:DQM_UPDATE_PID)";
                var psi=new ProcessStartInfo(Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe"),
                    "-NoLogo -NoProfile -NonInteractive -WindowStyle Hidden -Command \""+command+"\""){
                    UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=appRoot
                };
                psi.EnvironmentVariables.Remove("PSModulePath");
                psi.EnvironmentVariables["DQM_UPDATE_EXE"]=Application.ExecutablePath;
                psi.EnvironmentVariables["DQM_UPDATE_ROOT"]=appRoot;
                psi.EnvironmentVariables["DQM_UPDATE_ZIP"]=zipPath;
                psi.EnvironmentVariables["DQM_UPDATE_HASH"]=digest;
                psi.EnvironmentVariables["DQM_UPDATE_PID"]=selfPid.ToString();
                string signal=@"Local\DQM4.Update."+Guid.NewGuid().ToString("N");
                psi.EnvironmentVariables["DQM_UPDATE_READY"]=signal;
                using(var ready=new EventWaitHandle(false,EventResetMode.ManualReset,signal))
                using(var worker=Process.Start(psi)){
                    if(!ready.WaitOne(15000))throw new IOException("无法启动更新程序。");
                }
                BeginInvoke((Action)delegate{
                    quit=true;
                    Close();
                });
            }catch(Exception ex){
                try{if(Directory.Exists(tempDir))Directory.Delete(tempDir,true);}catch(Exception){}
                if(!IsDisposed)try{
                    BeginInvoke((Action)delegate{
                        updatingApp=false;
                        SetActions();
                        if(updateBtn!=null)updateBtn.Text=hasUpdate?"新版 "+latestTag:"检查手记更新";
                        Problem("自动更新失败："+ex.Message);
                    });
                }catch(InvalidOperationException){}
            }
        });
    }
}
