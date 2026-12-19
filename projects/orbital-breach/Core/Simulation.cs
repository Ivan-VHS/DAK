using System.Numerics;

namespace OrbitalBreach.Core;

/// <summary>
/// Deterministic 60 Hz sector simulation. Fixed-capacity arrays own all hot-loop
/// entities; the Core assembly has no renderer, audio-device or UI dependency.
/// </summary>
public sealed class Simulation
{
    private const int ProjectileCapacity = 128;
    private const int EnemyCapacity = 24;
    private const int CargoCapacity = 12;
    private const float WorldCullRadius = 620f;

    private readonly Projectile[] _projectiles = new Projectile[ProjectileCapacity];
    private readonly EnemyState[] _enemies = new EnemyState[EnemyCapacity];
    private readonly CargoState[] _cargo = new CargoState[CargoCapacity];

    private SeedRng _rng;
    private float _accumulator;
    private bool _pendingPressed;
    private int _hostTick;
    private int _stepCount;
    private int _slotIndex;
    private int _stallEntries;
    private int _spawnedCargo;
    private int _lastDeliveryTick = -1000;
    private int _gatePhase;
    private SlotKind _lastAction = SlotKind.G;
    private AudioCue _pendingAudio;
    private float _actionCooldown;
    private float _gateBaseAngle;

    public Simulation(ulong seed, SlotPlan plan)
    {
        Seed = seed == 0 ? 0x9E3779B97F4A7C15UL : seed;
        Plan = plan;
        _rng = new SeedRng(Seed);
        Replay = new ReplayBuffer(Seed, Plan);

        Ship = new ShipState
        {
            Radius = 218f,
            AngularVelocity = 2.25f,
            Hull = 100f,
            LootMultiplier = 1f
        };

        _gateBaseAngle = _rng.NextFloat() * MathF.Tau;
        _gatePhase = _rng.NextInt(150);
        Gate = new ExtractionGate
        {
            Angle = _gateBaseAngle,
            Radius = 300f,
            Open = true,
            WindowProgress = 0f
        };
        Phase = RunPhase.InFlight;
        ResultMessage = "Recover two containers and reach extraction.";
    }

    public ulong Seed { get; }
    public SlotPlan Plan { get; }
    public ReplayBuffer Replay { get; }
    public ShipState Ship { get; private set; }
    public ExtractionGate Gate { get; private set; }
    public RunPhase Phase { get; private set; }
    public string ResultMessage { get; private set; }
    public int HostTick => _hostTick;
    public int StepCount => _stepCount;
    public int CurrentSlot => _slotIndex;
    public int StallEntries => _stallEntries;
    public int SpawnedCargo => _spawnedCargo;
    public float Progress => Math.Clamp(_stepCount / (float)SlotTables.SectorDurationTicks, 0f, 1f);

    public ReadOnlySpan<Projectile> Projectiles => _projectiles;
    public ReadOnlySpan<EnemyState> Enemies => _enemies;
    public ReadOnlySpan<CargoState> Cargo => _cargo;

    public AudioCue ConsumeAudioCues()
    {
        AudioCue cues = _pendingAudio;
        _pendingAudio = AudioCue.None;
        return cues;
    }

    /// <summary>
    /// Adds real time to the fixed-step accumulator. A button edge is latched
    /// until a simulation tick consumes it, even if the render frame was short.
    /// </summary>
    public void Update(float frameDt, bool buttonPressed, bool buttonHeld)
    {
        if (frameDt <= 0f || float.IsNaN(frameDt))
            return;

        _accumulator += Math.Clamp(frameDt, 0f, 0.25f);
        _pendingPressed |= buttonPressed;

        while (_accumulator >= SlotTables.FixedDt)
        {
            Step(_pendingPressed, buttonHeld);
            _pendingPressed = false;
            _accumulator -= SlotTables.FixedDt;
        }
    }

    private void Step(bool pressed, bool held)
    {
        _hostTick++;
        Replay.Record(_hostTick, pressed, held);

        if (Phase != RunPhase.InFlight)
            return;

        if (Ship.HitStopFrames > 0)
        {
            Ship.HitStopFrames--;
            return;
        }

        _stepCount++;
        int nextSlot = Math.Min((_stepCount - 1) / SlotTables.SlotDurationTicks, SlotPlan.Length - 1);
        if (nextSlot != _slotIndex)
        {
            _slotIndex = nextSlot;
            _pendingAudio |= AudioCue.Beat;
        }

        Ship.Heat = MathF.Max(0f, Ship.Heat - 8f * SlotTables.FixedDt);
        Ship.ShieldTimer = MathF.Max(0f, Ship.ShieldTimer - SlotTables.FixedDt);
        Ship.ParryTimer = MathF.Max(0f, Ship.ParryTimer - SlotTables.FixedDt);
        Ship.PulseCooldown = MathF.Max(0f, Ship.PulseCooldown - SlotTables.FixedDt);
        _actionCooldown = MathF.Max(0f, _actionCooldown - SlotTables.FixedDt);
        if (Ship.OverloadLockTicks > 0)
            Ship.OverloadLockTicks--;

        Ship.AngularVelocity *= 0.992f;
        if (MathF.Abs(Ship.AngularVelocity) < SlotTables.MinAngularSpeed)
        {
            Ship.StallTime += SlotTables.FixedDt;
            if (Ship.StallTime > SlotTables.StallGraceSeconds)
            {
                if (Ship.StallTime - SlotTables.FixedDt <= SlotTables.StallGraceSeconds)
                {
                    _stallEntries++;
                    _pendingAudio |= AudioCue.GravityDrag;
                }

                Ship.Radius = MathF.Max(68f, Ship.Radius - 74f * SlotTables.FixedDt);
                float dragDamage = (9f + MathF.Max(0f, 170f - Ship.Radius) * 0.045f) * SlotTables.FixedDt;
                Ship.Hull = MathF.Max(0f, Ship.Hull - dragDamage);
                Ship.LootMultiplier = MathF.Max(1f, Ship.LootMultiplier - 0.45f * SlotTables.FixedDt);
            }
        }
        else
        {
            Ship.StallTime = 0f;
        }

        Ship.Angle = WrapAngle(Ship.Angle + Ship.AngularVelocity * SlotTables.FixedDt);
        RefreshShipPosition();

        if (pressed)
            ApplySlotAction(Plan.At(_slotIndex), held);

        ApplyOverload(held);
        UpdateCargo();
        UpdateEnemies();
        UpdateProjectiles();
        UpdateGate();
        TryDeliverCargo();

        if (Ship.Hull <= 0f)
        {
            Phase = RunPhase.Destroyed;
            ResultMessage = "HULL LOST — the gravity well consumed the ship.";
            return;
        }

        if (_stepCount >= SlotTables.SectorDurationTicks)
        {
            if (Ship.DeliveredCargo >= SlotTables.MinimumExtractedCargo)
            {
                Phase = RunPhase.Extracted;
                ResultMessage = "EXTRACTION CONFIRMED — cargo manifest secured.";
                _pendingAudio |= AudioCue.Extract;
            }
            else
            {
                Phase = RunPhase.Destroyed;
                ResultMessage = "EXTRACTION MISSED — insufficient cargo reached the gate.";
            }
        }
    }

    private void ApplySlotAction(SlotKind kind, bool held)
    {
        float synergy = SlotTables.SynergyMultiplier(_lastAction, kind);
        if (synergy > 1f)
        {
            Ship.LootMultiplier = Math.Clamp(Ship.LootMultiplier * synergy, 1f, 3.5f);
            Ship.Combo++;
        }

        _lastAction = kind;
        if (_actionCooldown > 0f || Ship.OverloadLockTicks > 0)
            return;

        switch (kind)
        {
            case SlotKind.A:
                FirePulse(synergy);
                break;

            case SlotKind.K:
                float sign = Ship.AngularVelocity >= 0f ? 1f : -1f;
                Ship.AngularVelocity = sign * Math.Clamp(MathF.Abs(Ship.AngularVelocity) + (held ? 2.1f : 1.35f) * synergy, 1.8f, 5.4f);
                Ship.Radius = Math.Clamp(Ship.Radius + (held ? 34f : 18f), 90f, 350f);
                TetherNearestCargo();
                _pendingAudio |= AudioCue.Tether;
                break;

            case SlotKind.G:
                Ship.Heat = MathF.Max(0f, Ship.Heat - 18f);
                Ship.ShieldTimer = held ? 0.74f : 0.42f;
                Ship.ParryTimer = 0.18f;
                bool parried = ReflectNearbyProjectiles(held ? 148f : 116f, 1.35f * synergy);
                _pendingAudio |= AudioCue.Shield;
                if (parried)
                {
                    Ship.HitStopFrames = Math.Max(Ship.HitStopFrames, 3);
                    _pendingAudio |= AudioCue.Parry;
                }
                break;
        }

        _actionCooldown = SlotTables.ActionCooldown(kind);
    }

    private void ApplyOverload(bool held)
    {
        if (!held)
        {
            Ship.HoldTime = 0f;
            return;
        }

        SlotKind active = Plan.At(_slotIndex);
        if (active == SlotKind.A)
            return;

        Ship.HoldTime += SlotTables.FixedDt;
        Ship.Heat = MathF.Min(100f, Ship.Heat + 29f * SlotTables.FixedDt);

        if (Ship.Heat >= 92f && Ship.OverloadLockTicks == 0)
        {
            Ship.OverloadLockTicks = 120;
            Ship.ShieldTimer = 0f;
            Ship.Hull = MathF.Max(0f, Ship.Hull - 4f);
            _pendingAudio |= AudioCue.Overload;
        }

        if (Ship.OverloadLockTicks > 0)
            return;

        if (active == SlotKind.K)
        {
            float sign = Ship.AngularVelocity >= 0f ? 1f : -1f;
            Ship.AngularVelocity = sign * Math.Clamp(MathF.Abs(Ship.AngularVelocity) + 0.72f * SlotTables.FixedDt, 1.8f, 5.4f);
            Ship.Radius = Math.Clamp(Ship.Radius + 7f * SlotTables.FixedDt, 90f, 350f);
        }
        else
        {
            Ship.ShieldTimer = MathF.Min(0.85f, Ship.ShieldTimer + 0.55f * SlotTables.FixedDt);
        }
    }

    private void FirePulse(float multiplier)
    {
        if (Ship.PulseCooldown > 0f)
            return;

        int target = -1;
        float nearest = float.MaxValue;
        for (int i = 0; i < _enemies.Length; i++)
        {
            ref EnemyState enemy = ref _enemies[i];
            if (!enemy.Active)
                continue;

            float distance = Vector2.DistanceSquared(enemy.Position, Ship.Position);
            if (distance < nearest)
            {
                nearest = distance;
                target = i;
            }
        }

        Vector2 direction = target >= 0
            ? SafeNormalize(_enemies[target].Position - Ship.Position)
            : UnitFromAngle(Ship.Angle + MathF.PI);

        SpawnProjectile(
            Ship.Position + direction * 18f,
            direction * 520f,
            22f * multiplier,
            hostile: false);

        Ship.PulseCooldown = 0.20f;
        Ship.Score += (int)(40f * multiplier);
        _pendingAudio |= AudioCue.Pulse;
    }

    private void TetherNearestCargo()
    {
        if (Ship.CarriedCargo >= 3)
            return;

        int target = -1;
        float nearest = 190f * 190f;
        for (int i = 0; i < _cargo.Length; i++)
        {
            ref CargoState item = ref _cargo[i];
            if (!item.Active || item.Tethered)
                continue;

            float distance = Vector2.DistanceSquared(item.Position, Ship.Position);
            if (distance < nearest)
            {
                nearest = distance;
                target = i;
            }
        }

        if (target >= 0)
            _cargo[target].Tethered = true;
    }

    private void UpdateCargo()
    {
        if (_stepCount % 82 == 19 && _spawnedCargo < 7)
            SpawnCargo();

        for (int i = 0; i < _cargo.Length; i++)
        {
            ref CargoState item = ref _cargo[i];
            if (!item.Active)
                continue;

            item.Lifetime -= SlotTables.FixedDt;
            if (item.Tethered)
            {
                Vector2 delta = Ship.Position - item.Position;
                float distance = delta.Length();
                if (distance < 34f)
                {
                    item.Active = false;
                    Ship.CarriedCargo = Math.Min(3, Ship.CarriedCargo + 1);
                    Ship.Score += 100;
                    _pendingAudio |= AudioCue.Tether;
                    continue;
                }

                Vector2 direction = distance > 0.001f ? delta / distance : Vector2.Zero;
                item.Position += direction * MathF.Min(520f * SlotTables.FixedDt, distance);
            }
            else if (item.Lifetime <= 0f)
            {
                item.Active = false;
            }
        }
    }

    private void SpawnCargo()
    {
        for (int i = 0; i < _cargo.Length; i++)
        {
            if (_cargo[i].Active)
                continue;

            float angle = _rng.NextFloat() * MathF.Tau;
            float radius = 150f + _rng.NextFloat() * 190f;
            _cargo[i] = new CargoState
            {
                Active = true,
                Position = UnitFromAngle(angle) * radius,
                Lifetime = 13f
            };
            _spawnedCargo++;
            return;
        }
    }

    private void UpdateEnemies()
    {
        if (_stepCount % 34 == 7)
            SpawnEnemy();

        for (int i = 0; i < _enemies.Length; i++)
        {
            ref EnemyState enemy = ref _enemies[i];
            if (!enemy.Active)
                continue;

            enemy.Angle = WrapAngle(enemy.Angle + enemy.AngularVelocity * SlotTables.FixedDt);
            enemy.Radius = MathF.Max(118f, enemy.Radius - 7f * SlotTables.FixedDt);
            enemy.Position = UnitFromAngle(enemy.Angle) * enemy.Radius;
            enemy.FireCooldown -= SlotTables.FixedDt;

            if (enemy.FireCooldown <= 0f)
            {
                Vector2 aim = SafeNormalize(Ship.Position - enemy.Position);
                float speed = 175f + _rng.NextFloat() * 85f;
                SpawnProjectile(enemy.Position, aim * speed, 10f + _rng.NextFloat() * 4f, hostile: true);
                enemy.FireCooldown = 0.72f + _rng.NextFloat() * 0.48f;
            }

            if (Vector2.DistanceSquared(enemy.Position, Ship.Position) < 24f * 24f)
            {
                enemy.Active = false;
                Ship.Hull = MathF.Max(0f, Ship.Hull - 12f);
                Ship.Combo = 0;
                Ship.LootMultiplier = 1f;
                Ship.HitStopFrames = 5;
                _pendingAudio |= AudioCue.Hit;
            }
        }
    }

    private void SpawnEnemy()
    {
        for (int i = 0; i < _enemies.Length; i++)
        {
            if (_enemies[i].Active)
                continue;

            float angle = _rng.NextFloat() * MathF.Tau;
            _enemies[i] = new EnemyState
            {
                Active = true,
                Angle = angle,
                Radius = 390f + _rng.NextFloat() * 65f,
                AngularVelocity = (_rng.NextFloat() - 0.5f) * 1.2f,
                FireCooldown = 0.35f + _rng.NextFloat() * 0.9f,
                Hull = 30f
            };
            return;
        }
    }

    private void UpdateProjectiles()
    {
        for (int i = 0; i < _projectiles.Length; i++)
        {
            ref Projectile projectile = ref _projectiles[i];
            if (!projectile.Active)
                continue;

            projectile.Lifetime -= SlotTables.FixedDt;
            projectile.Position += projectile.Velocity * SlotTables.FixedDt;

            if (projectile.Lifetime <= 0f || projectile.Position.LengthSquared() > WorldCullRadius * WorldCullRadius)
            {
                projectile.Active = false;
                continue;
            }

            if (projectile.Hostile)
            {
                float distanceSquared = Vector2.DistanceSquared(projectile.Position, Ship.Position);
                if (Ship.ParryTimer > 0f && distanceSquared < 126f * 126f)
                {
                    ReflectProjectile(ref projectile, 1.55f);
                    Ship.HitStopFrames = Math.Max(Ship.HitStopFrames, 2);
                    continue;
                }

                if (Ship.ShieldTimer > 0f && distanceSquared < 76f * 76f)
                {
                    ReflectProjectile(ref projectile, 1.45f);
                    continue;
                }

                if (distanceSquared < 23f * 23f)
                {
                    projectile.Active = false;
                    Ship.Hull = MathF.Max(0f, Ship.Hull - projectile.Damage);
                    Ship.Combo = 0;
                    Ship.LootMultiplier = 1f;
                    Ship.HitStopFrames = 5;
                    _pendingAudio |= AudioCue.Hit;
                }
            }
            else
            {
                for (int e = 0; e < _enemies.Length; e++)
                {
                    ref EnemyState enemy = ref _enemies[e];
                    if (!enemy.Active || Vector2.DistanceSquared(projectile.Position, enemy.Position) > 23f * 23f)
                        continue;

                    enemy.Hull -= projectile.Damage;
                    projectile.Active = false;
                    if (enemy.Hull <= 0f)
                    {
                        enemy.Active = false;
                        Ship.Combo++;
                        Ship.Score += (int)(300f * Ship.LootMultiplier);
                    }
                    break;
                }
            }
        }
    }

    private bool ReflectNearbyProjectiles(float radius, float bonus)
    {
        bool reflected = false;
        float radiusSquared = radius * radius;

        for (int i = 0; i < _projectiles.Length; i++)
        {
            ref Projectile projectile = ref _projectiles[i];
            if (!projectile.Active || !projectile.Hostile)
                continue;
            if (Vector2.DistanceSquared(projectile.Position, Ship.Position) > radiusSquared)
                continue;

            ReflectProjectile(ref projectile, bonus);
            reflected = true;
        }

        return reflected;
    }

    private void ReflectProjectile(ref Projectile projectile, float bonus)
    {
        Vector2 away = SafeNormalize(projectile.Position - Ship.Position);
        projectile.Hostile = false;
        projectile.Reflected = true;
        projectile.Velocity = away * MathF.Max(270f, projectile.Velocity.Length() * 1.45f);
        projectile.Damage *= bonus;
        Ship.Score += (int)(250f * bonus);
        Ship.Combo++;
        Ship.LootMultiplier = Math.Clamp(Ship.LootMultiplier * 1.05f, 1f, 3.5f);
        _pendingAudio |= AudioCue.Parry;
    }

    private void SpawnProjectile(Vector2 position, Vector2 velocity, float damage, bool hostile)
    {
        for (int i = 0; i < _projectiles.Length; i++)
        {
            if (_projectiles[i].Active)
                continue;

            _projectiles[i] = new Projectile
            {
                Active = true,
                Hostile = hostile,
                Position = position,
                Velocity = velocity,
                Damage = damage,
                Lifetime = 4.2f
            };
            return;
        }
    }

    private void UpdateGate()
    {
        int phase = (_stepCount + _gatePhase) % 150;
        Gate = new ExtractionGate
        {
            Angle = WrapAngle(_gateBaseAngle + MathF.Sin(_stepCount * 0.011f) * 0.22f),
            Radius = 300f,
            Open = phase < 58,
            WindowProgress = phase / 150f
        };
    }

    private void TryDeliverCargo()
    {
        if (!Gate.Open || Ship.CarriedCargo <= 0 || Ship.Radius < Gate.Radius - 18f)
            return;
        if (_stepCount - _lastDeliveryTick < 42)
            return;

        float angleDelta = MathF.Abs(SignedAngleDelta(Ship.Angle, Gate.Angle));
        if (angleDelta > 0.16f)
            return;

        Ship.CarriedCargo--;
        Ship.DeliveredCargo++;
        Ship.Score += (int)(1000f * Ship.LootMultiplier);
        Ship.LootMultiplier = Math.Clamp(Ship.LootMultiplier + 0.12f, 1f, 3.5f);
        _lastDeliveryTick = _stepCount;
        Ship.HitStopFrames = Math.Max(Ship.HitStopFrames, 2);
        _pendingAudio |= AudioCue.Extract;
    }

    private void RefreshShipPosition()
    {
        Vector2 radial = UnitFromAngle(Ship.Angle);
        Ship.Position = radial * Ship.Radius;
        Ship.Velocity = new Vector2(-radial.Y, radial.X) * (Ship.AngularVelocity * Ship.Radius);
    }

    private void EndForHullLoss()
    {
        if (Ship.Hull > 0f)
            return;

        Phase = RunPhase.Destroyed;
        ResultMessage = "HULL LOST — the gravity well consumed the ship.";
    }

    public ulong DeterministicHash()
    {
        const ulong offset = 14695981039346656037UL;
        const ulong prime = 1099511628211UL;
        ulong hash = offset;

        Mix(Seed);
        Mix(_rng.State);
        Mix((uint)_hostTick);
        Mix((uint)_stepCount);
        Mix((uint)_slotIndex);
        Mix((uint)Phase);
        MixFloat(Ship.Angle);
        MixFloat(Ship.AngularVelocity);
        MixFloat(Ship.Radius);
        MixFloat(Ship.StallTime);
        MixFloat(Ship.Heat);
        MixFloat(Ship.Hull);
        MixFloat(Ship.LootMultiplier);
        MixFloat(Ship.ShieldTimer);
        MixFloat(Ship.ParryTimer);
        MixFloat(Ship.PulseCooldown);
        MixFloat(Ship.HoldTime);
        MixFloat(Ship.Velocity.X);
        MixFloat(Ship.Velocity.Y);
        Mix((uint)Ship.OverloadLockTicks);
        Mix((uint)Ship.CarriedCargo);
        Mix((uint)Ship.DeliveredCargo);
        Mix((uint)_stallEntries);
        Mix((uint)_spawnedCargo);
        Mix((uint)_gatePhase);
        Mix((uint)_lastDeliveryTick);
        Mix((uint)_lastAction);
        MixFloat(_actionCooldown);
        MixFloat(_gateBaseAngle);
        MixFloat(Ship.Position.X);
        MixFloat(Ship.Position.Y);
        Mix((uint)Ship.Score);
        Mix((uint)Ship.Combo);
        Mix((uint)Ship.CarriedCargo);
        Mix((uint)Ship.DeliveredCargo);
        Mix((uint)Ship.HitStopFrames);
        Mix(Gate.Open ? 1UL : 0UL);
        MixFloat(Gate.Angle);
        MixFloat(Gate.Radius);
        MixFloat(Gate.WindowProgress);
        Mix((ushort)_pendingAudio);

        for (int i = 0; i < _projectiles.Length; i++)
        {
            ref Projectile p = ref _projectiles[i];
            Mix(p.Active ? 1UL : 0UL);
            if (!p.Active)
                continue;
            Mix(p.Hostile ? 1UL : 0UL);
            MixFloat(p.Position.X);
            MixFloat(p.Position.Y);
            MixFloat(p.Velocity.X);
            MixFloat(p.Velocity.Y);
            MixFloat(p.Damage);
            MixFloat(p.Lifetime);
            Mix(p.Reflected ? 1UL : 0UL);
        }

        for (int i = 0; i < _enemies.Length; i++)
        {
            ref EnemyState e = ref _enemies[i];
            Mix(e.Active ? 1UL : 0UL);
            if (!e.Active)
                continue;
            MixFloat(e.Angle);
            MixFloat(e.Radius);
            MixFloat(e.Hull);
            MixFloat(e.FireCooldown);
            MixFloat(e.Position.X);
            MixFloat(e.Position.Y);
            MixFloat(e.AngularVelocity);
        }

        for (int i = 0; i < _cargo.Length; i++)
        {
            ref CargoState c = ref _cargo[i];
            Mix(c.Active ? 1UL : 0UL);
            if (!c.Active)
                continue;
            Mix(c.Tethered ? 1UL : 0UL);
            MixFloat(c.Position.X);
            MixFloat(c.Position.Y);
            MixFloat(c.Lifetime);
        }

        return hash;

        void Mix(ulong value)
        {
            for (int b = 0; b < 8; b++)
            {
                hash ^= (byte)(value & 0xFF);
                hash *= prime;
                value >>= 8;
            }
        }

        void MixFloat(float value) => Mix((uint)BitConverter.SingleToInt32Bits(value));
    }

    private static float WrapAngle(float angle)
    {
        angle %= MathF.Tau;
        return angle < 0f ? angle + MathF.Tau : angle;
    }

    private static float SignedAngleDelta(float from, float to)
    {
        float delta = (to - from + MathF.PI) % MathF.Tau;
        if (delta < 0f)
            delta += MathF.Tau;
        return delta - MathF.PI;
    }

    private static Vector2 UnitFromAngle(float angle) =>
        new(MathF.Cos(angle), MathF.Sin(angle));

    private static Vector2 SafeNormalize(Vector2 value)
    {
        float lengthSquared = value.LengthSquared();
        return lengthSquared > 0.0001f ? value / MathF.Sqrt(lengthSquared) : Vector2.UnitX;
    }
}
