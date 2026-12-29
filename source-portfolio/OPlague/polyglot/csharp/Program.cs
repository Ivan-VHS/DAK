using System.Runtime.InteropServices;
using Vhs.Polyglot;
internal static class Program
{
  private static int Main()
  {
    if (VhsPolyglotNative.AbiVersion() != 1u) return 1;
    nint id = Marshal.StringToCoTaskMemUTF8("vhs.polyglot.csharp-smoke");
    nint version = Marshal.StringToCoTaskMemUTF8("1.0.0");
    try
    {
      var module = new VhsPolyglotModuleV1 {
        AbiVersion = 1u, StructSize = (uint)Marshal.SizeOf<VhsPolyglotModuleV1>(),
        ModuleIdUtf8 = id, ModuleVersionUtf8 = version, Capabilities = 0UL
      };
      int status = VhsPolyglotNative.ValidateModule(ref module);
      if (status != 0) {
        string? name = Marshal.PtrToStringUTF8(VhsPolyglotNative.StatusName(status));
        Console.Error.WriteLine($"Unexpected status: {name ?? status.ToString()}"); return 2;
      }
      module.AbiVersion = 99u;
      if (VhsPolyglotNative.ValidateModule(ref module) != 2) return 3;
      Console.WriteLine("C# P/Invoke ABI smoke test passed.");
      return 0;
    }
    finally { Marshal.FreeCoTaskMem(id); Marshal.FreeCoTaskMem(version); }
  }
}
