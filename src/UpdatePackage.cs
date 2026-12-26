using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

[assembly: System.Reflection.AssemblyVersion(UpdatePackage.Number + ".0")]
[assembly: System.Reflection.AssemblyInformationalVersion(UpdatePackage.Version)]

// The worker loads the launcher assembly into memory so the executable can be replaced.
public static class UpdatePackage {
    internal const string Number="0.19.0";
    public const string Version="v"+Number;
    const string Launcher="原野手记.exe";
    public const long MaxDownload=64L*1024*1024;

    public static string ZipName(string tag){
        if(!Regex.IsMatch(tag,@"\Av[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}\z"))
            throw new InvalidDataException("版本号格式异常。");
        return "DQM4Helper-"+tag+"-win-x64.zip";
    }

    public static string ParseChecksum(string text,string tag){
        var match=Regex.Match(text,@"\A([0-9a-fA-F]{64})  "+Regex.Escape(ZipName(tag))+@"\r?\n?\z");
        if(!match.Success)throw new InvalidDataException("校验文件格式或版本不符。");
        return match.Groups[1].Value;
    }

    static string[] PackageFiles(){
        using(var stream=typeof(UpdatePackage).Assembly.GetManifestResourceStream("journal.package"))
        using(var reader=new StreamReader(stream,Encoding.UTF8))
            return reader.ReadToEnd().Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
    }

    // Only shipped files can be replaced. Reject unknown paths, duplicates and partial packages.
    static void ReadPackage(string zip,string digest,string stage){
        using(var file=File.OpenRead(zip)){
            if(file.Length>MaxDownload)throw new InvalidDataException("更新包过大。");
            using(var hash=SHA256.Create()){
                string actual=BitConverter.ToString(hash.ComputeHash(file)).Replace("-","");
                if(!actual.Equals(digest,StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("更新包 SHA-256 校验失败，已取消更新。");
            }
            file.Position=0;
            var missing=new HashSet<string>(PackageFiles(),StringComparer.Ordinal);
            using(var archive=new ZipArchive(file,ZipArchiveMode.Read)){
                long remaining=128L*1024*1024;
                foreach(var entry in archive.Entries){
                    if(!missing.Remove(entry.FullName) || entry.Length<=0 || entry.Length>remaining)
                        throw new InvalidDataException("更新包文件清单异常，请到发布页手动更新。");
                    remaining-=entry.Length;
                    if(stage==null)continue;
                    string path=Path.Combine(stage,entry.FullName);
                    Directory.CreateDirectory(Path.GetDirectoryName(path));
                    using(var input=entry.Open())
                    using(var output=new FileStream(path,FileMode.CreateNew,FileAccess.Write)){
                        var buffer=new byte[32768];
                        int n;
                        while((n=input.Read(buffer,0,buffer.Length))>0){
                            if(output.Length+n>entry.Length)throw new InvalidDataException("文件过大。");
                            output.Write(buffer,0,n);
                        }
                        if(output.Length!=entry.Length)throw new InvalidDataException("文件不完整。");
                    }
                }
                if(missing.Count!=0)throw new InvalidDataException("更新包缺少文件。");
            }
        }
    }

    public static void Verify(string zip,string digest){ReadPackage(zip,digest,null);}

    static void CheckDestination(string root,string name){
        string path=root;
        foreach(var part in name.Split('/')){
            path=Path.Combine(path,part);
            if((Directory.Exists(path) || File.Exists(path)) &&
               (File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)
                throw new IOException("更新目录包含链接，请手动更新："+path);
        }
    }

    // Keep staging, backup and destination on the same volume for atomic per-file replacement.
    public static void Install(string root,string zip,string digest,Action restart){
        string work=Path.Combine(root,".update-"+Guid.NewGuid().ToString("N"));
        string stage=Path.Combine(work,"stage"),backup=Path.Combine(work,"backup");
        bool keep=false;
        var changed=new Stack<string>();
        Directory.CreateDirectory(work);
        try{
            ReadPackage(zip,digest,stage);
            var files=PackageFiles();
            foreach(var name in files)CheckDestination(root,name);
            foreach(var name in files){
                string source=Path.Combine(stage,name),target=Path.Combine(root,name);
                string old=Path.Combine(backup,name);
                Directory.CreateDirectory(Path.GetDirectoryName(target));
                if(File.Exists(target)){
                    Directory.CreateDirectory(Path.GetDirectoryName(old));
                    try{File.Replace(source,target,old);}
                    catch{
                        // Windows can move the original to its backup before reporting a failure.
                        if(File.Exists(old))changed.Push(name);
                        throw;
                    }
                }else File.Move(source,target);
                changed.Push(name);
            }
            if(restart!=null)restart();
        }catch(Exception error){
            while(changed.Count!=0){
                string name=changed.Pop(),old=Path.Combine(backup,name),target=Path.Combine(root,name);
                try{
                    if(File.Exists(old)){
                        if(File.Exists(target))File.Replace(old,target,null);
                        else File.Move(old,target);
                    }else File.Delete(target);
                }catch(Exception){keep=true;}
            }
            if(keep)throw new IOException("部分文件未能还原。请保留备份并手动恢复："+backup,error);
            throw new IOException("更新失败，已保留原版本。"+error.Message,error);
        }finally{
            if(!keep)try{Directory.Delete(work,true);}catch(IOException){}catch(UnauthorizedAccessException){}
        }
    }

    public static void RunWorker(string root,string zip,string digest,int pid){
        try{
            Process parent=null;
            try{parent=Process.GetProcessById(pid);}catch(ArgumentException){}
            if(parent!=null)using(parent){
                if(!parent.WaitForExit(20000))throw new IOException("启动器仍在运行，已取消更新。");
            }
            foreach(string key in new[]{"EXE","ROOT","ZIP","HASH","PID","READY"})
                Environment.SetEnvironmentVariable("DQM_UPDATE_"+key,null);
            bool first;
            using(var guard=new EventWaitHandle(false,EventResetMode.AutoReset,@"Local\DQM4.Journal.Launcher",out first)){
                if(!first || Process.GetProcessesByName("DragonQuestMonsters4-Win64-Shipping").Length!=0)
                    throw new IOException("游戏或启动器仍在运行，已取消更新。");
                Install(root,zip,digest,delegate{
                    guard.Close();
                    using(var p=Process.Start(new ProcessStartInfo(Path.Combine(root,Launcher)){
                        UseShellExecute=false,WorkingDirectory=root
                    })){
                        if(p==null)throw new IOException("新版启动器无法启动。");
                    }
                });
            }
        }catch(Exception ex){
            MessageBox.Show(ex.Message,"原野手记更新失败",MessageBoxButtons.OK,MessageBoxIcon.Error);
        }finally{
            try{File.Delete(zip);Directory.Delete(Path.GetDirectoryName(zip));}catch(Exception){}
        }
    }
}
