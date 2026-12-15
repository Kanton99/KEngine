struct VSInput{
	float2 inPosition;
	float3 inColor;
	float2 inTexCoord;
}

struct UniformBuffer{
	float4x4 model, view, proj;
}
ConstantBuffer<UniformBuffer> ubo;

struct VertextOutput{
	float4 sv_position : SV_Position;
  float3 color;
	float2 fragTexCoord;
};

[shader("vertex")]
VertextOutput vertMain(VSInput input){
	VertextOutput output;
	output.sv_position = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(input.inPosition,0.0,1.0))));
  output.color = input.inColor;
	output.fragTexCoord = input.inTexCoord;
	return output;
}
Sampler2D texture;
[shader("fragment")]
float4 fragMain(VertextOutput inVert) : SV_Target{
	return texture.Sample(inVert.fragTexCoord);
}
