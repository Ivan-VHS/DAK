using System.Numerics;
using EntropyRelay.Core;

namespace EntropyRelay.Phases;

public sealed class PulseController
{
    private readonly double _frequency;

    public PulseController(ulong seed)
    {
        var random = new SeededRandom(seed);
        _frequency = 1.05 + random.NextDouble() * 0.5;
        PhaseAngle = random.NextDouble() * Math.Tau;
    }

    public double PhaseAngle { get; private set; }
    public float Energy { get; private set; }
    public float LastAccuracy { get; private set; }
    public int PerfectPulses { get; private set; }

    public float WaveValue => (float)Math.Sin(PhaseAngle);

    public void Update(double deltaSeconds) => PhaseAngle = (PhaseAngle + _frequency * deltaSeconds) % Math.Tau;

    public float ApplyImpulse(Impulse impulse)
    {
        var distance = WrappedDistance(PhaseAngle, Math.PI / 2.0);
        var beatAccuracy = Math.Exp(-distance * distance * 2.9);
        LastAccuracy = (float)(beatAccuracy * (0.75 + impulse.TimingAccuracy * 0.25));

        if (LastAccuracy >= 0.68f)
        {
            Energy = Math.Min(100f, Energy + 18f * LastAccuracy);
            PerfectPulses++;
        }
        else if (LastAccuracy >= 0.38f)
        {
            Energy = Math.Min(100f, Energy + 7f * LastAccuracy);
        }

        return LastAccuracy;
    }

    private static double WrappedDistance(double left, double right)
    {
        var difference = left - right;
        return Math.Abs(Math.Atan2(Math.Sin(difference), Math.Cos(difference)));
    }
}

public sealed class OrbitController
{
    private readonly Vector2 _gateway = new(9.5f, 0.0f);
    private readonly Vector2[] _planets;
    private readonly float[] _planetMasses;
    private Vector2 _wellPosition;
    private bool _wellActive;
    private double _stableTime;

    public OrbitController(ulong seed)
    {
        var random = new SeededRandom(seed);
        Position = new Vector2(-9.0f, -3.2f);
        Velocity = new Vector2(1.7f, 0.42f);
        _planets =
        [
            new Vector2(-1.5f, 3.4f + (float)random.NextDouble()),
            new Vector2(4.0f, -3.0f - (float)random.NextDouble())
        ];
        _planetMasses = [10f + (float)random.NextDouble() * 4f, 8f + (float)random.NextDouble() * 5f];
    }

    public Vector2 Position { get; private set; }
    public Vector2 Velocity { get; private set; }
    public float DistanceToGateway => Vector2.Distance(Position, _gateway);
    public float RouteProgress => Math.Clamp(1f - DistanceToGateway / 19.5f, 0f, 1f);
    public bool ReachedGateway { get; private set; }
    public float HazardDamage { get; private set; }

    public void Press() => _wellActive = true;

    public void Release(Impulse impulse)
    {
        _wellActive = false;
        var toGateway = SafeNormalize(_gateway - Position);
        var hold = (float)Math.Clamp(impulse.HoldDurationSeconds, 0.0, 1.8);
        var slingStrength = hold < 0.22f ? 1.05f : hold < 0.92f ? 2.15f : 1.35f;
        Velocity += toGateway * slingStrength;
    }

    public void Update(double deltaSeconds, double holdDurationSeconds)
    {
        var remaining = (float)deltaSeconds;
        while (remaining > 0f)
        {
            var step = Math.Min(remaining, 1f / 120f);
            Simulate(step, (float)holdDurationSeconds);
            remaining -= step;
        }

        var distance = DistanceToGateway;
        if (distance < 3.0f) Velocity *= 0.94f;
        var radialSpeed = Math.Abs(Vector2.Dot(Velocity, SafeNormalize(_gateway - Position)));
        _stableTime = distance < 2.0f && radialSpeed < 3.8f ? _stableTime + deltaSeconds : Math.Max(0.0, _stableTime - deltaSeconds * 0.75);
        ReachedGateway = _stableTime >= 0.7;
    }

    private void Simulate(float deltaSeconds, float holdDurationSeconds)
    {
        var acceleration = Vector2.Zero;
        if (_wellActive)
        {
            var heading = SafeNormalize(Velocity);
            var wellDistance = 2.0f + Math.Clamp(holdDurationSeconds, 0f, 1.6f) * 3.4f;
            _wellPosition = Position + heading * wellDistance;
            acceleration += Attraction(Position, _wellPosition, 24f, 1.8f);
        }

        for (var i = 0; i < _planets.Length; i++)
        {
            acceleration += Attraction(Position, _planets[i], _planetMasses[i], 2.2f);
            var planetDistance = Vector2.Distance(Position, _planets[i]);
            if (planetDistance < 1.05f)
            {
                HazardDamage = Math.Min(1f, HazardDamage + deltaSeconds * 0.16f);
            }
        }

        Velocity = (Velocity + acceleration * deltaSeconds) * 0.9985f;
        var speed = Velocity.Length();
        if (speed > 7.5f) Velocity = Velocity / speed * 7.5f;
        Position += Velocity * deltaSeconds;
        Position = Vector2.Clamp(Position, new Vector2(-13f, -9f), new Vector2(13f, 9f));
    }

    public Vector2[] PredictTrajectory(int steps, float stepSeconds)
    {
        var points = new Vector2[steps];
        var position = Position;
        var velocity = Velocity;
        for (var i = 0; i < steps; i++)
        {
            var acceleration = Vector2.Zero;
            for (var planet = 0; planet < _planets.Length; planet++)
            {
                acceleration += Attraction(position, _planets[planet], _planetMasses[planet], 2.2f);
            }
            velocity = (velocity + acceleration * stepSeconds) * 0.9985f;
            position += velocity * stepSeconds;
            points[i] = position;
        }
        return points;
    }

    public Vector2 Gateway => _gateway;
    public IReadOnlyList<Vector2> Planets => _planets;

    private static Vector2 Attraction(Vector2 position, Vector2 source, float mass, float softening)
    {
        var direction = source - position;
        var distanceSquared = Math.Max(softening * softening, direction.LengthSquared());
        return SafeNormalize(direction) * Math.Min(18f, mass / distanceSquared);
    }

    private static Vector2 SafeNormalize(Vector2 value)
    {
        var lengthSquared = value.LengthSquared();
        return lengthSquared < 0.00001f ? Vector2.UnitX : value / MathF.Sqrt(lengthSquared);
    }
}

public sealed class GardenController
{
    private const int GridSize = 8;
    private readonly byte[,] _cells = new byte[GridSize, GridSize];
    private readonly bool[,] _target = new bool[GridSize, GridSize];
    private double _tickAccumulator;
    private int _growthTicks;
    private int _decayTicks;

    public GardenController(ulong seed)
    {
        var random = new SeededRandom(seed);
        for (var x = 1; x <= 6; x++) _target[x, 3] = true;
        for (var y = 1; y <= 6; y++) _target[3, y] = true;

        for (var x = 0; x < GridSize; x++)
        for (var y = 0; y < GridSize; y++)
        {
            if (_target[x, y]) _cells[x, y] = 2;
            else if (random.NextDouble() < 0.11) _cells[x, y] = 1;
        }
    }

    public bool GrowthMode { get; private set; } = true;
    public int Ticks { get; private set; }
    public float PatternScore { get; private set; }
    public float Density { get; private set; }
    public float ModeBalance => Ticks == 0 ? 0f : 1f - Math.Abs(_growthTicks - _decayTicks) / (float)Ticks;
    public bool Completed => PatternScore >= 0.80f && Ticks >= 5 && _growthTicks > 0 && _decayTicks > 0;
    public string ModeName => GrowthMode ? "GROWTH" : "DECAY";

    public void ToggleMode()
    {
        GrowthMode = !GrowthMode;
    }

    public void Update(double deltaSeconds)
    {
        _tickAccumulator += deltaSeconds;
        while (_tickAccumulator >= 0.48)
        {
            _tickAccumulator -= 0.48;
            Tick();
        }
    }

    public string[] RenderRows()
    {
        var rows = new string[GridSize];
        for (var y = 0; y < GridSize; y++)
        {
            var row = new char[GridSize];
            for (var x = 0; x < GridSize; x++)
            {
                row[x] = _cells[x, y] switch
                {
                    0 => _target[x, y] ? 'x' : '.',
                    1 => ':',
                    2 => '+',
                    _ => '#'
                };
            }
            rows[y] = new string(row);
        }
        return rows;
    }

    private void Tick()
    {
        var next = new byte[GridSize, GridSize];
        if (GrowthMode) _growthTicks++;
        else _decayTicks++;
        for (var x = 0; x < GridSize; x++)
        for (var y = 0; y < GridSize; y++)
        {
            var neighbors = CountLivingNeighbors(x, y);
            var current = _cells[x, y];
            next[x, y] = GrowthMode ? Grow(current, neighbors) : Decay(current, neighbors);
        }

        Array.Copy(next, _cells, next.Length);
        Ticks++;
        EvaluatePattern();
    }

    private static byte Grow(byte current, int neighbors)
    {
        return current switch
        {
            0 when neighbors == 2 => 1,
            1 when neighbors >= 2 => 2,
            2 when neighbors >= 2 => 3,
            2 when neighbors == 0 => 1,
            _ => current
        };
    }

    private static byte Decay(byte current, int neighbors)
    {
        return current switch
        {
            3 => 2,
            2 => 1,
            1 when neighbors <= 1 => 0,
            _ => current
        };
    }

    private int CountLivingNeighbors(int centerX, int centerY)
    {
        var count = 0;
        for (var x = Math.Max(0, centerX - 1); x <= Math.Min(GridSize - 1, centerX + 1); x++)
        for (var y = Math.Max(0, centerY - 1); y <= Math.Min(GridSize - 1, centerY + 1); y++)
        {
            if ((x != centerX || y != centerY) && _cells[x, y] >= 2) count++;
        }
        return count;
    }

    private void EvaluatePattern()
    {
        var targetCount = 0;
        var targetBloom = 0;
        var offPatternBloom = 0;
        var living = 0;
        for (var x = 0; x < GridSize; x++)
        for (var y = 0; y < GridSize; y++)
        {
            if (_cells[x, y] >= 2) living++;
            if (_target[x, y])
            {
                targetCount++;
                if (_cells[x, y] >= 2) targetBloom++;
            }
            else if (_cells[x, y] == 3)
            {
                offPatternBloom++;
            }
        }

        var targetCoverage = targetBloom / (float)targetCount;
        var noisePenalty = Math.Min(0.35f, offPatternBloom / 28f);
        var spatialMatch = Math.Clamp(targetCoverage - noisePenalty, 0f, 1f);
        PatternScore = Math.Clamp(spatialMatch * 0.70f + ModeBalance * 0.30f, 0f, 1f);
        Density = living / 64f;
    }
}

public sealed class SignalController
{
    private float _amplitude = 0.08f;
    private float _noise = 0.06f;
    private double _goodSeconds;
    private double _elapsed;
    private double _claritySum;

    public float Correlation { get; private set; }
    public float Clarity { get; private set; }
    public float Amplitude => _amplitude;
    public float Noise => _noise;
    public double GoodSeconds => _goodSeconds;
    public bool Completed => _goodSeconds >= 3.2;

    public void Update(double deltaSeconds, bool isPressed, double holdDurationSeconds, float gardenQuality)
    {
        var delta = (float)deltaSeconds;
        if (isPressed)
        {
            var holdPressure = Math.Clamp((float)holdDurationSeconds, 0f, 1.6f);
            _amplitude = Math.Min(1f, _amplitude + delta * (0.58f + holdPressure * 0.08f));
            _noise = Math.Min(0.95f, _noise + delta * (0.045f + _amplitude * 0.18f));
        }
        else
        {
            _amplitude = Math.Max(0.08f, _amplitude - delta * 0.105f);
            _noise = Math.Max(0.015f, _noise - delta * 0.62f);
        }

        Correlation = Math.Clamp(1f - Math.Abs(_amplitude - 0.48f) * 1.18f - _noise * 0.82f, 0f, 1f);
        Clarity = Math.Clamp(Correlation * (0.78f + gardenQuality * 0.22f), 0f, 1f);
        _elapsed += deltaSeconds;
        _claritySum += Clarity * deltaSeconds;
        if (Correlation >= 0.70f) _goodSeconds += deltaSeconds;
        else _goodSeconds = Math.Max(0.0, _goodSeconds - deltaSeconds * 0.7);
    }

    public float AverageClarity => _elapsed <= 0.0 ? Clarity : (float)(_claritySum / _elapsed);
}

public sealed class MemoryController
{
    private const int GridSize = 8;
    private readonly bool[,] _revealed = new bool[GridSize, GridSize];
    private readonly float[,] _integrity = new float[GridSize, GridSize];
    private readonly List<MemoryFragment> _fragments;
    private readonly int[] _scanOrder;
    private readonly float _signalClarity;
    private int _scanIndex;

    public MemoryController(ulong seed, float signalClarity)
    {
        _signalClarity = Math.Clamp(signalClarity, 0.15f, 1f);
        for (var x = 0; x < GridSize; x++)
        for (var y = 0; y < GridSize; y++) _integrity[x, y] = 1f;

        var random = new SeededRandom(seed);
        var occupied = new HashSet<int>();
        _fragments = new List<MemoryFragment>();
        string[] phrases =
        [
            "THE FIRST LIGHT",
            "ROOTS REACHED THE VOID",
            "WE BUILT A SECOND SUN",
            "THE LAST VOICE WAS OURS",
            "REMEMBER THE PULSE"
        ];

        foreach (var phrase in phrases)
        {
            int location;
            do location = random.NextInt(GridSize * GridSize);
            while (!occupied.Add(location));
            _fragments.Add(new MemoryFragment(phrase, location % GridSize, location / GridSize));
        }

        _scanOrder = Enumerable.Range(0, GridSize * GridSize).OrderBy(_ => random.NextUInt64()).ToArray();
    }

    public int Scans { get; private set; }
    public int FragmentsFound { get; private set; }
    public float Integrity => _integrity.Cast<float>().Average();
    public bool Completed => FragmentsFound == _fragments.Count || Integrity <= 0.08f || Scans >= 30;
    public IReadOnlyList<string> FoundFragments => _fragments.Where(fragment => fragment.Found).Select(fragment => fragment.Text).ToArray();

    public string? Scan()
    {
        if (Completed) return null;
        var cell = _scanOrder[_scanIndex++ % _scanOrder.Length];
        var centerX = cell % GridSize;
        var centerY = cell / GridSize;
        var revealRadius = 1.05f + _signalClarity * 2.35f;
        var damageRadius = 2.65f - _signalClarity * 1.55f;
        var cellDamage = 0.16f + (1f - _signalClarity) * 0.13f;

        for (var x = Math.Max(0, centerX - 3); x <= Math.Min(GridSize - 1, centerX + 3); x++)
        for (var y = Math.Max(0, centerY - 3); y <= Math.Min(GridSize - 1, centerY + 3); y++)
        {
            var distance = Vector2.Distance(new Vector2(centerX, centerY), new Vector2(x, y));
            if (distance <= revealRadius) _revealed[x, y] = true;
            if (distance <= damageRadius) _integrity[x, y] = Math.Max(0f, _integrity[x, y] - cellDamage);
        }

        Scans++;
        foreach (var fragment in _fragments)
        {
            if (!fragment.Found && _revealed[fragment.X, fragment.Y])
            {
                fragment.Found = true;
                FragmentsFound++;
                return fragment.Text;
            }
        }

        return null;
    }

    public string[] RenderRows()
    {
        var rows = new string[GridSize];
        for (var y = 0; y < GridSize; y++)
        {
            var row = new char[GridSize];
            for (var x = 0; x < GridSize; x++)
            {
                row[x] = _revealed[x, y] ? (_integrity[x, y] < 0.35f ? '~' : '*') : '?';
            }
            rows[y] = new string(row);
        }
        return rows;
    }

    private sealed class MemoryFragment(string text, int x, int y)
    {
        public string Text { get; } = text;
        public int X { get; } = x;
        public int Y { get; } = y;
        public bool Found { get; set; }
    }
}
