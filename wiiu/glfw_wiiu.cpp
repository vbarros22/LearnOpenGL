/*
 * GLFW for the LearnOpenGL examples on the Wii U (see include/GLFW/glfw3.h).
 *
 * Each example runs with its folder on the SD card as the working
 * directory, where its shaders are: sd:/wiiu/apps/learnopengl/<example>/.
 * Its output (std::cout, where the examples report shader and framebuffer
 * errors) goes to <example>.log in that folder.
 */

#include <GLFW/glfw3.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <coreinit/time.h>
#include <gx2/display.h>
#include <gx2gl/present.h>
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

void glfwSwapBuffers(GLFWwindow *)
{
    GX2GL_Present();
    if (++g_frames == 1) printf("first frame shown\n");
}

void glfwPollEvents(void)
{
    VPADStatus status;
    VPADReadError error;

    if (VPADRead(VPAD_CHAN_0, &status, 1, &error) != 1 || error != VPAD_READ_SUCCESS) {
        return;
    }

    g_hold = status.hold;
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
