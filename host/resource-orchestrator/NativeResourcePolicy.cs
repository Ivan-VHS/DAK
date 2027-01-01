using System.Runtime.InteropServices;

namespace Dak.ResourceOrchestrator;

internal static class NativeResourcePolicy
{
    private const string LibraryName = "dak_resource_policy";

    [DllImport(LibraryName, EntryPoint = "dak_ro_memory_pressure_next", CallingConvention = CallingConvention.Cdecl)]
    private static extern int MemoryPressureNext(
        ushort utilizationPermille, byte currentState,
        ushort warningEnterPermille, ushort criticalEnterPermille,
        ushort warningExitPermille, ushort criticalExitPermille,
        out byte nextState);

    [DllImport(LibraryName, EntryPoint = "dak_ro_worker_load_permille", CallingConvention = CallingConvention.Cdecl)]
    private static extern uint WorkerLoadPermille(
        uint activeTasks, uint taskCapacity, ushort memoryPressurePermille);

    internal static MemoryPressure NextPressure(ushort utilizationPermille, MemoryPressure current)
    {
        var status = MemoryPressureNext(utilizationPermille, (byte)current, 700, 900, 650, 850, out var next);
        if (status != 0 || next > (byte)MemoryPressure.Critical)
            throw new InvalidOperationException("The native DAK policy rejected the memory sample.");
        return (MemoryPressure)next;
    }

    internal static uint WorkerLoad(WorkerLoad worker)
    {
        ArgumentNullException.ThrowIfNull(worker);
        var score = WorkerLoadPermille(worker.ActiveTasks, worker.TaskCapacity, worker.MemoryPressurePermille);
        if (score == uint.MaxValue)
            throw new ArgumentOutOfRangeException(nameof(worker), "Worker capacity or memory pressure is invalid.");
        return score;
    }
}
