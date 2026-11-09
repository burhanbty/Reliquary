"""Render the lunar atlas, its disintegration and the encoded glass stack on the GPU."""

import moderngl
import numpy as np
from PIL import Image


WIDTH, HEIGHT = 1920, 1080
SCENE_SIZE = (1536, 864)

FULLSCREEN = """
#version 330
out vec2 uv;
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    uv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0., 1.);
}
"""

SPACE = """
uniform vec2 resolution;
uniform vec2 center;
uniform float distanceToMoon;
uniform float shot;
uniform float clockTime;
uniform float breakup;
uniform float journey;
uniform float plates;
uniform float returnLight;
uniform sampler2D moonMap;
uniform sampler2D dataMap;

const float focal = 1.02;
const vec3 ice = vec3(.26, .75, 1.);
const vec3 pearl = vec3(.83, .91, 1.);
const vec3 lilac = vec3(.64, .46, .95);

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * .1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

mat2 rotation(float a) {
    float c = cos(a), s = sin(a);
    return mat2(c, s, -s, c);
}

float turning() { return -.11 + .014 * min(shot, 20.); }

vec3 fromMoon(vec3 p) {
    p.xz = rotation(turning()) * p.xz;
    return p;
}

vec3 toMoon(vec3 p) {
    p.xz = rotation(-turning()) * p.xz;
    return p;
}

float releaseKey(vec3 n) {
    return .50 + .28*n.x - .20*n.y
         + .055*sin(10.*n.x + 3.*n.y) + .025*cos(18.*n.y);
}

float dissolve(vec3 n) {
    return smoothstep(releaseKey(n)-.09, releaseKey(n)+.09, breakup*1.24-.12);
}

vec2 surfaceUV(vec3 local) {
    return vec2(.5) + .493*local.xy;
}

vec4 projectPoint(vec3 p) {
    float z = distanceToMoon - p.z;
    vec2 clip = (center*2.-1.)*z + p.xy*2.*focal*vec2(resolution.y/resolution.x,1.);
    return vec4(clip, 1.002*z-.12, z);
}

vec3 platePoint(vec2 coord, float index) {
    float layer = index - 2.5;
    // A slight bow and beveled corners give each glass sheet a tangible profile.
    vec3 p = vec3(coord * vec2(1.46, .80),
                  layer*.123 + .047*coord.x*coord.x);
    p.x += layer*.07;
    p.y += layer*.011;
    p.xz = rotation(-.61 + .09*sin(.30*shot)) * p.xz;
    p.yz = rotation(-.39 + .07*cos(.21*shot)) * p.yz;
    p.xy = rotation(.18 + .055*sin(.28*shot)) * p.xy;
    return p;
}
"""

WORLD = "#version 330\n" + SPACE + """
in vec2 uv;
out vec4 frag;

float stars(vec2 q, float scale) {
    vec2 g = q*scale;
    vec2 id = floor(g);
    float h = hash(id);
    vec2 delta = fract(g)-vec2(hash(id+31.),hash(id+91.));
    return step(.984,h)*exp(-dot(delta,delta)*155.)*(h-.97)*9.;
}

void main() {
    vec2 coord = (uv-center) * vec2(resolution.x/resolution.y,1.);
    vec2 k = coord / focal;
    vec3 direction = normalize(vec3(k,-1.));
    float lunarDistance = max(1.03,distanceToMoon);
    vec3 eye = vec3(0,0,lunarDistance);
    float b = dot(eye,direction);
    float disc = b*b - dot(eye,eye) + 1.;
    float limbDist = sqrt(max(0.,dot(eye,eye)-b*b));
    float bearing = atan(coord.y,coord.x);
    float leftSun = pow(max(0., dot(normalize(coord+1e-6),normalize(vec2(-.77,.66)))),2.);
    vec3 background = vec3(.010,.017,.035);
    vec2 at = (uv-vec2(.72,.50))*vec2(1.6,1.);
    background += vec3(.016,.038,.078)*exp(-dot(at,at)*3.);
    background += vec3(.028,.012,.040)*exp(-13.*dot(at-vec2(.37,-.24),at-vec2(.37,-.24)));
    vec2 starsAt=uv*vec2(resolution.x/resolution.y,1.) + vec2(clockTime*.00095,-clockTime*.00026);
    background += vec3(.60,.75,1.) * (stars(starsAt,32.)+stars(starsAt+.413,64.)*.42);
    float light = (1.-breakup*.88) * (.45+.55*leftSun);
    float outside = max(limbDist-1.,0.);
    if (disc <= 0.) {
        background += light*(ice*.19*exp(-outside*32.)+ice*.052*exp(-outside*6.));
        background += light*vec3(.58,.71,.83)*exp(-outside*174.)*.85;
    }
    vec3 color = background;
    if (disc > 0.) {
        vec3 n = normalize(eye + direction*(-b-sqrt(disc)));
        vec3 local = toMoon(n);
        vec2 m = surfaceUV(local);
        float albedo = texture(moonMap,m).r;
        float localAvg = textureLod(moonMap,m,2.1).r;
        float terrain = max(0., albedo + (albedo-localAvg)*.75 - .022);
        vec3 sunlight = normalize(vec3(-.73,.52,.22+.15*returnLight));
        float ndl = dot(n,sunlight);
        float key = pow(clamp(ndl*1.15+.20,0.,1.), .93);
        float rim = max(0., 1.-dot(n,-direction));
        vec3 stone = mix(vec3(.020,.036,.065), vec3(.77,.86,.94), pow(terrain,1.06));
        float sunrise=.70+.30*smoothstep(0.,6.5,shot);
        vec3 surface = stone*(.12 + key*(sunrise+.16*returnLight));
        surface += ice*pow(rim,4.)*(.09+.60*leftSun);
        surface += lilac*pow(rim,5.)*.17*(1.-leftSun);
        float gone = dissolve(local);
        float front = exp(-abs(releaseKey(local)-(breakup*1.24-.12))*52.);
        float crack = smoothstep(.66,.95,hash(floor(m*220.)));
        surface += (pearl+ice)*front*(.21+.43*crack);
        color = mix(surface,background,gone);
    }
    // Atmosphere only blooms around the sunward portion of the limb.
    float scatter = exp(-abs(limbDist-1.)*240.)*leftSun*(1.-breakup);
    color += vec3(.53,.73,.92)*scatter;
    vec2 source = normalize(vec2(-.77,.66))*focal/sqrt(lunarDistance*lunarDistance-1.);
    vec2 flare = coord-source;
    float gleam = exp(-abs(flare.x)*16.-abs(flare.y)*680.);
    color+=ice*gleam*.40*(1.-breakup)*(.56+.44*sin(shot*.42+.4));
    frag=vec4(color,1.);
}
"""

DIELECTRIC_VERTEX = "#version 330\n" + SPACE + """
in vec2 corner;
out vec2 sheetUV;
flat out int sheet;
void main() {
    sheet=gl_InstanceID;
    sheetUV=corner;
    gl_Position=projectPoint(platePoint(corner,float(sheet)));
}
"""

DIELECTRIC_FRAGMENT = "#version 330\n" + SPACE + """
in vec2 sheetUV;
flat in int sheet;
out vec4 frag;

void main() {
    vec2 p=sheetUV, q=p*.5+.5;
    float radius=.042;
    vec2 d=abs(p)-vec2(1.-radius);
    float sd=length(max(d,0.))+min(max(d.x,d.y),0.)-radius;
    if(sd>0.)discard;
    float rim=exp(sd*150.);
    float edge=exp(sd*590.);
    float index=float(sheet);
    vec2 crop=vec2(.1+index*.065,.14+index*.024);
    vec2 window=mix(vec2(.205,.200),vec2(.047,.092),smoothstep(18.,21.9,shot));
    vec2 coordinates=crop+q*window;
    vec2 native=coordinates*vec2(textureSize(dataMap,0));
    vec2 pixelWidth=fwidth(native);
    float micro=smoothstep(18.5,20.9,shot)*(1.-smoothstep(.28,.9,max(pixelWidth.x,pixelWidth.y)));
    float exact=texelFetch(dataMap,ivec2(native),0).r;
    float cells=mix(texture(dataMap,coordinates).r,exact,micro);
    float broad=textureLod(dataMap,coordinates,2.).r;
    float band=smoothstep(.84,.89,1.-max(abs(p.x)*.87,abs(p.y)*.94));
    float tickLines=smoothstep(.78,.99,cos(q.y*420.+index))*smoothstep(.90,.96,abs(p.x))*.20;
    float fresnel=.5+.5*sin(8.*q.x-3.*q.y+clockTime*.58-index*.40);
    float stripe=q.x+.24*q.y-fract(.062*shot+.105*index);
    float beam=exp(-pow(stripe*13.,2.));
    float filament=exp(-pow((stripe-.035)*130.,2.));
    float lip=exp(-abs(sd+.023)*220.);
    vec3 fiber=mix(ice,lilac,smoothstep(.40,1.,q.x+index*.04));
    vec3 c=vec3(.018,.026,.064)+fiber*(.044+.29*cells+.06*broad+.47*beam*cells+.04*band);
    c += fiber*rim*(.73+.55*fresnel)+pearl*edge*(.69+.43*fresnel)+fiber*tickLines;
    float etch=exp(-pow((q.x+.35*q.y-.03-index*.16)*100.,2.));
    float charge=.63*exp(-pow((shot-16.1)*.66,2.));
    c += fiber*lip*.45 + pearl*filament*(.034+.12*beam)*(1.-.45*q.y);
    c += charge*(fiber*.31+pearl*(.26*beam+.32*etch+.22*cells));
    c *= .56+.44*smoothstep(.01,.33,abs(stripe+.19));
    float dive=smoothstep(17.,21.0,shot);
    c+=dive*(ice*cells*.14+fiber*beam*.25+pearl*filament*.21);
    vec2 cellEdge=abs(fract(native+.5)-.5) / max(vec2(.008),pixelWidth);
    float engraved=exp(-min(cellEdge.x,cellEdge.y)*.79);
    vec2 blockEdge=abs(fract(native*.25+.5)-.5)*4./max(vec2(.008),pixelWidth);
    float rail=exp(-min(blockEdge.x,blockEdge.y)*.67);
    c=mix(c,c*(1.-.61*engraved)+fiber*(.12+.13*cells)*rail,micro);
    float a=plates*(.31+.12*cells+.17*beam+.36*rim);
    // The foremost sheet carries a clearer photographic region of the encoded image.
    if(sheet==5) a+=plates*(.25+.08*broad);
    if(sheet==5) a=mix(a,.94,micro);
    frag=vec4(c,clamp(a,0.,.98));
}
"""

CHIP_VERTEX = "#version 330\n" + SPACE + """
in vec2 corner;
in vec3 lunar;
in vec4 target;
in vec2 randoms;
out vec2 localUV;
out vec3 faceColor;
out float opacity;
void main(){
    float rnd=randoms.x, grain=randoms.y;
    float key=releaseKey(lunar);
    float freed=dissolve(lunar);
    float p=smoothstep(.29*key,.72+.28*key,journey);
    float span=sin(3.14159*p);
    vec3 source=fromMoon(lunar)*1.0015;
    vec3 destination=platePoint(target.xy,target.z);
    vec3 pos=mix(source,destination,p);
    float wave=clockTime*.68+target.z*.45 + lunar.y*4.;
    // Several coherent paths carry the fragments, keeping parallax and recognizable mass.
    float lane=floor(grain*9.)/8.;
    pos.x += span*(.34+.94*lane)*sin(p*4.7+lunar.y*1.2+lane*1.5);
    pos.y += span*(.77*cos(p*4.8+lane*2.2+lunar.x*1.8)+.17*sin(wave));
    pos.z += span*(.87*sin(p*3.6+lane*4.5)+.24*grain);
    vec4 projected=projectPoint(pos);
    float size=(.73+2.62*rnd*rnd+.8*grain)*(.63+.66*span);
    float bright=texture(moonMap,surfaceUV(lunar)).r;
    float payload=texture(dataMap,target.xy*.15+.42+target.z*.021).r;
    float glint=pow(max(0.,sin(wave+rnd*24.+p*8.)),8.);
    vec3 tint=mix(ice,lilac, .58*smoothstep(.46,.93,grain));
    faceColor=mix(tint*.46,pearl,.12+.6*bright+.22*glint) * (.53+.55*bright+.38*glint+.24*payload);
    float later=1.-smoothstep(.79,1.,p)*.86;
    float leftFalloff=smoothstep(.20,.85,projected.x/projected.w+.50);
    float surge=.65*exp(-pow((shot-15.2)*.71,2.));
    faceColor+=pearl*surge*(.3+.7*bright);
    opacity=freed*(.50+.46*bright)*later*(1.-plates*.54)*(.16+.84*leftFalloff);
    localUV=corner;
    vec2 oriented=rotation(rnd*2.+span*(4.*grain+clockTime*.36))*
                  (corner*vec2(1.+span*1.55,.70));
    projected.xy+=oriented*(size/max(.8,distanceToMoon-pos.z))*3.8/resolution*projected.w;
    gl_Position=projected;
}
"""

CHIP_FRAGMENT = """
#version 330
in vec2 localUV;
in vec3 faceColor;
in float opacity;
out vec4 frag;
void main() {
    float face = abs(localUV.x*.75+localUV.y*.25);
    float specular = .60 + .28*step(localUV.y,.08) + .19*step(.74,face);
    frag=vec4(faceColor*specular,opacity);
}
"""

STRAND_VERTEX = "#version 330\n" + SPACE + """
in float path;
in vec3 strand;
out vec3 tint;
out float intensity;
void main(){
    float lane=strand.x, seed=strand.y;
    float a=path*6.28318+seed*.29;
    float shift=.21*shot+lane;
    float movement=sin(clamp(journey,0.,1.)*3.14159);
    float outer=1.15+.31*lane+.07*sin(a*2.+shift);
    vec3 pos=vec3(outer*cos(a),outer*sin(a),.12*sin(a*2.));
    pos.yz=rotation(-.96+.15*lane+.21*sin(shift*.2))*pos.yz;
    pos.xz=rotation(.42+.25*lane)*pos.xz;
    pos.xy=rotation(.30+.17*lane+.07*sin(shift*.4))*pos.xy;
    pos+=(.5+.5*sin(a*2.+seed))*movement*vec3(.33*sin(shift),.45*lane,.60*sin(a+2.*lane));
    tint=mix(ice,lilac,lane*.8);
    float moving=pow(.5+.5*cos(a-1.75-shift),7.);
    float visible= smoothstep(-.1,.12,pos.z)+breakup*.75;
    float nearby=fract(seed*3.1);
    intensity = visible*(.027+.12*movement+.25*moving)*(.3+.7*nearby);
    intensity *= (1.-plates*.67)*(1.-smoothstep(.49,.83,nearby)*.49);
    gl_Position=projectPoint(pos);
}
"""

STRAND_FRAGMENT = """
#version 330
in vec3 tint;
in float intensity;
out vec4 frag;
void main(){frag=vec4(tint,intensity);}
"""

FLOW_VERTEX = "#version 330\n" + SPACE + """
in float path;
in vec3 strand;
out vec3 tint;
out float intensity;
void main(){
    float lane=strand.x, seed=strand.y;
    float winding=floor(seed*5.);
    float theta=6.28318*lane+(.07+.024*winding)*seed;
    float r=.76+.16*sin(theta*2.+winding*.24);
    vec2 xy=r*vec2(cos(theta),sin(theta));
    vec3 source=fromMoon(vec3(xy,sqrt(1.-r*r)));
    float progress=smoothstep(.08,.89,journey);
    float p=clamp(progress+(path-.57)*(.6+.1*seed),0.,1.);
    vec3 target=platePoint(vec2(xy.x*.92,xy.y*.92),winding);
    vec3 pos=mix(source,target,p);
    float span=sin(3.14159*p);
    pos.x+=span*(.34+.94*lane)*sin(p*4.7+xy.y*1.2+lane*1.5);
    pos.y+=span*(.77*cos(p*4.8+lane*2.2+xy.x*1.8)+.17*sin(clockTime*.68+winding*.45+xy.y*4.));
    pos.z+=span*(.87*sin(p*3.6+lane*4.5)+.24*seed);
    tint=mix(ice,lilac,.66*seed)+pearl*.24;
    float pulse=.5+.5*cos(path*9.0-clockTime*2.+seed*6.);
    intensity=pow(sin(path*3.14159),1.25)*span*(.15+.36*pulse);
    intensity*=smoothstep(.10,.36,journey)*(1.-smoothstep(.82,1.,journey));
    gl_Position=projectPoint(pos);
}
"""

FINISH = """
#version 330
uniform sampler2D scene;
uniform vec2 resolution;
in vec2 uv;
out vec4 frag;
void main() {
    vec3 base=textureLod(scene,uv,0.).rgb;
    vec3 medium=textureLod(scene,uv,3.8).rgb;
    vec3 broad=textureLod(scene,uv,6.2).rgb;
    vec3 glow=.12*max(medium-.17,0.)+.18*max(broad-.13,0.);
    float noise=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    vec3 color=base+glow+(noise-.5)*.005;
    frag=vec4(color,1.);
}
"""


def smooth(start, end, value):
    p = float(np.clip((value - start) / (end - start), 0, 1))
    return p * p * (3 - 2 * p)


def make_matter(atlas_rgb, frame_rgb):
    """Build a reusable OpenGL renderer. All shot times are in global film seconds."""
    ctx = moderngl.create_standalone_context(require=330)
    with ctx:
        quad = np.float32([[-1, -1], [1, -1], [-1, 1], [-1, 1], [1, -1], [1, 1]])
        quad_buffer = ctx.buffer(quad.tobytes())
        world = ctx.program(vertex_shader=FULLSCREEN, fragment_shader=WORLD)
        background = ctx.vertex_array(world, [])
        glass = ctx.program(vertex_shader=DIELECTRIC_VERTEX, fragment_shader=DIELECTRIC_FRAGMENT)
        sheets = ctx.vertex_array(glass, [(quad_buffer, "2f", "corner")])
        chip = ctx.program(vertex_shader=CHIP_VERTEX, fragment_shader=CHIP_FRAGMENT)
        rng = np.random.default_rng(8268)
        # Sample equal projected areas on the same visible hemisphere as the atlas illustration.
        number = 16800
        xy = rng.uniform(-1, 1, (number*2, 2))
        xy = xy[(xy*xy).sum(axis=1) < .995][:number]
        lunar = np.column_stack([xy, np.sqrt(1-(xy*xy).sum(axis=1))])
        target = np.column_stack([np.clip(xy[:,0]*1.06, -.99,.99),
                                  np.clip(xy[:,1]*1.15, -.99,.99),
                                  rng.integers(0,6,number), np.zeros(number)])
        particles = np.float32(np.column_stack([lunar,target,rng.uniform(0,1,(number,2))]))
        particle_buffer = ctx.buffer(particles.tobytes())
        fragments = ctx.vertex_array(chip,[(quad_buffer,"2f","corner"),
            (particle_buffer,"3f 4f 2f /i","lunar","target","randoms")])
        filament = ctx.program(vertex_shader=STRAND_VERTEX, fragment_shader=STRAND_FRAGMENT)
        path_buf = ctx.buffer(np.linspace(0,1,320,dtype="f4").tobytes())
        lane = np.linspace(0,1,19)
        strands = np.float32(np.column_stack([lane,rng.uniform(0,1,len(lane)),lane*0]))
        strand_buf = ctx.buffer(strands.tobytes())
        orbits = ctx.vertex_array(filament,[(path_buf,"f","path"), (strand_buf,"3f /i","strand")])
        flow = ctx.program(vertex_shader=FLOW_VERTEX, fragment_shader=STRAND_FRAGMENT)
        lane = np.repeat(np.linspace(0,1,14),5)+rng.uniform(-.015,.015,70)
        fibers = np.float32(np.column_stack([lane,rng.uniform(0,1,70),lane*0]))
        fiber_buf = ctx.buffer(fibers.tobytes())
        trails = ctx.vertex_array(flow,[(path_buf,"f","path"),(fiber_buf,"3f /i","strand")])
        final = ctx.program(vertex_shader=FULLSCREEN,fragment_shader=FINISH)
        graded = ctx.vertex_array(final,[])
        crop = atlas_rgb.crop((125,139,636,650)).convert("RGB").getchannel("R")
        moon = ctx.texture(crop.size,1,crop.transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes())
        data = ctx.texture(frame_rgb.size,1,frame_rgb.convert("L").transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes())
        for tex in (moon,data):
            tex.build_mipmaps()
            tex.filter = (moderngl.LINEAR_MIPMAP_LINEAR,moderngl.LINEAR)
            tex.repeat_x = tex.repeat_y = False
        working = ctx.texture(SCENE_SIZE,4)
        working.repeat_x = working.repeat_y = False
        working.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
        scene = ctx.framebuffer([working])
        output = ctx.simple_framebuffer((WIDTH,HEIGHT),components=3)
        for program in (world,glass,chip,filament,flow):
            if "moonMap" in program:
                program["moonMap"].value = 0
            if "dataMap" in program:
                program["dataMap"].value = 1
            if "resolution" in program:
                program["resolution"].value = SCENE_SIZE
        final["scene"].value = 2

    def render(t):
        reverse = t >= 30
        shot = 21.7 - 13.8*smooth(30,33.30,t) if reverse else t
        pullback = smooth(.1,9.8,shot)
        distance = 1.52 + 1.43*pullback
        center_x = .96 - .235*pullback
        center_y = .14 + .37*pullback
        # Approach obliquely, then cross the near edges of the glass sheets.
        glide = smooth(16.55,21.95,shot)
        distance -= 2.29*glide
        center_x -= .32*glide
        center_y += .07*glide
        if reverse:
            distance += .077*smooth(33,36,t)
            center_y += .017*smooth(33,36,t)
        uniforms = {
            "center": (center_x,center_y), "distanceToMoon": distance,
            "shot": shot, "clockTime": t, "breakup": smooth(9.7,14.15,shot),
            "journey": smooth(10.,18.6,shot), "plates": smooth(14.35,17.7,shot),
            "returnLight": smooth(30,33,t),
        }
        with ctx:
            scene.use()
            ctx.disable(moderngl.DEPTH_TEST | moderngl.BLEND)
            moon.use(0)
            data.use(1)
            for program in (world,glass,chip,filament,flow):
                for name,value in uniforms.items():
                    if name in program:
                        program[name].value = value
            background.render(moderngl.TRIANGLES,vertices=3)
            ctx.enable(moderngl.BLEND)
            ctx.blend_func = moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA
            if uniforms["plates"] > 0:
                sheets.render(instances=6)
            if uniforms["breakup"] > 0:
                fragments.render(instances=number)
            ctx.blend_func = moderngl.SRC_ALPHA,moderngl.ONE
            orbits.render(moderngl.LINE_STRIP,instances=len(strands))
            if .10 < uniforms["journey"] < 1.0:
                trails.render(moderngl.LINE_STRIP,instances=len(fibers))
            ctx.disable(moderngl.BLEND)
            working.build_mipmaps()
            working.use(2)
            output.use()
            graded.render(moderngl.TRIANGLES,vertices=3)
            pixels = output.read(components=3,alignment=1)
        return Image.frombytes("RGB",(WIDTH,HEIGHT),pixels,"raw","RGB",0,-1)

    return render
