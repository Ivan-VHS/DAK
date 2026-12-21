namespace OrbitalBreach.Core;

public static class SlotTables
{
    public const float FixedDt = 1f / 60f;
    public const int SlotDurationTicks = 75;
    public const int SectorDurationTicks = SlotPlan.Length * SlotDurationTicks;
    public const float MinAngularSpeed = 1.15f;
    public const float StallGraceSeconds = 0.35f;
    public const int MinimumExtractedCargo = 2;

    public static float SynergyMultiplier(SlotKind previous, SlotKind current) =>
        (previous, current) switch
        {
            (SlotKind.K, SlotKind.A) => 1.35f,
            (SlotKind.A, SlotKind.G) => 1.25f,
            (SlotKind.G, SlotKind.K) => 1.30f,
            _ => 1.0f
        };

    public static float ActionCooldown(SlotKind kind) => kind switch
    {
        SlotKind.A => 0.20f,
        SlotKind.K => 0.42f,
        SlotKind.G => 0.55f,
        _ => 0.5f
    };
}
