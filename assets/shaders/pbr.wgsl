struct VertexInput {
    @location(0) position: vec3f,
    @location(1) normal: vec3f,
}

struct VertexOutput {
    @builtin(position) position: vec4f,
    @location(0) normal: vec3f,
    @location(1) worldPosition: vec3f,
}

struct CameraUniforms {
    projectionMatrix: mat4x4f,
    viewMatrix: mat4x4f,
    position: vec3f,
}

struct ObjectUniforms {
    modelMatrix: mat4x4f,
}

struct MaterialUniforms {
    baseColor: vec4f,
    metallic: f32,
    roughness: f32,
}

@group(0) @binding(0)
var<uniform> uCameraUniforms: CameraUniforms;
@group(1) @binding(0)
var<uniform> uObjectUniforms: ObjectUniforms;
@group(2) @binding(0)
var<uniform> uMaterialUniforms: MaterialUniforms;

@vertex
fn vs_main(in: VertexInput) -> VertexOutput {
    var out: VertexOutput;
    var position = vec4f(in.position, 1.0);

    position = uObjectUniforms.modelMatrix * position;
    out.worldPosition = position.xyz;

    position = uCameraUniforms.viewMatrix * position;
    position = uCameraUniforms.projectionMatrix * position;
    out.position = position;

    out.normal = normalize((uObjectUniforms.modelMatrix * vec4f(in.normal, 0.0)).xyz);

    return out;
}

const PI: f32 = 3.14159265359;

// GGX normal distribution function
fn distributionGGX(N: vec3f, H: vec3f, roughness: f32) -> f32 {
    let a = roughness * roughness;
    let a2 = a * a;
    let NdotH = max(dot(N, H), 0.0);
    let NdotH2 = NdotH * NdotH;

    let denominator = NdotH2 * (a2 - 1.0) + 1.0;

    return a2 / max(PI * denominator * denominator, 0.0001);
}

// Schlick-GGX geometry function
fn geometrySchlickGGX(NdotV: f32, roughness: f32) -> f32 {
    let r = roughness + 1.0;
    let k = (r * r) / 8.0;

    return NdotV / (NdotV * (1.0 - k) + k);
}

// Smith geometry function
fn geometrySmith(N: vec3f, V: vec3f, L: vec3f, roughness: f32) -> f32 {
    let NdotV = max(dot(N, V), 0.0);
    let NdotL = max(dot(N, L), 0.0);

    let ggxV = geometrySchlickGGX(NdotV, roughness);
    let ggxL = geometrySchlickGGX(NdotL, roughness);

    return ggxV * ggxL;
}

// Schlick Fresnel approximation
fn fresnelSchlick(cosTheta: f32, F0: vec3f) -> vec3f {
    return F0 + (vec3f(1.0) - F0) * pow(1.0 - clamp(cosTheta, 0.0, 1.0), 5.0);
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    // Surface properties
    let N = normalize(in.normal);
    let V = normalize(uCameraUniforms.position - in.worldPosition);

    let albedo = uMaterialUniforms.baseColor.rgb;
    let metallic = clamp(uMaterialUniforms.metallic, 0.0, 1.0);
    let roughness = clamp(uMaterialUniforms.roughness, 0.045, 1.0);

    // Static directional light
    // L points FROM the surface TOWARD the light.
    let L = normalize(vec3f(0.5, 0.9, -0.3));
    let H = normalize(V + L);

    let lightColor = vec3f(1.0, 1.0, 1.0);
    let lightIntensity = 3.0;
    let radiance = lightColor * lightIntensity;

    // Reflectance at normal incidence
    let F0 = mix(vec3f(0.04), albedo, metallic);

    // Cook-Torrance BRDF
    let NDF = distributionGGX(N, H, roughness);
    let G = geometrySmith(N, V, L, roughness);
    let F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    let numerator = NDF * G * F;
    let denominator = max(4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0), 0.0001);

    let specular = numerator / denominator;

    // Diffuse contribution
    let kS = F;
    let kD = (vec3f(1.0) - kS) * (1.0 - metallic);

    let NdotL = max(dot(N, L), 0.0);

    let Lo = (kD * albedo / PI + specular) * radiance * NdotL;

    // Simple ambient approximation
    let ambient = vec3f(0.03) * albedo * (1.0 - metallic);

    let color = ambient + Lo;

    return vec4f(color, uMaterialUniforms.baseColor.a);
}
