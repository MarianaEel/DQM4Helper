using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Text;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

sealed partial class Journal {
    const string CurrentVersion="v0.18.0";
    const string RepoPrefix="https://github.com/MarianaEel/DQM4Helper/";
    const string ReleaseApi="https://api.github.com/repos/MarianaEel/DQM4Helper/releases/latest";

    Button updateBtn;
    bool checkingUpdate,updatingApp,hasUpdate;
    string latestTag,latestNotes,latestZipUrl,latestHtmlUrl;

    static int[] ParseVer(string tag){
        var res=new int[3];
        if(string.IsNullOrWhiteSpace(tag))return res;
        string s=tag.Trim();
        if(s.StartsWith("v",StringComparison.OrdinalIgnoreCase))s=s.Substring(1);
        int dash=s.IndexOf('-');
        if(dash>=0)s=s.Substring(0,dash);
        var parts=s.Split('.');
        for(int i=0;i<3 && i<parts.Length;i++)Int32.TryParse(parts[i],out res[i]);
        return res;
    }

    static bool IsNewer(string candidate,string current){
        var a=ParseVer(candidate);
        var b=ParseVer(current);
        for(int i=0;i<3;i++){
            if(a[i]!=b[i])return a[i]>b[i];
        }
        return false;
    }

    void OnUpdateClick(){
        if(updatingApp || busy)return;
        if(hasUpdate)PromptAndApplyUpdate();
        else CheckUpdateAsync(false);
    }

    void CheckUpdateAsync(bool silent){
        if(checkingUpdate || updatingApp)return;
        checkingUpdate=true;
        if(!silent){
            status.ForeColor=Soft;
            status.Text="正在检查 GitHub 最新版本（当前 "+CurrentVersion+"）…";
            if(updateBtn!=null)updateBtn.Text="检查中…";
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
                        if(obj.TryGetValue("assets",out v) && v is System.Collections.ArrayList){
                            foreach(var item in (System.Collections.ArrayList)v){
                                var asset=item as Dictionary<string,object>;
                                if(asset==null)continue;
                                object nameObj,urlObj;
                                if(asset.TryGetValue("name",out nameObj) && asset.TryGetValue("browser_download_url",out urlObj)
                                   && nameObj!=null && urlObj!=null){
                                    string aname=nameObj.ToString();
                                    string aurl=urlObj.ToString();
                                    if(aname.EndsWith(".zip",StringComparison.OrdinalIgnoreCase)
                                       && aurl.StartsWith(RepoPrefix,StringComparison.OrdinalIgnoreCase)){
                                        zipUrl=aurl;
                                        break;
                                    }
                                }
                            }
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
                                tag=t;
                                htmlUrl=loc;
                                zipUrl=RepoPrefix+"releases/download/"+t+"/DQM4Helper-"+t+"-win-x64.zip";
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
                    if(err!=null || string.IsNullOrEmpty(tag)){
                        if(updateBtn!=null)updateBtn.Text=hasUpdate?"新版 "+latestTag:"检查更新";
                        if(!silent){
                            status.ForeColor=Gold;
                            status.Text="检查更新失败（无法连接 GitHub），可稍后重试。";
                        }
                        return;
                    }
                    if(IsNewer(tag,CurrentVersion)){
                        hasUpdate=true;
                        latestTag=tag;
                        latestNotes=notes??"";
                        latestZipUrl=zipUrl;
                        latestHtmlUrl=(!string.IsNullOrEmpty(htmlUrl) && htmlUrl.StartsWith(RepoPrefix,StringComparison.OrdinalIgnoreCase))
                            ?htmlUrl:RepoPrefix+"releases/latest";
                        if(updateBtn!=null){updateBtn.Text="新版 "+tag;updateBtn.Invalidate();}
                        status.ForeColor=Gold;
                        status.Text="发现新版本 "+tag+"（当前 "+CurrentVersion+"），点击顶部「新版 "+tag+"」一键更新。";
                        if(!silent)PromptAndApplyUpdate();
                    }else{
                        hasUpdate=false;
                        if(updateBtn!=null)updateBtn.Text="检查更新";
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
        if(!hasUpdate || updatingApp)return;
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
        if(GameId()!=0){
            Problem("请先保存并完全退出游戏，再执行自动更新（避免游戏插件文件被占用）。");
            return;
        }
        StartAutoUpdate(latestZipUrl,latestTag);
    }

    void StartAutoUpdate(string zipUrl,string tag){
        updatingApp=true;
        foreach(Control c in Controls)if(c is Tile && !((Tile)c).system)c.Enabled=false;
        status.ForeColor=Gold;
        status.Text="正在下载 "+tag+" 更新包…";
        if(updateBtn!=null)updateBtn.Text="更新中…";
        string appRoot=Root.TrimEnd('\\','/');
        string exePath=Application.ExecutablePath;
        int selfPid=Process.GetCurrentProcess().Id;

        Task.Run(delegate{
            string tempDir=Path.Combine(Path.GetTempPath(),"DQM4Helper_update_"+Guid.NewGuid().ToString("N"));
            string zipPath=Path.Combine(tempDir,"update.zip");
            string stageDir=Path.Combine(tempDir,"stage");
            try{
                Directory.CreateDirectory(tempDir);
                ServicePointManager.SecurityProtocol=(SecurityProtocolType)3072 | SecurityProtocolType.Tls12;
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
                try{BeginInvoke((Action)(()=>{status.Text="正在解压并准备应用更新…";}));}catch(InvalidOperationException){}
                ZipFile.ExtractToDirectory(zipPath,stageDir);
                string srcRoot=stageDir;
                if(!File.Exists(Path.Combine(srcRoot,"原野手记.exe"))){
                    var dirs=Directory.GetDirectories(stageDir);
                    if(dirs.Length==1 && File.Exists(Path.Combine(dirs[0],"原野手记.exe")))srcRoot=dirs[0];
                }
                if(!File.Exists(Path.Combine(srcRoot,"原野手记.exe")))
                    throw new InvalidOperationException("更新包格式异常，未找到 原野手记.exe");

                string scriptPath=Path.Combine(tempDir,"apply.ps1");
                string ps=
                    "$ErrorActionPreference='Stop'\r\n"+
                    "$pidToWait="+selfPid+"\r\n"+
                    "for($i=0;$i -lt 60;$i++){ if(-not (Get-Process -Id $pidToWait -ErrorAction SilentlyContinue)){ break }; Start-Sleep -Milliseconds 250 }\r\n"+
                    "$src='"+srcRoot.Replace("'","''")+"'\r\n"+
                    "$dst='"+appRoot.Replace("'","''")+"'\r\n"+
                    "Get-ChildItem -Path $src -Recurse -File | ForEach-Object {\r\n"+
                    "  $rel=$_.FullName.Substring($src.Length).TrimStart('\\','/')\r\n"+
                    "  $target=Join-Path $dst $rel\r\n"+
                    "  $dir=Split-Path $target -Parent\r\n"+
                    "  if(-not (Test-Path $dir)){ New-Item -ItemType Directory -Path $dir -Force | Out-Null }\r\n"+
                    "  Copy-Item -Path $_.FullName -Destination $target -Force\r\n"+
                    "}\r\n"+
                    "Start-Process -FilePath '"+exePath.Replace("'","''")+"' -WorkingDirectory $dst\r\n"+
                    "Start-Sleep -Seconds 1\r\n"+
                    "Remove-Item -Path '"+tempDir.Replace("'","''")+"' -Recurse -Force -ErrorAction SilentlyContinue\r\n";
                File.WriteAllText(scriptPath,ps,new UTF8Encoding(true));

                var psi=new ProcessStartInfo(Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe"),
                    "-NoLogo -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \""+scriptPath+"\""){
                    UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=tempDir
                };
                psi.EnvironmentVariables.Remove("PSModulePath");
                Process.Start(psi);

                BeginInvoke((Action)delegate{
                    quit=true;
                    Close();
                });
            }catch(Exception ex){
                try{if(Directory.Exists(tempDir))Directory.Delete(tempDir,true);}catch(Exception){}
                if(!IsDisposed)try{
                    BeginInvoke((Action)delegate{
                        updatingApp=false;
                        foreach(Control c in Controls)if(c is Tile)c.Enabled=true;
                        if(updateBtn!=null)updateBtn.Text=hasUpdate?"新版 "+latestTag:"检查更新";
                        Problem("自动更新失败："+ex.Message);
                    });
                }catch(InvalidOperationException){}
            }
        });
    }
}
