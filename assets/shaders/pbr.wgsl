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

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let normal = normalize(in.normal);
    let lightDirection1 = vec3f(0.5, -0.9, 0.1);
    let lightDirection2 = vec3f(0.2, 0.4, 0.3);
    let shading1 = max(0.0, dot(lightDirection1, normal));
    let shading2 = max(0.0, dot(lightDirection2, normal));
    let shading = shading1 + shading2;
    let color = vec3f(1.0, 1.0, 1.0) * shading * vec3f(
            uMaterialUniforms.baseColor.x,
            uMaterialUniforms.baseColor.y,
            uMaterialUniforms.baseColor.z,
        );
    return vec4f(color, 1.0);
}
