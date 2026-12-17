// Host tests for RQES2ShaderBuilder free functions
// (reversed, not device-verified). Reversed externals
// (GetMobileEffectSetting, RQCaps, RQMaxBones) are
// stubbed weak; the unreversed external OS_SystemChip is
// stubbed strong. pixelSrc/vertexSrc are the real
// definitions from RQES2ShaderBuilderFree.cpp. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/Renderer/RQES2ShaderBuilderFree.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- stubs -------------------------------------------------------
static int32 g_chip = 0;
static int g_chipCalls;
int32 StubChip() asm("_Z13OS_SystemChipv");
int32 StubChip() {
    g_chipCalls++;
    return g_chip;
}

static int32 g_effect = 0;
static int g_effectCalls;
__attribute__((weak)) int32 StubEffect()
    asm("_Z22GetMobileEffectSettingv");
__attribute__((weak)) int32 StubEffect() {
    g_effectCalls++;
    return g_effect;
}

__attribute__((weak)) bool RQCaps[16] asm("RQCaps");
__attribute__((weak)) int32 RQMaxBones asm("RQMaxBones");

static bool Has(const char* src, const char* needle) {
    return std::strstr(src, needle) != nullptr;
}
static int Count(const char* src, const char* needle) {
    int n = 0;
    for (const char* p = src; (p = std::strstr(p, needle));
         p += std::strlen(needle))
        n++;
    return n;
}
static void ResetAll() {
    pixelSrc.Reset();
    vertexSrc.Reset();
    std::memset(RQCaps, 0, sizeof(RQCaps));
    RQMaxBones = 0;
    g_chip = 0;
    g_effect = 0;
    g_chipCalls = 0;
    g_effectCalls = 0;
}

int main() {
    // Layout pins (also in the header).
    CHECK(sizeof(ShaderCreator) == 0x2001);
    CHECK(sizeof(pixelSrc.shaderSrc) == 8193);

    // flags = 0: exact minimal shaders, no newline joins.
    ResetAll();
    BuildPixelSource(0);
    CHECK(g_chipCalls == 1);
    CHECK(std::string(pixelSrc.shaderSrc) ==
          "precision mediump float;void main(){lowp vec4 "
          "fcolor;fcolor = 0.0;gl_FragColor = fcolor;}");
    BuildVertexSource(0);
    CHECK(std::string(vertexSrc.shaderSrc) ==
          "#version 100\nprecision highp float;uniform mat4 "
          "ProjMatrix;uniform mat4 ViewMatrix;uniform mat4 "
          "ObjMatrix;attribute vec3 Position;attribute vec3 "
          "Normal;attribute vec4 GlobalColor;void main() {"
          "\tvec4 WorldPos = ObjMatrix * "
          "vec4(Position,1.0);\tvec4 ViewPos = ViewMatrix * "
          "WorldPos;\tgl_Position = ProjMatrix * ViewPos;}");

    // Builders do not reset: a second call appends again.
    BuildPixelSource(0);
    CHECK(Count(pixelSrc.shaderSrc,
                "precision mediump float;") == 2);
    // Reset clears only the first byte (stale bytes stay).
    pixelSrc.Reset();
    CHECK(pixelSrc.shaderSrc[0] == 0);
    CHECK(pixelSrc.shaderSrc[1] == 'r');

    // Pixel: diffuse + colour + fog + alpha modulate.
    ResetAll();
    BuildPixelSource(0x20 | 0x10 | 0x400 | 0x4);
    CHECK(Has(pixelSrc.shaderSrc,
              "uniform sampler2D Diffuse;"));
    CHECK(Has(pixelSrc.shaderSrc,
              "texture2D(Diffuse, Out_Tex0, -0.5)"));
    CHECK(Has(pixelSrc.shaderSrc, "fcolor *= Out_Color;"));
    CHECK(Has(pixelSrc.shaderSrc, "FogColor, Out_FogAmt"));
    CHECK(Has(pixelSrc.shaderSrc,
              "gl_FragColor.a *= AlphaModulate;"));
    // RQCaps[14] drops the -0.5 bias; bit 11 forces -1.5.
    ResetAll();
    RQCaps[14] = true;
    BuildPixelSource(0x20);
    CHECK(Has(pixelSrc.shaderSrc,
              "texture2D(Diffuse, Out_Tex0);"));
    ResetAll();
    RQCaps[14] = true;
    BuildPixelSource(0x20 | 0x800);
    CHECK(Has(pixelSrc.shaderSrc, "Out_Tex0, -1.5"));

    // Pixel env header: bit 6 picks Out_Tex1, else
    // Out_Refl; detail header only without the env mask.
    ResetAll();
    BuildPixelSource(0x40);
    CHECK(Has(pixelSrc.shaderSrc, "Out_Tex1;"));
    CHECK(Has(pixelSrc.shaderSrc,
              "texture2D(EnvMap, Out_Tex1).xyz"));
    ResetAll();
    BuildPixelSource(0x1000000);
    CHECK(Has(pixelSrc.shaderSrc, "Out_Refl;"));
    CHECK(Has(pixelSrc.shaderSrc, "ReflTexture"));
    ResetAll();
    BuildPixelSource(0x10000 | 0x10 | 0x20);
    CHECK(Has(pixelSrc.shaderSrc, "DetailTiling;"));
    CHECK(Has(pixelSrc.shaderSrc, "Out_Tex0.xy * "
                                   "DetailTiling"));

    // Pixel alpha test: chip 13 + diffuse flips the bit-9
    // line order and uses diffuseColor thresholds.
    ResetAll();
    g_chip = 13;
    BuildPixelSource(0x1 | 0x20 | 0x200);
    CHECK(Has(pixelSrc.shaderSrc, "/*ATBEGIN*/"
                                  "gl_FragColor.a = "
                                  "Out_Color.a;if "
                                  "(diffuseColor.a < 0.5)"));
    CHECK(Has(pixelSrc.shaderSrc, "/*ATEND*/}"));
    ResetAll();
    BuildPixelSource(0x1 | 0x200);
    CHECK(Has(pixelSrc.shaderSrc,
              "if (gl_FragColor.a < 0.5) { discard; }"
              "gl_FragColor.a = Out_Color.a;"));
    ResetAll();
    g_chip = 13;
    BuildPixelSource(0x1 | 0x800);
    CHECK(Has(pixelSrc.shaderSrc, "gl_FragColor.a < 0.8"));

    // Pixel specular/fog gate on RQCaps[8].
    ResetAll();
    BuildPixelSource(0x2000 | 0x40 | 0x400);
    CHECK(Has(pixelSrc.shaderSrc, "Out_Spec;"));
    CHECK(Has(pixelSrc.shaderSrc, "fcolor.xyz += Out_Spec;"));
    CHECK(Has(pixelSrc.shaderSrc, "FogColor, Out_FogAmt"));
    ResetAll();
    RQCaps[8] = true;
    BuildPixelSource(0x2000 | 0x40 | 0x400);
    CHECK(!Has(pixelSrc.shaderSrc, "fcolor.xyz += Out_Spec;"));
    CHECK(!Has(pixelSrc.shaderSrc, "FogColor, Out_FogAmt"));

    // Vertex: bones size from RQMaxBones * 3, w-bones bit.
    ResetAll();
    RQMaxBones = 64;
    BuildVertexSource(0x80);
    CHECK(Has(vertexSrc.shaderSrc,
              "uniform highp vec4 Bones[192];"));
    CHECK(Has(vertexSrc.shaderSrc, "BoneToLocal[3]"));
    CHECK(!Has(vertexSrc.shaderSrc, "BlendIndexArray.w"));
    ResetAll();
    RQMaxBones = 1;
    BuildVertexSource(0x180);
    CHECK(Has(vertexSrc.shaderSrc, "Bones[3];"));
    CHECK(Has(vertexSrc.shaderSrc, "BlendIndexArray.w*3+2"));

    // Vertex lighting + back light: effect is queried
    // even when the 0x1180 mask rejects the line (quirk).
    ResetAll();
    g_effect = 3;
    BuildVertexSource(0x2 | 0x2000);
    CHECK(g_effectCalls == 2); // header + lighting block
    CHECK(!Has(vertexSrc.shaderSrc, "DirBackLightDirection"));
    ResetAll();
    g_effect = 3;
    BuildVertexSource(0x2 | 0x2000 | 0x80);
    CHECK(Has(vertexSrc.shaderSrc,
              "uniform vec3 DirBackLightDirection;"));
    CHECK(Has(vertexSrc.shaderSrc,
              "DirBackLightDirection, WorldNormal"));

    // Vertex WorldNormal selection, incl. the missing
    // line when bit 1 and the env mask are both clear.
    ResetAll();
    BuildVertexSource(0x40);
    CHECK(Has(vertexSrc.shaderSrc,
              "vec3 WorldNormal = vec3(0.0, 0.0, 0.0);"));
    ResetAll();
    BuildVertexSource(0);
    CHECK(!Has(vertexSrc.shaderSrc, "WorldNormal"));
    ResetAll();
    BuildVertexSource(0x2 | 0x1 | 0x200 | 0x2000);
    CHECK(Has(vertexSrc.shaderSrc, "* 0.85;"));

    // Vertex texcoord expressions + NormalMatrix form.
    ResetAll();
    BuildVertexSource(0x20 | 0x40000);
    CHECK(Has(vertexSrc.shaderSrc, "attribute vec4 "
                                   "TexCoord0;"));
    CHECK(Has(vertexSrc.shaderSrc,
              "Out_Tex0 = TexCoord0.xy / TexCoord0.w;"));
    ResetAll();
    BuildVertexSource(0x20 | 0x20000 | 0x2000000);
    CHECK(Has(vertexSrc.shaderSrc,
              "Out_Tex0 = (NormalMatrix * vec3(TexCoord0 / "
              "512.0, 1.0)).xy;"));

    // Vertex colour name + clamp only on the lit path.
    ResetAll();
    BuildVertexSource(0x10 | 0x100000);
    CHECK(Has(vertexSrc.shaderSrc, "InterpColor = mix("));
    CHECK(Has(vertexSrc.shaderSrc, "Out_Color = InterpColor;"));
    CHECK(!Has(vertexSrc.shaderSrc, "clamp(Out_Color"));
    ResetAll();
    BuildVertexSource(0x2 | 0x10);
    CHECK(Has(vertexSrc.shaderSrc, "GlobalColor.w);"));
    CHECK(Has(vertexSrc.shaderSrc, "clamp(Out_Color"));

    // Vertex specular exponent from RQCaps[13], env and
    // bones variants; RQCaps[8] suppresses both.
    ResetAll();
    BuildVertexSource(0x2000 | 0x40);
    CHECK(Has(vertexSrc.shaderSrc, "10.0), 0.0) * "
                                   "EnvMapCoefficient"));
    ResetAll();
    RQCaps[13] = true;
    BuildVertexSource(0x2000 | 0x80);
    CHECK(Has(vertexSrc.shaderSrc, "5.0), 0.0) * 0.125;"));
    ResetAll();
    RQCaps[8] = true;
    BuildVertexSource(0x2000 | 0x40);
    CHECK(!Has(vertexSrc.shaderSrc, "specAmt"));

    if (failures == 0)
        std::printf("test_rq_es2_shader_builder_free: OK\n");
    return failures ? 1 : 0;
}
