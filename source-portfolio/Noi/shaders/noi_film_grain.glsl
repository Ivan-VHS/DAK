//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Fine Film Grain — very fine static texture
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec2 q = floor(HOOKED_pos / HOOKED_pt);
    float n = fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453) - 0.5;
    return vec4(clamp(c.rgb + n * 0.012, 0.0, 1.0), c.a);
}
