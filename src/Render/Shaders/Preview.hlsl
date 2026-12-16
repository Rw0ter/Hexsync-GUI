cbuffer Material : register(b0) {
    float4 turn, effect, tint, marks, extra, shape, detail, style;
    float4 colors[4], decals[5];
    float4 material, transform, bounds, maps, inputs, stage, region;
    float4 weave[15];
    float4 textile[13];
};
cbuffer Skeleton : register(b1){
    row_major float3x4 bones[128];
};
SamplerState smoothTex : register(s0);
Texture2D studio : register(t11);
float3 probe(float3 dir, float mip) {
    float2 uv=float2(.5+atan2(dir.x,-dir.z)*.15915494,acos(clamp(-dir.y,-1,1))*.31830989);
    return studio.SampleLevel(smoothTex,uv,mip).rgb;
}
float3 prefilter(float3 dir, float rough) {
    float mip=.45+rough*5.75;
    float3 tangent=normalize(cross(dir,abs(dir.y)<.99?float3(0,1,0):float3(1,0,0)));
    float3 vertical=cross(dir,tangent);
    float spread=rough*rough*.92;
    float3 result=probe(dir,mip)*.32;
    [unroll]for(int i=0;i<6;i++){
        float a=i*1.0471975512;
        float3 offset=cos(a)*tangent+sin(a)*vertical;
        result+=probe(normalize(dir+offset*spread),mip)*(.68/6);
    }
    return result;
}
float3 shoulder(float3 hdr) {
    float3 peak=max(0,hdr-.67);
    return min(.67,hdr)+.33*peak/(peak+.33);
}
Texture2D<float> castMap : register(t27);
SamplerComparisonState compareDepth : register(s1);
float3 keyVector(){return normalize(shape.z==5?float3(-.09,-.94,-.34):float3(-.22,-.86,-.56));}
float3 lightSpace(float3 position){
    float3 light=keyVector();
    float3 right=normalize(cross(light,float3(0,1,0)));
    float3 up=cross(light,right);
    float scale=shape.z==5?.86:1.76;
    return float3(dot(position,right)*scale,dot(position,up)*scale,.5-dot(position,light)*(shape.z==5?.38:.80));
}
float visibility(float3 position, float3 normal) {
    float3 p=lightSpace(position+normal*.00125);
    float2 uv=p.xy*float2(.5,-.5)+.5;
    float bias=.00065+.0011*(1-saturate(dot(normal,keyVector())));
    float2 gradient=0;
    float spacing=.00125;
    if(shape.z==5){
        float2 dx=ddx(uv),dy=ddy(uv);
        float determinant=dx.x*dy.y-dx.y*dy.x;
        gradient=float2(dy.y,-dy.x)*ddx(p.z)+float2(-dx.y,dx.x)*ddy(p.z);
        gradient/=abs(determinant)>1e-13?determinant:1;
        gradient=clamp(gradient,-6,6);
        bias=.00048+.00094*dot(abs(gradient),1);
        spacing=1./1024;
    }
    float k=0;
    [unroll]for(int i=-1;i<=1;i++) [unroll]for(int j=-1;j<=1;j++){
        float2 offset=float2(i,j)*spacing;
        k+=castMap.SampleCmpLevelZero(compareDepth,uv+offset,p.z+dot(gradient,offset)-bias);
    }
    return k/9;
}
Texture2D layerIndex : register(t19);
Texture2D tintIndex : register(t20);
Texture2D weavePattern : register(t21);
Texture2D surfaceDye[4] : register(t22);
Texture2D scattering : register(t26);
Texture2D yarn[4] : register(t28);
Texture2D filament[4] : register(t32);
Texture2D objectMap : register(t36);
Texture2D roughMap : register(t12);
Texture2D metalMap : register(t13);
Texture2D normalMap : register(t14);
Texture2D smoothMap : register(t15);
Texture2D satin : register(t18);
Texture2D fabric : register(t17);
Texture2D noPaint : register(t16);
Texture2D surface : register(t10);
Texture2D art : register(t0);
Texture2D paint : register(t1);
Texture2D occlusion : register(t2);
Texture2D normals : register(t3);
Texture2D masks : register(t4);
Texture2D stickers[5] : register(t5);

struct Varying {
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float2 panel : TEXCOORD1;
    float3 world : TEXCOORD2;
};
float3 rotate3(float3 q) {
    float3 r=float3(q.x*turn.x+q.z*turn.y,q.y,q.z*turn.x-q.x*turn.y);
    return float3(r.x,r.y*turn.z-r.z*turn.w,r.z*turn.z+r.y*turn.w);
}
Varying VS(float3 p : POSITION, float3 n : NORMAL, float2 uv : TEXCOORD0, uint4 joints : BLENDINDICES, float4 weights : BLENDWEIGHT) {
    Varying v;
    float2 rest=p.xy;
    if(shape.z>0){
        weights/=max(.001,dot(weights,1));
        float3x4 skin=0;
        [unroll]for(int k=0;k<4;k++)skin+=bones[joints[k]]*weights[k];
        p=mul(skin,float4(p,1));
        n=mul((float3x3)skin,n);
        if(shape.z!=5){
            float3 center=mul(bones[1],float4(0,1.08775,-.07248,1));
            p-=float3(center.x*.99,0,center.z*.96);
            p=p*float3(.49,-.49,-.49)+float3(0,.483,0);
            n*=float3(1,-1,-1);
        }
    }
    float3 q=rotate3(p);
    float w=1+q.z*inputs.w;
    v.pos=float4(q.x*effect.x,-q.y*effect.x*1.5,q.z*.35+.5*w,w);
    if(region.w)v.pos=float4(lightSpace(q),1);
    v.world=q;
    v.normal=rotate3(n);
    v.uv=uv.xy;
    v.panel=rest/max(shape.xy,.001)+.5;
    return v;
}
float hash(float2 p) {return frac(sin(dot(p,float2(41.35,289.13)))*17354.253);}
float noise(float2 p) {
    float2 i=floor(p),u=frac(p);u=u*u*(3-2*u);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),u.x),lerp(hash(i+float2(0,1)),hash(i+1),u.x),u.y);
}
float3 surfaceNormal(Varying v,float2 patUv,float amount,float2 slopes) {
    float3 n=normalize(v.normal);
    float3 p=ddx(v.world),q=ddy(v.world);
    float2 a=ddx(v.uv),b=ddy(v.uv);
    float signUV=sign(a.x*b.y-a.y*b.x);
    float3 t=b.y*p-a.y*q, u=a.x*q-b.x*p;
    float2 rg=normals.Sample(smoothTex,v.uv).rg*2-1;
    float2 top=normalMap.Sample(smoothTex,patUv).rg*2-1;
    if(maps.z>0)rg=lerp(rg,top,amount*.88);
    rg+=slopes;
    if(shape.z>=4 && inputs.x>=0)rg.y=-rg.y;
    if(shape.z==5 && inputs.x<0)rg*=float2(1.27,-1.27);
    t-=n*dot(n,t);
    t*=signUV*rsqrt(max(dot(t,t),1.e-20));
    float3 bitangent=cross(n,t);
    bitangent*=sign(dot(bitangent,u))*signUV;
    float z=sqrt(max(.02,1-dot(rg,rg)));
    return normalize(n*z+detail.x*(rg.x*t+rg.y*bitangent));
}
float3 linearRGB(float3 c){
    return lerp(c/12.92,pow(max(0,(c+.055)/1.055),2.4),step(.04045,c));
}
float3 srgb(float3 c){
    return lerp(c*12.92,1.055*pow(max(0,c),1/2.4)-.055,step(.0031308,c));
}
float3 colorMask(float3 m) {
    float3 col=lerp(linearRGB(colors[0].rgb),linearRGB(colors[1].rgb),m.r);
    col=lerp(col,linearRGB(colors[2].rgb),m.g);
    return lerp(col,linearRGB(colors[3].rgb),m.b);
}
float seedValue(uint id){
    uint a=(uint)effect.z+id*747796405u;
    a=((a>>16)^a)*0x45d9f3bu;
    a=((a>>16)^a)*0x45d9f3bu;
    return float(((a>>16)^a)&65535)/65535.0;
}
float2 paintUV(float2 uv){
    float angle=radians(lerp(transform.x,transform.y,seedValue(1)));
    float2 delta=float2(lerp(transform.z,transform.w,seedValue(2)),lerp(bounds.x,bounds.y,seedValue(3)));
    float2 local=(uv-.5)*material.x*(bounds.z>0?1:inputs.x);
    float s,c;sincos(angle,s,c);
    return float2(c*local.x-s*local.y,s*local.x+c*local.y)+.5+delta;
}
float3 studioSpecular(float3 v,float3 n,float3 l,float rough,float3 F0) {
    float3 h=normalize(v+l);
    float nh=saturate(dot(n,h)),nv=saturate(dot(n,v)),nl=saturate(dot(n,l));
    float a=max(.018,rough*rough),a2=a*a;
    float d=nh*nh*(a2-1)+1;
    float D=a2/(3.141593*d*d);
    float V=.5/max(.001,nl*lerp(nv,1,a)+nv*lerp(nl,1,a));
    float3 F=F0+(1-F0)*pow(1-saturate(dot(h,v)),5);
    return D*V*F*nl;
}
float4 texelId(Texture2D ids,float2 uv){
    uint w,h;
    ids.GetDimensions(w,h);
    return ids.Load(int3(int2(frac(uv)*float2(w,h)),0));
}
float3 wearable(float2 uv, inout float ao, out float rough,out float metal,out float2 slopes,out float cloth) {
    bool modern=textile[3].w>0;
    float4 panel=texelId(layerIndex,uv);
    float4 weights=float4(saturate(1-dot(panel.rgb,1)),panel.rgb);
    weights/=max(.001,dot(weights,1));
    float id=modern?texelId(tintIndex,uv).r:panel.a;
    // Endpoint ramps and centered ID bins use different quantization.
    bool ramp=textile[3].w>1.5;
    int slot=clamp(int(ramp?ceil(id*7-.02):floor(id*8)),0,7);
    float4 dye=weave[slot];
    float2 pos=uv;
    if(textile[1].x>0)pos.x=abs(pos.x);
    float2 local=(pos-textile[0].zw)*textile[0].xy;
    float s,c;sincos(radians(weave[14].z),s,c);
    float2 pt=float2(c*local.x-s*local.y,s*local.x+c*local.y)+textile[0].zw+weave[14].xy;
    if(effect.z)pt+=float2(seedValue(1),seedValue(2))-.5;
    float4 object=objectMap.SampleBias(smoothTex,uv,-.35);
    float4 pattern=weavePattern.SampleBias(smoothTex,pt,modern?-.78:-.43);
    bool replace=((uint)textile[12].x & (1u<<slot))!=0;
    if(modern)weights=weights.yzwx;
    slopes=0;
    float4 info=0;
    float3 dyed=0, yarnTint=0;
    rough=metal=0;
    float relief=0;
    [unroll]for(int i=0;i<4;i++){
        float2 tc=uv*float2(textile[4][i],textile[5][i]);
        float4 grain=yarn[i].SampleBias(smoothTex,tc,-.68);
        float4 detailMap=filament[i].SampleBias(smoothTex,tc,-.65);
        info+=detailMap*weights[i];
        float2 center=modern?yarn[i].SampleLevel(smoothTex,.5,8).rg:float2(.5,.5);
        slopes+=2*(grain.xy-center)*weights[i]*textile[6][i];
        rough+=weights[i]*saturate(((grain.z-.5)*(1+textile[8][i])+.5)*textile[7][i]);
        metal+=weights[i]*grain.a;
        relief+=weights[i]*textile[11][i];
        if(modern){
            float3 src=surfaceDye[i].SampleBias(smoothTex,tc,-.42).rgb;
            float gray=dot(src,float3(.25,.60,.15));
            float3 tone=saturate((lerp(gray.xxx,src,textile[9][i])-.5)*textile[10][i]+.5);
            float3 modulation=abs(weave[8+i].rgb);
            yarnTint+=weights[i]*modulation;
            float intensity=max(modulation.r,max(modulation.g,modulation.b));
            float sat=1-min(modulation.r,min(modulation.g,modulation.b))/max(.001,intensity);
            float3 base=linearRGB(tone)*min(1.95,intensity);
            float3 dyeLayer=modulation*lerp(.86,1.34,gray);
            float3 selected=lerp(base,dyeLayer,smoothstep(.02,.68,sat));
            float3 color=lerp(linearRGB(tone),selected,detailMap.w);
            if(weave[14].w>0)
                color=lerp(color,linearRGB(dye.rgb)*(.58+.72*gray),dye.w*detailMap.w);
            dyed+=weights[i]*color;
        }
    }
    ao=saturate(object.r*info.g);
    cloth=info.b;
    float blend=replace?1:0;
    if(modern) {
        float opacity=pattern.a;
        if(textile[12].y>0)opacity=smoothstep(max(0,textile[12].y-.2),min(1,textile[12].y+.17),opacity);
        blend*=opacity*lerp(1,info.a,textile[2].w);
        float3 ink=linearRGB(pattern.rgb);
        float3 backdrop=dyed;
        bool paint=textile[3].y>0;
        if(!paint){
            float brightest=max(yarnTint.r,max(yarnTint.g,yarnTint.b));
            float3 ratio=yarnTint/max(brightest,.001);
            float saturation=1-min(ratio.r,min(ratio.g,ratio.b));
            float3 combined=lerp(2*backdrop*ink,1-2*(1-backdrop)*(1-ink),step(.5,ink));
            float absorption=smoothstep(.45,.73,saturation)*(1-smoothstep(.10,.30,brightest));
            ink=lerp(ink,lerp(combined,ink*ratio*ratio,.12)*pow(max(.12,ratio),.77),absorption);
        }
        dyed=lerp(backdrop,ink,blend);
        rough=lerp(rough,textile[2].z,blend*(paint?1:.42));
        cloth=lerp(cloth,textile[12].z,blend);
        if(paint)slopes*=1-.32*blend;
    }else{
        int4 order=clamp(int4(weave[12])-1,0,7);
        float3 paintColor=lerp(linearRGB(weave[order.x].rgb),linearRGB(weave[order.y].rgb),pattern.r);
        paintColor=lerp(lerp(paintColor,linearRGB(weave[order.z].rgb),pattern.g),linearRGB(weave[order.w].rgb),pattern.b);
        dyed=lerp(linearRGB(dye.rgb),weave[13].w==2?linearRGB(pattern.rgb):paintColor,blend);
        float purity=max(dyed.r,max(dyed.g,dyed.b))-min(dyed.r,min(dyed.g,dyed.b));
        float printDensity=blend*saturate(textile[2].x*.10);
        float pigment=printDensity*smoothstep(.28,.42,purity);
        float gray=dot(dyed,float3(.25,.63,.12));
        float3 saturated=max(dyed*.08,(dyed-gray)*1.32+gray*.84);
        dyed=lerp(dyed,saturated,pigment);
        float yarnContrast=.91+printDensity*1.62;
        float coarse=cloth*(1-printDensity);
        float threads=1+(info.r-.5-.23*coarse)*yarnContrast;
        dyed*=clamp(threads,.19,1.82);
        slopes*=1+.07*printDensity-.49*coarse;
        cloth=max(cloth,.82*printDensity);
        rough=max(rough,.57*cloth);
        rough*=lerp(1,textile[2].z,blend);
    }
    metal=lerp(metal,textile[2].y,blend);
    float contact=object.b*.74+.18+.50*saturate((object.g-.52)*(1+relief));
    float aged=saturate(effect.w*contact*(1.16+.54*(1-info.r)));
    float neutral=dot(dyed,float3(.2126,.7152,.0722));
    dyed=lerp(dyed,neutral.xxx*.63+.054,aged*.75);
    rough=clamp(rough+.24*aged,.21+.16*cloth,.95);
    return saturate(dyed);
}
float4 PS(Varying v) : SV_Target {
    if(detail.w==2 && style.w==0)return tint;
    float2 uv=v.panel;
    float3 original=art.Sample(smoothTex,v.uv).rgb;
    float3 base=original;
    int skin=(int)effect.y;
    int family=(int)detail.z;
    float2 p=uv*float2(8,5)+effect.z*.053;
    float s=noise(p+noise(3*p)+.4*noise(7*p))+.17*noise(19*p);
    float grain=hash(floor(v.uv*1700));
    float lum=dot(original,float3(.3,.57,.13));
    float ao=shape.w?occlusion.Sample(smoothTex,v.uv).r:1;
    float3 mask=masks.Sample(smoothTex,v.uv).rgb;
    float protect=inputs.y?noPaint.Sample(smoothTex,v.uv).r:0;
    float2 pos=paintUV(v.uv);
    if(family==2)pos=paintUV(v.panel*float2(1,shape.y/shape.x));
    bool fade=extra.w==3;
    bool jewel=extra.w==2;
    if(fade){
        float angle=lerp(transform.x,transform.y,seedValue(1));
        float shift=lerp(transform.z,transform.w,seedValue(2))-.5*(transform.z+transform.w);
        float slope=sin(radians(angle+60))*shape.y;
        float span=clamp(.78/material.x,.59,.9);
        float axis=bounds.z<0?1-uv.x:uv.x;
        float coord=(bounds.z==2?.47:.548)+(axis-.5)*span+(uv.y-.5)*(slope-.105)+shift*.36+(angle+60)*.005;
        if(bounds.z==-2)coord=.5-(axis-.5)*.86+(uv.y-.5)*.19+shift*.07;
        if(stage.x)coord=.876-uv.x*1.115+(uv.y-.5)*.103+shift*.12+(angle+60)*.003;
        else if(bounds.z<0 && shape.y<.32)coord+=.12;
        pos=float2(clamp(coord,.025,.975),uv.y*.69+.16+seedValue(3)*.12);
    }
    if(region.y>0 || region.z)pos=v.uv;
    if(inputs.y==2 || region.z){
        float4 coverageMap=occlusion.Sample(smoothTex,v.uv);
        ao=coverageMap.g;
        protect=coverageMap.a;
    }
    float4 tex=paint.SampleBias(smoothTex,pos,region.z?-.55:0);
    float alpha=maps.w?smoothMap.Sample(smoothTex,pos).r:tex.a;
    float2 substrate=surface.Sample(smoothTex,v.uv).rg;
    float rough=inputs.z?substrate.r:.55;
    float metal=inputs.z?substrate.g:0;
    bool gamma=extra.y>0;
    float2 slopes=0;
    float cloth=0;
    float amount=0;
    float pearl=0;
    if(shape.z>0 && shape.z<3){rough=substrate.g<.01?.5:substrate.g;metal=0;}
    if(shape.z==2){
        rough=detail.y?fabric.Sample(smoothTex,v.uv).r:.51;
        metal=inputs.z?substrate.g:0;
    }
    if(region.x==1)rough=dot(fabric.Sample(smoothTex,v.uv).rg,.5);
    if(region.x>1)rough=normals.Sample(smoothTex,v.uv).a;
    if((skin>0 || tint.w>0) && inputs.x>=0) {
        float3 coat=linearRGB(original);
        float coverage=1-protect;
        float gloss=material.y;
        float alloy=0;
        if(family==1)coat=colorMask(mask);
        if(family==2)coat=colorMask(tex.rgb);
        if(family==3)coat=linearRGB(colors[0].rgb);
        if(family==4||family==5){
            coat=colorMask(tex.rgb);
            gloss=alpha<.5?1-alpha*2:gloss;
            if(detail.y)coverage*=smoothstep(.02,.98,mask.r);
        }
        if(family>=3&&family<=5)alloy=1;
        if(family>=6&&family<=8){
            coat=linearRGB(tex.rgb);
            if(family==7||family==8)alloy=alpha;
            if(family==7&&detail.y)coverage*=mask.r;
            if(family==6&&alpha<.5)gloss=1-alpha*2;
        }
        if(family==9){
            float3 regions=detail.y?mask:float3(smoothstep(.14,.4,lum),smoothstep(.4,.68,lum),smoothstep(.46,.66,s));
            coat=colorMask(regions)*(extra.z?.35+.95*tex.rgb:.62+lum);
            gloss=.7;
        }
        if(maps.x>0)gloss=roughMap.Sample(smoothTex,pos).r;
        if(maps.y>0)alloy=metalMap.Sample(smoothTex,pos).r;
        if(region.z){
            coat=linearRGB(tex.rgb);
            gloss=.50+.19*(roughMap.Sample(smoothTex,pos).r-.5);
            alloy=.018;
        }
        if(weave[13].x>0){
            coat=wearable(v.uv,ao,gloss,alloy,slopes,cloth);
            coverage=1;
        }
        if(region.y>0){
            coat=linearRGB(tex.rgb);
            gloss=maps.x>0?gloss:material.y;
            alloy=.055;
            coverage=1;
        }
        coat*=max(material.z,.1);
        float wear=effect.w*(.7+.24*grain+.22*s+.23*(1-ao));
        amount=weave[13].x>0?1:saturate(coverage)*(1-smoothstep(.73,1,wear));
        if(region.z){
            float wearMap=metalMap.Sample(smoothTex,pos).r;
            amount=coverage*(1-smoothstep(.45,.94,wear+.58*(.62-wearMap)));
        }
        if(gamma){
            float strength=dot(coat,float3(.2126,.7152,.0722));
            coat=max(0,lerp(strength.xxx,coat,1.39))*float3(.133,.333,.377);
            float cool=smoothstep(.54,.92,coat.b/max(.005,coat.g));
            coat.r+=cool*coat.g*.028;
            coat.b=lerp(coat.b,.61*coat.g+.17*coat.b,cool*.49);
            if(extra.w)coat*=float3(.85,1.36,1.1);
            else if(!stage.x){
                float green=smoothstep(.03,.18,coat.g-coat.b);
                coat.b=lerp(coat.b,coat.g,green*.13);
                coat.r=lerp(coat.r,.045*coat.g,.32);
            }
            coat*=lerp(.52,1.32,smoothstep(.022,.25,strength));
            base=original*float3(.55,.58,.65)*(.92+.55*lum+.11*grain);
            gloss=lerp(gloss,material.y,.24);
        }
        if(fade||jewel){
            float brightness=dot(coat,float3(.2126,.7152,.0722));
            coat=max(0,lerp(brightness.xxx,coat,fade?1.29:1.18));
            if(fade)coat=pow(coat,1.24)*float3(.33,.315,.315);
            else coat*=stage.w?float3(.24,.43,.56):float3(.48,.397,.46);
            base=original*(.62+.21*lum);
        }
        if(tint.w>0){coat=lerp(coat,linearRGB(tint.rgb)*(.43+lum),.79);amount=max(amount,.85);}
        base=lerp(base,srgb(coat),amount);
        metal=lerp(metal,alloy,amount);
        rough=lerp(rough,gloss,amount);
        pearl=material.w*amount;
        if(region.y>0){
            float partial=smoothMap.Sample(smoothTex,v.uv).r;
            pearl*=region.y==1?partial:smoothstep(.1,.58,tex.r);
        }
    }
    float3 n=surfaceNormal(v,pos,amount,slopes);
    float patina=stage.y?satin.SampleBias(smoothTex,v.uv,-.46).r:substrate.r;
    if(stage.x){
        float detailWeight=amount*saturate(metal);
        rough=lerp(patina,rough,amount);
        rough+=detailWeight*(patina-.44)*.37;
        float fine=patina-satin.SampleBias(smoothTex,v.uv,2.1).r;
        float2 maskGradient=float2(ddx(tex.r+tex.g-tex.b),ddy(tex.r+tex.g-tex.b));
        float2 slope=clamp(float2(ddx(fine),ddy(fine))*.058+maskGradient*.12,-.024,.024);
        n=normalize(n+float3(slope,0)*detailWeight);
    }
    [unroll]for(int i=0;i<5;i++){
        float m=i==4?extra.x:marks[min(i,3)];
        float2 d=(uv-float2(.22+.139*i,.135)-decals[i].xy)*float2(1,max(.16,shape.y)/shape.x);
        float4 decal=stickers[i].Sample(smoothTex,d*9+.5);
        if(m>0 && max(abs(d.x),abs(d.y))<.055)base=lerp(base,decal.rgb,decal.a);
    }
    bool agent=shape.z>0 && shape.z<3;
    float3 view=normalize(float3(0,0,-1/inputs.w)-v.world);
    float3 reflection=reflect(-view,n);
    float facing=saturate(dot(n,view));
    float edge=pow(1-facing,4);
    float3 albedo=shape.z==1?pow(saturate(base),2.2):linearRGB(base);
    if(region.y>0){
        float3 shift=cos(float3(.9,3.1,5.3)+facing*8.3+reflection.y*2.2);
        albedo*=1+saturate(pearl*.105)*(.12+.25*(1-facing))*shift;
    }else albedo*=1+clamp(pearl,-2,2)*float3(.115,-.074,.097)*(1-facing);
    rough=clamp(rough+.12*effect.w,.13,.93);
    float3 ambient=probe(n,7.1);
    float3 env=agent?probe(reflection,1.2+6.7*rough):prefilter(reflection,rough);
    float3 key=normalize(agent?float3(-.55,-.75,-.36):float3(-.42,-.85,-.68));
    float3 back=normalize(agent?float3(.32,-.86,.78):float3(.19,-.67,.74));
    float main=saturate(dot(n,key));
    float fill=saturate(dot(n,normalize(float3(.9,-.39,-.26))));
    float kick=pow(saturate(dot(n,back)),2);
    float spec=pow(saturate(dot(n,normalize(view+key))),lerp(122,12,rough*rough));
    float3 light=.304+main*1.05+facing*.18+min(ambient,.65)*.42;
    light+=float3(.96,.89,.82)*fill*.21+1.9*kick;
    if(agent){
        light=.10+.93*min(ambient,.31)+float3(.62,.78,1)*(main*1.55+kick*1.84);
        light+=float3(1,.843,.718)*fill*1.68;
        light+=float3(.42,.69,1.06)*pow(saturate(dot(n,normalize(float3(-.93,-.17,.32)))),3);
        light*=.82+.28*smoothstep(-.46,.2,-v.world.y);
    }
    if(shape.z==2){
        key=normalize(float3(.16,-1,.43));
        main=saturate(dot(n,key));
        spec=pow(saturate(dot(n,normalize(view+key))),lerp(160,11,rough*rough));
        float soft=saturate(dot(n,normalize(float3(-.59,-.52,-.76))));
        light=.052+.16*min(ambient,.26)+float3(1,.98,.955)*main*2.61;
        light+=float3(.89,.927,1)*soft*.53+float3(1,.87,.78)*fill*.36;
        float top=smoothstep(-.32,.32,-v.world.y);
        light*=.69+.41*top;
        float shadow=1-.58*exp(-120*pow(abs(v.world.y+.034),2))*(1-main);
        light*=shadow;
    }
    if(detail.w==7)metal=.65;
    float3 specColor=lerp(.033,max(gamma?.012:.035,albedo),metal);
    float3 fresnel=specColor+(1-specColor)*edge*(1-rough*.78);
    float3 linearColor=albedo*light*(.16+.84*ao*ao);
    float strip=pow(saturate(1-abs(reflection.y+.87)*2.2),lerp(19,5,rough));
    float3 glossy=(.64*env+spec*1.65+strip*1.94)*fresnel*(1-.58*rough)*ao;
    if(agent){
        glossy=glossy*.29+float3(.036,.069,.12)*edge*(.4+main);
    }
    if(shape.z==2){
        float rimLight=pow(saturate(dot(n,normalize(float3(.78,-.41,.69)))),3);
        float glint=pow(saturate(dot(reflection,key)),lerp(440,14,rough*rough));
        float softbox=pow(saturate(dot(reflection,normalize(float3(-.43,-.74,-.52)))),220);
        glossy=.003*env*ao+(.18+edge*.08)*spec*(1-rough)+edge*.017*main+.013*rimLight;
        glossy+=glint*(1-rough)*.55;
        float polished=metal*(1-smoothstep(.14,.32,rough));
        float3 reflected=probe(reflection,.27+rough*4.2);
        float3 glassF=lerp(float3(.16,.21,.29),.89,pow(1-facing,5));
        float3 glass=reflected*glassF;
        glass=glass/(1+1.9*glass);
        glass+=float3(1,.83,.63)*studioSpecular(view,n,key,max(.145,rough),.048)*.92;
        glossy=lerp(glossy,glass+.016*edge+2.6*glint+1.58*softbox,polished);
        linearColor=pow(max(linearColor,0),1.14)*1.28*(1-.98*polished)*(.34+.66*ao);
    }
    if(region.x>0){
        float3 source=keyVector();
        float visible=visibility(v.world,normalize(v.normal));
        float incidence=saturate(dot(n,source));
        float broad=saturate(dot(n,normalize(float3(.24,-.43,-.87))));
        float3 layer=scattering.Sample(smoothTex,v.uv).rgb;
        float cloth=surface.Sample(smoothTex,v.uv).b;
        float vlight=.025+.11*min(1,ambient.g)+(.45+1.36*visible)*incidence+(.13+.32*visible)*broad;
        float occluded=lerp(.20,1,ao*ao);
        float3 fabricLight=float3(1.04,.965,.88)*vlight;
        float dress=smoothstep(.12,.58,lum);
        float3 detailLight=albedo*fabricLight*occluded*lerp(.50,.95,dress);
        float3 sheen=studioSpecular(view,n,source,max(.39,rough),.032);
        float3 glints=(glossy*.25+sheen*(.36+.26*cloth)+edge*.02*main)*(.22+.78*visible);
        if(region.x==1){
            float3 skinLight=lerp(fabricLight,float3(1.12,.91,.82)*(.19+(incidence*1.42+broad*.53)*(.11+.89*visible)),layer.g);
            detailLight=albedo*skinLight*occluded*lerp(1.0,.88,layer.r);
            glints+=visible*(sheen*(.55+layer.g*1.3)+.016*incidence*layer.r);
            float glass=smoothstep(.35,.75,metal)*(1-smoothstep(.29,.4,rough));
            float3 mirror=probe(reflection,1.25);
            float hot=pow(saturate(dot(reflection,source)),180);
            float3 tinted=mirror*.004+float3(.76,.91,1)*smoothstep(.3,.95,1-facing)*.7;
            tinted+=2.25*hot+.42*pow(saturate(dot(reflection,normalize(float3(-.67,-.60,-.38)))),162);
            detailLight*=1-glass;
            glints=lerp(glints,tinted,glass);
        }
        if(region.x==2){
            float cotton=(1-smoothstep(.055,.2,max(original.r,original.b)-min(original.r,original.b)))*dress;
            detailLight*=.80+.16*incidence;
            detailLight+=albedo*cotton*occluded*(1-visible)*float3(.53,.50,.46);
            glints*=.76+.31*visible;
        }
        if(region.x==3){
            detailLight*=lerp(.43,.89,smoothstep(.09,.86,incidence*visible+.27*broad));
            glints*=.55+.28*visible;
        }
        linearColor=detailLight;
        glossy=glints;
    }
    if(shape.z==2 && !region.x){
        float k=visibility(v.world,normalize(v.normal));
        linearColor*=.79+.21*k;
        glossy*=.95+.05*k;
    }
    if(!agent){
        float3 direction1=normalize(float3(10,-66.03886,73)-v.world*24);
        float3 direction2=normalize(float3(20,-66.03886,73)-v.world*24);
        float3 overhead=normalize(direction1+direction2);
        float backlight=.5*(saturate(dot(n,direction1))+saturate(dot(n,direction2)));
        float front=saturate(dot(n,normalize(float3(-.32,-.85,-.44))));
        float top=1-smoothstep(-.60,.86,n.y);
        float3 bounce=lerp(float3(.16,.14,.13),float3(.38,.42,.51),top);
        float3 diffuse=bounce+min(ambient,.88)*.36+.76*front+2.61328*backlight;
        float3 f0=lerp(.035,albedo,saturate(metal));
        float3 F=f0+(1-f0)*pow(1-facing,5);
        float3 indirect=env*F*(1-.70*rough);
        float3 lit=albedo*diffuse*(1-.45*metal);
        float3 half1=normalize(view+direction1);
        float3 half2=normalize(view+direction2);
        float area=37.482834/198;
        float width=area*area+rough*rough*.57;
        float lobe=exp2(-max(0,1-dot(n,half1))*3.7/width)+exp2(-max(0,1-dot(n,half2))*3.7/width);
        float bandLight=exp2(-abs(reflection.z-overhead.z)*9.5/max(.1,rough)) * smoothstep(.28,.65,-reflection.y);
        float3 clearCoat=float3(.88,.94,1.0)*(lobe*.47+bandLight*.30)*(1-rough*.85);
        float3 specular=2.61328*clearCoat*(.53+.47*metal);
        float band=pow(saturate(1-abs(reflection.y+.935)*2.3),lerp(35,6,rough));
        specular+=float3(.78,.86,1)*band*(.06+.41*metal)*(1-rough);
        float amountOfShade=lerp(.16,1,ao*ao);
        linearColor=lit*amountOfShade;
        glossy=(indirect+specular)*ao;
        if(region.z){
            float3 dye=albedo;
            float density=dot(dye,float3(.213,.715,.072));
            float blue=step(dye.r,dye.b)*saturate((dye.b-dye.r)*3.6);
            float3 coating=lerp(dye,max(0,dye*1.22-density*.22),blue);
            float depth=lerp(.235,1.05,smoothstep(.012,.33,density));
            float brightness=smoothstep(.08,.36,density);
            coating*=lerp(1+brightness*float3(.11,.13,.17),float3(.62,.54,.68),blue);
            float3 diffusePaint=float3(.88,.966,1.12)*(.36+.71*front+2.4*backlight);
            linearColor=coating*depth*diffusePaint*amountOfShade;
            float3 glint=studioSpecular(view,n,overhead,max(.24,rough*.68),.027);
            float3 varnish=float3(.77,.87,1.09)*(glint*3.65+.61*bandLight);
            glossy=ao*(indirect*.28+varnish+edge*.034*top);
        }
        if(stage.z){
            linearColor*=lerp(float3(.36,.448,.57),float3(1.48,1.13,.86),amount);
            glossy*=lerp(.42,.71,amount);
        }
        if(stage.x){
            float3 sun=normalize(float3(.5627,-.5737,-.5950));
            float3 sunColor=float3(.9911,.7913,.5583)*2.254902;
            float3 spec=studioSpecular(view,n,sun,rough,lerp(.038,albedo,metal));
            float3 clear=studioSpecular(view,n,sun,.13+rough*.27,.041);
            float3 reflected=prefilter(reflection,rough*.69);
            float3 coatF=lerp(.033,.66,pow(1-facing,5));
            float3 sheen=lerp(F,coatF,.24);
            float3 reflectedLight=reflected*(sheen*2.4+coatF*.33);
            float3 diffuseLight=(.23+min(.44,ambient)*.38+sunColor*max(0,dot(n,sun))*.67);
            float3 polished=albedo*diffuseLight*.73;
            float3 highlight=(spec+clear*.28)*sunColor+reflectedLight;
            float blend=amount*saturate(metal*1.4);
            linearColor=lerp(linearColor,polished*amountOfShade,blend);
            glossy=lerp(glossy,highlight*ao,blend);
        }
        if(gamma || jewel || fade){
            float cloud=dot(albedo,float3(.2126,.7152,.0722));
            float depth=lerp(.59,1.45,smoothstep(.023,.22,cloud));
            linearColor*=lerp(1,depth,amount);
            if(!stage.x)glossy+=amount*(edge*.16+.09*band)*float3(.69,.85,1);
            if(gamma&&!stage.x){
                float stripTop=smoothstep(.55,.84,-reflection.y)*smoothstep(-.32,.10,reflection.z);
                float clear=saturate(.94-rough)*amount;
                glossy*=lerp(.80,1,amount);
                glossy+=(clear*stripTop*2.45+clear*lobe*1.14)*float3(.98,.99,1);
            }
        }
    }
    if(shape.z==5){
        bool skinSurface=inputs.x<0;
        float3 barn=normalize(float3(.008,-.639,.769));
        float3 keyDir=keyVector();
        float lightOcclusion=visibility(v.world,normalize(v.normal));
        float ndl=saturate(dot(n,keyDir));
        float backLight=saturate(dot(n,barn));
        float falloff=dot(n,normalize(float3(-.4,-.84,-.36)));
        float soft=saturate(falloff*.86+.14);
        float3 skyTint=float3(.76,.88,1.08);
        float3 horizon=skyTint*(.027+min(.49,ambient)*.33);
        float cavity=pow(saturate(ao),1.27);
        float3 direct=float3(.84,1,1.10)*(1.38*ndl+1.10*soft*soft);
        float3 indirect=horizon*.38+.048*fill;
        float3 surface=albedo;
        if(skinSurface) {
            float2 skinMap=normals.SampleBias(smoothTex,v.uv,-.45).ba;
            rough=skinMap.x;
            float wrap=.07+.22*skinMap.y;
            float transmission=saturate((dot(n,keyDir)+wrap)/(1+wrap));
            direct=float3(4.15,3.88,4.6)*pow(transmission,2.46);
            indirect=float3(.082,.055,.046)+min(ambient,.41)*.15;
            surface*=float3(1.14,1.02,.98);
        }
        float3 illumination=direct*(.055+.945*lightOcclusion)+indirect+backLight*2.7;
        linearColor=surface*illumination*(.04+.96*cavity);
        float grazing=pow(1-facing,5);
        float smoothness=1-rough;
        float3 F0=lerp(skinSurface?.029:.041-.014*cloth,albedo,metal);
        float3 f=F0+(max(F0,smoothness)-F0)*grazing;
        float3 radiance=env*f*(1.28-rough*.83);
        float polish=skinSurface?0:saturate(1.24-rough)*(1-metal);
        rough*=1-.31*polish*(1-cloth);
        if(!skinSurface)linearColor*=1-.28*(1-smoothstep(.009,.038,dot(albedo,.333)));
        float3 high=studioSpecular(view,n,keyDir,rough,F0)*float3(.81,.96,1.07);
        float3 glint=studioSpecular(view,n,barn,rough,F0)*float3(.78,.97,1);
        float fuzz=skinSurface?.06:(.055+.17*cloth)*textile[1].y;
        float3 sheen=skyTint*fuzz*grazing*(ndl*lightOcclusion+backLight);
        glossy=(radiance*.69+high*lightOcclusion*1.28+glint*2.82+sheen)*cavity;
        if(skinSurface)glossy*=.88;
        else{
            float woven=cloth*saturate(textile[2].x*.10);
            glossy*=1-.35*cloth;
            glossy+=skyTint*lightOcclusion*pow(ndl,3)*woven*.061*cavity;
        }
    }
    if(shape.z==4){
        bool bare=inputs.x<0;
        float3 topLight=keyVector();
        float top=saturate(dot(n,topLight));
        float soft=saturate(dot(n,normalize(float3(-.45,-.67,-.52))));
        float shade=visibility(v.world,n);
        float3 sky=float3(.78,.86,1)*(.16+min(.56,ambient)*.23+.79*soft)+.31*fill;
        float3 direct=top*2.42*(.15+.85*shade)+sky;
        if(!bare){
            float bounce=saturate(dot(n,normalize(float3(-.07,.83,-.76))));
            float softbox=saturate(dot(n,normalize(float3(.16,-.48,-.83))));
            float3 indirect=float3(.64,.74,1)*(.15+.14*softbox)+float3(.29,.27,.23)*bounce;
            float sheenScale=saturate(textile[1].y*.71);
            float fabricWeight=saturate(1-dot(albedo,float3(.25,.63,.12))*1.7);
            float energy=length(albedo);
            float ink=(1-.64*cloth)*fabricWeight;
            direct+=indirect*(.55+ink+sheenScale*.48)+float3(.95,.99,1)*(ink*(.29+.62*softbox)+.47*soft*sheenScale);
            direct+=float3(.97,1,1.2)*top*top*1.7;
            if(textile[3].w>0)direct*=1.04-.30*smoothstep(.25,.76,energy);
            else {
                float fiber=saturate((1-textile[1].y)*2.4)*cloth;
                float matte=smoothstep(.2,.6,energy);
                direct*=1-.14*fiber-.18*matte;
                direct*=1+.82*top*top;
            }
        }
        if(!bare) {
            float incident=dot(direct,float3(.2126,.7152,.0722));
            float excess=max(0,incident-1.18);
            float compressed=incident-excess+excess*.72/(.72+excess);
            direct*=compressed/max(.001,incident); // Preserve fabric contrast before the display shoulder.
        }
        linearColor=albedo*direct*(bare?.14+.86*ao*ao:.12+.88*pow(saturate(ao),.88));
        float fiber=bare?0:saturate((1-textile[1].y)*2.4)*cloth;
        float printed=bare?0:saturate(textile[2].x*.1);
        float weaveLight=lerp(.92+.12*top,.50+.40*top,printed);
        linearColor*=lerp(1,weaveLight,fiber);
        if(bare)linearColor*=float3(1.03,.91,.79);

        float3 specColor=lerp(.028-.015*cloth,albedo,metal);
        float3 specular=studioSpecular(view,n,topLight,rough,specColor);
        float fresnel=pow(1-facing,4);
        float3 margin=float3(.56,.72,1)*fresnel*top;
        float3 sheen=cloth*(.045+.20*textile[1].y)*margin;
        float3 brdf=studioSpecular(view,n,normalize(float3(-.52,-.75,-.53)),max(.47,rough),specColor);
        float3 glow=smoothstep(.12,.62,top)*pow(saturate(dot(n,normalize(view+topLight))),28)*float3(.065,.086,.15);
        float3 reflected=env*(specColor+.20*fresnel)*(.48-.26*rough);
        glossy=ao*(reflected+shade*(specular*2.3+sheen+.09*margin)+(bare?0:glow+brdf*(.56-.41*fiber)));
        glossy*=lerp(1,.49+.84*top,fiber);
    }
    if(shape.z==3){
        linearColor*=float3(1.66,1.52,1.23);
        glossy*=.82;
    }
    float3 hdr=shoulder(max(0,linearColor+glossy));
    base=shape.z==1?pow(hdr,1/2.2):srgb(hdr);
    float rim=pow(1-facing,3);
    float opacity=1;
    if(detail.w>0){
        float3 wave=.55+.45*cos(float3(0,2,4)+6.28*facing+v.world.y*4);
        float ripple=.65+.35*sin(v.uv.y*83+sin(v.uv.x*41+effect.z)*4+effect.z*2);
        if(detail.w==1)base=tint.rgb*(.21+.60*main+.27*fill+.13*facing);
        if(detail.w==2)base=tint.rgb;
        if(detail.w==3)base=tint.rgb*(.34+1.1*edge);
        if(detail.w==4)base=lerp(base,tint.rgb,saturate(3.4*rim));
        if(detail.w==5)base=lerp(tint.rgb,wave,.58)*(.71+.27*main);
        if(detail.w==6)base=tint.rgb*(.57+.6*ripple)+.12*rim;
        if(detail.w==7)base=lerp(base,tint.rgb,.34)+.24*env+.4*spec;
        opacity=tint.w*(detail.w==3?.69:1);
    }
    if(style.w>0){
        float strength=style.w==2?.62:style.w==4?rim:style.w==3?.1+rim*.78:.24+rim*.61;
        base=lerp(base,style.rgb,strength);
    }
    return float4(base,opacity);
}
