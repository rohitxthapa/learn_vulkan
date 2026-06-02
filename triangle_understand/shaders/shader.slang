struct VSInput {
    float2 pos   : POSITION;
    float3 color : COLOR;
};

struct VSOutput {
    float4 color    : COLOR;
    float4 position : SV_Position;
};

[shader("vertex")]
VSOutput vertexMain(VSInput input) {
    VSOutput output;
    output.position = float4(input.pos, 0.0, 1.0);
    output.color    = float4(input.color, 1.0);
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput input) : SV_Target {
    return input.color;
}
