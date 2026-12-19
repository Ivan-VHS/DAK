using System.Collections.Concurrent;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace EntropyRelay.Core;

public sealed class InputSystem : IDisposable
{
    private readonly ConcurrentQueue<InputEvent> _events = new();
    private readonly object _gate = new();
    private bool _pressed;
    private long _pressedAt;

    public event Action<long>? OnPress;
    public event Action<Impulse>? OnRelease;

    public bool IsPressed
    {
        get { lock (_gate) return _pressed; }
    }

    public double HoldDurationSeconds
    {
        get
        {
            lock (_gate)
            {
                return _pressed ? Stopwatch.GetElapsedTime(_pressedAt).TotalSeconds : 0.0;
            }
        }
    }

    public void Press()
    {
        lock (_gate)
        {
            if (_pressed) return;
            _pressed = true;
            _pressedAt = Stopwatch.GetTimestamp();
            _events.Enqueue(InputEvent.Press(_pressedAt));
        }
    }

    public void Release()
    {
        lock (_gate)
        {
            if (!_pressed) return;
            var releasedAt = Stopwatch.GetTimestamp();
            var duration = Math.Max(0.0, Stopwatch.GetElapsedTime(_pressedAt, releasedAt).TotalSeconds);
            _pressed = false;
            var envelope = Math.Clamp(1.0 - Math.Abs(duration - 0.16) / 0.72, 0.0, 1.0);
            _events.Enqueue(InputEvent.Release(new Impulse(duration, envelope, releasedAt)));
        }
    }

    public void Tap()
    {
        Press();
        Release();
    }

    public void DrainEvents()
    {
        while (_events.TryDequeue(out var inputEvent))
        {
            if (inputEvent.IsPress)
            {
                OnPress?.Invoke(inputEvent.Timestamp);
            }
            else if (inputEvent.Impulse is { } impulse)
            {
                OnRelease?.Invoke(impulse);
            }
        }
    }

    public void Dispose() => Release();

    private readonly record struct InputEvent(bool IsPress, long Timestamp, Impulse? Impulse)
    {
        public static InputEvent Press(long timestamp) => new(true, timestamp, null);
        public static InputEvent Release(Impulse impulse) => new(false, impulse.ReleasedAt, impulse);
    }
}

public sealed class ConsoleInputHost : IDisposable
{
    private const int StandardInputHandle = -10;
    private const ushort KeyEventType = 0x0001;
    private const ushort EscapeKey = 0x1B;
    private const ushort SpaceKey = 0x20;

    private readonly InputSystem _input;
    private readonly CancellationTokenSource _cancellation = new();

    public ConsoleInputHost(InputSystem input) => _input = input;

    public bool SupportsKeyRelease => OperatingSystem.IsWindows();
    public event Action? OnExit;

    public void Start()
    {
        var reader = new Thread(SupportsKeyRelease ? ReadWindowsInput : ReadPortableInput)
        {
            IsBackground = true,
            Name = "EntropyRelay.Input"
        };
        reader.Start();
    }

    private void ReadWindowsInput()
    {
        var handle = GetStdHandle(StandardInputHandle);
        var records = new InputRecord[1];
        while (!_cancellation.IsCancellationRequested)
        {
            if (!ReadConsoleInput(handle, records, 1, out var count) || count == 0) continue;
            var record = records[0];
            if (record.EventType != KeyEventType) continue;
            var key = record.KeyEvent;
            if (key.VirtualKeyCode == EscapeKey && key.KeyDown != 0)
            {
                _cancellation.Cancel();
                OnExit?.Invoke();
                break;
            }
            if (key.VirtualKeyCode != SpaceKey) continue;
            if (key.KeyDown != 0) _input.Press();
            else _input.Release();
        }
    }

    private void ReadPortableInput()
    {
        while (!_cancellation.IsCancellationRequested)
        {
            var key = Console.ReadKey(intercept: true);
            if (key.Key == ConsoleKey.Escape)
            {
                _cancellation.Cancel();
                OnExit?.Invoke();
                break;
            }
            if (key.Key == ConsoleKey.Spacebar) _input.Tap();
        }
    }

    public void Dispose()
    {
        _cancellation.Cancel();
        _input.Release();
        _cancellation.Dispose();
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct KeyEventRecord
    {
        public uint KeyDown;
        public ushort RepeatCount;
        public ushort VirtualKeyCode;
        public ushort VirtualScanCode;
        public char UnicodeChar;
        public uint ControlKeyState;
    }

    [StructLayout(LayoutKind.Explicit, Size = 20)]
    private struct InputRecord
    {
        [FieldOffset(0)] public ushort EventType;
        [FieldOffset(4)] public KeyEventRecord KeyEvent;
    }

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern IntPtr GetStdHandle(int standardHandle);

    [DllImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool ReadConsoleInput(IntPtr consoleInput, [Out] InputRecord[] buffer, uint length, out uint numberOfEventsRead);
}
