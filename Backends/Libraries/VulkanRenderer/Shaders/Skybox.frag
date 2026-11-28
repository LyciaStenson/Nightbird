#version 450

layout(set = 0, binding = 6) uniform samplerCube skyboxSampler;

layout(location = 0) in vec3 fragDir;

layout(location = 0) out vec4 outColor;

void main()
{
	vec3 hdr = texture(skyboxSampler, fragDir).rgb;
	vec3 mapped = hdr / (1.0 + hdr);
	outColor = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
