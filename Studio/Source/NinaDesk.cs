using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Media;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Markup;
using System.Web.Script.Serialization;
using System.Net;
using System.Speech.AudioFormat;
using System.Speech.Synthesis;
internal sealed class NinaDesk {
    internal readonly Window View;
    readonly string Drafts,Saved,Pref;
    string python=Environment.GetEnvironmentVariable("VICEAIR_TTS_PYTHON");
    string model=Environment.GetEnvironmentVariable("VICEAIR_TTS_MODEL");
    bool VoiceReady {get{return !string.IsNullOrWhiteSpace(python)&&!string.IsNullOrWhiteSpace(model);}}
    readonly JavaScriptSerializer json=new JavaScriptSerializer();
    readonly ListBox lines;readonly TextBox edit;readonly CheckBox enable;
    readonly string studio;
    string playable;bool busy;bool closed;bool showingInbox;
    SoundPlayer audio;
    T Get<T>(string name) where T:FrameworkElement{return (T)View.FindName(name);}
    void Button(string name,Action f){Get<Button>(name).Click+=(s,e)=>{try{f();}catch(Exception ex){Status(ex.Message);}};}
    void Status(string s){Get<TextBlock>("Info").Text=s;}
    bool FileEnabled(){
        try{Session.CheckLocal(Pref);return File.Exists(Pref)&&new FileInfo(Pref).Length<16&&File.ReadAllText(Pref).Trim()=="on";}
        catch{return false;}
    }
    readonly SessionIdeas ideas;
    void IdeasChanged(){
        if(closed)return;
        enable.IsChecked=FileEnabled();
        Get<CheckBox>("Large").IsChecked=JokeWriter.UseLarge(studio);
        try{int n=ideas.Inbox().Count;Get<Button>("Inbox").Content=n==0?"Inbox":"Inbox  ·  "+n;}
        catch{Get<Button>("Inbox").Content="Check inbox";}
        Get<CheckBox>("AfterPlay").IsChecked=ideas.Enabled;
        Get<TextBlock>("Hint").Text=ideas.Enabled
            ?"Up to three ideas per drive. Review the Inbox before recording. The game uses installed recordings only."
            :"Draft after play uses one theme from new radio cues. The latest 24 ideas stay in your private inbox.";
        if(!string.IsNullOrEmpty(ideas.Note))Status(ideas.Note);
        Update();
    }
    internal NinaDesk(string dir,List<string> rewind=null,SessionIdeas shared=null){
        studio=dir.TrimEnd('\\');
        Drafts=Path.Combine(studio,"drafts");
        Pref=Path.Combine(Drafts,"enabled.txt");
        Saved=Path.Combine(Drafts,"scripts.json");
        Session.CheckLocal(Drafts);Session.CheckLocal(Pref);Session.CheckLocal(Saved);
        Directory.CreateDirectory(Drafts);
        using(var x=Assembly.GetExecutingAssembly().GetManifestResourceStream("NinaDesk.xaml"))View=(Window)XamlReader.Load(x);
        View.Height=Math.Min(View.Height,SystemParameters.WorkArea.Height); View.Width=Math.Min(View.Width,SystemParameters.WorkArea.Width);
        lines=Get<ListBox>("Lines");edit=Get<TextBox>("Edit");enable=Get<CheckBox>("Enable");
        ideas=shared??new SessionIdeas(studio,rewind??new List<string>());
        ideas.Changed+=IdeasChanged;
        enable.IsChecked=FileEnabled();
        var big=Get<CheckBox>("Large");
        string largePath=Path.Combine(Drafts,"large.txt");
        big.IsChecked=JokeWriter.UseLarge(studio);
        big.Click+=(s,e)=>{
            try{
                Session.CheckLocal(largePath);
                File.WriteAllText(largePath,big.IsChecked==true?"on":"off");
                Status(big.IsChecked==true?"27B writer selected. Allow extra time and memory after play.":"4B writer selected. Uses less memory.");
            }catch{big.IsChecked=JokeWriter.UseLarge(studio);Status("Could not save the writer choice.");}
        };
        enable.Click+=(s,e)=>{
            try{
                File.WriteAllText(Pref,enable.IsChecked==true?"on":"off");
                if(enable.IsChecked!=true && ideas.Enabled)ideas.Toggle(false);
                Status(enable.IsChecked==true?"Local AI is on. Draft after play is optional.":"Local AI is off. You can still edit and keep scripts.");
            }catch{ideas.Dispose();enable.IsChecked=false;IdeasChanged();Status("Unable to save the local AI preference.");}
            Update();
        };
        Get<CheckBox>("AfterPlay").Click+=(s,e)=>{
            try{ideas.Toggle(enable.IsChecked==true && Get<CheckBox>("AfterPlay").IsChecked==true);}
            catch{IdeasChanged();Status("Could not save the after-play setting. Check your local drafts folder.");}
        };
        Button("SetupWriter",()=>{
            if(busy||ideas.Writing)return;
            busy=true;Update();
            bool saved=false;
            try{
                var panel=new WriterWindow(Drafts,JokeWriter.UseLarge(studio));
                saved=panel.Show(View);
            }finally{
                busy=false;IdeasChanged();Update();
            }
            if(saved)Status("Local AI is on. Choose a topic and Write drafts. Draft after play is optional.");
        });
        Button("Inbox",()=>{
            var batch=ideas.Inbox();
            if(batch.Count==0){Status("Your inbox is empty. Enable local AI and Draft after play, then leave Studio open while you play.");return;}
            Show("AFTER PLAY   /   INBOX",batch);
            ExplainOrigin();
        });
        lines.SelectionChanged+=(s,e)=>{if(lines.SelectedItem!=null){edit.Text=(string)lines.SelectedItem;ExplainOrigin();}};
        edit.TextChanged+=(s,e)=>{playable=null;Stop();Update();};
        Button("Mix",()=>{
            var picker=new Microsoft.Win32.OpenFileDialog{Title="Choose vice-air-favorites.tsv in your installed radio folder",Filter="Vice Air saved songs|vice-air-favorites.tsv",CheckFileExists=true,RestoreDirectory=true};
            if(picker.ShowDialog(View)!=true)return;
            if(!Path.GetFileName(picker.FileName).Equals("vice-air-favorites.tsv",StringComparison.OrdinalIgnoreCase))throw new Exception("Choose vice-air-favorites.tsv.");
            Status(Picks.Create(Path.GetDirectoryName(picker.FileName),Drafts));
        });
        Button("Facts",()=>{var f=MakeFactWindow();f.Owner=View;f.ShowDialog();});
        Button("Saved",()=>{var kept=Read();if(kept.Count==0){Status("No saved scripts yet. Select a line and choose Keep script.");return;}Show("SAVED SCRIPTS",kept.AsEnumerable().Reverse());});
        Button("Ideas",()=>{
            var item=Get<ComboBox>("Topic").SelectedItem as ComboBoxItem;
            var kind=item==null?null:item.Tag as string;
            if(!JokeWriter.Theme(kind))return;
            Show("WRITTEN IDEAS   /   "+kind.ToUpperInvariant(),JokeWriter.Ideas(kind));
            Status("Four written lines from the desk. Choose Ideas again for a different set.");
        });
        Button("Keep",Keep);Button("Write",()=>Work(false));Button("Make",()=>Work(true));
        Button("Play",()=>{if(audio!=null){Stop();return;}audio=new SoundPlayer(playable);audio.Load();audio.Play();Get<Button>("Play").Content="■  Stop";var t=new System.Windows.Threading.DispatcherTimer{Interval=TimeSpan.FromSeconds(Wave.Read(playable).Seconds+.1)};var a=audio;t.Tick+=(s,e)=>{t.Stop();if(a==audio)Stop();};t.Start();});
        Button("Folder",()=>{Directory.CreateDirectory(Drafts);Process.Start(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows),"explorer.exe"),"\""+Drafts+"\"");});
        View.Closing+=(s,e)=>{if(busy){e.Cancel=true;Status("Let the current local job finish before closing.");}};
        View.Closed+=(s,e)=>{closed=true;ideas.Changed-=IdeasChanged;if(shared==null)ideas.Dispose();Stop();};
        if(rewind!=null&&(rewind.Count==4||rewind.Count==8||rewind.Count==12))Show("REWIND SCRIPTS",rewind);
        else {
            Get<ComboBox>("Topic").SelectedIndex=1;
            Show("WRITING SAMPLES",new[]{"One of my plastic flamingos just flew off. I've been dusting that bird for months.","I've been beside that convertible for six chapters of his audiobook. I think it's the sister.","The petrol pump just asked if I wanted a receipt. No, darling. I want a minute."});
        }
        IdeasChanged();
        if(enable.IsChecked!=true)Status("Local AI is off. Choose Set up AI writer for help, or use Ideas and Windows WAV.");
        Update();
    }
    void Stop(){if(audio!=null){audio.Stop();audio.Dispose();audio=null;}Get<Button>("Play").Content="▶  Listen";}
    List<string> Read(){return File.Exists(Saved)?json.Deserialize<List<string>>(File.ReadAllText(Saved)):new List<string>();}
    void ExplainOrigin(){
        if(!showingInbox||lines.SelectedItem==null)return;
        var line=(string)lines.SelectedItem;
        string origin=JokeWriter.IsCard(line)?"Written idea":JokeWriter.KnownLead(line)?"Qwen ending":"Saved suggestion";
        Status(origin+"  ·  Edit or Keep script. Only recordings you install can go on air.");
    }
    internal void Show(string title,IEnumerable<string> data){
        showingInbox=title=="AFTER PLAY   /   INBOX";
        var items=data.ToArray();if(items.Length==0)throw new Exception("No usable lines in that batch.");
        Get<TextBlock>("Label").Text=title+"    ·    "+items.Length;
        lines.ItemsSource=items;lines.SelectedIndex=0;lines.ScrollIntoView(items[0]);edit.Text=items[0];edit.CaretIndex=0;edit.ScrollToHome();Update();
    }
    static string Key(string s){return Regex.Replace(s.ToLowerInvariant(),"[^a-z0-9]","");}
    void Keep(){
        var saved=Read();string text=edit.Text.Trim();
        if(saved.Any(a=>Key(a)==Key(text))){Status("That line is already saved.");return;}
        saved.Add(text);string tmp=Saved+"."+Guid.NewGuid().ToString("N");
        File.WriteAllText(tmp,json.Serialize(saved),new UTF8Encoding(false));
        if(File.Exists(Saved))File.Replace(tmp,Saved,null);else File.Move(tmp,Saved);
        Status("Saved locally. Use Saved scripts to review your lines.");
    }
    void Update(){
        int count=Regex.Matches(edit.Text,@"\S+").Count;
        bool ok=count>=4&&count<=24&&Key(edit.Text).Length>4&&!Regex.IsMatch(edit.Text,@"[\[\]<>\r\n]");
        bool on=enable.IsChecked==true;
        Get<TextBlock>("Words").Text=count+" words   ·   aim for 8–20";
        edit.IsReadOnly=busy;lines.IsEnabled=enable.IsEnabled=Get<ComboBox>("Topic").IsEnabled=!busy;
        Get<Button>("Facts").IsEnabled=Get<Button>("Mix").IsEnabled=Get<Button>("Saved").IsEnabled=!busy;
        Get<Button>("Keep").IsEnabled=!busy&&!ideas.Writing&&ok;
        ideas.ManualBusy=busy;
        enable.IsEnabled=!busy&&!ideas.Writing;
        Get<CheckBox>("Large").IsEnabled=on&&!busy&&!ideas.Writing;
        Get<CheckBox>("AfterPlay").IsEnabled=on&&!busy&&!ideas.Writing;
        Get<Button>("Inbox").IsEnabled=!busy;
        Get<Button>("Make").IsEnabled=!busy&&!ideas.Writing&&ok;
        Get<Button>("Make").Content=on&&VoiceReady?"Render with Qwen":"Windows WAV";
        Get<Button>("Ideas").IsEnabled=!busy;
        Get<Button>("SetupWriter").IsEnabled=!busy&&!ideas.Writing;
        Get<Button>("Write").IsEnabled=!busy&&!ideas.Writing&&on;
        Get<Button>("Play").IsEnabled=!busy&&File.Exists(playable);
    }
    static string Quote(string v){if(v.Contains("\""))throw new Exception("Invalid path.");return "\""+v+"\"";}
    void QwenVoice(string file,string text){
        Session.CheckLocal(python);Session.CheckLocal(model);
        var script=Path.Combine(studio,@"Source\OptionalVoice.py");
        Session.CheckLocal(script);
        if(!File.Exists(python)||!Path.GetFileName(python).Equals("python.exe",StringComparison.OrdinalIgnoreCase) ||
           !Directory.Exists(model)||!File.Exists(script))throw new Exception("Check your local voice paths. See Studio README.");
        var psi=new ProcessStartInfo(python,"-I "+Quote(script)+" "+Quote(file)){WorkingDirectory=studio,UseShellExecute=false,CreateNoWindow=true,RedirectStandardInput=true};
        psi.EnvironmentVariables["HF_HUB_OFFLINE"]="1";
        psi.EnvironmentVariables["VICEAIR_TTS_MODEL"]=model;
        using(var p=Process.Start(psi)){
            p.StandardInput.WriteLine(Convert.ToBase64String(Encoding.UTF8.GetBytes(text)));p.StandardInput.Close();
            if(!p.WaitForExit(240000)){try{p.Kill();}catch{}throw new Exception("The local job timed out. Your saved lines are unchanged.");}
            if(p.ExitCode!=0)throw new Exception("Check the local voice model and GPU, or try a shorter line.");
        }
    }
    internal static void RenderWindows(string path,string text){
        using(var buffer=new MemoryStream())
        using(var voice=new SpeechSynthesizer()){
            voice.SetOutputToAudioStream(buffer,new SpeechAudioFormatInfo(48000,AudioBitsPerSample.Sixteen,AudioChannel.Mono));
            voice.Speak(text); voice.SetOutputToNull();
            if(buffer.Length>1151040 || buffer.Length<=9600)throw new Exception("This recording exceeds 11.99 seconds. Shorten the script.");
            using(var output=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None)){var bytes=new Wave(buffer.ToArray()).ToWav();output.Write(bytes,0,bytes.Length);}
        }
    }
    internal static string[] WriteDrafts(string topic){
        string[] result;
        try{result=JokeWriter.Generate(topic);}
        catch{throw new Exception("Choose Set up AI writer to check Ollama and your model.");}
        if(result.Length==0)throw new Exception("No fresh endings passed this round. Try another angle or write your own.");
        return result;
    }
    async void QueryFact(Window f,TextBox artist,TextBox song,TextBox answer,Button find){
        if(busy)return;
        string a=artist.Text.Trim(),t=song.Text.Trim();
        if(a.Length<1||t.Length<1){answer.Text="Enter both an artist and a title.";return;}
        busy=true;Update();find.IsEnabled=artist.IsEnabled=song.IsEnabled=false;answer.Text="Checking MusicBrainz…";
        try{answer.Text=await Task.Run(()=>Facts.Lookup(a,t));}
        catch{answer.Text="No verified match. The lookup was unavailable.";}
        finally{busy=false;find.IsEnabled=artist.IsEnabled=song.IsEnabled=true;Update();}
    }
    internal Window MakeFactWindow(){
        var f=new Window{Title="Track facts • MusicBrainz",WindowStartupLocation=WindowStartupLocation.CenterOwner,Height=485,Width=600,MinHeight=475,MinWidth=530,Background=View.Background,Foreground=View.Foreground,FontSize=15,FontFamily=View.FontFamily};
        var stack=new StackPanel{Margin=new Thickness(23)};
        f.Content=stack;
        stack.Children.Add(new TextBlock{Text="Check a recording",FontSize=24,FontWeight=FontWeights.SemiBold,Margin=new Thickness(0,0,0,8)});
        stack.Children.Add(new TextBlock{Text="Look up sends only the artist and title you type to MusicBrainz. Your library stays private. Review the source before using a date on air.",TextWrapping=TextWrapping.Wrap,Margin=new Thickness(0,0,0,12)});
        var a=new TextBox();var t=new TextBox();
        foreach(var x in new[]{a,t}){
            stack.Children.Add(new TextBlock{Text=x==a?"Artist":"Song title",FontSize=13,Margin=new Thickness(0,0,0,3)});
            x.Padding=new Thickness(9,6,9,6);x.MaxLength=100;x.Margin=new Thickness(0,0,0,8);stack.Children.Add(x);
        }
        var find=new Button{Content="Look up",Style=(Style)View.Resources[typeof(Button)],Padding=new Thickness(17,8,17,8),HorizontalAlignment=HorizontalAlignment.Left};
        stack.Children.Add(find);
        var answer=new TextBox{Text="No lookup yet. This check never plays audio or changes your script.",IsReadOnly=true,Background=f.Background,Foreground=f.Foreground,BorderThickness=new Thickness(0),TextWrapping=TextWrapping.Wrap,Height=105,VerticalScrollBarVisibility=ScrollBarVisibility.Auto,Margin=new Thickness(0,12,0,0)};
        stack.Children.Add(answer);
        find.Click+=(s,e)=>QueryFact(f,a,t,answer,find);
        f.Closing+=(s,e)=>{if(busy)e.Cancel=true;};
        return f;
    }

    async void Work(bool sound){
        if(busy||(!sound&&enable.IsChecked!=true))return;
        if((!sound||VoiceReady&&enable.IsChecked==true)&&JokeWriter.GameRunning()){
            Status("Finish playing before using the local model. The inbox and recorded lines are available now.");return;
        }
        Stop();busy=true;Update();
        try{
            string kind=(string)((ComboBoxItem)Get<ComboBox>("Topic").SelectedItem).Tag;
            if(!JokeWriter.Theme(kind))throw new Exception("Select a theme.");
            string key=Guid.NewGuid().ToString("N");
            Directory.CreateDirectory(Drafts);
            string path=Path.Combine(Drafts,key+".wav");
            string text=edit.Text.Trim();bool useQwen=VoiceReady && enable.IsChecked==true;
            Status(sound?(useQwen?"Generating a local voice draft. Allow a minute.":"Making a WAV with Windows speech…"):"Writing with local Qwen. Review each suggestion before keeping it.");
            if(sound){
                await Task.Run(()=>{if(useQwen)QwenVoice(path,text);else RenderWindows(path,text);});
                if(closed)return;
                Wave.Read(path);playable=path;
                Status("Draft ready. Listen here or import "+Path.GetFileName(path)+" into a break.");
            }else{
                var results=await Task.Run(()=>WriteDrafts(kind));
                if(closed)return;
                if(results.Length>0 && results.All(JokeWriter.IsCard)){
                    Show("WRITTEN IDEAS   /   "+kind.ToUpperInvariant(),results);
                    Status("The model edits missed the mark. These are original desk lines for this theme.");
                    return;
                }
                Show("QWEN DRAFTS   /   "+kind.ToUpperInvariant(),results);
                Status((results.Length==1?"One suggestion ready.":results.Length+" suggestions ready.")+" Edit a line and choose Keep script to save it.");
            }
        }catch(Exception ex){Status(ex.Message);}
        finally{busy=false;Update();}
    }
}

