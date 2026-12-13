using System.Runtime.InteropServices;
using Vhs.Polyglot;
internal static class Program {
  private static int Main() {
    if (VhsPolyglotNative.AbiVersion() != 1u) return 1;
    nint id = Marshal.StringToCoTaskMemUTF8("vhs.polyglot.csharp-smoke");
    nint ver = Marshal.StringToCoTaskMemUTF8("1.0.0");
    try {
      var m = new VhsPolyglotModuleV1 { AbiVersion=1, StructSize=(uint)Marshal.SizeOf<VhsPolyglotModuleV1>(),
        ModuleIdUtf8=id, ModuleVersionUtf8=ver, Capabilities=0 };
      int status = VhsPolyglotNative.Validate(ref m);
      if (status != 0) { Console.Error.WriteLine(Marshal.PtrToStringUTF8(VhsPolyglotNative.StatusName(status))); return 2; }
      m.AbiVersion = 99;
      if (VhsPolyglotNative.Validate(ref m) != 2) return 3;
      Console.WriteLine("C# P/Invoke ABI smoke test passed."); return 0;
    } finally { Marshal.FreeCoTaskMem(id); Marshal.FreeCoTaskMem(ver); }
  }
}
