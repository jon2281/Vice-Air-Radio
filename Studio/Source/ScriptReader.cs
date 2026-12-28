using System;
using System.Speech.Synthesis;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Threading;

internal interface IScriptReader {
    void Read(string text, Action<bool> completed);
    void Stop();
}

// Windows owns the voice selection. Only plain text goes to the default device.
// Initialization, cancellation and disposal of the speech engine stay off the UI thread.
internal sealed class ScriptReader : IScriptReader {
    private readonly Dispatcher dispatcher=Dispatcher.CurrentDispatcher;
    private readonly object engineLock=new object();
    private TaskCompletionSource<bool> pending;

    public void Stop(){
        var current=pending;
        pending=null;
        if(current!=null)current.TrySetResult(false);
    }

    public void Read(string text,Action<bool> completed){
        Stop();
        var job=new TaskCompletionSource<bool>();
        pending=job;
        Task.Run(()=>{
            bool ok=false;
            try{
                lock(engineLock){
                    if(job.Task.IsCompleted)return;
                    using(var voice=new SpeechSynthesizer()){
                        if(job.Task.IsCompleted)return;
                        voice.SpeakCompleted+=(s,e)=>job.TrySetResult(!e.Cancelled && e.Error==null);
                        voice.SpeakAsync(text);
                        ok=job.Task.Wait(TimeSpan.FromMinutes(2)) && job.Task.Result;
                        if(!ok)voice.SpeakAsyncCancelAll();
                    }
                }
            }catch(Exception){ok=false;}
            if(!dispatcher.HasShutdownStarted)dispatcher.BeginInvoke(new Action(()=>{
                if(job!=pending)return;
                pending=null;
                completed(ok);
            }));
        });
    }
}
