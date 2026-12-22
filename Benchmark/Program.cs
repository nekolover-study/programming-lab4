using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Diagnostics;
using System.Globalization;

[InProcess, WarmupCount(2), IterationCount(5), InvocationCount(128)]
public class Race
{
    public static string[] Modes => new[] { "Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor" };

    [Params("cpp", "rust")]
    public string Language { get; set; } = "cpp";

    [ParamsSource(nameof(Modes))]
    public string Mode { get; set; } = "Mutex";

    // Измеряется весь запуск, включая создание процесса и проверку результата.
    [Benchmark]
    public long Run()
    {
        var dir = Environment.GetEnvironmentVariable("LR4_BIN") ?? Environment.CurrentDirectory;
        var start = new ProcessStartInfo(Path.Combine(dir, "race_" + Language))
        {
            UseShellExecute = false, RedirectStandardOutput = true,
            ArgumentList = { "4", "256", Mode }
        };
        using var proc = Process.Start(start) ?? throw new Exception("Cannot start race");
        string result = proc.StandardOutput.ReadToEnd();
        proc.WaitForExit();
        if (proc.ExitCode != 0 || !result.StartsWith(Mode + " 4x256 = 1024 ASCII OK  "))
            throw new Exception("Invalid result: " + result);
        return long.Parse(result.Split(' ', StringSplitOptions.RemoveEmptyEntries)[6]);
    }

    public static void Main(string[] args)
    {
        CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;
        Environment.SetEnvironmentVariable("LR4_BIN",Environment.CurrentDirectory);
        if (args.FirstOrDefault() == "bench")
        {
            var summary = BenchmarkRunner.Run<Race>();
            if (summary.Reports.Count() != 12 || summary.Reports.Any(r => !r.Success))
                Environment.ExitCode = 1;
            return;
        }
        Console.WriteLine("Language Mode       Native_us Stopwatch_ms");
        foreach (var language in new[] { "cpp", "rust" })
        foreach (var mode in Modes)
        {
            var race = new Race { Language = language, Mode = mode };
            race.Run();
            var inner = new long[5];
            var outer = new double[5];
            for (int i = 0; i < 5; i++)
            {
                var timer = Stopwatch.StartNew();
                inner[i] = race.Run();
                timer.Stop();
                outer[i] = timer.Elapsed.TotalMilliseconds;
            }
            Array.Sort(inner);
            Array.Sort(outer);
            Console.WriteLine($"{language,-8} {mode,-10} {inner[2],8} {outer[2],12:F4}");
        }
    }
}
