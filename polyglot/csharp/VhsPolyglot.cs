using System.Reflection;
using System.Runtime.InteropServices;
namespace Vhs.Polyglot;
[StructLayout(LayoutKind.Sequential)]
internal struct VhsPolyglotModuleV1 {
  internal uint AbiVersion, StructSize;
  internal nint ModuleIdUtf8, ModuleVersionUtf8;
  internal ulong Capabilities;
}
internal static class VhsPolyglotNative {
  private const string Library = "vhs_polyglot";
  static VhsPolyglotNative() => NativeLibrary.SetDllImportResolver(typeof(VhsPolyglotNative).Assembly, Resolve);
  internal static void EnsureResolver() { }
  [DllImport(Library, EntryPoint="vhs_polyglot_abi_version", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
  internal static extern uint AbiVersion();
  [DllImport(Library, EntryPoint="vhs_polyglot_validate_module_v1", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
  internal static extern int Validate(ref VhsPolyglotModuleV1 module);
  [DllImport(Library, EntryPoint="vhs_polyglot_status_name", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
  internal static extern nint StatusName(int status);
  private static nint Resolve(string name, Assembly assembly, DllImportSearchPath? path) {
    _ = assembly; _ = path;
    if (name != Library) return nint.Zero;
    string? dir = Environment.GetEnvironmentVariable("VHS_POLYGLOT_NATIVE_DIR");
    if (string.IsNullOrWhiteSpace(dir)) return nint.Zero;
    string file = OperatingSystem.IsWindows() ? "vhs_polyglot.dll" :
      OperatingSystem.IsMacOS() ? "libvhs_polyglot.dylib" : "libvhs_polyglot.so";
    return NativeLibrary.Load(Path.Combine(dir, file));
  }
}

[StructLayout(LayoutKind.Sequential)]
internal struct DuckPlatformModuleV2 {
  internal uint AbiVersion, StructSize;
  internal nint ModuleIdUtf8;
  internal uint ModuleIdBytes;
  internal nint ModuleVersionUtf8;
  internal uint ModuleVersionBytes;
  internal ulong RequiredCapabilities, OptionalCapabilities;
  internal uint Flags, Reserved;
}
internal static class DuckPlatformV2Native {
  private const string Library = "vhs_polyglot";
  static DuckPlatformV2Native() => VhsPolyglotNative.EnsureResolver();
  [DllImport(Library, EntryPoint="duck_platform_abi_version", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
  internal static extern uint AbiVersion();
  [DllImport(Library, EntryPoint="duck_platform_validate_module_v2", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
  internal static extern int Validate(ref DuckPlatformModuleV2 module);
  [DllImport(Library, EntryPoint="duck_platform_authorize_module_v2", ExactSpelling=true, CallingConvention=CallingConvention.Cdecl)]
  internal static extern int Authorize(ref DuckPlatformModuleV2 module, ulong granted, out ulong enabledOptional);
}
