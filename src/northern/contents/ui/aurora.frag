#version 440
layout(location=0) in vec2 qt_TexCoord0;
layout(location=0) out vec4 fragColor;
layout(std140,binding=0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float phase;
};
float hash(vec2 p) {
    vec3 q = fract(p.xyx * vec3(.1031,.1030,.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x+q.y)*q.z);
}

// Silhouette of the 16:9 lake artwork, from west to east.
float ridge(float x) {
    const float h[33] = float[33](.159,.147,.106,.066,.089,.080,.053,.086,.131,.169,
        .18,.184,.22,.206,.219,.249,.271,.273,.243,.267,.253,.271,.281,.304,
        .32,.32,.311,.323,.305,.304,.31,.294,.30);
    float a = clamp(x*32.,0.,31.999);
    int i=int(a);
    return mix(h[i],h[i+1],fract(a));
}

vec3 curtain(vec2 p, float t, float k) {
    float u=p.x*8. + .55*sin(t+4.*p.x) + k;
    float wave=sin(u+.5*sin(2.*u-t)+.45*cos(t+k));
    float edge=.121+.06*p.x+.047*wave+.018*sin(3.*u+t)+.024*sin(2.*t+k);
    float d=edge-p.y;
    float ray=u*24.+sin(5.*u+t)*3.+sin(u*13.-t);
    float beam=.71+.13*sin(ray)+.09*sin(2.7*ray+t)+.07*sin(ray*5.2);
    float light=smoothstep(-.021,.014,d)*exp(-max(d,0.)*16.)*beam;
    light+=.12*exp(-abs(d)*15.);
    vec3 tint=mix(vec3(.035,1.,.65),vec3(.09,.54,1.),.5+.5*sin(u*.9+t+k));
    tint=mix(tint,vec3(.57,.31,.98),smoothstep(.026,.145,d));
    return tint*light*(.69+.30*cos(u*1.5-t));
}

float meteor(vec2 p, float time, vec2 origin) {
    float age=fract(time);
    if(age>.064) return 0.;
    float f=age/.064;
    vec2 delta=(p-origin)*vec2(1.778,1.)-vec2(-.27,.16)*f;
    float s=dot(delta,vec2(.860,-.510));
    float r=length(delta-vec2(.860,-.510)*max(0.,s));
    return sin(f*3.141593)*exp(-max(s,0.)*31.)*(exp(-r*1250.)+.20*exp(-r*190.));
}

float mistNoise(vec2 v) {
    vec2 b=floor(v), u=fract(v);
    u=u*u*(3.-2.*u);
    return mix(mix(hash(b),hash(b+vec2(1,0)),u.x),
               mix(hash(b+vec2(0,1)),hash(b+1.),u.x),u.y);
}

// Integrate drifting ribbons through three depths of the tree line.
float fog(vec2 p,float t) {
    float density=0.;
    for(int i=0;i<3;++i) {
        float layer=float(i);
        float a=t+layer*2.1;
        float center=.351+.052*layer+.052*p.x-.058*smoothstep(.39,.72,p.x)
                    +.018*sin(p.x*10.+layer)+.008*cos(a);
        vec2 v=vec2(p.x*6.-.58*sin(a), (p.y-center)*35.+.28*cos(a));
        float n=mistNoise(v+layer*7.)+.45*mistNoise(v*2.3+vec2(cos(a),sin(a))*.37);
        float h=v.y+.72*(n-.7);
        density+=smoothstep(.35,1.32,n)*exp(-h*h*1.6);
    }
    return density*(1.-smoothstep(.58,.94,p.x));
}

// Project waves onto the lake plane. Integer harmonics close after 30 seconds.
vec2 swell(vec2 p,float t) {
    float z=1./max(.04,p.y-.505);
    vec2 x=vec2((p.x-.5)*z*1.778,z);
    vec4 a=vec4(dot(x,vec2(3.,21.)), dot(x,vec2(-9.,36.)),
                dot(x,vec2(15.,62.)), dot(x,vec2(-4.,97.)));
    vec4 slope=cos(a+t*vec4(7.,-9.,12.,15.));
    return vec2(dot(slope,vec4(.4,.28,.21,.11)),dot(slope,vec4(.15,-.25,.35,-.25)));
}

void main() {
    vec2 p=qt_TexCoord0;
    float t=phase*6.2831853;
    vec3 rgb=vec3(0.);
    if(p.y>.26 && p.y<.535)
        rgb+=vec3(.61,.81,.96)*fog(p,t)*.37;
    if(p.y<.34 || p.y>.547) {
        bool lake=p.y>.5;
        vec2 q=p;
        float mask;
        if(lake) {
            float water=smoothstep(.566,.658,p.y)*(1.-smoothstep(.59,.63,p.x+.68*(p.y-1.)))
                         *(1.-smoothstep(.79,.862,p.x));
            vec2 wave=swell(p,t);
            q.y=.935-p.y+.048*wave.x;
            q.x+=.025*wave.y;
            mask=water*.47*(1.-smoothstep(.84,.94,p.y));
            float moon=p.x-.826+.037*wave.y;
            float glitter=exp(-moon*moon*620.)*smoothstep(.15,.95,wave.x);
            rgb+=water*vec3(.61,.83,1.)*(.16*pow(.5+.5*wave.x,3.)+.85*glitter);
        } else {
            mask=1.-smoothstep(ridge(p.x)-.057,ridge(p.x)-.005,p.y);
            vec2 cell=p*vec2(95.,53.);
            float n=hash(floor(cell));
            vec2 offset=fract(cell)-.15-.7*vec2(n,fract(83.*n));
            float blink=pow(.5+.5*cos(t*(2.+floor(5.*n))+n*91.),5.);
            rgb+=vec3(.75,.94,1.)*step(.86,n)*blink*exp(-length(offset)*17.)*mask;
            rgb+=vec3(.67,.94,1.)*mask*(meteor(p,phase-.17,vec2(.76,.021))+
                meteor(p,phase-.734,vec2(.58,.004))*.78);
        }
        q.x+=.13*(q.y-.12);
        rgb+=mask*(.71+.20*cos(t))*(curtain(q,t,0.)+.52*curtain(q,t,2.7));
    }
    // Drifting lights near the shore. All paths close at one revolution.
    if(p.y>.59) {
        vec2 c=p*vec2(18.,10.);
        float n=hash(floor(c));
        vec2 z=fract(c)-.5-vec2(.31*sin(t+73.*n),.32*cos(2.*t+51.*n));
        float glow=exp(-length(z)*56.)+.15*exp(-length(z)*12.);
        rgb+=vec3(.56,.96,1.)*smoothstep(.6,.82,p.y)*step(.57,n)*glow*pow(.5+.5*sin(3.*t+n*31.),3.);
    }
    rgb=clamp(rgb,vec3(0.),vec3(1.));
    fragColor=qt_Opacity*vec4(rgb,max(rgb.r,max(rgb.g,rgb.b)));
}
