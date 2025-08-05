using System;
using System.Threading;

class Program
{
    static void Main(string[] args)
    {
        Console.Title = "Chimera Target";
        Console.WriteLine("--- Chimera Target Program ---");
        Console.WriteLine($"Process ID: {System.Diagnostics.Process.GetCurrentProcess().Id}");
        Console.WriteLine("Target is running. Inject Chimera.dll now.");
        Console.WriteLine("-----------------------------------------");
        Console.WriteLine("Press 'q' to quit.");

        while (true)
        {
            Console.Write("> ");
            var key = Console.ReadKey(true);

            if (key.KeyChar == '1')
            {
                Console.WriteLine("\nRunning Workload 1...");
                Workload1(); 
            }
            else if (key.KeyChar == '2')
            {
                Console.WriteLine("\nRunning Workload 2...");
                Workload2();
            }
            else if (key.KeyChar == 'q' || key.KeyChar == 'Q')
            {
                Console.WriteLine("\nQuitting.");
                break;
            }
        }
    }
    public static void Workload1()
    {
        int x = 1;
        Console.WriteLine($"Workload 1 finished. Result: {x}");
    }
    public static void Workload2()
    {
        string y = "hello";
        Console.WriteLine($"Workload 2 finished. Result: {y}");
    }
}