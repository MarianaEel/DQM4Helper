using System;
using System.IO;
using System.Drawing;
using System.Collections.Generic;
using Microsoft.Win32;

sealed partial class Journal {
    // Only inspect the Steam client's library artwork for this app. Never copy
    // a Steam file into the project, release directory or user's image cache.
    const string App = "3681610";
    const string Hero = "library_hero.jpg";
    const string Logo = "logo.png";
    static string heroPath;
    static string SteamCache(){
        foreach(string key in new[]{@"HKEY_CURRENT_USER\Software\Valve\Steam",
                @"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam",
                @"HKEY_LOCAL_MACHINE\SOFTWARE\Valve\Steam"}){
            try{
                string root=Registry.GetValue(key,key.StartsWith("HKEY_CURRENT_USER",StringComparison.Ordinal)?"SteamPath":"InstallPath",null) as string;
                if(String.IsNullOrEmpty(root) || root.Length<3 || root[1]!=':' || (root[2]!='/' && root[2]!='\\'))continue;
                string dir=Path.Combine(Path.GetFullPath(root),"appcache","librarycache");
                if(Directory.Exists(dir))return dir;
            }catch(IOException){}catch(ArgumentException){}catch(UnauthorizedAccessException){}
             catch(System.Security.SecurityException){}catch(NotSupportedException){}
        }
        return null;
    }
    static bool Local(string path){
        return (File.GetAttributes(path)&FileAttributes.ReparsePoint)==0;
    }
    static List<string> Candidates(string cache,string file){
        var result=new List<string>();
        if(String.IsNullOrEmpty(cache))return result;
        string app=Path.Combine(cache,App);
        try{
            if(!Local(cache))return result;
            if(Directory.Exists(app) && Local(app)){
                foreach(string folder in Directory.EnumerateDirectories(app)){
                    if(result.Count>=64)break;
                    var leaf=Path.GetFileName(folder);
                    if((leaf.Length==40 || leaf.Length==64) && Array.TrueForAll(leaf.ToCharArray(),Uri.IsHexDigit)
                       && Local(folder)){
                        var candidate=Path.Combine(folder,file);
                        if(File.Exists(candidate))result.Add(candidate);
                    }
                }
                result.Add(Path.Combine(app,file));
            }
            result.Add(Path.Combine(cache,App+"_"+file));
            result.Sort(delegate(string a,string b){return File.GetLastWriteTimeUtc(b).CompareTo(File.GetLastWriteTimeUtc(a));});
        }catch(IOException){}catch(UnauthorizedAccessException){}catch(System.Security.SecurityException){}
        return result;
    }
    static Bitmap Decode(Stream stream){
        if(stream==null || stream.Length<24 || stream.Length>16*1024*1024)return null;
        using(var img=Image.FromStream(stream,false,false)){
            if(img.Width>8192 || img.Height>8192 || (long)img.Width*img.Height>20000000)return null;
            return new Bitmap(img);
        }
    }
    static Bitmap ReadArt(string path){
        try{
            if(File.Exists(path) && Local(path))
                using(var stream=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete))
                    return Decode(stream);
        }catch(IOException){}catch(UnauthorizedAccessException){}catch(System.Security.SecurityException){}
         catch(ArgumentException){}catch(OutOfMemoryException){}catch(System.Runtime.InteropServices.ExternalException){}
        return null;
    }
    static Bitmap Embedded(string resource){
        using(var stream=typeof(Journal).Assembly.GetManifestResourceStream(resource))return Decode(stream);
    }
    void LoadArt(bool fallback){
        heroPath=null;
        string cache=fallback?null:SteamCache();
        if(!fallback)foreach(string file in new[]{Hero,Logo,"3.png","29.png","7.png","10.png"}){
            var choices=new List<string>();
            if(file==Hero || file==Logo){
                choices.Add(At(Path.Combine("data","home",file)));
                choices.AddRange(Candidates(cache,file));
            }else{
                choices.Add(At(Path.Combine("data","portraits",file)));
                choices.Add(At(Path.Combine("build","wiki-icons",file)));
                choices.Add(At(Path.Combine("data","home",file)));
            }
            foreach(string path in choices){
                var image=ReadArt(path);
                if(image==null)continue;
                art[file]=image;
                if(file==Hero)heroPath=path;
                break;
            }
            if(!art.ContainsKey(file)){
                var packaged=Embedded("home."+file);
                if(packaged!=null)art[file]=packaged;
            }
        }
        if(!art.ContainsKey(Hero))art[Hero]=Embedded("journal.meadow.png");
        Disposed+=delegate{foreach(var img in art.Values)if(img!=null)img.Dispose();};
    }
}
