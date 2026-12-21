using System.Reflection;
using System.Runtime.InteropServices;

namespace Dak.Approval.Interop;

public enum ApprovalMoneyStatus
{
    Ok = 0,
    InvalidArgument = 1,
    InvalidCurrency = 2,
    InvalidScale = 3,
    CurrencyMismatch = 4,
    Overflow = 5
}

public sealed class ApprovalMoneyException : InvalidOperationException
{
    public ApprovalMoneyStatus Status { get; }

    public ApprovalMoneyException(ApprovalMoneyStatus status, string operation)
        : base($"DAK approval money {operation} failed: {status}")
    {
        Status = status;
    }
}

internal static class NativeMoney
{
    private const string LibraryName = "dak_approval_money";
    private static readonly object VersionLock = new();
    private static bool _versionChecked;

    static NativeMoney()
    {
        NativeLibrary.SetDllImportResolver(typeof(NativeMoney).Assembly, ResolveLibrary);
    }

    private static IntPtr ResolveLibrary(
        string libraryName,
        Assembly assembly,
        DllImportSearchPath? searchPath)
    {
        _ = assembly;
        _ = searchPath;
        if (!string.Equals(libraryName, LibraryName, StringComparison.Ordinal))
        {
            return IntPtr.Zero;
        }

        string? configuredPath = Environment.GetEnvironmentVariable("DAK_APPROVAL_MONEY_LIBRARY");
        if (string.IsNullOrWhiteSpace(configuredPath) || !Path.IsPathFullyQualified(configuredPath))
        {
            throw new DllNotFoundException(
                "Set DAK_APPROVAL_MONEY_LIBRARY to the absolute path of the trusted DAK native library.");
        }
        if (!File.Exists(configuredPath))
        {
            throw new DllNotFoundException($"DAK approval native library does not exist: {configuredPath}");
        }
        return NativeLibrary.Load(configuredPath);
    }

    [DllImport(LibraryName, EntryPoint = "dak_approval_abi_version", CallingConvention = CallingConvention.Cdecl)]
    private static extern uint AbiVersion();

    [DllImport(LibraryName, EntryPoint = "dak_approval_money_validate", CallingConvention = CallingConvention.Cdecl)]
    private static extern int ValidateNative(
        long amountMinor,
        int scale,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string currency);

    [DllImport(LibraryName, EntryPoint = "dak_approval_money_rescale", CallingConvention = CallingConvention.Cdecl)]
    private static extern int RescaleNative(long amountMinor, int fromScale, int toScale, out long result);

    [DllImport(LibraryName, EntryPoint = "dak_approval_money_compare", CallingConvention = CallingConvention.Cdecl)]
    private static extern int CompareNative(
        long leftMinor,
        int leftScale,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string leftCurrency,
        long rightMinor,
        int rightScale,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string rightCurrency,
        out int ordering);

    [DllImport(LibraryName, EntryPoint = "dak_approval_money_add", CallingConvention = CallingConvention.Cdecl)]
    private static extern int AddNative(
        long leftMinor,
        int leftScale,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string leftCurrency,
        long rightMinor,
        int rightScale,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string rightCurrency,
        out long resultMinor,
        out int resultScale);

    [DllImport(LibraryName, EntryPoint = "dak_approval_money_apply_ratio", CallingConvention = CallingConvention.Cdecl)]
    private static extern int ApplyRatioNative(long amountMinor, long numerator, long denominator, out long result);

    internal static void EnsureCompatibleAbi()
    {
        lock (VersionLock)
        {
            if (_versionChecked)
            {
                return;
            }
            uint version = AbiVersion();
            if (version != 1)
            {
                throw new BadImageFormatException($"Unsupported DAK approval money ABI {version}; expected 1.");
            }
            _versionChecked = true;
        }
    }

    internal static void Validate(long amountMinor, int scale, string currency)
    {
        EnsureCompatibleAbi();
        ThrowIfFailed(ValidateNative(amountMinor, scale, currency), "validate");
    }

    internal static long Rescale(long amountMinor, int fromScale, int toScale)
    {
        EnsureCompatibleAbi();
        ThrowIfFailed(RescaleNative(amountMinor, fromScale, toScale, out long result), "rescale");
        return result;
    }

    internal static int Compare(MoneyAmount left, MoneyAmount right)
    {
        EnsureCompatibleAbi();
        ThrowIfFailed(CompareNative(
            left.MinorUnits, left.Scale, left.Currency,
            right.MinorUnits, right.Scale, right.Currency,
            out int ordering), "compare");
        return ordering;
    }

    internal static MoneyAmount Add(MoneyAmount left, MoneyAmount right)
    {
        EnsureCompatibleAbi();
        ThrowIfFailed(AddNative(
            left.MinorUnits, left.Scale, left.Currency,
            right.MinorUnits, right.Scale, right.Currency,
            out long resultMinor, out int resultScale), "add");
        return new MoneyAmount(resultMinor, resultScale, left.Currency, validateNative: false);
    }

    internal static long ApplyRatio(long amountMinor, long numerator, long denominator)
    {
        EnsureCompatibleAbi();
        ThrowIfFailed(ApplyRatioNative(amountMinor, numerator, denominator, out long result), "apply ratio");
        return result;
    }

    private static void ThrowIfFailed(int status, string operation)
    {
        if (status != (int)ApprovalMoneyStatus.Ok)
        {
            throw new ApprovalMoneyException((ApprovalMoneyStatus)status, operation);
        }
    }
}

public sealed class MoneyAmount
{
    public long MinorUnits { get; }
    public int Scale { get; }
    public string Currency { get; }

    public MoneyAmount(long minorUnits, int scale, string currency)
        : this(minorUnits, scale, currency, validateNative: true)
    {
    }

    internal MoneyAmount(long minorUnits, int scale, string currency, bool validateNative)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(currency);
        MinorUnits = minorUnits;
        Scale = scale;
        Currency = currency;
        if (validateNative)
        {
            NativeMoney.Validate(minorUnits, scale, currency);
        }
    }

    public MoneyAmount RescaleTo(int targetScale)
    {
        long result = NativeMoney.Rescale(MinorUnits, Scale, targetScale);
        return new MoneyAmount(result, targetScale, Currency, validateNative: false);
    }

    public MoneyAmount ApplyRatio(long numerator, long denominator)
    {
        long result = NativeMoney.ApplyRatio(MinorUnits, numerator, denominator);
        return new MoneyAmount(result, Scale, Currency, validateNative: false);
    }

    public int CompareTo(MoneyAmount other)
    {
        ArgumentNullException.ThrowIfNull(other);
        return NativeMoney.Compare(this, other);
    }

    public static MoneyAmount operator +(MoneyAmount left, MoneyAmount right)
    {
        ArgumentNullException.ThrowIfNull(left);
        ArgumentNullException.ThrowIfNull(right);
        return NativeMoney.Add(left, right);
    }
}
