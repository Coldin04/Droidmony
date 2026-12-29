#version 450
// Approximate a Gaussian in the current pass, without storage images or dispatches.
layout(set=HPS_SET,binding=0) uniform sampler2D src;
layout(location=0) out vec4 o;
layout(push_constant) uniform P { vec4 from; ivec2 size; ivec2 taps; vec2 sigma; vec2 look; vec4 mask; ivec2 at; int flip; } p;

void main(){
    vec2 c=gl_FragCoord.xy-vec2(p.at);
    if(p.flip!=0)c.y=float(p.size.y)-c.y;
    c*=p.from.zw/vec2(p.size);
    vec2 px=1./vec2(textureSize(src,0));
    vec4 s=vec4(0);
    // Pair opposite samples from equal-probability intervals of a normal
    // distribution. Permute y by (13*i+6) mod 32 to cover both axes.
    // Keep offsets constant so the compiler can issue independent fetches.
#define READ(d) textureLod(src,(p.from.xy+clamp(c+(d)*p.sigma,vec2(.5),p.from.zw-.5))*px,0)
#define PAIR(x,y) s+=READ(vec2(x,y))+READ(-vec2(x,y))
    PAIR(0.039176,0.533410);
    PAIR(0.117770,-1.229859);
    PAIR(0.197099,0.039176);
    PAIR(0.277690,1.417797);
    PAIR(0.360130,-0.445097);
    PAIR(0.445097,0.626099);
    PAIR(0.533410,-1.077516);
    PAIR(0.626099,0.117770);
    PAIR(0.724514,1.675940);
    PAIR(0.830511,-0.360130);
    PAIR(0.946782,0.724514);
    PAIR(1.077516,-0.946782);
    PAIR(1.229859,0.197099);
    PAIR(1.417797,2.153875);
    PAIR(1.675940,-0.277690);
    PAIR(2.153875,0.830511);
    s/=32.;
    float l=dot(s.rgb,vec3(.213,.715,.072));
    s.rgb=max((l+(s.rgb-l)*p.look.x)*p.look.y,vec3(0));
    o=vec4(mix(s.rgb,p.mask.rgb*s.a,p.mask.a),s.a);
}
