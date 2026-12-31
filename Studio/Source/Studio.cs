using System;
using System.Collections.Generic;
using System.IO;
using System.Media;
using System.Reflection;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Automation.Peers;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Threading;
using Microsoft.Win32;

[assembly:AssemblyProduct("Vice Air Studio")]
[assembly:AssemblyTitle("Vice Air Studio")]
[assembly:AssemblyVersion("1.2.0.0")]
[assembly:AssemblyFileVersion("1.2.0.3")]

internal interface IAudio { void Play(Wave wav); void Stop(); }
internal sealed class LocalAudio:IAudio {
    private SoundPlayer player;
    private MemoryStream stream;
    public void Play(Wave wav){
        stream=new MemoryStream(wav.ToWav(),false);
        player=new SoundPlayer(stream);
        player.Load();
        player.Play();
    }
    public void Stop(){
        if(player!=null){player.Stop();player.Dispose();player=null;}
        if(stream!=null){stream.Dispose();stream=null;}
    }
}

internal sealed class Studio {
    internal readonly Window View;
    private readonly ListBox list;
    private readonly Session session;
    private readonly IAudio audio;
    private readonly IScriptReader reader;
    private bool reading;
    private int job;
    private readonly DispatcherTimer timer=new DispatcherTimer();
    private readonly List<TextBlock> marks=new List<TextBlock>();
    private readonly List<Row> rows=new List<Row>();
    private readonly Brush mint, muted, accent;
    private Row playing;
    private readonly List<Clip> visible=new List<Clip>();
    private readonly List<Clip> rewinds=new List<Clip>();
    private readonly List<string> groups=new List<string>();
    private readonly ComboBox group;
    private List<Clip> sequence;
    private bool comparing;
    private string rewindLabel{get{return "▶   Play all "+rewinds.Count+" rewinds";}}
    private int reel=-1;
    private string lastFolder;
    private Clip Current{get{return visible[list.SelectedIndex];}}
    private sealed class Row {
        internal Take Take;
        internal Border Panel;
        internal Button Listen, Choose;
        internal TextBlock Caption;
        internal string Duration;
    }
    private T Get<T>(string name)where T:FrameworkElement{return (T)View.FindName(name);}
    private void Click(string name,Action act){Get<Button>(name).Click+=(s,e)=>Run(act);}
    private void Run(Action action){
        try{action();}
        catch(Exception e){Stop();Status(e.Message,true);}
    }
    private static SolidColorBrush ColorBrush(string hex){return (SolidColorBrush)new BrushConverter().ConvertFromString(hex);}
    private void Status(string text,bool warning=false){
        TextBlock label=Get<TextBlock>("Status");
        label.Text=text;
        label.Foreground=warning?accent:muted;
        var peer=UIElementAutomationPeer.FromElement(label);
        if(peer!=null)peer.RaiseAutomationEvent(AutomationEvents.LiveRegionChanged);
    }
    private void Ready(){
        if(session.RecordedCount==0)Status("Read a script aloud or import a recording to start. All work stays in this folder.");
        else if(!session.HasGeneral)Status("You can save a news-only set. Include at least one general break for use in the game.");
        else Status("Your picks save automatically. Save set creates a separate folder and leaves the radio unchanged.");
    }
    internal Studio(Session data,IAudio player,IScriptReader scriptReader,SessionIdeas ideas=null){
        session=data;
        audio=player;
        reader=scriptReader;
        using(var xaml=Assembly.GetExecutingAssembly().GetManifestResourceStream("Studio.xaml"))View=(Window)XamlReader.Load(xaml);
        View.Width=Math.Min(View.Width,SystemParameters.WorkArea.Width);
        View.Height=Math.Min(View.Height,SystemParameters.WorkArea.Height);
        mint=(Brush)View.Resources["Mint"];muted=(Brush)View.Resources["Muted"];accent=(Brush)View.Resources["Accent"];
        list=Get<ListBox>("Breaks");
        group=Get<ComboBox>("Group");
        list.SelectionChanged+=(s,e)=>{if(list.SelectedIndex>=0)Run(Render);};
        foreach(var c in session.Clips)if(Session.Category(c.id)=="Rewinds")rewinds.Add(c);
        if(session.HasEncore){
            foreach(var f in new[]{"All breaks","Encore","Bonus","Original","Rewinds","Studio breaks","Driving & night","Saved songs","After the news"}){
                int count=session.Clips.FindAll(c=>Matches(c,f)).Count;
                if(count==0)continue;
                groups.Add(f);
                group.Items.Add(f+"   ·   "+count);
            }
            group.Visibility=Visibility.Visible;
            Get<StackPanel>("Versions").Visibility=Visibility.Visible;
            group.SelectedIndex=0;
            group.SelectionChanged+=(s,e)=>{if(group.SelectedIndex>=0)Run(()=>Browse(groups[group.SelectedIndex]));};
            Click("Compare",()=>Begin(true));
        }
        Browse("All breaks");
        if(rewinds.Count>0){
            Get<Button>("Rewinds").Visibility=Visibility.Visible;
            Get<Button>("Rewinds").Content=rewindLabel;
        }
        Click("Rewinds",()=>Begin(false));
        timer.Tick+=(s,e)=>Run(AdvancePlayback);
        Click("Next",()=>Move(1));
        Click("Prev",()=>Move(-1));
        Click("Stop",()=>{Stop();Ready();});
        Click("Read",Read);
        Click("Import",()=>{
            Stop();
            var picker=new OpenFileDialog{Title="Import a mono 48 kHz PCM16 take",Filter="WAV audio (*.wav)|*.wav",CheckFileExists=true,Multiselect=false,RestoreDirectory=true};
            if(picker.ShowDialog(View)==true)Import(picker.FileName);else Ready();
        });
        Click("Desk",()=>{Stop();var desk=new NinaDesk(AppDomain.CurrentDomain.BaseDirectory,rewinds.ConvertAll(c=>c.text),ideas);desk.View.Owner=View;desk.View.ShowDialog();Ready();});
        if(ideas!=null){
            ideas.Changed+=()=>{if(!View.IsVisible||playing!=null||reading)return;Status(ideas.Note);};
            View.Loaded+=(s,e)=>ideas.Start();
            View.Closing+=(s,e)=>{if(ideas.Writing){e.Cancel=true;Status("Let Nina finish writing the after-play shortlist before closing.");}};
            View.Closed+=(s,e)=>ideas.Dispose();
        }
        Click("Export",()=>{
            Stop();
            lastFolder=session.Export();
            Get<Button>("Copy").Visibility=Visibility.Visible;
            int n=session.RecordedCount;
            Status("Saved "+n+(n==1?" PCM file":" PCM files")+" in sets\\"+Path.GetFileName(lastFolder)+"."
                +(session.HasGeneral?"":" Include a general break for game use."));
        });
        Click("Copy",()=>{Clipboard.SetText(lastFolder);Status("Copied the folder path for "+Path.GetFileName(lastFolder)+".");});
        View.PreviewKeyDown+=Keys;
        View.Closed+=(s,e)=>Stop();
    }
    internal void Import(string path){
        var take=session.Import(Current,path);
        Render();
        Get<ScrollViewer>("Scroll").ScrollToBottom();
        rows[rows.Count-1].Listen.Focus();
        Status(take.name+(session.Selected(Current)==take?" is the default take for this break.":" added. Choose it to include it in the set.")
            +(session.HasGeneral?"":" Include a general break for game use."));
    }
    private static bool Matches(Clip c,string kind){
        return kind=="All breaks"||Session.Bank(c.id)==kind||Session.Category(c.id)==kind;
    }
    private void Browse(string filter){
        Stop();
        var before=list.SelectedIndex>=0?Current:null;
        list.Items.Clear();visible.Clear();marks.Clear();
        foreach(var c in session.Clips){
            if(!Matches(c,filter))continue;
            visible.Add(c);
            var tile=new DockPanel();
            var mark=new TextBlock{Foreground=mint,Width=20,FontWeight=FontWeights.Bold,TextAlignment=TextAlignment.Right};
            marks.Add(mark);
            DockPanel.SetDock(mark,Dock.Right);tile.Children.Add(mark);
            tile.Children.Add(new TextBlock{Text=session.HasEncore?Session.Bank(c.id).Substring(0,1):marks.Count.ToString("00"),Width=session.HasEncore?21:28,Foreground=session.HasEncore&&Session.Bank(c.id)=="Encore"?mint:session.HasEncore&&Session.Bank(c.id)=="Bonus"?accent:muted,FontSize=13,VerticalAlignment=VerticalAlignment.Center});
            tile.Children.Add(new TextBlock{Text=c.name,TextTrimming=TextTrimming.CharacterEllipsis});
            var item=new ListBoxItem{Content=tile,ToolTip=session.HasEncore?Session.Bank(c.id)+" · "+c.name:c.name};
            TextSearch.SetText(item,c.name);
            list.Items.Add(item);
        }
        list.SelectedIndex=Math.Max(0,visible.IndexOf(before));
        list.ScrollIntoView(list.SelectedItem);
    }
    private List<Clip> Versions(){
        var cue=Session.Cue(Current.id);
        var result=new List<Clip>();
        foreach(var prefix in new[]{"","encore-","bonus-"}){
            var c=session.Clips.Find(item=>item.id==prefix+cue);
            if(c!=null)result.Add(c);
        }
        return result;
    }
    private void Move(int delta){
        int index=list.SelectedIndex+delta;
        if(index<0||index>=list.Items.Count)return;
        list.SelectedIndex=index;
        list.ScrollIntoView(list.SelectedItem);
    }
    private void Keys(object sender,KeyEventArgs e){
        var key=e.Key==Key.System?e.SystemKey:e.Key;
        var mod=Keyboard.Modifiers;
        if(key==Key.Escape){Stop();Ready();e.Handled=true;}
        if(mod==ModifierKeys.Alt&&(key==Key.Left||key==Key.Right)){
            Move(key==Key.Left?-1:1);e.Handled=true;
        }
        if(mod!=ModifierKeys.None&&mod!=ModifierKeys.Control)return;
        int i=key>=Key.NumPad1&&key<=Key.NumPad9?key-Key.NumPad1:key>=Key.D1&&key<=Key.D9?key-Key.D1:-1;
        if(i>=0&&i<rows.Count){
            e.Handled=true;
            if(!e.IsRepeat)Run(()=>{if(mod==ModifierKeys.Control)Pick(rows[i]);else Listen(rows[i]);});
        }
    }
    private void Render(){
        Stop();
        Ready();
        var c=Current;
        int i=list.SelectedIndex;
        Get<Button>("Prev").IsEnabled=i!=0;
        Get<Button>("Next").IsEnabled=i!=list.Items.Count-1;
        Get<TextBlock>("Position").Text=(session.HasEncore?Session.Bank(c.id).ToUpperInvariant():"BREAK")+" "+(i+1).ToString("00")+" / "+visible.Count+"     ·     "+Session.Cue(c.id);
        if(session.HasEncore){
            var versions=Versions();
            Get<TextBlock>("Partner").Text=String.Join("   →   ",versions.ConvertAll(item=>Session.Bank(item.id)).ToArray());
            Get<Button>("Compare").ToolTip=String.Join("  •  ",versions.ConvertAll(item=>Session.Bank(item.id)+" · "+item.name).ToArray());
        }
        Get<TextBlock>("Title").Text=c.name;
        Get<TextBlock>("Script").Text=c.text;
        var body=Get<StackPanel>("Takes");
        body.Children.Clear();rows.Clear();
        Get<Border>("Empty").Visibility=c.takes.Count==0?Visibility.Visible:Visibility.Collapsed;
        Get<TextBlock>("Shortcuts").Visibility=c.takes.Count==0?Visibility.Collapsed:Visibility.Visible;
        foreach(var take in c.takes){
            var row=new Row{Take=take};
            int number=rows.Count+1;
            var content=new DockPanel();
            row.Panel=new Border{Background=ColorBrush("#1D2534"),BorderThickness=new Thickness(1),Padding=new Thickness(13,10,11,10),CornerRadius=new CornerRadius(8),Margin=new Thickness(0,0,0,8),Child=content};
            row.Choose=new Button{Width=94,Margin=new Thickness(8,0,0,0),Padding=new Thickness(5,7,5,7)};
            row.Listen=new Button{Width=94,Padding=new Thickness(5,7,5,7)};
            DockPanel.SetDock(row.Choose,Dock.Right);content.Children.Add(row.Choose);
            DockPanel.SetDock(row.Listen,Dock.Right);content.Children.Add(row.Listen);
            row.Choose.Click+=(s,e)=>Run(()=>Pick(row));
            row.Listen.Click+=(s,e)=>Run(()=>Listen(row));
            var caption=new StackPanel{Margin=new Thickness(0,0,7,0),VerticalAlignment=VerticalAlignment.Center};
            caption.Children.Add(new TextBlock{Text=number+".   "+take.name,FontSize=15,FontWeight=FontWeights.SemiBold,TextTrimming=TextTrimming.CharacterEllipsis,ToolTip=take.name});
            row.Caption=new TextBlock{FontSize=12,Margin=new Thickness(0,2,0,0),Foreground=muted,TextTrimming=TextTrimming.CharacterEllipsis};
            caption.Children.Add(row.Caption);content.Children.Add(caption);
            try{row.Duration=session.Audio(take).Seconds.ToString("0.00")+" s";}
            catch(Exception ex){
                row.Duration="Unavailable";
                row.Listen.IsEnabled=row.Choose.IsEnabled=false;
                row.Panel.ToolTip=ex.Message;
                row.Caption.Foreground=accent;
            }
            rows.Add(row);body.Children.Add(row.Panel);
        }
        Refresh();
        Get<ScrollViewer>("Scroll").ScrollToTop();
    }
    private void Refresh(){
        var current=Current;
        var pick=session.Selected(current);
        var shown=playing==null?pick:playing.Take;
        Get<TextBlock>("Script").Text=shown!=null&&!string.IsNullOrWhiteSpace(shown.text)?shown.text:current.text;
        bool custom=session.HasPick(current);
        for(int i=0;i<marks.Count;i++){
            var c=visible[i];
            marks[i].Text=session.HasPick(c)?"✓":c.takes.Count==0?"":"●";
            AutomationProperties.SetName((ListBoxItem)list.Items[i],(i+1)+". "+(session.HasEncore?Session.Bank(c.id)+" ":"")+c.name+
                (session.HasPick(c)?", chosen":c.takes.Count==0?", script only":", default take"));
        }
        int count=session.RecordedCount;
        Get<TextBlock>("Count").Text=count+" of "+session.Clips.Count+" recorded";
        Get<Button>("Export").IsEnabled=count>0;
        Get<Button>("Export").ToolTip=count>0?"Save a separate set of your chosen recordings.":"Import at least one WAV to save a set.";
        Get<Button>("Stop").IsEnabled=playing!=null||reading;
        Get<Button>("Read").Content=reading?"■   Stop reading":"▶   Read aloud";
        var line=Get<TextBlock>("Picked");
        line.Text=pick==null?(custom?"Previous take missing. Choose a new take.":"Script only   ·   Skipped when saving a set")
            :(custom?"Your pick   ·   ":"Default   ·   ")+pick.name;
        foreach(var r in rows){
            bool selected=r.Take==pick;
            bool listening=r==playing;
            r.Panel.BorderBrush=selected?mint:ColorBrush("#303B50");
            r.Choose.Content=selected&&custom?"✓  Chosen":"Choose";
            r.Choose.Foreground=selected?mint:Brushes.White;
            r.Choose.Background=ColorBrush(selected?"#204341":"#303A4D");
            r.Listen.Content=listening?"■  Stop":"▶  Listen";
            r.Listen.Foreground=listening?accent:Brushes.White;
            r.Caption.Text=r.Duration+(selected&&!custom?"     ·     Default":"")+(listening?"     ·     Playing":"");
            AutomationProperties.SetName(r.Listen,(listening?"Stop ":"Listen to ")+r.Take.name+", "+r.Duration);
            AutomationProperties.SetName(r.Choose,"Choose "+r.Take.name+(selected?(custom?", currently chosen":", currently default"):""));
            if(selected&&!r.Listen.IsEnabled)line.Text="Take unavailable. Choose another recording.";
        }
        line.ToolTip=line.Text;
    }
    private void Pick(Row row){
        if(reading)Stop();
        session.Pick(Current,row.Take);Refresh();
        Status("Saved "+row.Take.name+" for "+Current.name+".");
    }
    private void Read(){
        bool toggle=reading;
        string script=Get<TextBlock>("Script").Text;
        Stop();
        if(toggle){Ready();return;}
        reading=true;
        int token=++job;
        Refresh();
        Get<TextBlock>("Script").Text=script;
        Status("Reading with the default Windows voice. Press Esc to stop.");
        reader.Read(script,ok=>{
            if(token!=job||!reading)return;
            reading=false;
            Refresh();
            if(ok)Ready();
            else Status("Windows speech is unavailable. You can still read the script and import WAV recordings.",true);
        });
    }
    private void Begin(bool pair){
        if(reel>=0 && comparing==pair){Stop();Ready();return;}
        var playlist=pair?Versions():rewinds;
        if(session.HasEncore&&playlist.Exists(item=>!visible.Contains(item)))
            group.SelectedIndex=groups.IndexOf(pair?Session.Category(Current.id):"Rewinds");
        PlaySequence(playlist,0,pair);
    }
    private void PlaySequence(List<Clip> queue,int index,bool pair){
        Stop();
        int entry=visible.IndexOf(queue[index]);
        if(entry<0)throw new InvalidDataException("Choose another recording.");
        list.SelectedIndex=entry;
        list.ScrollIntoView(list.SelectedItem);
        var row=rows.Find(r=>r.Take==session.Selected(Current));
        if(row==null||!row.Listen.IsEnabled)throw new InvalidDataException(Current.name+" needs a playable take.");
        Listen(row);
        sequence=queue;
        reel=index;
        comparing=pair;
        timer.Interval+=TimeSpan.FromMilliseconds(350);
        Get<Button>(pair?"Compare":"Rewinds").Content=pair?"■   Stop comparison":"■   Stop rewinds";
        Status((pair?"Version ":"Rewind ")+(index+1)+" of "+queue.Count+"   ·   "+Session.Bank(Current.id)+"   ·   "+Current.name+"   ·   Esc to stop");
    }
    internal void AdvancePlayback(){
        if(reel>=0&&reel+1<sequence.Count)PlaySequence(sequence,reel+1,comparing);
        else{Stop();Ready();}
    }
    private void Listen(Row row){
        bool toggle=playing==row;
        Stop();
        if(toggle){Ready();return;}
        var wav=session.Audio(row.Take);
        playing=row;
        audio.Play(wav);
        timer.Interval=TimeSpan.FromSeconds(wav.Seconds+0.1);
        timer.Start();
        Refresh();
        Status("Playing "+row.Take.name+". Pick another Listen button to switch takes.");
    }
    private void Stop(){
        timer.Stop();
        if(reel>=0){
            reel=-1;sequence=null;
            Get<Button>("Rewinds").Content=rewindLabel;
            Get<Button>("Compare").Content="▶   Compare versions";
        }
        if(reading){++job;reading=false;reader.Stop();Refresh();}
        if(playing!=null){playing=null;audio.Stop();Refresh();}
    }
    [STAThread]
    public static void Main(){
        try{
            var root=AppDomain.CurrentDomain.BaseDirectory;
            bool first;
            using(var mutex=new System.Threading.Mutex(true,@"Local\ViceAirStudio-"+root.ToUpperInvariant().GetHashCode().ToString("X"),out first)){
                if(!first)throw new InvalidOperationException("Vice Air Studio is already open for this folder.");
                var app=new Application();
                var data=new Session(root);
                var ui=new Studio(data,new LocalAudio(),new ScriptReader(),new SessionIdeas(root,data.Clips.ConvertAll(c=>c.text)));
                try{
                    WriterSetup.Link(root,Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData));
                }catch{ui.Status("For the in-game link, keep Studio in the full extracted folder on a writable local drive.",true);}
                if(Array.IndexOf(Environment.GetCommandLineArgs(),"--desk")>=0){
                    EventHandler open=null;
                    open=(s,e)=>{
                        ui.View.ContentRendered-=open;
                        ui.Get<Button>("Desk").RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
                    };
                    ui.View.ContentRendered+=open;
                }
                app.Run(ui.View);
            }
        }catch(Exception e){MessageBox.Show(e.Message,"Vice Air Studio",MessageBoxButton.OK,MessageBoxImage.Warning);}
    }
}
