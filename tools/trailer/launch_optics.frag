#version 330

uniform float time;
uniform vec2 resolution;
uniform sampler2DArray returns;
out vec4 fragColor;

const vec3 cyan = vec3(0.17, 0.68, 1.00);
const vec3 lilac = vec3(0.63, 0.38, 1.00);
const vec3 ice = vec3(0.75, 0.91, 1.00);

mat3 rotateY(float a) {
    return mat3(cos(a), 0, -sin(a), 0, 1, 0, sin(a), 0, cos(a));
}
mat3 rotateZ(float a) {
    return mat3(cos(a), sin(a), 0, -sin(a), cos(a), 0, 0, 0, 1);
}
mat3 rotateX(float a) {
    return mat3(1, 0, 0, 0, cos(a), sin(a), 0, -sin(a), cos(a));
}
float roundedRect(vec2 p, vec2 halfSize, float radius) {
    vec2 q = abs(p) - halfSize + radius;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
}
float gaussian(float x, float width) {
    return exp(-x*x/(width*width));
}

// A virtual strip-light studio. Its reflections stay in world space as the
// plates turn, so the bright edges travel independently of the printed data.
vec3 studio(vec3 dir) {
    vec3 top = normalize(vec3(-0.65, 0.76, -0.4));
    vec3 side = normalize(vec3(0.91, -0.12, 0.4));
    float ceiling = pow(max(0.0, dot(dir, top)), 12.0);
    float bar = gaussian(dir.y + dir.x*0.37 - 0.37, 0.054);
    float rim = gaussian(dir.y - dir.x*0.6 + 0.34, 0.10);
    return vec3(0.035, 0.055, 0.09) + 2.5*ice*ceiling
        + 1.6*cyan*bar + lilac*rim + 0.8*lilac*pow(max(0.0,dot(dir,side)),17.0);
}

vec3 plate(vec3 base, vec3 eye, vec3 ray, float index, float elapsed) {
    float opening = smoothstep(0.0, 3.9, elapsed);
    float turn = smoothstep(4.7, 6.65, elapsed);
    float dist = index - 1.5;
    vec3 center = vec3(1.58 + dist*(0.24 + 0.56*opening),
                       0.02 + dist*(0.07 + 0.17*opening), dist*0.49);
    float yaw = -0.52 - 0.22*opening + 0.10*dist + 0.065*sin(elapsed*0.8);
    mat3 rotation = rotateZ(0.19 + 0.065*dist - turn*0.31) *
                    rotateY(yaw + turn*0.69) * rotateX(-0.20 + turn*1.58);
    vec3 ro = transpose(rotation)*(eye-center);
    vec3 rd = transpose(rotation)*ray;
    vec3 normal = rotation*vec3(0,0,1);
    float len = -ro.z/rd.z;
    if (len < 0.0) return base;
    vec2 local = (ro+rd*len).xy;
    vec2 size = vec2(1.36,0.91);
    float edge = roundedRect(local,size,0.095);
    float aa = max(fwidth(edge),0.0013);
    float coverage = 1.0-smoothstep(-aa,aa,edge);
    float halo = exp(-abs(edge)*18.0) * exp(-abs(edge)*1.8);
    vec3 accent = mix(cyan,lilac,index/4.0);
    base += accent*halo*(0.08+0.08*opening);
    if (coverage < 0.002) return base;

    vec2 uv = local/size*0.5+0.5;
    float inset = roundedRect(local, size-vec2(0.125), 0.024);
    float field = 1.0-smoothstep(-aa,aa,inset);
    vec2 dataUV = (local/(size-vec2(0.125))*0.5+0.5);
    float data = texture(returns,vec3(dataUV.x,1.0-dataUV.y,index)).r;
    float glass = 0.16+0.24*pow(1.0-abs(dot(-ray,normal)),1.5);
    vec3 reflected = studio(reflect(ray,normal));
    float sweep = gaussian(local.x + local.y*0.74 - (sin(elapsed*0.68+index*0.6)*1.68), 0.24);
    vec3 face = base*vec3(0.45,0.63,0.80) + reflected*glass + accent*0.04;
    face = mix(face, face*0.58 + (0.08+0.69*data)*mix(ice,accent,0.52)*
                (0.51+0.4*sweep), 0.91*field);
    face += ice*pow(sweep,3.0)*0.13;
    float rim = gaussian(edge+0.021,0.026) + 0.4*gaussian(edge+0.067,0.007);
    float inner = gaussian(inset,0.009);
    float shine = 0.34+1.44*pow(abs(sin(local.x*1.49+local.y*0.7+elapsed*0.37)),5.0);
    face += rim*mix(reflected,ice,0.62)*shine + inner*accent*0.47;
    return mix(base,face,coverage);
}

// A continuous caustic: many close optical paths, each with a different
// wavelength and focal point. It opens into a horizon on the final chord.
vec3 caustic(vec2 p, float t, bool finalShot) {
    float height = finalShot ? -0.80 : -0.95;
    float shift = finalShot ? 0.0 : 1.42;
    float intro = finalShot ? smoothstep(0.0, 2.7, t) : 0.5;
    vec3 glow = vec3(0);
    for (int i=0;i<26;i++) {
        float k = float(i)/25.0;
        float x = p.x - shift;
        float bend = 0.108*sin(2.1*x-t*0.48+k*2.3) + 0.069*sin(4.8*x+k*1.3);
        float centre = height + 0.29 - 0.105*x*x + bend
            + (k-0.5)*(0.052 + 0.33*pow(sin(x*0.82+t*0.15+k*0.4),2.0)) + intro*0.07;
        float d = p.y-centre;
        float focus = 0.32 + 0.64*pow(0.5+0.5*cos(x*2.7-k*2.6+t*0.25),4.0);
        vec3 spectral = mix(cyan,lilac,smoothstep(0.14,0.92,k));
        if (finalShot) spectral = mix(spectral,vec3(1.0,0.62,0.26),
            0.72*smoothstep(0.53,1.0,k)*smoothstep(0.0,2.2,t));
        glow += spectral*focus*(0.024*gaussian(d,0.060) + 0.30*gaussian(d,0.0035));
    }
    return glow;
}

void main() {
    vec2 p = (gl_FragCoord.xy*2.0-resolution)/resolution.y;
    bool finalShot = time>=36.0;
    float t = finalShot ? time-36.0 : time-22.0;
    vec3 col = vec3(0.001,0.002,0.005);
    col += cyan*0.031*exp(-length((p-vec2(0.85,0.1))*vec2(1.12,1.2))*1.5);
    col += lilac*0.021*exp(-length((p+vec2(0.5,0.6))*vec2(0.8,1.4))*1.5);
    col += caustic(p,t,finalShot)*(finalShot ? 0.98 : 0.33);
    if (!finalShot) {
        vec3 eye = vec3(0.15*sin(t*0.25), 0.04*cos(t*0.48),
                        5.30+0.18*cos(t*0.39)+1.0*smoothstep(1.0,3.3,t));
        vec3 ray = normalize(vec3(p.x,p.y,-2.12));
        for (int i=0;i<4;i++) col = plate(col,eye,ray,float(i),t);
        if (t>=6.0) {
            float breath = smoothstep(6.0,6.6,t);
            col = mix(col,vec3(0.004,0.007,0.016) + 0.08*caustic(p,t,false),breath*0.87);
        }
    } else {
        // An elongated anamorphic reflection accompanies the final decay.
        col += ice*gaussian(p.y+0.04,0.29)*gaussian(p.x,1.22)*0.024;
    }
    col = 1.0-exp(-col*1.23);
    col = pow(max(col,vec3(0)),vec3(1.0/2.03));
    float grain = fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453);
    fragColor = vec4(col+(grain-0.5)*0.008,1.0);
}
