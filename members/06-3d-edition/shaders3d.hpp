#pragma once
// Thành viên 06 (bản 3D): mã GLSL #version 330 dùng chung cho cảnh 3D.
// - LIT: ánh sáng tuyến tính + bóng đổ shadow map (PCF 5x5) + vật liệu theo đối tượng + ACES filmic.
// - DEPTH: pass chiều sâu cho shadow map (hỗ trợ alpha-cutout của lá cây).
// - SKY: vòm trời chuyển sắc, mây cụm hai lớp, mặt trời/trăng có quầng, sao + ngân hà.
// - WATER: mặt biển đổi màu theo độ sâu, caustics, bọt sóng quanh bờ cát và ghềnh đá.

namespace caro::view3d::shaders {

// Hàm dùng chung: ACES filmic (xấp xỉ Narkowicz) + gamma 2.2.
#define CARO_GLSL_COMMON                                                                                   \
    "vec3 acesFilm(vec3 x){ const float a=2.51; const float b=0.03; const float c=2.43; const float d=0.59;" \
    " const float e=0.14; return clamp((x*(a*x+b))/(x*(c*x+d)+e),0.0,1.0); }\n"                             \
    "vec3 toDisplay(vec3 lin, float exposure){ return pow(acesFilm(lin*exposure), vec3(1.0/2.2)); }\n"      \
    "float h13(vec3 p){ p=fract(p*0.3183099+vec3(0.1,0.2,0.3)); p*=17.0; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }\n" \
    "float h12(vec2 p){ vec3 q=fract(vec3(p.xyx)*0.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }\n" \
    "float vnoise(vec2 p){ vec2 i=floor(p); vec2 f=fract(p); f=f*f*(3.0-2.0*f);"                           \
    " return mix(mix(h12(i),h12(i+vec2(1,0)),f.x), mix(h12(i+vec2(0,1)),h12(i+vec2(1,1)),f.x), f.y); }\n"   \
    "float fbm(vec2 p){ float s=0.0; float a=0.5; for(int i=0;i<5;i++){ s+=a*vnoise(p); p=p*2.03+vec2(17.1,9.2); a*=0.5; } return s/0.96875; }\n"

inline const char* LIT_VS = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; in vec3 vertexNormal; in vec4 vertexColor;
uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal;
out vec3 fragPosition; out vec2 fragTexCoord; out vec3 fragNormal; out vec4 fragColor;
void main(){
  vec4 wp = matModel*vec4(vertexPosition,1.0);
  fragPosition = wp.xyz;
  fragTexCoord = vertexTexCoord;
  fragColor = vertexColor;
  fragNormal = normalize(mat3(matNormal)*vertexNormal);
  gl_Position = mvp*vec4(vertexPosition,1.0);
})";

inline const char* LIT_FS = "#version 330\n" CARO_GLSL_COMMON R"(
in vec3 fragPosition; in vec2 fragTexCoord; in vec3 fragNormal; in vec4 fragColor;
uniform sampler2D texture0; uniform vec4 colDiffuse;
uniform sampler2D shadowMap; uniform int shadowOn; uniform mat4 lightVP; uniform float shadowTexel; uniform float shadowRange;
uniform vec3 viewPos; uniform vec3 lightDir; uniform vec3 lightColor;
uniform vec3 skyAmbient; uniform vec3 groundAmbient; uniform vec3 fogColor; uniform float fogDensity; uniform float exposure;
uniform vec4 matA;   // độ bóng specular, shininess, fresnel, tán xạ dưới bề mặt (lá)
uniform vec4 matB;   // lấp lánh (tuyết), ngưỡng alpha, độ phủ (tuyết/rêu), tự phát sáng
uniform vec3 coverColor;
uniform float time;
uniform vec3 pointPos; uniform vec3 pointColor; // đèn lồng ấm (đêm rừng)
out vec4 finalColor;

// Giữ độ phủ của lá (alpha-cutout) ở mipmap xa: tăng alpha theo mức LOD ước lượng.
float mipAlpha(float a){
  if(matB.y <= 0.0) return a;
  vec2 ts = vec2(textureSize(texture0,0));
  vec2 dx = dFdx(fragTexCoord*ts), dy = dFdy(fragTexCoord*ts);
  float lod = max(0.0, 0.5*log2(max(dot(dx,dx), dot(dy,dy))));
  return a*(1.0+lod*0.3);
}

float shadowAt(vec3 n, vec3 l){
  if(shadowOn==0) return 1.0;
  float ndl = clamp(dot(n,l),0.0,1.0);
  // Normal-offset + slope bias: chống "shadow acne" mà không làm bóng tách khỏi chân vật.
  vec3 wp = fragPosition + n*shadowTexel*shadowRange*(0.6+1.4*(1.0-ndl));
  vec4 lp = lightVP*vec4(wp,1.0);
  vec3 p = lp.xyz/lp.w*0.5+0.5;
  if(p.x<=0.0||p.x>=1.0||p.y<=0.0||p.y>=1.0||p.z>=1.0) return 1.0;
  float bias = 0.00012 + 0.00035*(1.0-ndl);
  float s = 0.0;
  // PCF 5x5, xoay nhẹ theo vị trí để mép bóng mềm không bị răng cưa.
  float ang = h12(gl_FragCoord.xy)*6.2831;
  mat2 rot = mat2(cos(ang),-sin(ang),sin(ang),cos(ang));
  for(int x=-2;x<=2;x++) for(int y=-2;y<=2;y++){
    vec2 o = rot*vec2(float(x),float(y))*shadowTexel*1.1;
    float d = texture(shadowMap, p.xy+o).r;
    s += (p.z-bias > d) ? 0.0 : 1.0;
  }
  s /= 25.0;
  // Mờ dần ở rìa vùng shadow map.
  vec2 e = min(p.xy, 1.0-p.xy);
  return mix(1.0, s, smoothstep(0.0, 0.06, min(e.x,e.y)));
}

void main(){
  vec4 base = texture(texture0, fragTexCoord)*colDiffuse*fragColor;
  base.a = mipAlpha(base.a);
  if(base.a < matB.y) discard;
  if(matB.y > 0.0) base.a = 1.0;
  vec3 albedo = pow(base.rgb, vec3(2.2));
  vec3 n = normalize(fragNormal);
  if(!gl_FrontFacing) n = -n;
  vec3 l = normalize(-lightDir);
  vec3 v = normalize(viewPos-fragPosition);
  // Lớp phủ (tuyết trên cành/đá, rêu trên đá) theo hướng pháp tuyến lên trên.
  if(matB.z > 0.0){
    float jitter = (vnoise(fragPosition.xz*3.0+fragPosition.y*2.0)-0.5)*0.35;
    float cover = matB.z*smoothstep(0.18, 0.6, n.y+jitter);
    albedo = mix(albedo, pow(coverColor, vec3(2.2)), cover);
  }
  float ndl = dot(n,l);
  float sh = shadowAt(n,l);
  float diff = max(ndl,0.0)*sh;
  // Lá cây: ánh sáng xuyên qua (tán xạ dưới bề mặt) khi nhìn ngược sáng + mặt sau vẫn được chiếu.
  float sss = matA.w*(0.55*pow(clamp(dot(v,-l),0.0,1.0),3.0)*sh + 0.35*max(-ndl,0.0));
  vec3 h = normalize(l+v);
  float nh = max(dot(n,h),0.0);
  float spec = matA.x*pow(nh, matA.y)*(matA.y+8.0)/(8.0*3.14159)*diff;
  float fres = matA.z*pow(1.0-max(dot(n,v),0.0),5.0);
  vec3 amb = mix(groundAmbient, skyAmbient, 0.5+0.5*n.y);
  vec3 c = albedo*(amb + lightColor*diff) + albedo*lightColor*sss + lightColor*spec + fres*skyAmbient*1.4;
  // Tuyết lấp lánh: các hạt băng nhỏ bắt ánh nắng.
  if(matB.x > 0.0){
    float r = h13(floor(fragPosition*vec3(26.0)));
    float tw = 0.55+0.45*sin(time*2.5+r*80.0);
    c += lightColor*matB.x*step(0.975,r)*pow(max(dot(reflect(-l,n),v),0.0),6.0)*sh*tw*6.0;
  }
  if(dot(pointColor,pointColor) > 0.0){
    vec3 pl = pointPos-fragPosition;
    float pd = length(pl);
    float att = 1.0/(1.0+0.09*pd*pd);
    c += albedo*pointColor*att*(max(dot(n,pl/pd),0.0)*0.85+0.15);
  }
  c += albedo*matB.w*3.0;
  float dist = length(viewPos-fragPosition);
  float f = 1.0-exp(-pow(fogDensity*dist,1.6));
  c = mix(c, fogColor, clamp(f,0.0,1.0));
  finalColor = vec4(toDisplay(c, exposure), base.a);
})";

inline const char* DEPTH_VS = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor;
uniform mat4 mvp;
out vec2 fragTexCoord; out float fragAlpha;
void main(){ fragTexCoord = vertexTexCoord; fragAlpha = vertexColor.a; gl_Position = mvp*vec4(vertexPosition,1.0); })";

inline const char* DEPTH_FS = R"(#version 330
in vec2 fragTexCoord; in float fragAlpha;
uniform sampler2D texture0; uniform vec4 colDiffuse; uniform float alphaCutoff;
out vec4 finalColor;
void main(){
  float a = texture(texture0, fragTexCoord).a*colDiffuse.a*fragAlpha;
  vec2 ts = vec2(textureSize(texture0,0));
  vec2 dx = dFdx(fragTexCoord*ts), dy = dFdy(fragTexCoord*ts);
  a *= 1.0 + max(0.0, 0.5*log2(max(dot(dx,dx), dot(dy,dy))))*0.3;
  if(a < alphaCutoff) discard;
  finalColor = vec4(1.0);
})";

inline const char* SKY_VS = R"(#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 dirLocal;
void main(){ dirLocal = vertexPosition; gl_Position = mvp*vec4(vertexPosition,1.0); })";

inline const char* SKY_FS = "#version 330\n" CARO_GLSL_COMMON R"(
in vec3 dirLocal;
uniform vec3 zenith; uniform vec3 horizon; uniform vec3 below; uniform vec3 sunDir; uniform vec3 sunColor; uniform vec3 haloColor;
uniform float sunSize; uniform int night; uniform float starAmount; uniform float time; uniform float exposure;
uniform vec3 cloudLit; uniform vec3 cloudShade; uniform float cloudCover; uniform float cloudSpeed; uniform float flareAmount;
uniform vec3 fogColor;
out vec4 finalColor;

float clouds(vec2 uv){ return fbm(uv) * 0.75 + 0.25*vnoise(uv*3.7+vec2(3.1,1.7)); }

void main(){
  vec3 d = normalize(dirLocal);
  float y = d.y;
  // Gradient trời: chân trời -> thiên đỉnh, bên dưới chân trời hoà vào màu sương mù.
  float t = pow(clamp(y,0.0,1.0), 0.45);
  vec3 col = mix(horizon, zenith, t);
  col = mix(col, below, smoothstep(0.0,-0.18,y));
  float sd = max(dot(d, normalize(sunDir)),0.0);
  // Ánh nắng toả ở chân trời phía mặt trời.
  col += haloColor*pow(sd,6.0)*0.45*(1.0-t*0.6);
  if(night==1){
    // Sao nhiều kích thước + ngân hà mờ.
    vec3 sp = d*180.0;
    vec3 cell = floor(sp);
    float r = h13(cell);
    vec3 cpos = cell + 0.5 + (vec3(h13(cell+1.3),h13(cell+2.7),h13(cell+4.1))-0.5)*0.7;
    float dist = length(sp-cpos);
    float size = 0.06 + 0.22*pow(h13(cell+7.7),6.0);
    float tw = 0.6+0.4*sin(time*(1.5+r*3.0)+r*40.0);
    float star = step(0.93, r)*smoothstep(size, 0.0, dist)*tw;
    vec3 bandN = normalize(vec3(0.35,0.55,0.75));
    float band = exp(-pow(dot(d,bandN)/0.2,2.0));
    float mw = band*fbm(d.xz*6.0/(abs(d.y)+0.6)+d.y*3.0);
    col += vec3(0.45,0.5,0.75)*mw*mw*0.22*starAmount;
    col += mix(vec3(0.75,0.82,1.0), vec3(1.0,0.86,0.7), h13(cell+9.1))*star*starAmount*2.2*smoothstep(0.0,0.12,y);
    col += vec3(0.9,0.93,1.0)*step(0.995,h13(floor(d*420.0)))*0.35*starAmount*smoothstep(0.0,0.2,y);
  }
  // Mây cụm hai lớp: mặt đón sáng sáng rực, mặt dưới đổ bóng.
  if(y > -0.02){
    vec2 wind = vec2(time*cloudSpeed, time*cloudSpeed*0.35);
    vec3 sdir = normalize(sunDir);
    for(int layer=0; layer<2; layer++){
      float scale = layer==0 ? 0.55 : 1.1;
      vec2 uv = d.xz/(y+0.09)*scale + wind*(layer==0?1.0:1.6) + vec2(layer*13.7);
      float cov = cloudCover - float(layer)*0.06;
      float n0 = clouds(uv);
      float dens = smoothstep(1.0-cov, 1.0-cov+0.16, n0);
      if(dens <= 0.001) continue;
      vec2 toSun = normalize(sdir.xz+vec2(1e-4))*0.11;
      float n1 = clouds(uv+toSun);
      float lit = clamp(0.58 + (n0-n1)*7.0, 0.0, 1.0);
      float under = smoothstep(0.0,0.35, n0-(1.0-cov));
      vec3 cc = mix(cloudShade, cloudLit, lit*(1.0-0.45*under));
      cc += haloColor*pow(sd,10.0)*0.9*(1.0-dens*0.6);            // viền mây sáng khi gần mặt trời
      float fade = smoothstep(-0.02, 0.18, y)*(layer==0?1.0:0.8);
      col = mix(col, cc, dens*fade*0.96);
    }
  }
  // Mặt trời / mặt trăng có quầng.
  float ang = acos(clamp(dot(d, normalize(sunDir)),-1.0,1.0));
  if(night==1){
    vec3 sdn = normalize(sunDir);
    vec3 ax = normalize(cross(sdn, vec3(0,1,0)));
    vec3 ay = cross(ax, sdn);
    vec2 q = vec2(dot(d,ax), dot(d,ay))/sunSize;
    float rr = length(q);
    if(rr < 1.0){
      float z = sqrt(1.0-rr*rr);
      float craters = fbm(q*3.5+vec2(4.0,1.0));
      float maria = smoothstep(0.45,0.7,fbm(q*1.6+vec2(9.0,2.0)));
      float shade = 0.55+0.45*z;
      vec3 moon = sunColor*(1.0-0.35*maria)*(0.75+0.35*craters)*shade;
      col = mix(col, moon, smoothstep(1.0,0.96,rr));
    }
    col += haloColor*(exp(-ang/(sunSize*1.6))*0.9 + exp(-ang/(sunSize*7.0))*0.35);
  } else {
    float disk = smoothstep(sunSize, sunSize*0.82, ang);
    col = mix(col, sunColor*3.0, disk);
    col += haloColor*(exp(-ang/(sunSize*2.0))*1.3 + exp(-ang/(sunSize*9.0))*0.55);
  }
  // Mù chân trời để khớp sương mù của địa hình.
  col = mix(col, fogColor, smoothstep(0.16, 0.0, abs(y))*0.55);
  finalColor = vec4(toDisplay(col, exposure), 1.0);
})";

inline const char* WATER_VS = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord;
uniform mat4 mvp; uniform mat4 matModel; uniform float time;
out vec3 fragPosition; out vec3 fragNormal;
float wave(vec2 p){
  return 0.07*sin(dot(p,vec2(0.32,0.18))+time*1.3) + 0.05*sin(dot(p,vec2(-0.21,0.37))+time*1.7)
       + 0.025*sin(dot(p,vec2(0.71,-0.43))+time*2.6);
}
void main(){
  vec4 wp = matModel*vec4(vertexPosition,1.0);
  float h = wave(wp.xz);
  float hx = wave(wp.xz+vec2(0.2,0.0))-h, hz = wave(wp.xz+vec2(0.0,0.2))-h;
  wp.y += h;
  fragPosition = wp.xyz;
  fragNormal = normalize(vec3(-hx/0.2, 1.0, -hz/0.2));
  gl_Position = mvp*vec4(vertexPosition+vec3(0.0,h,0.0),1.0);
})";

inline const char* WATER_FS = "#version 330\n" CARO_GLSL_COMMON R"(
in vec3 fragPosition; in vec3 fragNormal;
uniform sampler2D texture0; uniform vec4 heightInfo; // extent, minH, maxH, waterY
uniform vec3 viewPos; uniform vec3 lightDir; uniform vec3 lightColor; uniform vec3 skyZenith; uniform vec3 skyHorizon;
uniform vec3 sandColor; uniform vec3 fogColor; uniform float fogDensity; uniform float exposure; uniform float time;
uniform vec4 rocks[12]; uniform int rockCount;
out vec4 finalColor;
void main(){
  vec2 uv = fragPosition.xz/heightInfo.x + 0.5;
  float ground = mix(heightInfo.y, heightInfo.z, texture(texture0, uv).r);
  float depth = max(heightInfo.w - ground, 0.0);
  // Gợn sóng nhỏ cho pháp tuyến.
  vec2 p = fragPosition.xz;
  float n1 = vnoise(p*1.3+vec2(time*0.35,time*0.2)), n2 = vnoise(p*2.7-vec2(time*0.25,-time*0.3));
  vec3 n = normalize(fragNormal + vec3(n1-0.5, 0.0, n2-0.5)*0.35);
  vec3 v = normalize(viewPos-fragPosition);
  vec3 l = normalize(-lightDir);
  // Màu theo độ sâu: xanh ngọc gần bờ (thấy đáy cát + caustics) -> xanh lam đậm ngoài khơi.
  vec3 turquoise = pow(vec3(0.27,0.86,0.80),vec3(2.2));
  vec3 mid = pow(vec3(0.07,0.55,0.72),vec3(2.2));
  vec3 deep = pow(vec3(0.03,0.22,0.48),vec3(2.2));
  vec3 water = mix(turquoise, mid, smoothstep(0.2,2.2,depth));
  water = mix(water, deep, smoothstep(2.0,6.5,depth));
  vec2 cp = p*0.9;
  float caus = pow(1.0-abs(vnoise(cp+time*0.4)-vnoise(cp*1.3-time*0.33)), 8.0);
  vec3 sand = pow(sandColor, vec3(2.2))*(0.8+1.4*caus);
  float see = exp(-depth*1.25);
  vec3 body = mix(water*(0.55+0.45*max(dot(n,l),0.0)), sand*lightColor, see*0.85);
  // Phản chiếu bầu trời (fresnel) + điểm sáng mặt trời.
  vec3 r = reflect(-v, n);
  vec3 sky = mix(pow(skyHorizon,vec3(2.2)), pow(skyZenith,vec3(2.2)), pow(clamp(r.y,0.0,1.0),0.5));
  float fres = 0.02 + 0.98*pow(1.0-max(dot(n,v),0.0),5.0);
  vec3 c = mix(body, sky, clamp(fres*0.85,0.0,1.0));
  float spec = pow(max(dot(r,l),0.0), 220.0);
  float glint = step(0.9, vnoise(p*7.0+time*1.2))*pow(max(dot(r,l),0.0), 24.0);
  c += lightColor*(spec*5.0 + glint*1.2);
  // Bọt sóng trắng quanh bờ cát và ghềnh đá.
  float foamEdge = smoothstep(0.55, 0.0, depth);
  float surf = smoothstep(0.6, 1.0, sin(depth*7.0 - time*2.2 + vnoise(p*0.8)*4.0))*smoothstep(1.3, 0.25, depth);
  float rockFoam = 0.0;
  for(int i=0;i<12;i++){
    if(i>=rockCount) break;
    float dd = length(p-rocks[i].xy) - rocks[i].z;
    rockFoam = max(rockFoam, smoothstep(0.9, 0.0, dd)*(0.55+0.45*sin(time*2.0+dd*6.0+float(i))));
  }
  float foam = clamp(foamEdge*0.85 + surf*0.7 + rockFoam, 0.0, 1.0);
  foam *= smoothstep(0.25, 0.75, vnoise(p*3.5 + vec2(time*0.3, -time*0.2))*0.6 + 0.5*foam);
  c = mix(c, lightColor*0.95 + pow(skyZenith,vec3(2.2))*0.25, foam);
  float dist = length(viewPos-fragPosition);
  float f = 1.0-exp(-pow(fogDensity*dist,1.6));
  c = mix(c, fogColor, clamp(f,0.0,1.0));
  finalColor = vec4(toDisplay(c, exposure), 1.0);
})";

} // namespace caro::view3d::shaders
