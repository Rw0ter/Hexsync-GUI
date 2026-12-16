Texture2D source : register(t0);
SamplerState filtering : register(s0);
struct Quad {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};
Quad VS(uint index:SV_VertexID) {
    Quad q;
    q.uv=float2((index<<1)&2,index&2);
    q.position=float4(q.uv*float2(2,-2)+float2(-1,1),0,1);
    return q;
}
float4 Blur(float2 uv,float2 delta) {
    float alpha=0,total=0;
    [unroll]for(int i=-10;i<=10;i++){
        float w=exp(-.042*i*i);
        alpha+=w*source.SampleLevel(filtering,uv+i*delta,0).a;
        total+=w;
    }
    return float4(1,1,1,alpha/total);
}
float4 Horizontal(Quad q):SV_TARGET { return Blur(q.uv,float2(1.0/480,0)); }
float4 Vertical(Quad q):SV_TARGET { return Blur(q.uv,float2(0,1.0/320)); }
