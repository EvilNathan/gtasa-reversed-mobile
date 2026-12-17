#include "RQES2ShaderBuilderFree.h"

#include <cstdio>
#include <cstring>

// BuildPixelSource / BuildVertexSource, reversed from
// libGTASA.so arm64 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the
// original are kept and noted in the header. Every
// AppendLine call site in the target is an snprintf into
// a 512-byte stack buffer followed by the inlined
// strcat; APPEND_LINE reproduces that pair exactly
// (INFERENSI: a macro in the original, since the
// snprintf and the AppendLine share one DWARF line).

namespace ext {
int32 OS_SystemChip() asm("_Z13OS_SystemChipv"); // 0x32154C
int32 GetMobileEffectSetting()
    asm("_Z22GetMobileEffectSettingv");        // 0x70AD80
extern bool RQCaps[16] asm("RQCaps");          // 0x896130
extern int32 RQMaxBones asm("RQMaxBones");     // 0x896140
} // namespace ext

ShaderCreator pixelSrc;
ShaderCreator vertexSrc;

#define APPEND_LINE(src, ...)                                      \
    do {                                                           \
        char tmp[512];                                             \
        std::snprintf(tmp, sizeof(tmp), __VA_ARGS__);              \
        (src).AppendLine(tmp);                                     \
    } while (0)

// 0x263618 (:50). See header for quirks.
void BuildPixelSource(uint32 flags) {
    const int32 chip = ext::OS_SystemChip();
    APPEND_LINE(pixelSrc, "precision mediump float;");
    if (flags & 0x20) {
        APPEND_LINE(pixelSrc, "uniform sampler2D Diffuse;");
        APPEND_LINE(pixelSrc, "varying mediump vec2 Out_Tex0;");
    }
    if (flags & 0x01000040) {
        APPEND_LINE(pixelSrc, "uniform sampler2D EnvMap;");
        APPEND_LINE(pixelSrc,
                    "uniform lowp float EnvMapCoefficient;");
        if (flags & 0x40)
            APPEND_LINE(pixelSrc,
                        "varying mediump vec2 Out_Tex1;");
        else
            APPEND_LINE(pixelSrc,
                        "varying mediump vec3 Out_Refl;");
    } else if (flags & 0x10000) {
        APPEND_LINE(pixelSrc, "uniform sampler2D EnvMap;");
        APPEND_LINE(pixelSrc, "uniform float DetailTiling;");
    }
    if (flags & 0x400) {
        APPEND_LINE(pixelSrc,
                    "varying mediump float Out_FogAmt;");
        APPEND_LINE(pixelSrc, "uniform lowp vec3 FogColor;");
    }
    const uint32 color = flags & 0x12;
    if (color)
        APPEND_LINE(pixelSrc, "varying lowp vec4 Out_Color;");
    const uint32 spec = flags & 0x010001C0;
    if ((flags & 0x2000) && spec)
        APPEND_LINE(pixelSrc, "varying lowp vec3 Out_Spec;");
    if (flags & 0x4)
        APPEND_LINE(pixelSrc,
                    "uniform lowp float AlphaModulate;");
    if (flags & 0x80000) {
        APPEND_LINE(pixelSrc,
                    "varying mediump vec2 Out_WaterDetail;");
        APPEND_LINE(pixelSrc,
                    "varying mediump vec2 Out_WaterDetail2;");
        APPEND_LINE(pixelSrc,
                    "varying mediump float Out_WaterAlphaBlend;");
    }
    APPEND_LINE(pixelSrc, "void main()");
    APPEND_LINE(pixelSrc, "{");
    APPEND_LINE(pixelSrc, "lowp vec4 fcolor;");
    if (!(flags & 0x20)) {
        if (color)
            APPEND_LINE(pixelSrc, "fcolor = Out_Color;");
        else
            APPEND_LINE(pixelSrc, "fcolor = 0.0;");
    } else {
        if (flags & 0x800)
            APPEND_LINE(pixelSrc,
                        "lowp vec4 diffuseColor = "
                        "texture2D(Diffuse, Out_Tex0, -1.5);");
        else if (ext::RQCaps[14])
            APPEND_LINE(pixelSrc,
                        "lowp vec4 diffuseColor = "
                        "texture2D(Diffuse, Out_Tex0);");
        else
            APPEND_LINE(pixelSrc,
                        "lowp vec4 diffuseColor = "
                        "texture2D(Diffuse, Out_Tex0, -0.5);");
        APPEND_LINE(pixelSrc, "fcolor = diffuseColor;");
        if (color && !(flags & 0x10000))
            APPEND_LINE(pixelSrc, "fcolor *= Out_Color;");
        if (color && (flags & 0x10000) && (flags & 0x80000)) {
            APPEND_LINE(pixelSrc,
                        "float waterDetail = texture2D(EnvMap, "
                        "Out_WaterDetail, -1.0).x + "
                        "texture2D(EnvMap, Out_WaterDetail2, "
                        "-1.0).x;");
            APPEND_LINE(pixelSrc,
                        "fcolor *= vec4(Out_Color.xyz * "
                        "waterDetail * 1.1, Out_Color.w);");
            APPEND_LINE(pixelSrc,
                        "fcolor.a += Out_WaterAlphaBlend;");
        } else if (color && (flags & 0x10000)) {
            APPEND_LINE(pixelSrc,
                        "fcolor *= vec4(Out_Color.xyz * "
                        "texture2D(EnvMap, Out_Tex0.xy * "
                        "DetailTiling, -0.5).xyz * 2.0, "
                        "Out_Color.w);");
        } else if (flags & 0x80000) {
            APPEND_LINE(pixelSrc,
                        "fcolor.a += Out_WaterAlphaBlend;");
        }
    }
    if (flags & 0x40)
        APPEND_LINE(pixelSrc,
                    "fcolor.xyz = mix(fcolor.xyz, "
                    "texture2D(EnvMap, Out_Tex1).xyz, "
                    "EnvMapCoefficient);");
    if (flags & 0x1000000) {
        APPEND_LINE(pixelSrc,
                    "vec2 ReflPos = normalize(Out_Refl.xy) * "
                    "(Out_Refl.z * 0.5 + 0.5);");
        APPEND_LINE(pixelSrc,
                    "ReflPos = (ReflPos * vec2(0.5,0.5)) + "
                    "vec2(0.5,0.5);");
        APPEND_LINE(pixelSrc,
                    "lowp vec4 ReflTexture =  "
                    "texture2D(EnvMap, ReflPos);");
        APPEND_LINE(pixelSrc,
                    "fcolor.xyz = mix(fcolor.xyz,"
                    "ReflTexture.xyz, EnvMapCoefficient);");
        APPEND_LINE(pixelSrc,
                    "fcolor.w += ReflTexture.b * 0.125;");
    }
    bool noFog = !ext::RQCaps[8];
    if (spec && (flags & 0x2000) && noFog) {
        APPEND_LINE(pixelSrc, "fcolor.xyz += Out_Spec;");
        noFog = !ext::RQCaps[8]; // re-read (quirk kept)
    }
    if (noFog && (flags & 0x400))
        APPEND_LINE(pixelSrc,
                    "fcolor.xyz = mix(fcolor.xyz, FogColor, "
                    "Out_FogAmt);");
    if (flags & 0x4000000)
        APPEND_LINE(pixelSrc, "fcolor.xyz += fcolor.xyz * 0.5;");
    APPEND_LINE(pixelSrc, "gl_FragColor = fcolor;");
    if (flags & 0x1) {
        APPEND_LINE(pixelSrc, "/*ATBEGIN*/");
        if (chip == 13 && (flags & 0x20)) {
            if (flags & 0x800)
                APPEND_LINE(pixelSrc,
                            "if (diffuseColor.a < 0.8) { "
                            "discard; }");
            else if (flags & 0x200) {
                APPEND_LINE(pixelSrc,
                            "gl_FragColor.a = Out_Color.a;");
                APPEND_LINE(pixelSrc,
                            "if (diffuseColor.a < 0.5) { "
                            "discard; }");
            } else
                APPEND_LINE(pixelSrc,
                            "if (diffuseColor.a < 0.2) { "
                            "discard; }");
        } else {
            if (flags & 0x800)
                APPEND_LINE(pixelSrc,
                            "if (gl_FragColor.a < 0.8) { "
                            "discard; }");
            else if (flags & 0x200) {
                APPEND_LINE(pixelSrc,
                            "if (gl_FragColor.a < 0.5) { "
                            "discard; }");
                APPEND_LINE(pixelSrc,
                            "gl_FragColor.a = Out_Color.a;");
            } else
                APPEND_LINE(pixelSrc,
                            "if (gl_FragColor.a < 0.2) { "
                            "discard; }");
        }
        APPEND_LINE(pixelSrc, "/*ATEND*/");
    }
    if (flags & 0x4)
        APPEND_LINE(pixelSrc,
                    "gl_FragColor.a *= AlphaModulate;");
    APPEND_LINE(pixelSrc, "}");
}

// 0x263DBC (:189). See header for quirks.
void BuildVertexSource(uint32 flags) {
    APPEND_LINE(vertexSrc, "#version 100\n");
    APPEND_LINE(vertexSrc, "precision highp float;");
    APPEND_LINE(vertexSrc, "uniform mat4 ProjMatrix;");
    APPEND_LINE(vertexSrc, "uniform mat4 ViewMatrix;");
    APPEND_LINE(vertexSrc, "uniform mat4 ObjMatrix;");
    if (flags & 0x2) {
        APPEND_LINE(vertexSrc,
                    "uniform lowp vec3 AmbientLightColor;");
        APPEND_LINE(vertexSrc,
                    "uniform lowp vec4 MaterialEmissive;");
        APPEND_LINE(vertexSrc,
                    "uniform lowp vec4 MaterialAmbient;");
        APPEND_LINE(vertexSrc,
                    "uniform lowp vec4 MaterialDiffuse;");
        if (flags & 0x2000) {
            APPEND_LINE(vertexSrc,
                        "uniform lowp vec3 "
                        "DirLightDiffuseColor;");
            APPEND_LINE(vertexSrc,
                        "uniform vec3 DirLightDirection;");
            // Called before the mask check (quirk kept).
            const int32 effect = ext::GetMobileEffectSetting();
            if ((flags & 0x1180) && effect == 3)
                APPEND_LINE(vertexSrc,
                            "uniform vec3 "
                            "DirBackLightDirection;");
        }
        if (flags & 0x4000) {
            APPEND_LINE(vertexSrc,
                        "uniform lowp vec3 "
                        "DirLight2DiffuseColor;");
            APPEND_LINE(vertexSrc,
                        "uniform vec3 DirLight2Direction;");
        }
        if (flags & 0x8000) {
            APPEND_LINE(vertexSrc,
                        "uniform lowp vec3 "
                        "DirLight3DiffuseColor;");
            APPEND_LINE(vertexSrc,
                        "uniform vec3 DirLight3Direction;");
        }
    }
    APPEND_LINE(vertexSrc, "attribute vec3 Position;");
    APPEND_LINE(vertexSrc, "attribute vec3 Normal;");
    if (flags & 0x20) {
        if (flags & 0x40000)
            APPEND_LINE(vertexSrc, "attribute vec4 TexCoord0;");
        else
            APPEND_LINE(vertexSrc, "attribute vec2 TexCoord0;");
    }
    APPEND_LINE(vertexSrc, "attribute vec4 GlobalColor;");
    const uint32 bones = flags & 0x180;
    if (bones) {
        APPEND_LINE(vertexSrc, "attribute vec4 BoneWeight;");
        APPEND_LINE(vertexSrc, "attribute vec4 BoneIndices;");
        APPEND_LINE(vertexSrc,
                    "uniform highp vec4 Bones[%d];",
                    ext::RQMaxBones * 3);
    }
    if (flags & 0x20)
        APPEND_LINE(vertexSrc,
                    "varying mediump vec2 Out_Tex0;");
    if (flags & 0x2000000)
        APPEND_LINE(vertexSrc, "uniform mat3 NormalMatrix;");
    const uint32 env = flags & 0x01000040;
    if (env) {
        if (flags & 0x40)
            APPEND_LINE(vertexSrc,
                        "varying mediump vec2 Out_Tex1;");
        else
            APPEND_LINE(vertexSrc,
                        "varying mediump vec3 Out_Refl;");
        APPEND_LINE(vertexSrc,
                    "uniform lowp float EnvMapCoefficient;");
    }
    if (flags & 0x018807C0)
        APPEND_LINE(vertexSrc, "uniform vec3 CameraPosition;");
    if (flags & 0x400) {
        APPEND_LINE(vertexSrc,
                    "varying mediump float Out_FogAmt;");
        APPEND_LINE(vertexSrc, "uniform vec3 FogDistances;");
    }
    if (flags & 0x80000) {
        APPEND_LINE(vertexSrc, "uniform vec3 WaterSpecs;");
        APPEND_LINE(vertexSrc,
                    "varying mediump vec2 Out_WaterDetail;");
        APPEND_LINE(vertexSrc,
                    "varying mediump vec2 Out_WaterDetail2;");
        APPEND_LINE(vertexSrc,
                    "varying mediump float "
                    "Out_WaterAlphaBlend;");
    }
    if (flags & 0x100000) {
        APPEND_LINE(vertexSrc, "attribute vec4 Color2;");
        APPEND_LINE(vertexSrc,
                    "uniform lowp float ColorInterp;");
    }
    const uint32 color = flags & 0x12;
    if (color)
        APPEND_LINE(vertexSrc, "varying lowp vec4 Out_Color;");
    if ((flags & 0x2000) && (flags & 0x010001C0))
        APPEND_LINE(vertexSrc, "varying lowp vec3 Out_Spec;");
    APPEND_LINE(vertexSrc, "void main() {");
    if (bones) {
        APPEND_LINE(vertexSrc,
                    "\tivec4 BlendIndexArray = "
                    "ivec4(BoneIndices);");
        APPEND_LINE(vertexSrc, "\tmat4 BoneToLocal;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[0] = "
                    "Bones[BlendIndexArray.x*3] * "
                    "BoneWeight.x;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[1] = "
                    "Bones[BlendIndexArray.x*3+1] * "
                    "BoneWeight.x;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[2] = "
                    "Bones[BlendIndexArray.x*3+2] * "
                    "BoneWeight.x;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[3] = "
                    "vec4(0.0,0.0,0.0,1.0);");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[0] += "
                    "Bones[BlendIndexArray.y*3] * "
                    "BoneWeight.y;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[1] += "
                    "Bones[BlendIndexArray.y*3+1] * "
                    "BoneWeight.y;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[2] += "
                    "Bones[BlendIndexArray.y*3+2] * "
                    "BoneWeight.y;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[0] += "
                    "Bones[BlendIndexArray.z*3] * "
                    "BoneWeight.z;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[1] += "
                    "Bones[BlendIndexArray.z*3+1] * "
                    "BoneWeight.z;");
        APPEND_LINE(vertexSrc,
                    "\tBoneToLocal[2] += "
                    "Bones[BlendIndexArray.z*3+2] * "
                    "BoneWeight.z;");
        if (flags & 0x100) {
            APPEND_LINE(vertexSrc,
                        "\tBoneToLocal[0] += "
                        "Bones[BlendIndexArray.w*3] * "
                        "BoneWeight.w;");
            APPEND_LINE(vertexSrc,
                        "\tBoneToLocal[1] += "
                        "Bones[BlendIndexArray.w*3+1] * "
                        "BoneWeight.w;");
            APPEND_LINE(vertexSrc,
                        "\tBoneToLocal[2] += "
                        "Bones[BlendIndexArray.w*3+2] * "
                        "BoneWeight.w;");
        }
        APPEND_LINE(vertexSrc,
                    "\tvec4 WorldPos = ObjMatrix * "
                    "(vec4(Position,1.0) * BoneToLocal);");
    } else {
        APPEND_LINE(vertexSrc,
                    "\tvec4 WorldPos = ObjMatrix * "
                    "vec4(Position,1.0);");
    }
    if (flags & 0x800000) {
        APPEND_LINE(vertexSrc,
                    "    vec3 ReflVector = WorldPos.xyz - "
                    "CameraPosition.xyz;");
        APPEND_LINE(vertexSrc,
                    "\tvec3 ReflPos = normalize(ReflVector);");
        APPEND_LINE(vertexSrc,
                    "    ReflPos.xy = normalize(ReflPos.xy) "
                    "* (ReflPos.z * 0.5 + 0.5);");
        APPEND_LINE(vertexSrc,
                    "\tgl_Position = vec4(ReflPos.xy, "
                    "length(ReflVector) * 0.002, 1.0);");
    } else {
        APPEND_LINE(vertexSrc,
                    "\tvec4 ViewPos = ViewMatrix * WorldPos;");
        APPEND_LINE(vertexSrc,
                    "\tgl_Position = ProjMatrix * ViewPos;");
    }
    if ((flags & 0x2) && (flags & 0x201) == 0x201 &&
        (flags & 0xE000))
        APPEND_LINE(vertexSrc,
                    "vec3 WorldNormal = normalize(vec3("
                    "WorldPos.xy - CameraPosition.xy, "
                    "0.0001)) * 0.85;");
    else if (!(flags & 0x2) && env)
        APPEND_LINE(vertexSrc,
                    "vec3 WorldNormal = vec3(0.0, 0.0, 0.0);");
    else if (flags & 0x2) {
        if (bones)
            APPEND_LINE(vertexSrc,
                        "vec3 WorldNormal = mat3(ObjMatrix) "
                        "* (Normal * mat3(BoneToLocal));");
        else
            APPEND_LINE(vertexSrc,
                        "vec3 WorldNormal = (ObjMatrix * "
                        "vec4(Normal,0.0)).xyz;");
    }
    if (!ext::RQCaps[8] && (flags & 0x400))
        APPEND_LINE(vertexSrc,
                    "Out_FogAmt = clamp((length(WorldPos.xyz "
                    "- CameraPosition.xyz) - "
                    "FogDistances.x) * FogDistances.z, 0.0, "
                    "0.90);");
    if (flags & 0x20) {
        char texCoord[256];
        // The expression is the format string (quirk kept).
        if (flags & 0x40000)
            std::snprintf(texCoord, sizeof(texCoord),
                          "TexCoord0.xy / TexCoord0.w");
        else if (flags & 0x20000)
            std::snprintf(texCoord, sizeof(texCoord),
                          "TexCoord0 / 512.0");
        else
            std::snprintf(texCoord, sizeof(texCoord),
                          "TexCoord0");
        if (flags & 0x2000000)
            APPEND_LINE(vertexSrc,
                        "Out_Tex0 = (NormalMatrix * vec3(%s, "
                        "1.0)).xy;",
                        texCoord);
        else
            APPEND_LINE(vertexSrc, "Out_Tex0 = %s;", texCoord);
    }
    if (env) {
        APPEND_LINE(vertexSrc,
                    "vec3 reflVector = normalize("
                    "WorldPos.xyz - CameraPosition.xyz);");
        APPEND_LINE(vertexSrc,
                    "reflVector = reflVector - 2.0 * "
                    "dot(reflVector, WorldNormal) * "
                    "WorldNormal;");
        if (flags & 0x1000000)
            APPEND_LINE(vertexSrc, "Out_Refl = reflVector;");
        else
            APPEND_LINE(vertexSrc,
                        "Out_Tex1 = vec2(length("
                        "reflVector.xy), (reflVector.z * "
                        "0.5) + 0.25);");
    }
    char colorName[512];
    if (flags & 0x100000) {
        APPEND_LINE(vertexSrc,
                    "lowp vec4 InterpColor = "
                    "mix(GlobalColor, Color2, ColorInterp);");
        std::strcpy(colorName, "InterpColor");
    } else {
        std::strcpy(colorName, "GlobalColor");
    }
    if (flags & 0x2) {
        APPEND_LINE(vertexSrc, "vec3 Out_LightingColor;");
        if (!(flags & 0x8))
            APPEND_LINE(vertexSrc,
                        "Out_LightingColor = "
                        "AmbientLightColor * "
                        "MaterialAmbient.xyz + "
                        "MaterialEmissive.xyz;");
        else if (flags & 0x200)
            APPEND_LINE(vertexSrc,
                        "Out_LightingColor = "
                        "AmbientLightColor * "
                        "MaterialAmbient.xyz * 1.5;");
        else
            APPEND_LINE(vertexSrc,
                        "Out_LightingColor = "
                        "AmbientLightColor * "
                        "MaterialAmbient.xyz + %s.xyz;",
                        colorName);
        if (flags & 0xE000) {
            if (flags & 0x2000) {
                // Called before the mask check (quirk).
                const int32 effect =
                    ext::GetMobileEffectSetting();
                if ((flags & 0x1180) && effect == 3)
                    APPEND_LINE(vertexSrc,
                                "Out_LightingColor += "
                                "(max(dot(DirLightDirection, "
                                "WorldNormal), 0.0) + "
                                "max(dot("
                                "DirBackLightDirection, "
                                "WorldNormal), 0.0)) * "
                                "DirLightDiffuseColor;");
                else
                    APPEND_LINE(vertexSrc,
                                "Out_LightingColor += "
                                "max(dot(DirLightDirection, "
                                "WorldNormal), 0.0) * "
                                "DirLightDiffuseColor;");
            }
            if (flags & 0x4000)
                APPEND_LINE(vertexSrc,
                            "Out_LightingColor += "
                            "max(dot(DirLight2Direction, "
                            "WorldNormal), 0.0) * "
                            "DirLight2DiffuseColor;");
            if (flags & 0x8000)
                APPEND_LINE(vertexSrc,
                            "Out_LightingColor += "
                            "max(dot(DirLight3Direction, "
                            "WorldNormal), 0.0) * "
                            "DirLight3DiffuseColor;");
        }
    }
    if (color) {
        if (!(flags & 0x2)) {
            APPEND_LINE(vertexSrc, "Out_Color = %s;",
                        colorName);
        } else if (flags & 0x10) {
            APPEND_LINE(vertexSrc,
                        "Out_Color = vec4(("
                        "Out_LightingColor.xyz + %s.xyz * "
                        "1.5) * MaterialDiffuse.xyz, "
                        "(MaterialAmbient.w) * %s.w);",
                        colorName, colorName);
            APPEND_LINE(vertexSrc,
                        "Out_Color = clamp(Out_Color, 0.0, "
                        "1.0);");
        } else {
            APPEND_LINE(vertexSrc,
                        "Out_Color = vec4(Out_LightingColor "
                        "* MaterialDiffuse.xyz, "
                        "MaterialAmbient.w * %s.w);",
                        colorName);
            APPEND_LINE(vertexSrc,
                        "Out_Color = clamp(Out_Color, 0.0, "
                        "1.0);");
        }
    }
    if (!ext::RQCaps[8] && (flags & 0x2000)) {
        if (env) {
            APPEND_LINE(vertexSrc,
                        "float specAmt = max(pow(dot("
                        "reflVector, DirLightDirection), "
                        "%.1f), 0.0) * EnvMapCoefficient * "
                        "2.0;",
                        ext::RQCaps[13] ? 9.0 : 10.0);
            APPEND_LINE(vertexSrc,
                        "Out_Spec = specAmt * "
                        "DirLightDiffuseColor;");
        } else if (bones) {
            APPEND_LINE(vertexSrc,
                        "vec3 reflVector = normalize("
                        "WorldPos.xyz - "
                        "CameraPosition.xyz);");
            APPEND_LINE(vertexSrc,
                        "reflVector = reflVector - 2.0 * "
                        "dot(reflVector, WorldNormal) * "
                        "WorldNormal;");
            APPEND_LINE(vertexSrc,
                        "float specAmt = max(pow(dot("
                        "reflVector, DirLightDirection), "
                        "%.1f), 0.0) * 0.125;",
                        ext::RQCaps[13] ? 5.0 : 4.0);
            APPEND_LINE(vertexSrc,
                        "Out_Spec = specAmt * "
                        "DirLightDiffuseColor;");
        }
    }
    if (flags & 0x80000) {
        APPEND_LINE(vertexSrc,
                    "Out_WaterDetail = (Out_Tex0 * 4.0) + "
                    "vec2(WaterSpecs.x * -0.3, WaterSpecs.x "
                    "* 0.21);");
        APPEND_LINE(vertexSrc,
                    "Out_WaterDetail2 = (Out_Tex0 * -8.0) + "
                    "vec2(WaterSpecs.x * 0.12, WaterSpecs.x "
                    "* -0.05);");
        APPEND_LINE(vertexSrc,
                    "Out_WaterAlphaBlend = distance("
                    "WorldPos.xy, CameraPosition.xy) * "
                    "WaterSpecs.y;");
    }
    APPEND_LINE(vertexSrc, "}");
}

#undef APPEND_LINE
