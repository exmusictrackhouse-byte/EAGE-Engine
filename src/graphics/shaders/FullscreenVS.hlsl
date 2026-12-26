struct VSOutput { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };
VSOutput main(uint vertexID : SV_VertexID)
{
    VSOutput o;
    float2 uv = float2((vertexID << 1) & 2, vertexID & 2);
    o.uv = uv;
    o.position = float4(uv * float2(2,-2) + float2(-1,1), 0.0, 1.0);
    return o;
}
