#version 450

layout(set = 0, binding = 6) uniform samplerCube skyboxSampler;

layout(location = 0) in vec3 fragDir;

layout(location = 0) out vec4 outColor;

vec3 LinearToSRGB(vec3 c)
{
	vec3 lo = c * 12.92;
	vec3 hi = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;
	return mix(lo, hi, step(vec3(0.0031308), c));
}

void main()
{
	vec3 dir = fragDir;
	dir.z = -dir.z;
	vec3 hdr = texture(skyboxSampler, dir).rgb;
	outColor = vec4(LinearToSRGB(clamp(hdr, 0.0, 1.0)), 1.0);
}
