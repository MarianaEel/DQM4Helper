using System;
using System.IO;
using System.Net;
using System.Threading;
using System.Threading.Tasks;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using System.Windows.Media.Imaging;

sealed partial class Journal {
    const string WikiBase = "https://assets.gamewith.ai/dragon-quest-monsters-the-withered-world/";
    static readonly string[] WikiIndexPages = new[]{
        "https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/monsters",
        "https://gamewith.ai/dragon-quest-monsters-the-withered-world/en/monsters"
    };
    static readonly Regex IconUrlPattern = new Regex(
        @"https://assets\.gamewith\.ai/dragon-quest-monsters-the-withered-world/([0-9]{13}-[0-9]+)/icons/monsters/([0-9]+)\.webp",
        RegexOptions.Compiled);
    const int MaxIconBytes = 512 * 1024;
    static readonly Regex RevPattern = new Regex(@"^[0-9]{13}-[0-9]+$", RegexOptions.Compiled);
    volatile bool cachingPortraits;

    static List<KeyValuePair<int,string>> RefreshWikiIndex(List<KeyValuePair<int,string>> fallback){
        var known = new HashSet<int>();
        foreach(var kv in fallback) known.Add(kv.Key);
        var fresh = new Dictionary<int,string>();
        foreach(string pageUrl in WikiIndexPages){
            try{
                var req = (HttpWebRequest)WebRequest.Create(pageUrl);
                req.Timeout = 15000;
                req.ReadWriteTimeout = 15000;
                req.UserAgent = "Mozilla/5.0";
                using(var resp = (HttpWebResponse)req.GetResponse())
                using(var reader = new StreamReader(resp.GetResponseStream(), System.Text.Encoding.UTF8)){
                    string html = reader.ReadToEnd();
                    foreach(Match m in IconUrlPattern.Matches(html)){
                        int id;
                        if(Int32.TryParse(m.Groups[2].Value, out id) && (known.Count == 0 || known.Contains(id)))
                            fresh[id] = m.Groups[1].Value;
                    }
                }
                if(fresh.Count >= 550) break;
            }catch{}
        }
        if(fresh.Count < 550) return fallback;
        foreach(var kv in fallback) if(!fresh.ContainsKey(kv.Key)) fresh[kv.Key] = kv.Value;
        var merged = new List<KeyValuePair<int,string>>(fresh);
        merged.Sort((a, b) => a.Key.CompareTo(b.Key));
        try{
            string target = At(@"data\wiki.tsv");
            string tmp = target + ".tmp";
            using(var w = new StreamWriter(tmp, false, System.Text.Encoding.ASCII))
                foreach(var kv in merged) w.WriteLine(kv.Key + "\t" + kv.Value);
            if(File.Exists(target)) File.Delete(target);
            File.Move(tmp, target);
        }catch{}
        return merged;
    }

    static List<KeyValuePair<int,string>> ReadWikiIndex(){
        var list = new List<KeyValuePair<int,string>>();
        string path = At(@"data\wiki.tsv");
        if(!File.Exists(path)) return list;
        try{
            foreach(string raw in File.ReadAllLines(path)){
                string line = raw.Trim();
                if(line.Length == 0) continue;
                string[] parts = line.Split(new[]{' ','\t'}, StringSplitOptions.RemoveEmptyEntries);
                int id;
                if(parts.Length == 2 && Int32.TryParse(parts[0], out id) && id > 0 && RevPattern.IsMatch(parts[1]))
                    list.Add(new KeyValuePair<int,string>(id, parts[1]));
            }
        }catch(IOException){}catch(UnauthorizedAccessException){}
        return list;
    }

    static bool HasLocalPortrait(int id){
        string name = id + ".png";
        string custom = At(Path.Combine("data", "portraits", name));
        if(File.Exists(custom)) return true;
        string cached = At(Path.Combine("build", "wiki-icons", name));
        return File.Exists(cached);
    }

    static int CountLocalPortraits(List<KeyValuePair<int,string>> entries){
        int n = 0;
        foreach(var kv in entries) if(HasLocalPortrait(kv.Key)) n++;
        return n;
    }

    void MaybePromptPortraits(){
        if(cachingPortraits || busy) return;
        string marker = At(@"build\portraits-prompted.txt");
        if(File.Exists(marker)) return;
        var entries = ReadWikiIndex();
        if(entries.Count == 0) return;
        if(CountLocalPortraits(entries) >= entries.Count / 2){
            try{ Directory.CreateDirectory(At("build")); File.WriteAllText(marker, "ready"); }
            catch(IOException){}catch(UnauthorizedAccessException){}
            return;
        }
        try{ Directory.CreateDirectory(At("build")); File.WriteAllText(marker, "asked"); }
        catch(IOException){}catch(UnauthorizedAccessException){}
        string msg = "检测到本机尚未缓存怪物头像。\r\n\r\n" +
            "是否现在从社区攻略站（GameWith）下载头像并缓存到本机 build\\wiki-icons？\r\n" +
            "（仅保存在你自己的电脑，完成后图鉴离线秒开，不依赖 Python；选「否」则纯本地无图运行，之后随时可在「插件管理」里重新缓存。）";
        if(MessageBox.Show(this, msg, "缓存怪物头像", MessageBoxButtons.YesNo,
            MessageBoxIcon.Question, MessageBoxDefaultButton.Button1) == DialogResult.Yes){
            StartPortraitCache();
        }
    }

    static bool FetchOnePortrait(int id, string rev, string cacheDir){
        string target = Path.Combine(cacheDir, id + ".png");
        if(HasLocalPortrait(id)) return true;
        string temp = target + "." + Guid.NewGuid().ToString("N") + ".part";
        try{
            var req = (HttpWebRequest)WebRequest.Create(WikiBase + rev + "/icons/monsters/" + id + ".webp");
            req.AllowAutoRedirect = false;
            req.Timeout = 9000;
            req.ReadWriteTimeout = 9000;
            req.Accept = "image/webp";
            byte[] data;
            using(var resp = (HttpWebResponse)req.GetResponse()){
                if(resp.StatusCode != HttpStatusCode.OK) return false;
                string ct = resp.ContentType ?? "";
                if(!ct.StartsWith("image/webp", StringComparison.OrdinalIgnoreCase)) return false;
                using(var stream = resp.GetResponseStream())
                using(var ms = new MemoryStream()){
                    if(stream == null) return false;
                    byte[] buf = new byte[16384];
                    int read, total = 0;
                    while((read = stream.Read(buf, 0, buf.Length)) > 0){
                        total += read;
                        if(total > MaxIconBytes) return false;
                        ms.Write(buf, 0, read);
                    }
                    data = ms.ToArray();
                }
            }
            if(data.Length < 24) return false;
            using(var input = new MemoryStream(data)){
                var decoder = BitmapDecoder.Create(input, BitmapCreateOptions.PreservePixelFormat, BitmapCacheOption.OnLoad);
                if(decoder.Frames.Count == 0) return false;
                var frame = decoder.Frames[0];
                if(frame.PixelWidth <= 0 || frame.PixelWidth > 1024 || frame.PixelHeight <= 0 || frame.PixelHeight > 1024)
                    return false;
                var encoder = new PngBitmapEncoder();
                encoder.Frames.Add(BitmapFrame.Create(frame));
                using(var fs = new FileStream(temp, FileMode.Create, FileAccess.Write, FileShare.None))
                    encoder.Save(fs);
            }
            if(File.Exists(target)) File.Delete(target);
            File.Move(temp, target);
            return true;
        }catch{
            return false;
        }finally{
            try{ if(File.Exists(temp)) File.Delete(temp); }catch{}
        }
    }

    void StartPortraitCache(){
        if(cachingPortraits) return;
        var entries = ReadWikiIndex();
        if(entries.Count == 0){
            Problem("未找到 data\\wiki.tsv 索引文件，无法缓存头像。");
            return;
        }
        string cacheDir = At(@"build\wiki-icons");
        try{ Directory.CreateDirectory(cacheDir); }
        catch(Exception ex){ Problem("无法创建头像缓存目录：" + ex.Message); return; }
        cachingPortraits = true;
        if(cacheArt != null){ cacheArt.Enabled = false; cacheArt.Text = "正在缓存头像…"; }
        status.ForeColor = Soft;
        status.Text = "正在获取最新头像索引…";
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
        Task.Run(delegate{
            entries = RefreshWikiIndex(entries);
            int total = entries.Count, done = 0, ok = 0, added = 0;
            using(var gate = new SemaphoreSlim(4)){
                var tasks = new List<Task>(total);
                foreach(var kv in entries){
                    int id = kv.Key; string rev = kv.Value;
                    tasks.Add(Task.Run(delegate{
                        gate.Wait();
                        try{
                            bool existed = HasLocalPortrait(id);
                            if(existed){
                                Interlocked.Increment(ref ok);
                            }else if(FetchOnePortrait(id, rev, cacheDir)){
                                Interlocked.Increment(ref ok);
                                Interlocked.Increment(ref added);
                            }
                            int cur = Interlocked.Increment(ref done);
                            if(cur == total || cur % 12 == 0){
                                int curSnap = cur, okSnap = Volatile.Read(ref ok);
                                try{
                                    if(!IsDisposed && IsHandleCreated)
                                        BeginInvoke((Action)(()=>{
                                            status.ForeColor = Soft;
                                            status.Text = "正在缓存怪物头像：" + curSnap + " / " + total + "（已就绪 " + okSnap + "）";
                                            if(cacheArt != null) cacheArt.Text = "缓存中 " + curSnap + "/" + total;
                                        }));
                                }catch(ObjectDisposedException){}catch(InvalidOperationException){}
                            }
                        }finally{ gate.Release(); }
                    }));
                }
                Task.WaitAll(tasks.ToArray());
            }
            int finalOk = Volatile.Read(ref ok), finalAdded = Volatile.Read(ref added), missing = total - finalOk;
            try{
                if(!IsDisposed && IsHandleCreated)
                    BeginInvoke((Action)(()=>{
                        cachingPortraits = false;
                        if(cacheArt != null){ cacheArt.Enabled = !busy; cacheArt.Text = "缓存怪物头像"; }
                        status.ForeColor = finalOk > 0 ? Gold : System.Drawing.Color.FromArgb(255,166,142);
                        status.Text = finalOk > 0
                            ? "本地头像已就绪 " + finalOk + " / " + total + "（本次新增 " + finalAdded + " 张" + (missing > 0 ? "，" + missing + " 张源站暂缺" : "") + "）。"
                            : "头像下载失败，请检查网络连接或稍后在「插件管理」重试。";
                    }));
            }catch(ObjectDisposedException){}catch(InvalidOperationException){}
        });
    }
}
