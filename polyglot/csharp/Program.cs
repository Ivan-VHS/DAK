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
    } finally { Marshal.FreeCoTaskMem(id); Marshal.FreeCoTaskMem(ver); }

    if (DuckPlatformV2Native.AbiVersion() != 2u) return 4;
    nint moduleId = Marshal.StringToCoTaskMemUTF8("duck.mora.shell");
    nint moduleVersion = Marshal.StringToCoTaskMemUTF8("2.0.0");
    try {
      var v2 = new DuckPlatformModuleV2 {
        AbiVersion=2, StructSize=(uint)Marshal.SizeOf<DuckPlatformModuleV2>(),
        ModuleIdUtf8=moduleId, ModuleIdBytes=(uint)System.Text.Encoding.UTF8.GetByteCount("duck.mora.shell"),
        ModuleVersionUtf8=moduleVersion, ModuleVersionBytes=(uint)System.Text.Encoding.UTF8.GetByteCount("2.0.0"),
        RequiredCapabilities=1, OptionalCapabilities=6, Flags=1, Reserved=0
      };
      if (Marshal.SizeOf<DuckPlatformModuleV2>() != 64) return 5;
      if (DuckPlatformV2Native.Validate(ref v2) != 0) return 6;
      if (DuckPlatformV2Native.Authorize(ref v2, 3, out ulong enabled) != 0 || enabled != 2) return 7;
      if (DuckPlatformV2Native.Authorize(ref v2, 0, out _) != 7) return 8;
    } finally { Marshal.FreeCoTaskMem(moduleId); Marshal.FreeCoTaskMem(moduleVersion); }
    Console.WriteLine("C# P/Invoke ABI v1/v2 smoke tests passed.");
    return 0;
  }
}
