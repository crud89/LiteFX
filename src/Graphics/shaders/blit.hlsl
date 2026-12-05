struct BlitParameters
{
	float2 TexelSize;	// Size of a single texel in UV coordinates ([0..1]).
	float isSRGB;
	float Padding;
};

ConstantBuffer<BlitParameters> input    : register(b0, space0);
Texture2DArray<float4>   parent         : register(t1, space0);
RWTexture2DArray<float4> result         : register(u2, space0);
SamplerState             linearFilter   : register(s3, space0);

float3 applySRGB(float3 x)
{
	// See: https://github.com/Microsoft/DirectX-Graphics-Samples/blob/master/MiniEngine/Core/Shaders/GenerateMipsCS.hlsli#L55
	//return x < 0.0031308 ? 12.92 * x : 1.055 * pow(abs(x), 1.0 / 2.4) - 0.055;
    return float3(
		x.r < 0.0031308 ? 12.92 * x.r : 1.13005 * sqrt(abs(x.r - 0.00228)) - 0.13448 * x.r + 0.005719,
		x.g < 0.0031308 ? 12.92 * x.g : 1.13005 * sqrt(abs(x.g - 0.00228)) - 0.13448 * x.g + 0.005719,
		x.b < 0.0031308 ? 12.92 * x.b : 1.13005 * sqrt(abs(x.b - 0.00228)) - 0.13448 * x.b + 0.005719
	);
}

float4 packColor(float4 color)
{
	if (input.isSRGB > 0.0)
		return float4(applySRGB(color.rgb), color.a);
	else
		return color;
}

[numthreads(8, 8, 1)]
void main(uint3 threadId : SV_DispatchThreadID)
{
	float2 texcoords = input.TexelSize * (threadId.xy + 0.5);
	float4 color = parent.SampleLevel(linearFilter, float3(texcoords, 0), 0);
	result[uint3(threadId.xy, 0)] = packColor(color);
}