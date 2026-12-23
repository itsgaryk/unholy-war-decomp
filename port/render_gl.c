/*
 * Draws with OpenGL 3.3. DECOMP-302 owns this file with draw_list.c and renderer.h. For now the window
 * is only cleared, in a colour that shows that this ran.
 */
#include "host.h"
#include "renderer.h"

#include <SDL3/SDL_opengl.h>

static void (APIENTRY *g_glClearColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
static void (APIENTRY *g_glClear)(GLbitfield mask);
static void (APIENTRY *g_glViewport)(GLint x, GLint y, GLsizei width, GLsizei height);

void Render_Open(void)
{
    const GLubyte *(APIENTRY *getString)(GLenum name) = Host_GetGlFunction("glGetString");

    g_glClearColor = Host_GetGlFunction("glClearColor");
    g_glClear = Host_GetGlFunction("glClear");
    g_glViewport = Host_GetGlFunction("glViewport");
    Port_Log("OpenGL %s", (const char *)getString(GL_VERSION));
}

void Render_Show(s32 x, s32 y, s32 width, s32 height)
{
    s32 windowWidth;
    s32 windowHeight;

    PORT_TODO();
    Host_GetWindowSize(&windowWidth, &windowHeight);
    g_glViewport(0, 0, windowWidth, windowHeight);
    g_glClearColor(0.1f, 0.0f, 0.2f, 1.0f);
    g_glClear(GL_COLOR_BUFFER_BIT);
    Host_ShowFrame();
}
