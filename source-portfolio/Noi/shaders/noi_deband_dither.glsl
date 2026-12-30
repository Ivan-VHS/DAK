//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Gradient Dither — low amplitude banding decorrelation
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec2 q = floor(HOOKED_pos / HOOKED_pt);
    float n = fract(sin(dot(q, vec2(39.3468, 11.135))) * 24634.6345) - 0.5;
    return vec4(clamp(c.rgb + n / 1024.0, 0.0, 1.0), c.a);
}
