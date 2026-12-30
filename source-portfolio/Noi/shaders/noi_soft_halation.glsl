//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Soft Halation — restrained highlight bloom approximation
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt * 2.0;
    vec4 c = HOOKED_tex(p);
    vec3 blur = (HOOKED_tex(p + vec2(px.x, 0.0)).rgb + HOOKED_tex(p - vec2(px.x, 0.0)).rgb
               + HOOKED_tex(p + vec2(0.0, px.y)).rgb + HOOKED_tex(p - vec2(0.0, px.y)).rgb) * 0.25;
    float hi = smoothstep(0.62, 0.98, dot(blur, vec3(0.2126, 0.7152, 0.0722)));
    return vec4(clamp(c.rgb + blur * hi * 0.025, 0.0, 1.0), c.a);
}
