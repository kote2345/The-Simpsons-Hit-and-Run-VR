#version 450
#ifdef ENABLE_MULTIVIEW
#extension GL_EXT_multiview : require
#endif
layout(constant_id=0) const bool alphaTest=false;
layout(constant_id=1) const bool hdr=false;
layout(location=0) in vec4 colour;
layout(location=1) in vec2 uv;
layout(location=12) in vec3 viewNormalOut;
layout(location=0) out vec4 result;
layout(set=0,binding=0) uniform sampler2D diffuseTexture;
layout(set=2,binding=0) uniform sampler2DArray scene;
layout(set=1,binding=0,std140) uniform DrawConstants {
    mat4 modelview; vec4 materialColour; float alphaRef; int alphaCompare;
    vec4 ambientTerm; vec4 specularMaterial; vec4 fogColour; vec4 fogParams;
    vec4 tint; vec4 refraction; vec4 outputParams;
} draw;
void main() {
    vec4 surface=texture(diffuseTexture,uv)*colour;
    if(alphaTest && surface.a<draw.alphaRef) discard;
    vec2 size=vec2(textureSize(scene,0).xy);
    vec2 n=viewNormalOut.xy/max(length(viewNormalOut),0.0001);
    vec2 pixels=gl_FragCoord.xy+n*vec2(1,-1)*draw.refraction.x*size.y/480.0;
    vec2 coord=clamp(pixels,vec2(0.5),size-0.5)/size;
#ifdef ENABLE_MULTIVIEW
    float layer=float(gl_ViewIndex);
#else
    float layer=0.0;
#endif
    vec3 background=texture(scene,vec3(coord,layer)).rgb*draw.tint.rgb;
    if(hdr || draw.outputParams.x>0.5) surface.rgb=pow(max(surface.rgb,vec3(0)),vec3(2.2));
    result=vec4(mix(surface.rgb,background,clamp(draw.refraction.y,0.0,1.0)),1.0);
}
