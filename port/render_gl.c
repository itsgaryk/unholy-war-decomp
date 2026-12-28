/*
 * Draws with OpenGL 3.3. DECOMP-302 owns this file with draw_list.c and renderer.h.
 *
 * Colours have 5 bits, as on the console. The picture stores them times 8 in bytes, and the bits
 * below are left over from blending. They are cut off when the picture is shown, which gives the
 * same result as cutting them off after each step. Dithering has the console's pattern in the
 * finer pixels of the picture, where it is hardly seen as such.
 */
#include <stddef.h>

#include "host.h"
#include "renderer.h"

#define GL_GLEXT_PROTOTYPES /* only for the types: the functions come from the system at run time */
#include <SDL3/SDL_opengl.h>

#define MAX_VERTICES 0x3000
#define MAX_SCALE 8

#define GL_FUNCTIONS(X)                                                                       \
    X(ActiveTexture) X(AttachShader) X(BindBuffer) X(BindFragDataLocationIndexed)             \
    X(BindFramebuffer) X(BindTexture) X(BindVertexArray) X(BlendEquation) X(BlendFunc)        \
    X(BlitFramebuffer) X(BufferData) X(CheckFramebufferStatus) X(Clear) X(ClearColor)         \
    X(CompileShader) X(CreateProgram) X(CreateShader) X(DeleteFramebuffers)                   \
    X(DeleteTextures) X(Disable) X(DrawArrays) X(Enable) X(EnableVertexAttribArray)           \
    X(FramebufferTexture2D) X(GenBuffers) X(GenFramebuffers) X(GenTextures)                   \
    X(GenVertexArrays) X(GetProgramInfoLog) X(GetProgramiv) X(GetShaderInfoLog)               \
    X(GetShaderiv) X(GetString) X(GetUniformLocation) X(LinkProgram) X(PixelStorei)           \
    X(ReadPixels) X(Scissor) X(ShaderSource) X(TexImage2D) X(TexParameteri) X(TexSubImage2D)  \
    X(Uniform1i) X(Uniform4i) X(UseProgram) X(VertexAttribIPointer) X(VertexAttribPointer)    \
    X(Viewport)

#define DECLARE_FUNCTION(name) __typeof__(gl##name) *name;
static struct {
    GL_FUNCTIONS(DECLARE_FUNCTION)
} g_gl;

/* What a pass over the waiting triangles draws. Subtracting needs another setting than all else. */
enum { PASS_ALL, PASS_SOLID, PASS_BLENDED };

static GLuint g_vram;
static GLuint g_picture;
static GLuint g_pictureTarget;
static s32 g_scale; /* the picture's pixels for one of the console's, in each direction */
static GLuint g_drawProgram;
static GLint g_passUniform;
static GLuint g_showProgram;
static GLint g_areaUniform;
static GLint g_viewUniform;
static GLint g_scaleUniform;
static GLint g_pictureUniform;
static GLuint g_drawArray;
static GLuint g_showArray;

static RenderVertex g_vertices[MAX_VERTICES];
static s32 g_vertexCount;
static s32 g_subtract; /* the waiting triangles are all subtracted */
static s32 g_clip[4];

static const char g_drawVertexShader[] =
    "#version 330 core\n"
    "layout(location = 0) in vec2 place;\n"
    "layout(location = 1) in vec2 texturePlace;\n"
    "layout(location = 2) in uvec4 colorAndFlags;\n"
    "layout(location = 3) in uvec2 pageAndClut;\n"
    "layout(location = 4) in uvec4 limits;\n"
    "layout(location = 5) in uvec4 window;\n"
    "out vec2 uv;\n"
    "out vec3 color;\n"
    "flat out int flags;\n"
    "flat out ivec2 pageClut;\n"
    "flat out ivec4 uvLimits;\n"
    "flat out ivec4 uvWindow;\n"
    "void main() {\n"
    "    gl_Position = vec4(place / vec2(160.0, 240.0) - 1.0, 0.0, 1.0);\n"
    "    uv = texturePlace;\n"
    "    color = vec3(colorAndFlags.rgb);\n"
    "    flags = int(colorAndFlags.a);\n"
    "    pageClut = ivec2(pageAndClut);\n"
    "    uvLimits = ivec4(limits);\n"
    "    uvWindow = ivec4(window);\n"
    "}\n";

/* result is added to the picture's colour times keep, or subtracted from it. Halves are kept a
 * little below 0.5, so that the full 255 becomes 127 and not 128, which would be a step
 * brighter. */
static const char g_drawFragmentShader[] =
    "#version 330 core\n"
    "uniform usampler2D vram;\n"
    "uniform int pass;\n"
    "in vec2 uv;\n"
    "in vec3 color;\n"
    "flat in int flags;\n"
    "flat in ivec2 pageClut;\n"
    "flat in ivec4 uvLimits;\n"
    "flat in ivec4 uvWindow;\n"
    "out vec4 result;\n"
    "out vec4 keep;\n"
    "int load(int x, int y) {\n"
    "    return int(texelFetch(vram, ivec2(x & 1023, y & 511), 0).r);\n"
    "}\n"
    "const int dither[16] = int[](-4, 0, -3, 1, 2, -2, 3, -1, -3, 1, -4, 0, 3, -1, 2, -2);\n"
    "ivec3 unpack(int texel) {\n"
    "    return ivec3(texel, texel >> 5, texel >> 10) & 31;\n"
    "}\n"
    "int loadTexture() {\n"
    "    ivec2 at = clamp(max(ivec2(floor(uv)), 0) & 255, uvLimits.xy, uvLimits.zw);\n"
    "    at = (at & ~uvWindow.xy) | uvWindow.zw;\n"
    "    int x = (pageClut.x & 15) * 64;\n"
    "    int y = (pageClut.x & 16) * 16 + at.y;\n"
    "    int depth = (pageClut.x >> 7) & 3;\n"
    "    if (depth >= 2) {\n"
    "        return load(x + at.x, y);\n"
    "    }\n"
    "    int index = depth == 0 ? (load(x + (at.x >> 2), y) >> ((at.x & 3) * 4)) & 15\n"
    "                           : (load(x + (at.x >> 1), y) >> ((at.x & 1) * 8)) & 255;\n"
    "    return load((pageClut.y & 63) * 16 + index, pageClut.y >> 6);\n"
    "}\n"
    "void main() {\n"
    "    ivec3 light = ivec3(color + 0.001);\n"
    "    ivec3 drawn = light;\n" /* with 8 bits until the end, like light */
    "    bool blended = (flags & 4) != 0;\n"
    "    if ((flags & 16) != 0) {\n"
    "        drawn = unpack(load(int(uv.x), int(uv.y))) << 3;\n"
    "    } else if ((flags & 1) != 0) {\n"
    "        int texel = loadTexture();\n"
    "        if (texel == 0) {\n"
    "            discard;\n"
    "        }\n"
    "        drawn = unpack(texel) << 3;\n"
    "        if ((flags & 2) == 0) {\n"
    "            drawn = (drawn * light) >> 7;\n"
    "        }\n"
    "        blended = blended && (texel & 0x8000) != 0;\n"
    "    }\n"
    "    if (pass != 0 && blended != (pass == 2)) {\n"
    "        discard;\n"
    "    }\n"
    "    if ((flags & 8) != 0) {\n"
    "        ivec2 at = ivec2(gl_FragCoord.xy) & 3;\n"
    "        drawn += dither[at.y * 4 + at.x];\n"
    "    }\n"
    "    drawn = clamp(drawn, 0, 255) >> 3;\n"
    "    float kept = 0.0;\n"
    "    int units = 8;\n"
    "    if (blended) {\n"
    "        int mode = (pageClut.x >> 5) & 3;\n"
    "        kept = mode == 0 ? 0.499 : 1.0;\n"
    "        units = mode == 0 ? 4 : 8;\n"
    "        drawn = mode == 3 ? drawn >> 2 : drawn;\n"
    "    }\n"
    "    result = vec4(vec3(drawn * units) / 255.0, 0.0);\n"
    "    keep = vec4(kept);\n"
    "}\n";

static const char g_showVertexShader[] =
    "#version 330 core\n"
    "void main() {\n"
    "    gl_Position = vec4(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0,\n"
    "                       0.0, 1.0);\n"
    "}\n";

/* area is in the console's pixels, view in the window's. scale is 0 for colours of three bytes. */
static const char g_showFragmentShader[] =
    "#version 330 core\n"
    "uniform usampler2D vram;\n"
    "uniform sampler2D picture;\n"
    "uniform ivec4 area;\n"
    "uniform ivec4 view;\n"
    "uniform int scale;\n"
    "out vec4 result;\n"
    "int loadByte(int x, int y) {\n"
    "    ivec2 at = ivec2(area.x + (x >> 1), area.y + y) & ivec2(1023, 511);\n"
    "    int pair = int(texelFetch(vram, at, 0).r);\n"
    "    return (pair >> ((x & 1) * 8)) & 255;\n"
    "}\n"
    "vec3 load(ivec2 at) {\n"
    "    int size = max(scale, 1);\n"
    "    at = clamp(at, ivec2(0), area.zw * size - 1);\n"
    "    if (scale == 0) {\n"
    "        return vec3(loadByte(at.x * 3, at.y), loadByte(at.x * 3 + 1, at.y),\n"
    "                    loadByte(at.x * 3 + 2, at.y)) / 255.0;\n"
    "    }\n"
    "    vec3 stored = texelFetch(picture, area.xy * size + at, 0).rgb;\n"
    "    return vec3(ivec3(stored * 255.0 + 0.5) >> 3) / 31.0;\n"
    "}\n"
    "void main() {\n"
    "    vec2 at = (gl_FragCoord.xy - vec2(view.xy)) / vec2(view.zw);\n"
    "    at = vec2(at.x, 1.0 - at.y) * vec2(area.zw * max(scale, 1)) - 0.5;\n"
    "    ivec2 first = ivec2(floor(at));\n"
    "    vec2 part = at - vec2(first);\n"
    "    result = vec4(mix(mix(load(first), load(first + ivec2(1, 0)), part.x),\n"
    "                      mix(load(first + ivec2(0, 1)), load(first + 1), part.x), part.y),\n"
    "                  1.0);\n"
    "}\n";

static GLuint MakeProgram(const char *vertexShader, const char *fragmentShader)
{
    const char *sources[2] = {vertexShader, fragmentShader};
    const GLenum types[2] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER};
    GLuint program = g_gl.CreateProgram();
    char message[500] = "";
    GLint works;
    s32 i;

    for (i = 0; i < 2; i++) {
        GLuint shader = g_gl.CreateShader(types[i]);

        g_gl.ShaderSource(shader, 1, &sources[i], NULL);
        g_gl.CompileShader(shader);
        g_gl.GetShaderiv(shader, GL_COMPILE_STATUS, &works);
        if (!works) {
            g_gl.GetShaderInfoLog(shader, sizeof(message), NULL, message);
            Port_Fail("The graphics driver refused a shader: %s", message);
        }
        g_gl.AttachShader(program, shader);
    }
    /* Names that a program doesn't have are ignored. */
    g_gl.BindFragDataLocationIndexed(program, 0, 0, "result");
    g_gl.BindFragDataLocationIndexed(program, 0, 1, "keep");
    g_gl.LinkProgram(program);
    g_gl.GetProgramiv(program, GL_LINK_STATUS, &works);
    if (!works) {
        g_gl.GetProgramInfoLog(program, sizeof(message), NULL, message);
        Port_Fail("The graphics driver refused a program: %s", message);
    }
    g_gl.UseProgram(program);
    g_gl.Uniform1i(g_gl.GetUniformLocation(program, "vram"), 0);
    g_gl.Uniform1i(g_gl.GetUniformLocation(program, "picture"), 1);
    return program;
}

static GLuint MakeTexture(GLint format, s32 width, s32 height, GLenum channels, GLenum type)
{
    GLuint texture;

    g_gl.GenTextures(1, &texture);
    g_gl.BindTexture(GL_TEXTURE_2D, texture);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, channels, type, NULL);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    return texture;
}

/* Makes the picture as large as the window needs, and keeps what is in it. */
static void SetScale(s32 scale)
{
    GLuint oldPicture = g_picture;
    GLuint oldTarget = g_pictureTarget;
    s32 oldScale = g_scale;

    if (scale == oldScale) {
        return;
    }
    g_scale = scale;
    g_gl.ActiveTexture(GL_TEXTURE1);
    g_picture = MakeTexture(GL_RGBA8, PICTURE_WIDTH * scale, PICTURE_HEIGHT * scale, GL_RGBA,
                            GL_UNSIGNED_BYTE);
    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.GenFramebuffers(1, &g_pictureTarget);
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_pictureTarget);
    g_gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_picture, 0);
    if (g_gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        Port_Fail("The graphics driver can't draw into a picture of this size.");
    }
    g_gl.Disable(GL_SCISSOR_TEST);
    g_gl.ClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    g_gl.Clear(GL_COLOR_BUFFER_BIT);
    if (oldScale != 0) {
        g_gl.BindFramebuffer(GL_READ_FRAMEBUFFER, oldTarget);
        g_gl.BlitFramebuffer(0, 0, PICTURE_WIDTH * oldScale, PICTURE_HEIGHT * oldScale, 0, 0,
                             PICTURE_WIDTH * scale, PICTURE_HEIGHT * scale, GL_COLOR_BUFFER_BIT,
                             GL_NEAREST);
        g_gl.DeleteFramebuffers(1, &oldTarget);
        g_gl.DeleteTextures(1, &oldPicture);
    }
}

/* The scale at which a frame of 240 lines has at least as many as the window */
static s32 GetWindowScale(void)
{
    s32 width;
    s32 height;
    s32 scale;

    Host_GetWindowSize(&width, &height);
    if (height > width * 3 / 4) {
        height = width * 3 / 4;
    }
    scale = (height + 239) / 240;
    return scale < 1 ? 1 : scale > MAX_SCALE ? MAX_SCALE : scale;
}

void Render_Open(void)
{
#define LOAD_FUNCTION(name)                                                      \
    g_gl.name = Host_GetGlFunction("gl" #name);                                  \
    if (g_gl.name == NULL) {                                                     \
        Port_Fail("The graphics driver has no gl" #name ", a part of OpenGL 3.3."); \
    }
    GL_FUNCTIONS(LOAD_FUNCTION)
    static u16 nothing[VRAM_WIDTH * VRAM_HEIGHT];
    GLuint buffer;

    Port_Log("OpenGL %s", (const char *)g_gl.GetString(GL_VERSION));
    g_gl.PixelStorei(GL_UNPACK_ALIGNMENT, 2);
    g_gl.Disable(GL_DITHER);
    g_vram = MakeTexture(GL_R16UI, VRAM_WIDTH, VRAM_HEIGHT, GL_RED_INTEGER, GL_UNSIGNED_SHORT);
    g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, VRAM_WIDTH, VRAM_HEIGHT, GL_RED_INTEGER,
                       GL_UNSIGNED_SHORT, nothing);
    SetScale(GetWindowScale());
    Render_SetClip(0, 0, PICTURE_WIDTH, PICTURE_HEIGHT);

    g_drawProgram = MakeProgram(g_drawVertexShader, g_drawFragmentShader);
    g_passUniform = g_gl.GetUniformLocation(g_drawProgram, "pass");
    g_showProgram = MakeProgram(g_showVertexShader, g_showFragmentShader);
    g_areaUniform = g_gl.GetUniformLocation(g_showProgram, "area");
    g_viewUniform = g_gl.GetUniformLocation(g_showProgram, "view");
    g_scaleUniform = g_gl.GetUniformLocation(g_showProgram, "scale");
    g_pictureUniform = g_gl.GetUniformLocation(g_showProgram, "picture");

    g_gl.GenVertexArrays(1, &g_showArray);
    g_gl.GenVertexArrays(1, &g_drawArray);
    g_gl.BindVertexArray(g_drawArray);
    g_gl.GenBuffers(1, &buffer);
    g_gl.BindBuffer(GL_ARRAY_BUFFER, buffer);
#define ATTRIBUTE(index, count, type, member)                                             \
    g_gl.EnableVertexAttribArray(index);                                                  \
    g_gl.VertexAttribIPointer(index, count, type, sizeof(RenderVertex),                   \
                              (void *)offsetof(RenderVertex, member))
    g_gl.EnableVertexAttribArray(0);
    g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(RenderVertex),
                             (void *)offsetof(RenderVertex, x));
    g_gl.EnableVertexAttribArray(1);
    g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(RenderVertex),
                             (void *)offsetof(RenderVertex, u));
    ATTRIBUTE(2, 4, GL_UNSIGNED_BYTE, r);
    ATTRIBUTE(3, 2, GL_UNSIGNED_SHORT, page);
    ATTRIBUTE(4, 4, GL_UNSIGNED_BYTE, minU);
    ATTRIBUTE(5, 4, GL_UNSIGNED_BYTE, windowMaskU);
}

/* The second picture, for what is drawn between two of the game's */
static GLuint g_between;
static GLuint g_betweenTarget;
static s32 g_betweenScale; /* 0: there is none */
static GLuint g_drawTarget; /* where to draw: 0 for the picture itself */

static void MakeBetween(void)
{
    if (g_betweenScale == g_scale) {
        return;
    }
    if (g_betweenScale != 0) {
        g_gl.DeleteFramebuffers(1, &g_betweenTarget);
        g_gl.DeleteTextures(1, &g_between);
    }
    g_betweenScale = g_scale;
    g_gl.ActiveTexture(GL_TEXTURE2);
    g_between = MakeTexture(GL_RGBA8, PICTURE_WIDTH * g_scale, PICTURE_HEIGHT * g_scale, GL_RGBA,
                            GL_UNSIGNED_BYTE);
    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.GenFramebuffers(1, &g_betweenTarget);
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_betweenTarget);
    g_gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_between, 0);
    if (g_gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        Port_Fail("The graphics driver can't draw into a second picture of this size.");
    }
}

static void SetScissor(s32 x, s32 y, s32 width, s32 height)
{
    g_gl.Enable(GL_SCISSOR_TEST);
    g_gl.Scissor(x * g_scale, y * g_scale, width * g_scale, height * g_scale);
}

static void DrawPass(s32 pass)
{
    g_gl.Uniform1i(g_passUniform, pass);
    g_gl.BlendEquation(pass == PASS_BLENDED ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);
    g_gl.DrawArrays(GL_TRIANGLES, 0, g_vertexCount);
}

/* Draws the waiting triangles. */
static void Flush(void)
{
    if (g_vertexCount == 0) {
        return;
    }
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_drawTarget != 0 ? g_drawTarget : g_pictureTarget);
    g_gl.Viewport(0, 0, PICTURE_WIDTH * g_scale, PICTURE_HEIGHT * g_scale);
    SetScissor(g_clip[0], g_clip[1], g_clip[2], g_clip[3]);
    g_gl.UseProgram(g_drawProgram);
    g_gl.BindVertexArray(g_drawArray);
    g_gl.BufferData(GL_ARRAY_BUFFER, g_vertexCount * sizeof(RenderVertex), g_vertices,
                    GL_STREAM_DRAW);
    g_gl.Enable(GL_BLEND);
    g_gl.BlendFunc(GL_ONE, GL_SRC1_COLOR);
    if (g_subtract) {
        if (g_vertices[0].flags & DRAW_TEXTURED) {
            DrawPass(PASS_SOLID);
        }
        DrawPass(PASS_BLENDED);
    } else {
        DrawPass(PASS_ALL);
    }
    g_vertexCount = 0;
}

void Render_SetClip(s32 x, s32 y, s32 width, s32 height)
{
    Flush();
    g_clip[0] = x;
    g_clip[1] = y;
    g_clip[2] = width > 0 ? width : 0;
    g_clip[3] = height > 0 ? height : 0;
}

void Render_AddTriangles(const RenderVertex *vertices, s32 count)
{
    s32 subtract = (vertices->flags & DRAW_BLENDED) &&
                   GET_BLEND_MODE(vertices->page) == BLEND_SUBTRACT;
    s32 i;

    /* A subtracted texture is drawn in two passes, which would mix up triangles that overlap. */
    if (subtract != g_subtract || (subtract && (vertices->flags & DRAW_TEXTURED)) ||
        (subtract && g_vertexCount != 0 && (g_vertices[0].flags & DRAW_TEXTURED)) ||
        g_vertexCount + count > MAX_VERTICES) {
        Flush();
    }
    g_subtract = subtract;
    for (i = 0; i < count; i++) {
        g_vertices[g_vertexCount++] = vertices[i];
    }
}

/* Cuts an area off at the picture's edge. Returns 0 if nothing is left. */
static s32 ClipToPicture(s32 x, s32 y, s32 *width, s32 *height)
{
    if (x + *width > PICTURE_WIDTH) {
        *width = PICTURE_WIDTH - x;
    }
    if (y + *height > PICTURE_HEIGHT) {
        *height = PICTURE_HEIGHT - y;
    }
    return *width > 0 && *height > 0;
}

void Render_Fill(s32 x, s32 y, s32 width, s32 height, u16 color)
{
    static u16 pixels[VRAM_WIDTH * VRAM_HEIGHT];
    s32 i;

    Flush();
    for (i = 0; i < width * height; i++) {
        pixels[i] = color;
    }
    g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RED_INTEGER, GL_UNSIGNED_SHORT,
                       pixels);
    if (ClipToPicture(x, y, &width, &height)) {
        g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_pictureTarget);
        SetScissor(x, y, width, height);
        g_gl.ClearColor((color & 31) * 8 / 255.0f, ((color >> 5) & 31) * 8 / 255.0f,
                        ((color >> 10) & 31) * 8 / 255.0f, 0.0f);
        g_gl.Clear(GL_COLOR_BUFFER_BIT);
    }
}

void Render_Load(s32 x, s32 y, s32 width, s32 height, const u16 *pixels)
{
    RenderVertex corners[6] = {0};
    s32 clip[4];
    s32 i;

    Flush();
    g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RED_INTEGER, GL_UNSIGNED_SHORT,
                       pixels);
    if (!ClipToPicture(x, y, &width, &height)) {
        return;
    }
    for (i = 0; i < 6; i++) {
        s32 corner = i < 3 ? i : i - 2;

        corners[i].x = corners[i].u = x + (corner & 1) * width;
        corners[i].y = corners[i].v = y + (corner >> 1) * height;
        corners[i].flags = DRAW_COPY;
    }
    for (i = 0; i < 4; i++) {
        clip[i] = g_clip[i];
    }
    Render_SetClip(x, y, width, height);
    Render_AddTriangles(corners, 6);
    Render_SetClip(clip[0], clip[1], clip[2], clip[3]);
}

void Render_Move(s32 x, s32 y, s32 width, s32 height, s32 toX, s32 toY)
{
    Flush();
    if (!ClipToPicture(x, y, &width, &height) || !ClipToPicture(toX, toY, &width, &height)) {
        return;
    }
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_pictureTarget);
    g_gl.Disable(GL_SCISSOR_TEST);
    g_gl.BlitFramebuffer(x * g_scale, y * g_scale, (x + width) * g_scale, (y + height) * g_scale,
                         toX * g_scale, toY * g_scale, (toX + width) * g_scale,
                         (toY + height) * g_scale, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void Render_StartBetween(void)
{
    s32 left = g_clip[0] * g_scale;
    s32 bottom = g_clip[1] * g_scale;
    s32 right = left + g_clip[2] * g_scale;
    s32 top = bottom + g_clip[3] * g_scale;

    Flush();
    MakeBetween();
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_betweenTarget);
    g_gl.BindFramebuffer(GL_READ_FRAMEBUFFER, g_pictureTarget);
    g_gl.Disable(GL_SCISSOR_TEST);
    g_gl.BlitFramebuffer(left, bottom, right, top, left, bottom, right, top, GL_COLOR_BUFFER_BIT,
                         GL_NEAREST);
    g_drawTarget = g_betweenTarget;
}

void Render_EndBetween(void)
{
    Flush();
    g_drawTarget = 0;
}

/* Clears the window and returns its size. */
static void StartWindow(s32 *width, s32 *height)
{
    Flush();
    Host_GetWindowSize(width, height);
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    g_gl.Disable(GL_SCISSOR_TEST);
    g_gl.Disable(GL_BLEND);
    g_gl.Viewport(0, 0, *width, *height);
    g_gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    g_gl.Clear(GL_COLOR_BUFFER_BIT);
}

void Render_Show(s32 x, s32 y, s32 width, s32 height, s32 rgb24, s32 between)
{
    s32 windowWidth;
    s32 windowHeight;
    s32 viewWidth;
    s32 viewHeight;

    StartWindow(&windowWidth, &windowHeight);
    /* The console's picture fills a television of 4:3, whatever its number of pixels. */
    viewWidth = windowWidth;
    viewHeight = windowWidth * 3 / 4;
    if (viewHeight > windowHeight) {
        viewWidth = windowHeight * 4 / 3;
        viewHeight = windowHeight;
    }
    if (viewWidth > 0 && viewHeight > 0) {
        s32 left = (windowWidth - viewWidth) / 2;
        s32 bottom = (windowHeight - viewHeight) / 2;

        g_gl.Viewport(left, bottom, viewWidth, viewHeight);
        g_gl.UseProgram(g_showProgram);
        g_gl.BindVertexArray(g_showArray);
        g_gl.Uniform4i(g_areaUniform, x, y, width, height);
        g_gl.Uniform4i(g_viewUniform, left, bottom, viewWidth, viewHeight);
        g_gl.Uniform1i(g_scaleUniform, rgb24 ? 0 : g_scale);
        /* The number of its texture unit. One of another size is too old. */
        g_gl.Uniform1i(g_pictureUniform, between && g_betweenScale == g_scale ? 2 : 1);
        g_gl.DrawArrays(GL_TRIANGLES, 0, 3);
    }
    Host_ShowFrame();
    SetScale(GetWindowScale()); /* for the next frame */
}

void Render_ShowNothing(void)
{
    s32 width;
    s32 height;

    StartWindow(&width, &height);
    Host_ShowFrame();
}

u16 Render_GetPixel(s32 x, s32 y)
{
    u8 pixel[4];

    Flush();
    g_gl.BindFramebuffer(GL_FRAMEBUFFER, g_pictureTarget);
    g_gl.ReadPixels(x * g_scale + g_scale / 2, y * g_scale + g_scale / 2, 1, 1, GL_RGBA,
                    GL_UNSIGNED_BYTE, pixel);
    return pixel[0] >> 3 | (pixel[1] >> 3) << 5 | (pixel[2] >> 3) << 10;
}
