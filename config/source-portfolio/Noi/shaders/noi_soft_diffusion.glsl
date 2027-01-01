//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Soft Diffusion — restrained highlight diffusion
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt * 1.4;
    vec4 c = HOOKED_tex(p);
    vec3 blur = (HOOKED_tex(p + vec2(px.x,0.0)).rgb + HOOKED_tex(p - vec2(px.x,0.0)).rgb
               + HOOKED_tex(p + vec2(0.0,px.y)).rgb + HOOKED_tex(p - vec2(0.0,px.y)).rgb) * 0.25;
    float y = dot(blur,vec3(0.2126,0.7152,0.0722));
    float m = smoothstep(0.60,0.98,y) * 0.018;
    return vec4(clamp(c.rgb + blur * m,0.0,1.0),c.a);
}
