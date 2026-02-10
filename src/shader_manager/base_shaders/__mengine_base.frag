#version 450

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
    vec3 cameraPos; 
    float pad0;
    vec3 lightPos;
    float pad1;
    vec3 lightColor;
    float pad2;
} ubo;

layout(set = 1, binding = 0) uniform sampler2D texSampler;

layout(set = 1, binding = 1) uniform MaterialUBO {
    vec4 ambient;   
    vec4 diffuse;   
    vec4 specular;
} material;

const float AMBIENT_STRENGTH = 0.5f; 

void main() {
    vec4 texColor = texture(texSampler, fragTexCoord);
    
    vec3 N = normalize(fragNormal);
    vec3 V = normalize(ubo.cameraPos - fragPos);
    vec3 L = normalize(ubo.lightPos - fragPos);

    vec3 ambient = material.ambient.rgb * AMBIENT_STRENGTH * ubo.lightColor;

    float diff = max(dot(N, L), 0.0f);
    vec3 diffuse = diff * material.diffuse.rgb * ubo.lightColor;

    vec3 H = normalize(L + V);
    float shininess = max(material.specular.w, 32.0f);
    float spec = pow(max(dot(N, H), 0.0f), shininess);
    
    vec3 specular = spec * material.specular.rgb * ubo.lightColor;

    vec3 lighting = (ambient + diffuse) * texColor.rgb + specular;

    outColor = vec4(lighting, 1.0);
}
