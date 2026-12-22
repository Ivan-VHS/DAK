using System.Numerics;
using OrbitalBreach.Core;
using Raylib_cs;

namespace OrbitalBreach.Render;

public sealed class ArenaRenderer
{
    private static readonly Color Background = new(5, 8, 18, 255);
    private static readonly Color Panel = new(14, 21, 37, 245);
    private static readonly Color Muted = new(122, 145, 174, 255);
    private static readonly Color White = new(231, 240, 248, 255);
    private static readonly Color Amber = new(255, 178, 72, 255);
    private static readonly Color Lime = new(177, 236, 102, 255);
    private static readonly Color Cyan = new(75, 220, 240, 255);
    private static readonly Color Red = new(255, 75, 93, 255);
    private static readonly string[] DraftLabels = ["A  PULSE LANCE", "K  TETHER / BOOST", "G  PHASE SHIELD"];
    private static readonly Color[] DraftColors = [Amber, Lime, Cyan];

    private readonly Vector2[] _stars = new Vector2[112];
    private readonly CameraRig _camera = new();
    private float _visualTime;

    public ArenaRenderer(ulong visualSeed)
    {
        var rng = new SeedRng(visualSeed ^ 0xD1B54A32D192ED03UL);
        for (int i = 0; i < _stars.Length; i++)
            _stars[i] = new Vector2(rng.NextFloat(), rng.NextFloat());
    }

    public void DrawDraft(SlotPlan plan, ulong seed)
    {
        int width = Raylib.GetScreenWidth();
        int height = Raylib.GetScreenHeight();
        DrawBackground(width, height);
        Raylib.DrawText("ORBITAL BREACH", 46, 24, 38, White);
        Raylib.DrawText("SECTOR LOADOUT // 8 ORBIT CELLS // CHOOSE ONE ACTION PER CELL", 48, 71, 16, Muted);
        Raylib.DrawText($"SEED  {seed:X16}", width - 270, 36, 16, Cyan);

        for (int cell = 0; cell < SlotPlan.Length; cell++)
        {
            Rectangle card = GetDraftCellRect(width, height, cell);
            Raylib.DrawRectangle((int)card.X, (int)card.Y, (int)card.Width, (int)card.Height, Panel);
            Raylib.DrawRectangleLines((int)card.X, (int)card.Y, (int)card.Width, (int)card.Height,
                new Color(45, 63, 88, 255));
            Raylib.DrawText($"ORBIT CELL  {cell + 1:00}", (int)card.X + 15, (int)card.Y + 12, 18, White);

            for (int choice = 0; choice < DraftLabels.Length; choice++)
            {
                Rectangle option = GetDraftOptionRect(card, choice);
                bool selected = (int)plan.At(cell) == choice;
                Color color = DraftColors[choice];
                Raylib.DrawRectangle((int)option.X, (int)option.Y, (int)option.Width, (int)option.Height,
                    selected ? new Color(color.R, color.G, color.B, 62) : new Color(22, 31, 49, 255));
                Raylib.DrawRectangleLines((int)option.X, (int)option.Y, (int)option.Width, (int)option.Height,
                    selected ? color : new Color(45, 63, 88, 255));
                int labelY = (int)(option.Y + (option.Height - 14f) * 0.5f);
                Raylib.DrawText(DraftLabels[choice], (int)option.X + 8, labelY, 14, selected ? color : Muted);
                if (selected)
                    Raylib.DrawText("OK", (int)(option.X + option.Width - 34f), (int)(option.Y + (option.Height - 10f) * 0.5f),
                        10, White);
            }
        }

        int launchY = Math.Max(650, height - 85);
        Raylib.DrawRectangle(width / 2 - 145, launchY, 290, 48, new Color(31, 91, 108, 255));
        Raylib.DrawRectangleLines(width / 2 - 145, launchY, 290, 48, Cyan);
        Raylib.DrawText("LAUNCH SECTOR", width / 2 - 94, launchY + 14, 18, White);
        Raylib.DrawText("Flight control: one button only  //  SPACE or LEFT MOUSE", width / 2 - 255, launchY + 56, 14, Muted);
    }

    public bool HandleDraftClick(SlotPlan plan, Vector2 mouse, out SlotPlan updated, out bool launch)
    {
        updated = plan;
        launch = false;

        int width = Raylib.GetScreenWidth();
        int height = Raylib.GetScreenHeight();
        int launchY = Math.Max(650, height - 85);
        var launchRect = new Rectangle(width / 2f - 145f, launchY, 290f, 48f);
        if (Raylib.CheckCollisionPointRec(mouse, launchRect))
        {
            launch = true;
            return true;
        }

        for (int cell = 0; cell < SlotPlan.Length; cell++)
        {
            Rectangle card = GetDraftCellRect(width, height, cell);
            for (int choice = 0; choice < DraftLabels.Length; choice++)
            {
                Rectangle option = GetDraftOptionRect(card, choice);
                if (!Raylib.CheckCollisionPointRec(mouse, option))
                    continue;

                updated = plan.With(cell, (SlotKind)choice);
                return true;
            }
        }

        return false;
    }

    private static Rectangle GetDraftCellRect(int width, int height, int cell)
    {
        const float columnGap = 14f;
        const float maximumGridWidth = 1480f;
        const float minimumCardWidth = 180f;
        const float headerBottom = 128f;

        float sideMargin = Math.Clamp(width * 0.03f, 24f, 48f);
        float minimumGridWidth = minimumCardWidth * 4f + columnGap * 3f;
        float gridWidth = Math.Min(maximumGridWidth, Math.Max(minimumGridWidth, width - sideMargin * 2f));
        float cardWidth = (gridWidth - columnGap * 3f) / 4f;
        float cardHeight = Math.Clamp(height * 0.29f, 200f, 244f);
        float rowGap = Math.Clamp(height * 0.025f, 14f, 24f);

        int column = cell % 4;
        int row = cell / 4;
        float gridX = (width - gridWidth) * 0.5f;
        return new Rectangle(
            gridX + column * (cardWidth + columnGap),
            headerBottom + row * (cardHeight + rowGap),
            cardWidth,
            cardHeight);
    }

    private static Rectangle GetDraftOptionRect(Rectangle card, int choice)
    {
        float optionHeight = Math.Clamp((card.Height - 66f) / 3f, 40f, 48f);
        const float optionGap = 6f;
        return new Rectangle(
            card.X + 10f,
            card.Y + 48f + choice * (optionHeight + optionGap),
            card.Width - 20f,
            optionHeight);
    }

    public void DrawFlight(Simulation simulation, float frameDt, bool buttonHeld)
    {
        int width = Raylib.GetScreenWidth();
        int height = Raylib.GetScreenHeight();
        _visualTime += Math.Clamp(frameDt, 0f, 0.1f);
        _camera.Update(simulation.Ship, frameDt);

        DrawBackground(width, height);
        Vector2 center = new(width * 0.5f, height * 0.49f);

        Raylib.DrawCircleLines((int)center.X, (int)center.Y, 350f * _camera.Zoom, new Color(28, 43, 65, 255));
        Raylib.DrawCircleLines((int)center.X, (int)center.Y, 300f * _camera.Zoom, new Color(35, 52, 78, 255));
        Raylib.DrawCircleLines((int)center.X, (int)center.Y, 220f * _camera.Zoom, new Color(30, 47, 70, 255));
        DrawGravityCore(center, simulation.Ship.StallTime);
        DrawSlotRing(center, simulation.Plan, simulation.CurrentSlot, simulation.Ship.StallTime);

        Vector2 gate = _camera.ToScreen(Unit(simulation.Gate.Angle) * simulation.Gate.Radius, center, _visualTime, simulation.Ship.HitStopFrames);
        Color gateColor = simulation.Gate.Open ? Lime : Red;
        Raylib.DrawCircleV(gate, 10f, gateColor);
        Raylib.DrawCircleLines((int)gate.X, (int)gate.Y, 20f, gateColor);
        Raylib.DrawLineEx(gate - Unit(simulation.Gate.Angle) * 27f, gate + Unit(simulation.Gate.Angle) * 27f, 3f, gateColor);

        ReadOnlySpan<CargoState> cargo = simulation.Cargo;
        for (int i = 0; i < cargo.Length; i++)
        {
            if (!cargo[i].Active)
                continue;
            Vector2 p = _camera.ToScreen(cargo[i].Position, center, _visualTime, 0);
            Raylib.DrawCircleV(p, cargo[i].Tethered ? 8f : 6f, Amber);
            Raylib.DrawCircleLines((int)p.X, (int)p.Y, 12f, new Color(255, 190, 95, 150));
        }

        ReadOnlySpan<EnemyState> enemies = simulation.Enemies;
        for (int i = 0; i < enemies.Length; i++)
        {
            if (!enemies[i].Active)
                continue;
            Vector2 p = _camera.ToScreen(enemies[i].Position, center, _visualTime, 0);
            Vector2 forward = Unit(enemies[i].Angle + MathF.PI * 0.5f);
            Vector2 side = new(-forward.Y, forward.X);
            Raylib.DrawTriangle(p + forward * 13f, p - forward * 10f + side * 9f, p - forward * 10f - side * 9f, Red);
        }

        ReadOnlySpan<Projectile> projectiles = simulation.Projectiles;
        for (int i = 0; i < projectiles.Length; i++)
        {
            if (!projectiles[i].Active)
                continue;
            Vector2 p = _camera.ToScreen(projectiles[i].Position, center, _visualTime, simulation.Ship.HitStopFrames);
            Color color = projectiles[i].Hostile ? Red : Cyan;
            Raylib.DrawCircleV(p, projectiles[i].Hostile ? 4.5f : 3.5f, color);
            Vector2 tail = _camera.ToScreen(projectiles[i].Position - projectiles[i].Velocity * 0.035f, center, _visualTime, simulation.Ship.HitStopFrames);
            Raylib.DrawLineEx(tail, p, 2f, new Color(color.R, color.G, color.B, 150));
        }

        Vector2 ship = _camera.ToScreen(simulation.Ship.Position, center, _visualTime, simulation.Ship.HitStopFrames);
        DrawShip(ship, simulation.Ship.Angle + MathF.PI * 0.5f, buttonHeld, simulation.Ship.ShieldTimer > 0f);
        DrawHud(simulation, width, height, buttonHeld);
    }

    public void DrawResult(Simulation simulation)
    {
        int width = Raylib.GetScreenWidth();
        int height = Raylib.GetScreenHeight();
        DrawBackground(width, height);

        string title = simulation.Phase == RunPhase.Extracted ? "EXTRACTION COMPLETE" : "ORBITAL BREACH";
        Color accent = simulation.Phase == RunPhase.Extracted ? Lime : Red;
        int titleWidth = Raylib.MeasureText(title, 40);
        Raylib.DrawText(title, (width - titleWidth) / 2, height / 2 - 115, 40, accent);
        int messageWidth = Raylib.MeasureText(simulation.ResultMessage, 18);
        Raylib.DrawText(simulation.ResultMessage, (width - messageWidth) / 2, height / 2 - 48, 18, White);

        string score = $"SCORE  {simulation.Ship.Score:N0}     CARGO  {simulation.Ship.DeliveredCargo}     HULL  {simulation.Ship.Hull:0}";
        int scoreWidth = Raylib.MeasureText(score, 20);
        Raylib.DrawText(score, (width - scoreWidth) / 2, height / 2 + 4, 20, Cyan);

        string seed = $"SEED  {simulation.Seed:X16}    REPLAY FRAMES  {simulation.Replay.Count}";
        int seedWidth = Raylib.MeasureText(seed, 15);
        Raylib.DrawText(seed, (width - seedWidth) / 2, height / 2 + 47, 15, Muted);
        const string restart = "PRESS ENTER OR CLICK TO RETURN TO LOADOUT";
        int restartWidth = Raylib.MeasureText(restart, 16);
        Raylib.DrawText(restart, (width - restartWidth) / 2, height / 2 + 105, 16, White);
    }

    private void DrawHud(Simulation simulation, int width, int height, bool buttonHeld)
    {
        ShipState ship = simulation.Ship;
        Raylib.DrawRectangle(22, 18, width - 44, 92, new Color(8, 14, 27, 238));
        Raylib.DrawText("ORBITAL BREACH  /  EXTRACTION SECTOR", 40, 28, 17, White);
        Raylib.DrawText($"SEED {simulation.Seed:X16}", width - 270, 30, 14, Cyan);
        Raylib.DrawText($"HULL {ship.Hull:000}", 42, 63, 16, ship.Hull < 35f ? Red : White);
        Raylib.DrawRectangle(132, 66, 180, 12, new Color(41, 51, 68, 255));
        Raylib.DrawRectangle(132, 66, (int)(180f * Math.Clamp(ship.Hull / 100f, 0f, 1f)), 12, Lime);
        Raylib.DrawText($"HEAT {ship.Heat:00}", 340, 63, 16, ship.Heat > 70f ? Amber : White);
        Raylib.DrawRectangle(425, 66, 140, 12, new Color(41, 51, 68, 255));
        Raylib.DrawRectangle(425, 66, (int)(140f * Math.Clamp(ship.Heat / 100f, 0f, 1f)), 12, Amber);
        Raylib.DrawText($"CARGO {ship.CarriedCargo} / 3  →  DELIVERED {ship.DeliveredCargo}", 600, 63, 16, Cyan);
        Raylib.DrawText($"LOOT x{ship.LootMultiplier:0.00}", width - 170, 63, 16, Amber);

        int barWidth = Math.Min(width - 180, 760);
        int barX = (width - barWidth) / 2;
        int barY = height - 66;
        int cellWidth = barWidth / SlotPlan.Length;
        for (int i = 0; i < SlotPlan.Length; i++)
        {
            Color color = SlotColor(simulation.Plan.At(i));
            int x = barX + i * cellWidth;
            Raylib.DrawRectangle(x, barY, cellWidth - 3, 25,
                i == simulation.CurrentSlot ? new Color(color.R, color.G, color.B, 92) : new Color(19, 28, 44, 255));
            Raylib.DrawRectangleLines(x, barY, cellWidth - 3, 25, i == simulation.CurrentSlot ? color : new Color(53, 67, 87, 255));
            label = simulation.Plan.At(i) switch
            {
                SlotKind.A => $"{i + 1}  A",
                SlotKind.K => $"{i + 1}  K",
                _ => $"{i + 1}  G"
            };
            Raylib.DrawText(label, x + 8, barY + 6, 12, color);
        }

        float progressWidth = Math.Clamp(simulation.Progress, 0f, 1f) * (width - 60);
        Raylib.DrawRectangle(30, height - 28, width - 60, 5, new Color(39, 48, 64, 255));
        Raylib.DrawRectangle(30, height - 28, (int)progressWidth, 5, Cyan);

        string action = simulation.Plan.At(simulation.CurrentSlot) switch
        {
            SlotKind.A => "A / PULSE LANCE",
            SlotKind.K => "K / TETHER + BOOST",
            _ => "G / PHASE SHIELD"
        };
        Raylib.DrawText($"NEXT ACTION  {action}", 34, height - 103, 15, SlotColor(simulation.Plan.At(simulation.CurrentSlot)));
        Raylib.DrawText(buttonHeld ? "OVERLOAD // CORE HEATING" : "SPACE / LEFT CLICK  —  TAP OR HOLD TO OVERLOAD", 34, height - 129, 13, buttonHeld ? Amber : Muted);
        if (ship.StallTime > 0f)
            Raylib.DrawText("GRAVITY DRAG // ORBIT COLLAPSING", width - 330, height - 130, 15, Red);
    }

    private void DrawBackground(int width, int height)
    {
        Raylib.ClearBackground(Background);
        for (int i = 0; i < _stars.Length; i++)
        {
            int x = (int)(_stars[i].X * width);
            int y = (int)((_stars[i].Y * height + _visualTime * (2f + i % 5)) % height);
            byte alpha = (byte)(75 + i % 130);
            Raylib.DrawPixel(x, y, new Color(125, 162, 205, alpha));
        }
    }

    private static void DrawGravityCore(Vector2 center, float stallTime)
    {
        float danger = Math.Clamp(stallTime / 0.9f, 0f, 1f);
        Raylib.DrawCircleV(center, 48f, new Color(9, 13, 26, 255));
        Raylib.DrawCircleLines((int)center.X, (int)center.Y, 52f, new Color(74, 92, 128, 255));
        Raylib.DrawCircleLines((int)center.X, (int)center.Y, 59f, new Color(125, (byte)(40 + danger * 30), 58, (byte)(75 + danger * 140)));
        Raylib.DrawCircleV(center, 24f, new Color(1, 2, 7, 255));
    }

    private static void DrawSlotRing(Vector2 center, SlotPlan plan, int current, float stallTime)
    {
        float outer = 274f;
        for (int i = 0; i < SlotPlan.Length; i++)
        {
            float angle = i * MathF.Tau / SlotPlan.Length - MathF.PI * 0.5f;
            Vector2 start = center + Unit(angle) * (outer - 10f);
            Vector2 end = center + Unit(angle) * (outer + 10f);
            Color color = SlotColor(plan.At(i));
            if (i == current)
                color = new Color(color.R, color.G, color.B, 255);
            else
                color = new Color(color.R, color.G, color.B, 88);

            Raylib.DrawLineEx(start, end, i == current ? 7f : 3f, color);
        }

        if (stallTime > 0f)
            Raylib.DrawCircleLines((int)center.X, (int)center.Y, outer + 17f + stallTime * 8f, new Color(255, 54, 72, 150));
    }

    private static void DrawShip(Vector2 position, float heading, bool held, bool shielded)
    {
        Vector2 forward = Unit(heading);
        Vector2 side = new(-forward.Y, forward.X);
        Raylib.DrawTriangle(
            position + forward * 19f,
            position - forward * 13f + side * 11f,
            position - forward * 13f - side * 11f,
            White);
        Raylib.DrawCircleV(position, 4f, Cyan);
        if (shielded)
            Raylib.DrawCircleLines((int)position.X, (int)position.Y, held ? 31f : 26f, Cyan);
        if (held)
            Raylib.DrawCircleLines((int)position.X, (int)position.Y, 37f, Amber);
    }

    private static Color SlotColor(SlotKind kind) => kind switch
    {
        SlotKind.A => Amber,
        SlotKind.K => Lime,
        _ => Cyan
    };

    private static Vector2 Unit(float angle) => new(MathF.Cos(angle), MathF.Sin(angle));
}
