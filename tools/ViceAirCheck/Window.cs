using System;
using System.Drawing;
using System.IO;
using System.Diagnostics;
using System.Threading.Tasks;
using System.Windows.Forms;

internal sealed class Window : Form
{
    static Color Dark=Color.FromArgb(13,22,38), PanelColor=Color.FromArgb(26,41,63);
    static Color Mint=Color.FromArgb(107,234,206), Ink=Color.FromArgb(243,247,255);
    static Color Muted=Color.FromArgb(194,208,228), Amber=Color.FromArgb(255,206,142);
    Label path,latest,core,radio,rewind,notice,advice;
    Button browse,refresh;
    string folder,current;
    Check.Scan result;
    bool busy;
    Label Caption(Control parent,string text,int x,int y,int w,int h,float size,Color fg,bool bold=false){
        var l=new Label{
            Text=text,AutoSize=false,Location=new Point(x,y),Size=new Size(w,h),
            Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular),
            ForeColor=fg,BackColor=parent.BackColor,UseMnemonic=false,
            TextAlign=ContentAlignment.MiddleLeft,AutoEllipsis=true,AccessibleName=text
        };
        parent.Controls.Add(l);
        return l;
    }
    Button ActionButton(Control parent,string text,int x,int y,int w,EventHandler action,bool primary=false){
        var b=new Button{Text=text,Location=new Point(x,y),Size=new Size(w,39),
            BackColor=primary?Mint:Color.FromArgb(40,60,85),ForeColor=primary?Dark:Ink,
            UseVisualStyleBackColor=false,Font=new Font("Segoe UI",10,FontStyle.Bold),
            FlatStyle=FlatStyle.Flat,Cursor=Cursors.Hand,AccessibleName=text};
        b.FlatAppearance.BorderSize=0;
        b.Click+=action;parent.Controls.Add(b);return b;
    }
    Label Tile(int x,string caption){
        var p=new Panel{Location=new Point(x,179),Size=new Size(217,83),BackColor=PanelColor};
        Controls.Add(p);
        Caption(p,caption,14,9,193,23,9,Muted,true);
        return Caption(p,"—",14,32,197,39,12,Ink,true);
    }
    static void Set(Label l,string value) {l.Text=value;l.AccessibleName=value;}
    internal Window(){
        AutoScaleDimensions=new SizeF(96F,96F);AutoScaleMode=AutoScaleMode.Dpi;
        Text="Vice Air Check";BackColor=Dark;ForeColor=Ink;
        ClientSize=new Size(728,500);FormBorderStyle=FormBorderStyle.FixedSingle;
        StartPosition=FormStartPosition.CenterScreen;MaximizeBox=false;
        Font=new Font("Segoe UI",10);ShowIcon=false;
        Caption(this,"VICE AIR    /    WINDOWS",26,16,392,23,9,Mint,true);
        Caption(this,"Check the pause menu",24,39,446,45,20,Ink,true);
        latest=Caption(this,"Latest VISE    …",470,42,231,36,11,Mint,true);
        latest.TextAlign=ContentAlignment.MiddleRight;
        Caption(this,"LAUNCHER FOLDER",26,92,312,20,9,Muted,true);
        path=Caption(this,"Choose a copy of your game launcher",26,115,485,37,11,Ink);
        browse=ActionButton(this,"Choose folder",525,112,176,Pick,true);
        core=Tile(26,"VISE  /  INSTALLED");radio=Tile(255,"VICE AIR RADIO");rewind=Tile(484,"VICE REWIND");
        notice=Caption(this,"Before you update",26,279,670,33,14,Ink,true);
        advice=Caption(this,Check.Advice(null,null),26,315,669,68,11,Muted);
        advice.TextAlign=ContentAlignment.TopLeft;
        refresh=ActionButton(this,"Check again",26,397,151,async(s,e)=>await RefreshAll(true));
        ActionButton(this,"Vice Air guide",187,397,162,(s,e)=>Visit(Check.Guide));
        ActionButton(this,"Official VISE releases",359,397,224,(s,e)=>Visit(Check.Notes));
        ActionButton(this,"Close",593,397,108,(s,e)=>Close());
        Caption(this,"Read only   •   Checks GitHub for VISE   •   Folder paths stay on your PC",26,451,676,28,9,Muted);
        AllowDrop=true;
        DragEnter+=(s,e)=>e.Effect=!busy && e.Data.GetDataPresent(DataFormats.FileDrop)?DragDropEffects.Copy:DragDropEffects.None;
        DragDrop+=async(s,e)=>{
            var items=e.Data.GetData(DataFormats.FileDrop) as string[];
            if(!busy&&items!=null&&items.Length==1){folder=items[0];await RefreshAll(false);}
        };
    }
    void Visit(string url){
        try{Process.Start(new ProcessStartInfo(url){UseShellExecute=true});}
        catch{MessageBox.Show(this,url,"Open this link in your browser");}
    }
    async void Pick(object sender,EventArgs e){
        if(busy)return;
        using(var dlg=new FolderBrowserDialog{Description="Choose the launcher folder containing vise_core.dll or its plugins folder.",ShowNewFolderButton=false}){
            if(!String.IsNullOrEmpty(folder))dlg.SelectedPath=folder;
            if(dlg.ShowDialog(this)!=DialogResult.OK)return;
            folder=dlg.SelectedPath;
        }
        await RefreshAll(false);
    }
    async Task RefreshAll(bool online){
        if(busy)return;
        busy=true;refresh.Enabled=browse.Enabled=false;
        string target=folder;
        Set(notice,online?"Checking GitHub and local files…":"Reading the selected folder…");
        Set(advice,"No game files will be changed.");
        var query=online?Task.Run<string>(()=>Check.Latest()):Task.FromResult(current);
        Check.Scan scan=null;
        if(target!=null){
            try{scan=await Task.Run(()=>Check.Inspect(target));}catch{scan=null;}
        }
        current=await query;
        if(IsDisposed||Disposing)return;
        ShowResult(target,scan,current);
        busy=false;refresh.Enabled=browse.Enabled=true;
    }
    internal void ShowResult(string target,Check.Scan scan,string version){
        result=scan;
        Set(latest,version==null?"VISE check offline":"Latest VISE    "+version);
        latest.ForeColor=version==null?Amber:Mint;
        Set(path,target??"Choose a copy of your game launcher");
        Set(core,result==null?"—":result.LoaderText);
        Set(radio,result==null?"—":result.RadioText);
        Set(rewind,result==null?"—":result.RewindText);
        Set(notice,result==null?(target==null?"Before you update":"Check the folder"):
            result.Matched?"Current menu files match":result.RadioRecognized?"Review the menu before updating":"Menu support unknown");
        notice.ForeColor=result==null&&target==null?Ink:result!=null&&result.Matched?Mint:Amber;
        if(result!=null && result.Matched && version!=null &&
           new Version(version)>new Version(result.Version) && !result.Recognizes(version)){
            notice.ForeColor=Amber;
            Set(notice,"Current files match   /   Review the update first");
        }
        Set(advice,result==null&&target!=null?
            "Choose a readable local launcher folder with VISE or plugins. Select the actual folder instead of a shortcut or link.":
            Check.Advice(result,version));
    }
    [STAThread]
    static void Main(){
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        using(var view=new Window()){
            view.Shown+=async(s,e)=>await view.RefreshAll(true);
            Application.Run(view);
        }
    }
}
