using System;
using System.IO;
using System.Net;
using System.Reflection;
using System.Diagnostics;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Markup;
using System.Windows.Controls;
using SetupMode=WriterSetup.Mode;

// A modal Studio panel. The radio plug-in never contacts Ollama or WinGet.
internal sealed class WriterWindow {
    internal readonly Window View;
    internal bool Saved;
    readonly string folder;
    readonly bool currentLarge;
    WriterSetup.State state;
    CancellationTokenSource cancel;
    bool busy,closed;
    internal T Get<T>(string key)where T:FrameworkElement{return (T)View.FindName(key);}
    void Status(string text){if(!closed)Get<TextBlock>("Status").Text=text;}
    internal WriterWindow(string drafts,bool large){
        folder=drafts;currentLarge=large;
        using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream("WriterSetup.xaml"))View=(Window)XamlReader.Load(s);
        View.Height=Math.Min(View.Height,SystemParameters.WorkArea.Height);
        View.Width=Math.Min(View.Width,SystemParameters.WorkArea.Width);
        Get<Button>("Refresh").Click+=(sender,e)=>Check(false);
        Get<Button>("Main").Click+=(sender,e)=>Run();
        Get<RadioButton>("Four").Click+=(sender,e)=>Select(false);
        Get<RadioButton>("Big").Click+=(sender,e)=>Select(true);
        Get<Button>("ClosePage").Click+=(sender,e)=>View.Close();
        Get<Button>("Website").Click+=(sender,e)=>{
            try{using(var p=Process.Start(new ProcessStartInfo(WriterSetup.Site){UseShellExecute=true})){}}
            catch{Status("Open ollama.com/download/windows in a browser.");}
        };
        View.Closing+=(sender,e)=>{
            if(cancel!=null)cancel.Cancel();
            closed=true;
        };
    }
    internal bool Show(Window owner){
        View.Owner=owner;View.Loaded+=(sender,e)=>Check(true);
        View.ShowDialog();return Saved;
    }
    void ChangeBusy(bool value){
        if(closed)return;
        busy=value;
        Get<Button>("Refresh").IsEnabled=!busy;
        Get<Button>("Main").IsEnabled=!busy && state!=null && state.Mode!=SetupMode.Start && state.Mode!=SetupMode.Offline;
        Get<Button>("Website").IsEnabled=!busy;
        Get<StackPanel>("Models").IsEnabled=!busy;
        Get<Button>("ClosePage").Content=cancel!=null?"Cancel download":"Close";
    }
    void Select(bool large){
        if(busy||state==null||!state.Local)return;
        Present(state.Choose(large,false));
    }
    internal void Present(WriterSetup.State found){
        if(closed)return;
        state=found;var action=Get<Button>("Main");
        Get<StackPanel>("Models").Visibility=found.Local?Visibility.Visible:Visibility.Collapsed;
        Get<Button>("Website").Visibility=found.Local||found.Mode==SetupMode.Offline?Visibility.Collapsed:Visibility.Visible;
        Get<RadioButton>("Four").IsChecked=!found.Selected;
        Get<RadioButton>("Big").IsChecked=found.Selected;
        Get<TextBlock>("SmallState").Text=found.Four?"Installed":"≈ 4 GB";
        Get<TextBlock>("BigState").Text=found.Big?"Installed":"≈ 19 GB";
        action.Visibility=found.Mode==SetupMode.Start||found.Mode==SetupMode.Offline?Visibility.Collapsed:Visibility.Visible;
        string head,detail,body,note;
        switch(found.Mode){
            case SetupMode.Ready:
                head="Ollama is ready";
                body="Studio can use the model files you already have.";
                detail=WriterSetup.Name(found.Selected)+"   ·   No download needed";
                note="You can turn Local AI off at any time in Nina’s desk.";
                action.Content="Use this writer";break;
            case SetupMode.Download:
                head="Choose a local writer";
                body="Ollama is running. Choose an installed writer or download one.";
                detail=WriterSetup.Name(found.Selected)+"   ·   "+WriterSetup.Size(found.Selected)+" from the Ollama library";
                note=found.Selected?"Allow extra RAM and disk space for 27B.":"Ollama saves the model in its own library.";
                action.Content=found.Selected?"Download 27B":"Download 4B";break;
            case SetupMode.Install:
                head="Get Ollama for Windows";
                body="No local writer service was found. If you already have Ollama, open it from Start and choose Check again.";
                detail="WinGet can open the Ollama installer. Allow 4 GB for Ollama plus about 4 GB for the smaller writer.";
                note="Windows will show the installer. You can cancel at any time.";
                action.Content="Install Ollama";
                if(!File.Exists(WriterSetup.Winget)){
                    action.Visibility=Visibility.Collapsed;
                    detail="WinGet is unavailable. Use the official download below. Allow about 8 GB for Ollama and the 4B writer.";
                    note="After installing, open Ollama and select Check again.";
                }
                break;
            case SetupMode.Start:
                head="Open Ollama";
                body="An existing installation or model folder was found. Open Ollama from the Windows Start menu, then choose Check again.";
                detail="Ollama should be available at 127.0.0.1 on port 11434.";
                note="Keep your current models. No reinstall is needed if Ollama opens.";
                break;
            default:
                head="Couldn’t read the model list";
                body="Check your local Ollama service on port 11434, then try again.";
                detail="No models or settings have changed.";
                note="Recorded radio still works.";
                break;
        }
        Get<TextBlock>("TitleLine").Text=head;
        Get<TextBlock>("Summary").Text=body;
        Get<TextBlock>("Detail").Text=detail;
        Status(note);ChangeBusy(false);
    }
    async void Check(bool preferExisting){
        if(closed||busy)return;
        ChangeBusy(true);Status("Checking the local model list…");
        bool large=state==null?currentLarge:state.Selected;
        try{Present(await Task.Run(()=>WriterSetup.Detect(large,preferExisting||state==null||!state.Local)));}
        catch{Present(WriterSetup.Unavailable(true,true,large));}
    }
    async void Run(){
        if(busy||state==null||closed)return;
        bool large=state.Selected;
        var mode=state.Mode;
        ChangeBusy(true);
        try{
            if(mode==SetupMode.Ready){
                var now=await Task.Run(()=>WriterSetup.Detect(large,false));
                if(closed)return;
                if(now.Mode!=SetupMode.Ready){Present(now);return;}
                WriterSetup.Enable(folder,large);
                Saved=true;View.Close();return;
            }
            if(JokeWriter.GameRunning()){Status("Close the game before setting up the writer.");return;}
            if(mode==SetupMode.Install){
                if(MessageBox.Show(View,"Open the Windows installer for Ollama via WinGet? It needs at least 4 GB of disk space. You choose any model download separately.","Install Ollama",MessageBoxButton.YesNo,MessageBoxImage.Question,MessageBoxResult.No)!=MessageBoxResult.Yes)return;
                Status("Finish the Windows prompts. Open Ollama if it doesn’t start automatically.");
                bool ok=await Task.Run(()=>WriterSetup.Install());
                if(closed)return;
                var found=await Task.Run(()=>WriterSetup.Detect(large,true));
                Present(found);
                if(!found.Local)Status(ok?"Open Ollama from Start, then select Check again.":"If setup was canceled or unavailable, try again or use the official website.");
                return;
            }
            if(mode!=SetupMode.Download)return;
            if(MessageBox.Show(View,"Download "+WriterSetup.Name(large)+" ("+WriterSetup.Size(large)+") through your local Ollama app? The shared model remains installed if you turn the writer off.","Download writer",MessageBoxButton.YesNo,MessageBoxImage.Question,MessageBoxResult.No)!=MessageBoxResult.Yes)return;
            cancel=new CancellationTokenSource();
            ChangeBusy(true);Status("Requesting the model from Ollama…");
            var token=cancel.Token;
            IProgress<string> progress=new Progress<string>(t=>{if(!closed && cancel!=null)Status(t);});
            await Task.Run(()=>WriterSetup.Pull(large,progress.Report,token));
            if(closed)return;
            var fresh=await Task.Run(()=>WriterSetup.Detect(large,false));
            Present(fresh);
            if(fresh.Mode!=SetupMode.Ready)Status("Ollama hasn’t confirmed this model yet. Check again in a moment.");
        }catch(Exception){
            Status(mode==SetupMode.Ready?"Can’t save preferences. Extract the full ZIP to a writable local folder.":
                mode==SetupMode.Install?"WinGet could not finish. Use the official website below.":
                "Download interrupted. Check the network, free disk space and Ollama, then try again.");
        }finally{
            if(cancel!=null){cancel.Dispose();cancel=null;}
            ChangeBusy(false);
        }
    }
}
