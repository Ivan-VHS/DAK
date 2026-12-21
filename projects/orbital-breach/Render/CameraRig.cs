using System.Numerics;
using OrbitalBreach.Core;

namespace OrbitalBreach.Render;

public sealed class CameraRig
{
    private float _zoom = 1f;
    private Vector2 _offset;

    public float Zoom => _zoom;
    public Vector2 Offset => _offset;

    public void Update(in ShipState ship, float frameDt)
    {
        float targetZoom = 0.88f + (ship.Radius - 80f) / 1000f;
        targetZoom = Math.Clamp(targetZoom, 0.88f, 1.12f);
        float blend = 1f - MathF.Exp(-5f * Math.Clamp(frameDt, 0f, 0.1f));
        _zoom += (targetZoom - _zoom) * blend;

        Vector2 targetOffset = -ship.Position * 0.055f;
        _offset += (targetOffset - _offset) * blend;
    }

    public Vector2 ToScreen(Vector2 world, Vector2 center, float shakePhase, int hitStopFrames)
    {
        float shake = hitStopFrames > 0 ? 3.5f : 0f;
        Vector2 kick = new(MathF.Sin(shakePhase * 31f), MathF.Cos(shakePhase * 27f)) * shake;
        return center + (world + _offset) * _zoom + kick;
    }
}
