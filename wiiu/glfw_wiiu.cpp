/*
 * GLFW for the LearnOpenGL examples on the Wii U (see include/GLFW/glfw3.h).
 *
 * Each example runs with its folder on the SD card as the working
 * directory, where its shaders are: sd:/wiiu/apps/learnopengl/<example>/.
 * Its output (std::cout, where the examples report shader and framebuffer
 * errors) goes to <example>.log in that folder.
 */

#include <GLFW/glfw3.h>
#include <gl/gl.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <coreinit/time.h>
#include <gx2/display.h>
#include <gx2gl/present.h>
#include <gx2gl/stats.h>
#include <gx2gl/proc.h>
#include <vpad/input.h>
#include <whb/log.h>
#include <whb/log_cafe.h>
#include <whb/log_udp.h>
#include <whb/proc.h>

#ifndef LGL_EXAMPLE
#define LGL_EXAMPLE "example"
#endif

#define LGL_ROOT "fs:/vol/external01/wiiu/apps/learnopengl"

struct GLFWwindow {
    GX2GL_Context context;
    bool should_close;
    GLFWframebuffersizefun framebuffer_size;
    GLFWcursorposfun cursor_pos;
    GLFWscrollfun scroll;
};

static GLFWwindow g_window;
static OSTime g_start;
static double g_cursor_x, g_cursor_y;
static uint32_t g_hold;
static float g_lx, g_ly;
static unsigned g_frames;

static void screen_size(unsigned *w, unsigned *h)
{
    switch (GX2GetSystemTVScanMode()) {
    case GX2_TV_SCAN_MODE_480I:
    case GX2_TV_SCAN_MODE_480P: *w = 854; *h = 480; break;
    case GX2_TV_SCAN_MODE_720P: *w = 1280; *h = 720; break;
    default: *w = 1920; *h = 1080; break;
    }
}

unsigned int lglScreenWidth(void) { unsigned w, h; screen_size(&w, &h); return w; }
unsigned int lglScreenHeight(void) { unsigned w, h; screen_size(&w, &h); return h; }

int glfwInit(void)
{
    WHBProcInit();
    WHBLogCafeInit();
    WHBLogUdpInit();

    chdir(LGL_ROOT "/" LGL_EXAMPLE);
    if (freopen(LGL_ROOT "/" LGL_EXAMPLE "/" LGL_EXAMPLE ".log", "w", stdout)) {
        setvbuf(stdout, NULL, _IOLBF, 4096);
    }
    printf("LearnOpenGL %s on the Wii U, gx2gl\n", LGL_EXAMPLE);

    g_start = OSGetTime();
    return GLFW_TRUE;
}

void glfwTerminate(void)
{
    printf("exiting after %u frames\n", g_frames);
    fflush(stdout);
    if (g_window.context) {
        GX2GL_DeleteContext(g_window.context);
        g_window.context = NULL;
    }
    WHBProcShutdown();
}

void glfwWindowHint(int, int) {}

GLFWwindow *glfwCreateWindow(int width, int height, const char *title, GLFWmonitor *, GLFWwindow *)
{
    printf("window \"%s\" %dx%d asked; the TV is %ux%u\n", title ? title : "", width, height,
           lglScreenWidth(), lglScreenHeight());
    g_window.context = GX2GL_CreateContext();
    if (!g_window.context) {
        printf("GX2GL_CreateContext failed\n");
        return NULL;
    }
    g_cursor_x = width / 2.0;
    g_cursor_y = height / 2.0;
    return &g_window;
}

void glfwMakeContextCurrent(GLFWwindow *window)
{
    if (window) GX2GL_MakeCurrent(window->context);
}

GLFWglproc glfwGetProcAddress(const char *name)
{
    return (GLFWglproc)GX2GL_GetProcAddress(name);
}

int glfwWindowShouldClose(GLFWwindow *window)
{
    /* Only HOME quits: WHBProcIsRunning() then turns false. */
    (void)window;
    return !WHBProcIsRunning();
}

void glfwSetWindowShouldClose(GLFWwindow *, int) {}

/* What a frame cost, for the test reports: every 5 seconds, and each slow
 * frame (at most 20 of those). */
static void log_frame_stats(void)
{
    static OSTime last_frame = 0, last_report = 0;
    static int slow_reported = 0;
    OSTime now = OSGetSystemTime();
    uint32_t frame_us = last_frame ? (uint32_t)OSTicksToMicroseconds(now - last_frame) : 0;
    bool report = last_report == 0 || OSTicksToMilliseconds(now - last_report) >= 5000;
    bool slow = frame_us > 40000 && g_frames > 2 && slow_reported < 20;

    last_frame = now;
    if (!report && !slow) return;
    if (report) last_report = now;
    if (slow) ++slow_reported;

    GX2GL_FrameStats st;
    GX2GL_GetFrameStats(&st);
    printf("%s frame %u: %u ms | draws %u/%u ms, clears %u, uploads %u, "
           "gpu waits %u/%u ms (longest %u ms at line %d, %ux%u fmt 0x%x), "
           "slowest call %u ms: %s\n",
           slow ? "SLOW" : "stats", g_frames, frame_us / 1000, st.draws,
           st.draw_us / 1000, st.clears, st.texture_uploads, st.gpu_waits,
           st.gpu_wait_us / 1000, st.slowest_wait_us / 1000, st.slowest_wait_line,
           st.wait_log_count ? st.wait_log[0].width : 0,
           st.wait_log_count ? st.wait_log[0].height : 0,
           st.wait_log_count ? st.wait_log[0].format : 0,
           st.slowest_us / 1000, st.slowest_call ? st.slowest_call : "-");
}

/* GL errors, with the gx2gl function that raised them (the first 20). */
static void log_gl_errors(void)
{
    static int reported = 0;
    for (unsigned error; reported < 20 && (error = glGetError()) != 0; ++reported) {
        const char *site = GX2GL_GetLastErrorSite();
        printf("GL error 0x%04x in frame %u (%s)\n", error, g_frames, site ? site : "?");
    }
}

/*
 * Texture viewer, for finding which pass of an example goes wrong: MINUS
 * shows the example's next 2D texture over the whole screen instead of
 * its picture (G-buffers, shadow maps, SSAO...), PLUS goes back to the
 * picture. The log says which texture is shown. Values are shown as they
 * are, so positions and HDR colours above 1 come out white.
 */
static GLuint g_view_texture;
static uint32_t g_pressed;

static GLuint viewer_program(void)
{
    static GLuint program;
    static const char *vs =
        "#version 330 core\n"
        "layout(location = 0) in vec2 p;\n"
        "out vec2 uv;\n"
        "void main() { uv = p * 0.5 + 0.5; gl_Position = vec4(p, 0.0, 1.0); }\n";
    static const char *fs =
        "#version 330 core\n"
        "uniform sampler2D t;\n"
        "in vec2 uv;\n"
        "out vec4 c;\n"
        "void main() { c = vec4(abs(textureLod(t, uv, 0.0).rgb), 1.0); }\n";
    if (program) return program;
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, NULL);
    glShaderSource(f, 1, &fs, NULL);
    glCompileShader(v);
    glCompileShader(f);
    program = glCreateProgram();
    glAttachShader(program, v);
    glAttachShader(program, f);
    glLinkProgram(program);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) printf("viewer: the viewer's shaders didn't link\n");
    return program;
}

/* The next texture after `from` that binds as a 2D texture with a size. */
static GLuint next_2d_texture(GLuint from)
{
    GLint old_unit, old_texture;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &old_unit);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old_texture);
    GLuint found = 0;
    for (GLuint name = from + 1; name < from + 512 && !found; ++name) {
        if (!glIsTexture(name)) continue;
        glBindTexture(GL_TEXTURE_2D, name);
        if (glGetError() != 0) continue;
        GLint w = 0, h = 0, format = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &format);
        if (w > 0 && h > 0) {
            found = name;
            printf("viewer: texture %u, %dx%d, format 0x%04x\n", name, w, h, format);
        }
    }
    glBindTexture(GL_TEXTURE_2D, (GLuint)old_texture);
    glActiveTexture((GLenum)old_unit);
    while (glGetError() != 0) {}
    return found;
}

static void draw_viewed_texture(void)
{
    static GLuint vao, vbo;
    GLint program, vertex_array, array_buffer, unit, texture, draw_fb, read_fb;
    GLint viewport[4];
    GLboolean color_mask[4], depth_mask;
    GLboolean depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND),
              cull = glIsEnabled(GL_CULL_FACE), scissor = glIsEnabled(GL_SCISSOR_TEST),
              stencil = glIsEnabled(GL_STENCIL_TEST), srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vertex_array);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &array_buffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fb);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fb);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);

    if (!vao) {
        static const GLfloat triangle[] = {-1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f};
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(triangle), triangle, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void *)0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, (GLsizei)lglScreenWidth(), (GLsizei)lglScreenHeight());
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    GLuint viewer = viewer_program();
    glUseProgram(viewer);
    glUniform1i(glGetUniformLocation(viewer, "t"), 0);
    glBindTexture(GL_TEXTURE_2D, g_view_texture);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindVertexArray((GLuint)vertex_array);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)array_buffer);
    glBindTexture(GL_TEXTURE_2D, (GLuint)texture);
    glActiveTexture((GLenum)unit);
    glUseProgram((GLuint)program);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fb);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fb);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
    glDepthMask(depth_mask);
    if (depth) glEnable(GL_DEPTH_TEST);
    if (blend) glEnable(GL_BLEND);
    if (cull) glEnable(GL_CULL_FACE);
    if (scissor) glEnable(GL_SCISSOR_TEST);
    if (stencil) glEnable(GL_STENCIL_TEST);
    if (srgb) glEnable(GL_FRAMEBUFFER_SRGB);
}

static void update_viewer(void)
{
    if (g_pressed & VPAD_BUTTON_MINUS) {
        GLuint next = next_2d_texture(g_view_texture);
        if (!next) next = next_2d_texture(0);
        g_view_texture = next;
    }
    if ((g_pressed & VPAD_BUTTON_PLUS) && g_view_texture) {
        g_view_texture = 0;
        printf("viewer: off\n");
    }
    g_pressed = 0;
    if (g_view_texture) draw_viewed_texture();
}

void glfwSwapBuffers(GLFWwindow *)
{
    log_gl_errors();
    update_viewer();
    GX2GL_Present();
    if (++g_frames == 1) printf("first frame shown\n");
    log_frame_stats();
}

void glfwPollEvents(void)
{
    VPADStatus status;
    VPADReadError error;

    if (VPADRead(VPAD_CHAN_0, &status, 1, &error) != 1 || error != VPAD_READ_SUCCESS) {
        return;
    }

    g_hold = status.hold;
    g_pressed |= status.trigger;
    g_lx = status.leftStick.x;
    g_ly = status.leftStick.y;

    /* The right stick moves the "mouse"; screen y grows downwards. */
    const float dead = 0.15f, speed = 12.0f;
    float rx = status.rightStick.x, ry = status.rightStick.y;
    if (rx * rx + ry * ry > dead * dead && g_window.cursor_pos) {
        g_cursor_x += rx * speed;
        g_cursor_y -= ry * speed;
        g_window.cursor_pos(&g_window, g_cursor_x, g_cursor_y);
    }

    if (g_window.scroll) {
        if (g_hold & VPAD_BUTTON_R) g_window.scroll(&g_window, 0.0, 0.5);
        if (g_hold & VPAD_BUTTON_L) g_window.scroll(&g_window, 0.0, -0.5);
    }
}

int glfwGetKey(GLFWwindow *, int key)
{
    const float t = 0.3f;
    bool down = false;

    switch (key) {
    case GLFW_KEY_W: down = g_ly > t || (g_hold & VPAD_BUTTON_UP); break;
    case GLFW_KEY_S: down = g_ly < -t || (g_hold & VPAD_BUTTON_DOWN); break;
    case GLFW_KEY_A: down = g_lx < -t || (g_hold & VPAD_BUTTON_LEFT); break;
    case GLFW_KEY_D: down = g_lx > t || (g_hold & VPAD_BUTTON_RIGHT); break;
    case GLFW_KEY_UP: down = g_hold & VPAD_BUTTON_UP; break;
    case GLFW_KEY_DOWN: down = g_hold & VPAD_BUTTON_DOWN; break;
    case GLFW_KEY_LEFT: down = g_hold & VPAD_BUTTON_LEFT; break;
    case GLFW_KEY_RIGHT: down = g_hold & VPAD_BUTTON_RIGHT; break;
    case GLFW_KEY_SPACE: down = g_hold & VPAD_BUTTON_A; break;
    case GLFW_KEY_Q: down = g_hold & VPAD_BUTTON_Y; break;
    case GLFW_KEY_E: down = g_hold & VPAD_BUTTON_X; break;
    default: break;
    }
    return down ? GLFW_PRESS : GLFW_RELEASE;
}

double glfwGetTime(void)
{
    return (double)OSTicksToMicroseconds(OSGetTime() - g_start) / 1e6;
}

void glfwSetInputMode(GLFWwindow *, int, int) {}

void glfwGetFramebufferSize(GLFWwindow *, int *width, int *height)
{
    if (width) *width = (int)lglScreenWidth();
    if (height) *height = (int)lglScreenHeight();
}

GLFWframebuffersizefun glfwSetFramebufferSizeCallback(GLFWwindow *window, GLFWframebuffersizefun fn)
{
    GLFWframebuffersizefun old = window->framebuffer_size;
    window->framebuffer_size = fn;
    return old;
}

GLFWcursorposfun glfwSetCursorPosCallback(GLFWwindow *window, GLFWcursorposfun fn)
{
    GLFWcursorposfun old = window->cursor_pos;
    window->cursor_pos = fn;
    return old;
}

GLFWscrollfun glfwSetScrollCallback(GLFWwindow *window, GLFWscrollfun fn)
{
    GLFWscrollfun old = window->scroll;
    window->scroll = fn;
    return old;
}
