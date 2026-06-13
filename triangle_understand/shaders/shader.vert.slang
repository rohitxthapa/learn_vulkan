struct VSInput {
    float2 pos   : POSITION; // location 0
    float3 color : COLOR;    // location 1
};

struct VSOutput {
    float4 pos   : SV_Position;
    float3 color : COLOR;
};

[shader("vertex")]
VSOutput main(VSInput input) {
    VSOutput output;
    output.pos   = float4(input.pos, 0.0, 1.0);
    output.color = input.color;
    return output;
}
