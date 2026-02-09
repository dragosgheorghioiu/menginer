#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(location = 0) out vec4 outColor;

layout(set = 1, binding = 0) uniform sampler2D texSampler;

layout(set = 1, binding = 1) uniform MaterialUBO {
    vec4 ambient;   // .xyz = Ka (Ambient Color), .w = d (Dissolve/Alpha)
    vec4 diffuse;   // .xyz = Kd (Diffuse Color), .w = Padding
    vec4 specular;  // .xyz = Ks (Specular Color), .w = Ns (Shininess)
} material;

void main() {
    vec4 texColor = texture(texSampler, fragTexCoord);

    vec3 finalColor = texColor.rgb * material.diffuse.rgb;

    float alpha = texColor.a * material.ambient.w;

    outColor = vec4(finalColor, alpha);
}
