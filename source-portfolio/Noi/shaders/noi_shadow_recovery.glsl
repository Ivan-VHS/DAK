//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Shadow Detail — restrained shadow lift
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    float y = dot(c.rgb, vec3(0.2126,0.7152,0.0722));
    float lift = (1.0 - smoothstep(0.02,0.34,y)) * 0.018;
    return vec4(clamp(c.rgb + lift,0.0,1.0),c.a);
}
