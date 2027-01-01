using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Collections.Generic;

sealed partial class Journal {
    bool maintenance;
    Button manage;
    readonly Dictionary<string,Bitmap> art=new Dictionary<string,Bitmap>();
    void SetPage(bool mods){
        maintenance=mods;
        foreach(Control c in Controls){
            Tile t=c as Tile;
            if(t!=null && t.section!=0)t.Visible=t.section==(mods?2:1);
        }
        manage.Text=mods?"返回首页":"设置";
        minimizeOnStart.Visible=closeToTray.Visible=followSteam.Visible=mods;
        summary.Visible=!mods;AcceptButton=mods || NeedsSetup || busy?null:play;
        SetActions();
        if(ActiveControl!=null && !ActiveControl.Visible)ActiveControl=null;
        Invalidate(true);
    }
    bool VerifyHome(){
        if(!art.ContainsKey(Hero) || art[Hero]==null || !play.Visible || !book.Visible || install.Visible || minimizeOnStart.Visible)return false;
        manage.PerformClick();
        if(!maintenance || !minimizeOnStart.Visible || !closeToTray.Visible || !followSteam.Visible || play.Visible || book.Visible || !check.Visible || !install.Visible || !displaySettings.Visible || clean.Visible!=resident || !shortcut.Visible)return false;
        manage.PerformClick();
        if(maintenance || minimizeOnStart.Visible || closeToTray.Visible || followSteam.Visible || !play.Visible || !book.Visible || install.Visible || !summary.Visible)return false;
        bool hasPlans=false,hasTeam=false;
        foreach(Control c in Controls){
            if(!(c is Tile) || !((Tile)c).navigation)continue;
            if(c.Text=="培养计划" && c.Visible)hasPlans=true;
            if(c.Text=="我的队伍" && c.Visible)hasTeam=true;
            foreach(Control other in Controls)
                if(other!=c && other.Visible && c.Bounds.IntersectsWith(other.Bounds))return false;
        }
        if(!hasPlans || !hasTeam || Command("Book","",(int)Page.Lineup).Arguments!="--book 14" ||
           Command("Book","",(int)Page.Plans).Arguments!="--book 15" || Command("Book","",(int)Page.Tree).Arguments!="--book 11" ||
           Command("Book","",(int)Page.TreeRanch).Arguments!="--book 12" ||
           Command("Book","",(int)Page.TreeTeam).Arguments!="--book 13")return false;
        foreach(Control c in Controls)if(!ClientRectangle.Contains(c.Bounds))return false;
        return true;
    }
    protected override void WndProc(ref Message m){
        base.WndProc(ref m);
        if(m.Msg==0x84 && m.Result==(IntPtr)1 && PointToClient(Cursor.Position).Y<60)m.Result=(IntPtr)2;
    }
    protected override bool ProcessCmdKey(ref Message msg,Keys key){
        if(key==Keys.Escape && maintenance && manage.Enabled){SetPage(false);return true;}
        if(key==(Keys.Control|Keys.T) && !maintenance && !updatingApp && (!busy || Browsing)){OpenPage(Page.Tree);return true;}
        if(key==(Keys.Control|Keys.B) && !maintenance && !updatingApp && (!busy || Browsing)){OpenPage(Page.Lineup);return true;}
        return base.ProcessCmdKey(ref msg,key);
    }
    static GraphicsPath Round(int x,int y,int w,int h,int r){
        var p=new GraphicsPath();int d=2*r;
        p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
        p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();return p;
    }
    static void LabelAt(Graphics g,string text,int x,int y,int w,int h,int size,Color color,bool bold,bool center=false){
        using(var f=Face(size,bold))using(var brush=new SolidBrush(color))
        using(var fmt=new StringFormat{Alignment=center?StringAlignment.Center:StringAlignment.Near,LineAlignment=StringAlignment.Center,FormatFlags=StringFormatFlags.NoWrap,Trimming=StringTrimming.EllipsisCharacter})
            g.DrawString(text,f,brush,new RectangleF(x,y,w,h),fmt);
    }
    static void Star(Graphics g,Color color,float x,float y,float r,int n=4){
        var pts=new PointF[n*2];
        for(int i=0;i<pts.Length;i++){
            double angle=Math.PI*i/n-Math.PI/2;
            float a=i%2==0?r:r*(n==4?.31f:.52f);
            pts[i]=new PointF(x+a*(float)Math.Cos(angle),y+a*(float)Math.Sin(angle));
        }
        using(var b=new SolidBrush(color))g.FillPolygon(b,pts);
    }
    static void Prepare(Graphics g){
        g.SmoothingMode=SmoothingMode.AntiAlias;g.InterpolationMode=InterpolationMode.HighQualityBicubic;
        g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
    }
    static void JournalSymbol(Graphics g,int index,int y,Color accent){
        var saved=g.Save();
        g.TranslateTransform(80,y);
        using(var fill=new LinearGradientBrush(new Rectangle(-34,-34,68,68),Color.FromArgb(130,accent),Color.FromArgb(13,23,40),70f))
            g.FillEllipse(fill,-34,-34,68,68);
        using(var p=new Pen(Paper,2.7f)){
            p.LineJoin=LineJoin.Round;p.StartCap=p.EndCap=LineCap.Round;
            if(index==0){
                foreach(int sign in new[]{-1,1}){
                    using(var page=new GraphicsPath()){
                        page.AddBezier(0,-10,sign*5,-15,sign*13,-16,sign*19,-14);
                        page.AddLine(sign*19,-14,sign*19,12);
                        page.AddBezier(sign*19,12,sign*13,10,sign*5,11,0,16);
                        page.CloseFigure();g.DrawPath(p,page);
                    }
                }
                Star(g,Gold,10,-2,6);
            }else if(index==5){
                g.DrawEllipse(p,-6,-11,12,12);
                g.DrawArc(p,-12,5,24,24,180,180);
                foreach(int sign in new[]{-1,1}){
                    g.DrawEllipse(p,sign*16-4,-7,8,8);
                    g.DrawArc(p,sign*16-7,5,14,14,sign==1?270:180,90);
                }
                Star(g,Gold,0,-19,5);
            }else if(index==1){
                g.DrawLine(p,-8,0,0,0);
                g.DrawLines(p,new[]{new Point(8,-13),new Point(0,-13),new Point(0,13),new Point(8,13)});
                foreach(int dy in new[]{-13,13})g.DrawEllipse(p,8,dy-5,10,10);
                Star(g,Gold,-13,0,12);
            }else if(index==2){
                using(var heart=new GraphicsPath()){
                    heart.AddBezier(0,-9,-10,-25,-34,-7,0,17);
                    heart.AddBezier(0,17,34,-7,10,-25,0,-9);
                    g.DrawPath(p,heart);
                }
                Star(g,Gold,0,-1,7);
            }else{
                g.DrawLines(p,new[]{new Point(-21,-2),new Point(-11,-15),new Point(0,-19),new Point(11,-15),new Point(21,-2)});
                g.DrawLines(p,new[]{new Point(-16,-2),new Point(-16,15),new Point(16,15),new Point(16,-2)});
                g.DrawRectangle(p,-7,1,14,14);g.DrawLine(p,-6,2,6,14);g.DrawLine(p,6,2,-6,14);
                Star(g,Gold,0,-9,5);
            }
        }
        g.Restore(saved);
    }
    protected override void OnPaint(PaintEventArgs e){
        base.OnPaint(e);
        var g=e.Graphics;Prepare(g);
        using(var line=new Pen(Color.FromArgb(47,58,77))){
            g.DrawRectangle(line,0,0,899,611);g.DrawLine(line,26,552,874,552);
            g.DrawLine(line,809,19,809,41);
        }
        using(var line=new Pen(Gold,1.6f))g.DrawPolygon(line,new[]{new Point(42,11),new Point(58,30),new Point(42,49),new Point(26,30)});
        Star(g,Gold,42,30,13);
        LabelAt(g,"原野手记",67,8,118,43,22,Paper,true);
        LabelAt(g,"DQM4   /   COMPANION    "+CurrentVersion,172,11,210,40,11,Soft,true);
        using(var dot=new SolidBrush(status!=null && status.ForeColor!=Soft?status.ForeColor:Color.FromArgb(115,214,181)))g.FillEllipse(dot,27,578,7,7);
        if(maintenance){
            using(var b=new SolidBrush(PanelInk)){
                foreach(var rect in new[]{new Rectangle(26,68,848,134),new Rectangle(26,214,848,173),new Rectangle(26,399,848,136)})
                    using(var path=Round(rect.X,rect.Y,rect.Width,rect.Height,14))g.FillPath(b,path);
            }
            LabelAt(g,"启动与窗口",50,79,350,36,19,Paper,true);
            LabelAt(g,"点击任务栏图标展开手记。",51,151,267,33,14,Soft,false);
            LabelAt(g,"双击展开，右键退出会关闭离线窗口。",327,151,278,33,14,Soft,false);
            LabelAt(g,missing?"请先修复游戏插件。":"从桌面同时启动游戏和助手。",613,151,246,33,14,Soft,false,true);
            LabelAt(g,"游戏插件",50,225,214,36,19,Paper,true);
            LabelAt(g,gameRunning?"退出游戏后才能更改插件":busy && mode=="Book"?"关闭离线窗口后才能更改插件":"仅限单机使用",548,226,301,34,14,Gold,false,true);
            LabelAt(g,missing?"修复插件后可用。":!resident?"安装游戏插件后可用。":"手记需保持运行，最小化或收起到托盘都可以。",399,266,447,36,14,Soft,false);
            LabelAt(g,"图鉴与原野",50,410,350,36,19,Paper,true);
            LabelAt(g,"离线也能查看头像",244,460,205,44,14,Soft,false);
            LabelAt(g,"调整高亮、字号与位置",650,460,207,44,14,Soft,false);
            return;
        }
        using(var path=Round(26,61,848,274,15)){
            var save=g.Save();g.SetClip(path,CombineMode.Intersect);
            Bitmap img;
            if(art.TryGetValue(Hero,out img) && img!=null){
                float scale=Math.Max(848f/img.Width,274f/img.Height);
                float w=img.Width*scale,h=img.Height*scale;
                g.DrawImage(img,26+(848-w)/2,61+(274-h)/2,w,h);
            }
            using(var shade=new LinearGradientBrush(new Rectangle(25,61,376,274),Color.FromArgb(188,9,16,30),Color.FromArgb(0,9,16,30),0f))g.FillRectangle(shade,26,61,374,274);
            if(art.TryGetValue(Logo,out img))g.DrawImage(img,NeedsSetup && !playing && !(busy && mode=="Run")?new Rectangle(73,66,231,136):new Rectangle(59,73,289,170));
            else{
                Star(g,Gold,66,104,9);
                LabelAt(g,"DQM4   /   FIELD JOURNAL",85,90,280,28,13,Gold,true);
                LabelAt(g,"原野手记",48,112,306,70,46,Paper,true);
            }
            if(NeedsSetup && !playing && !(busy && mode=="Run")){
                using(var shadow=new LinearGradientBrush(new Rectangle(25,185,368,150),Color.FromArgb(0,9,16,30),Color.FromArgb(199,9,16,30),90f))g.FillRectangle(shadow,26,185,366,150);
                LabelAt(g,gameRunning?"请先退出游戏":missing?"游戏插件文件缺失":"首次使用  ·  推荐安装游戏插件",52,190,335,30,17,Paper,true);
                LabelAt(g,gameRunning?"更改游戏插件前需要先退出游戏。":missing?"修复插件后即可使用原野助手。":"只想试一次？选择「临时启动」。",52,217,336,26,13,Paper,false);
            }
            g.Restore(save);
            using(var edge=new Pen(Color.FromArgb(110,255,213,144)))g.DrawPath(edge,path);
        }
        LabelAt(g,"冒险手记",25,345,152,38,19,Paper,true);
        Star(g,Gold,118,365,6);
        LabelAt(g,"Ctrl + B  我的队伍      Ctrl + T  合成树",144,346,343,36,14,Soft,false);
    }
    Button ActionButton(string str,int x,int y,int w,int h,string kind,EventHandler click){
        Tile t=new Tile(this,kind){Text=str,AccessibleName=str,Bounds=new Rectangle(x,y,w,h),Cursor=Cursors.Hand,BackColor=Color.Transparent};
        t.Click+=click;Controls.Add(t);return t;
    }
    sealed class PreferenceBox:CheckBox {
        protected override void OnPaint(PaintEventArgs e){
            if(Enabled){base.OnPaint(e);return;}
            var g=e.Graphics;g.Clear(PanelInk);Prepare(g);
            using(var border=new Pen(Soft))g.DrawRectangle(border,0,9,12,12);
            if(Checked)using(var mark=new Pen(Soft,2))g.DrawLines(mark,new[]{new Point(2,15),new Point(5,18),new Point(10,12)});
            LabelAt(g,Text,17,0,Width-17,Height,15,Soft,false);
        }
    }
    sealed class Tile:Button {
        readonly Journal owner;
        readonly string id;
        readonly int index;
        public readonly int section;
        public bool navigation {get{return index>=0;}}
        public bool system {get{return id=="min" || id=="close";}}
        bool hot,down;
        static readonly string[] cards={"dex","route","wish","farm","medal","party"};
        static readonly string[] portraits={"3.png","","7.png","10.png","",""};
        static readonly int[] hues={0x62BDFF,0xB29BFF,0xFF93B4,0x71DBB4,0xFFCF68,0x62E0DF};
        public Tile(Journal window,string key){
            owner=window;id=key;index=Array.IndexOf(cards,id);
            section=(system || key=="manage" || key=="update")?0:(index>=0 || key=="play" || key=="link")?1:2;
            FlatStyle=FlatStyle.Flat;FlatAppearance.BorderSize=0;
            SetStyle(ControlStyles.UserPaint|ControlStyles.AllPaintingInWmPaint|ControlStyles.OptimizedDoubleBuffer|ControlStyles.SupportsTransparentBackColor,true);
            TabStop=!system;
        }
        protected override void OnMouseEnter(EventArgs e){base.OnMouseEnter(e);hot=true;Invalidate();}
        protected override void OnMouseLeave(EventArgs e){base.OnMouseLeave(e);hot=down=false;Invalidate();}
        protected override void OnMouseDown(MouseEventArgs e){base.OnMouseDown(e);down=true;Invalidate();}
        protected override void OnMouseUp(MouseEventArgs e){base.OnMouseUp(e);down=false;Invalidate();}
        protected override void OnGotFocus(EventArgs e){base.OnGotFocus(e);Invalidate();}
        protected override void OnLostFocus(EventArgs e){base.OnLostFocus(e);Invalidate();}
        protected override void OnTextChanged(EventArgs e){base.OnTextChanged(e);AccessibleName=Text;Invalidate();}
        protected override void OnSizeChanged(EventArgs e){
            base.OnSizeChanged(e);
            if(section==1 && index<0 && Width>4 && Height>4){
                var old=Region;
                using(var p=Round(1,1,Width-2,Height-2,9))Region=new Region(p);
                if(old!=null)old.Dispose();
            }
        }
        protected override void OnPaintBackground(PaintEventArgs e){
            if(section==1 && index<0)base.OnPaintBackground(e);
        }
        protected override void OnPaint(PaintEventArgs e){
            var g=e.Graphics;Prepare(g);
            if(section==0 || index>=0)g.Clear(Ink);
            else if(section==2)g.Clear(PanelInk);
            bool focus=Focused && ShowFocusCues,lit=Enabled && (hot || focus);
            int w=Width,h=Height;
            Color accent=index>=0?Color.FromArgb(unchecked((int)0xFF000000)|hues[index]):Gold;
            bool primary=id=="play" || (id=="install" && owner.NeedsSetup) || (id=="update" && owner.hasUpdate);
            using(var path=Round(2,2,w-5,h-5,index>=0?14:8)){
                if(index>=0){
                    using(var b=new SolidBrush(PanelInk))g.FillPath(b,path);
                    using(var glow=new LinearGradientBrush(ClientRectangle,Color.FromArgb(lit?118:68,accent),Color.FromArgb(0,accent),90f))g.FillPath(glow,path);
                    int y=lit?49:52;
                    var iconState=g.Save();
                    g.TranslateTransform((w-160)/2f,0);
                    using(var pen=new Pen(Color.FromArgb(95,accent),1.5f))g.DrawEllipse(pen,41,y-39,78,78);
                    Star(g,accent,32,y+12,5);Star(g,accent,128,y-13,7);Star(g,Color.FromArgb(171,accent),121,y-24,3);
                    Bitmap img;
                    if(owner.art.TryGetValue(portraits[index],out img)){
                        var saved=g.Save();using(var circle=new GraphicsPath()){
                            circle.AddEllipse(45,y-35,70,70);g.SetClip(circle,CombineMode.Intersect);
                            g.DrawImage(img,41,y-39,78,78);
                        }g.Restore(saved);
                    }else if(index!=4){
                        JournalSymbol(g,index,y,accent);
                    }else{
                        using(var b=new LinearGradientBrush(new Rectangle(45,y-35,70,70),Color.FromArgb(255,237,145),Color.FromArgb(228,134,36),60f))g.FillEllipse(b,45,y-35,70,70);
                        using(var pen=new Pen(Color.FromArgb(154,84,23),2))g.DrawEllipse(pen,51,y-29,58,58);
                        Star(g,Color.FromArgb(160,83,23),80,y+2,25,5);Star(g,Color.FromArgb(255,245,160),80,y-1,23,5);
                    }
                    g.Restore(iconState);
                    LabelAt(g,Text,0,94,w,35,17,lit?accent:Paper,true,true);
                }else{
                    Color bg=primary?Gold:section==0?Ink:Color.FromArgb(31,45,65);
                    if(lit)bg=primary?Color.FromArgb(255,224,169):id=="close"?Color.IndianRed:Color.FromArgb(49,66,90);
                    using(var b=new SolidBrush(bg))g.FillPath(b,path);
                    Color fg=primary?Ink:section==0&&!lit?Soft:Paper;
                    if(down)g.TranslateTransform(0,1);
                    string glyph=id=="play"?(owner.playing?"\uE921":owner.canCancel?"\uE711":owner.NeedsSetup && !owner.busy?"\uE896":owner.gameRunning?"\uE71B":"\uE768"):id=="link"?"\uE768":id=="update"?"\uE895":id=="manage"?(owner.maintenance?"\uE72B":"\uE713"):id=="min"?"\uE921":id=="close"?"\uE8BB":"";
                    if(glyph!="")using(var f=new Font("Segoe MDL2 Assets",system?13:16,GraphicsUnit.Pixel))using(var b=new SolidBrush(fg))
                        g.DrawString(glyph,f,b,system?9:id=="play"?17:9,h/2-9);
                    if(!system)LabelAt(g,Text,glyph==""?0:22,0,w-(glyph==""?0:22),h,id=="play"?16:14,fg,primary,true);
                    if(down)g.ResetTransform();
                }
                if(section!=0 || lit)using(var pen=new Pen(lit?accent:primary?Color.FromArgb(255,229,168):Color.FromArgb(75,accent),lit?2:1))g.DrawPath(pen,path);
                if(!Enabled || down)using(var b=new SolidBrush(Color.FromArgb(down?44:120,Ink)))g.FillPath(b,path);
            }
        }
    }
}
