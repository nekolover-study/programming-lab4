using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Diagnostics;

public enum Mode { Mutex, Semaphore, Barrier, SpinLock, SpinWait, Monitor }

[InProcess]
[WarmupCount(2), IterationCount(5)]
public class Race
{
    [ParamsAllValues] public Mode Primitive {get; set;}
    [Params(4)] public int Players {get; set;}
    [Params(256)] public int Steps {get; set;}

    [Benchmark]
    public int Run() => Play(false);

    public int Play(bool show)
    {
        using var mutex = new Mutex();
        using var semaphore = new Semaphore(1,1);
        using var barrier = new Barrier(Players);
        using var start = new Barrier(Players);
        var spin = new SpinLock(false);
        var gate = new object();
        int busy = 0, finished = 0;
        var rank = new int[Players];
        var tracks = new char[Players][];
        var workers = new Thread[Players];
        for (int i=0; i<Players; i++) {
            int id=i;
            workers[i] = new Thread(() => {
                var rng = new Random(100+id);
                var lane = tracks[id] = new char[Steps];
                start.SignalAndWait();
                for(int j=0; j<Steps; j++) {
                    char c=(char)rng.Next(33,127);
                    // У каждого участника своя дорожка, барьер разделяет раунды.
                    bool taken=false;
                    switch (Primitive) {
                    case Mode.Mutex:
                        mutex.WaitOne();
                        try { lane[j]=c; } finally { mutex.ReleaseMutex(); }
                        break;
                    case Mode.Semaphore:
                        semaphore.WaitOne();
                        try { lane[j]=c; } finally { semaphore.Release(); }
                        break;
                    case Mode.Barrier:
                        lane[j]=c;
                        barrier.SignalAndWait();
                        break;
                    case Mode.SpinLock:
                        try { spin.Enter(ref taken); lane[j]=c; }
                        finally { if(taken) spin.Exit(); }
                        break;
                    case Mode.SpinWait:
                        var wait = new SpinWait();
                        while(Interlocked.CompareExchange(ref busy,1,0)!=0) wait.SpinOnce();
                        try { lane[j]=c; } finally { Volatile.Write(ref busy,0); }
                        break;
                    case Mode.Monitor:
                        try { Monitor.Enter(gate,ref taken); lane[j]=c; }
                        finally { if(taken) Monitor.Exit(gate); }
                        break;
                    }
                }
                rank[Interlocked.Increment(ref finished)-1]=id;
            });
            workers[i].Start();
        }
        foreach(var t in workers) t.Join();
        if(show) foreach(int i in rank)
            Console.WriteLine($"#{i+1} {new string(tracks[i],0,Math.Min(40,Steps))}");
        return finished;
    }

    static void Main(string[] args)
    {
        if(args.FirstOrDefault()=="bench") { BenchmarkRunner.Run<Race>(); return; }
        int n=args.Length>0?int.Parse(args[0]):4, k=args.Length>1?int.Parse(args[1]):256;
        if(n<1 || n>64 || k<1 || k>1000000) throw new ArgumentOutOfRangeException();
        foreach(Mode m in Enum.GetValues<Mode>()) {
            var race=new Race{Primitive=m,Players=n,Steps=k};
            race.Play(false);
            var timer=Stopwatch.StartNew();
            for(int i=0;i<5;i++) race.Run();
            timer.Stop();
            Console.WriteLine($"{m} {timer.Elapsed.TotalMilliseconds/5:F4} ms");
            race.Play(true);
        }
    }
}
