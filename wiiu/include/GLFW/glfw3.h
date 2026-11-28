/*
 * The part of GLFW 3 the LearnOpenGL examples use, for the Wii U: the
 * "window" is the TV (mirrored to the GamePad), the OpenGL 3.3 context
 * comes from gx2gl, and the keyboard and mouse are the GamePad:
 *
 *   left stick   W A S D (move)
 *   right stick  mouse (look around)
 *   L / R        scroll wheel (zoom)
 *   A            space    (the examples' on/off toggles)
 *   Y / X        Q / E    (exposure and the like)
 *   HOME         quit
 */

#ifndef LGL_WIIU_GLFW3_H
#define LGL_WIIU_GLFW3_H

#ifdef __cplusplus
extern "C" {
#endif

#define GLFW_TRUE  1
#define GLFW_FALSE 0

#define GLFW_RELEASE 0
#define GLFW_PRESS   1

#define GLFW_KEY_SPACE  32
#define GLFW_KEY_A      65
#define GLFW_KEY_D      68
#define GLFW_KEY_E      69
#define GLFW_KEY_Q      81
#define GLFW_KEY_S      83
#define GLFW_KEY_W      87
#define GLFW_KEY_ESCAPE 256
#define GLFW_KEY_LEFT   263
#define GLFW_KEY_RIGHT  262
#define GLFW_KEY_UP     265
#define GLFW_KEY_DOWN   264

#define GLFW_CONTEXT_VERSION_MAJOR 0x00022002
#define GLFW_CONTEXT_VERSION_MINOR 0x00022003
#define GLFW_OPENGL_FORWARD_COMPAT 0x00022006
#define GLFW_OPENGL_PROFILE        0x00022008
#define GLFW_OPENGL_CORE_PROFILE   0x00032001
#define GLFW_SAMPLES               0x0002100D

#define GLFW_CURSOR          0x00033001
#define GLFW_CURSOR_NORMAL   0x00034001
#define GLFW_CURSOR_HIDDEN   0x00034002
#define GLFW_CURSOR_DISABLED 0x00034003

typedef struct GLFWwindow GLFWwindow;
typedef struct GLFWmonitor GLFWmonitor;
typedef void (*GLFWglproc)(void);
typedef void (*GLFWframebuffersizefun)(GLFWwindow *, int, int);
typedef void (*GLFWcursorposfun)(GLFWwindow *, double, double);
typedef void (*GLFWscrollfun)(GLFWwindow *, double, double);

int glfwInit(void);
void glfwTerminate(void);
void glfwWindowHint(int hint, int value);
GLFWwindow *glfwCreateWindow(int width, int height, const char *title,
                             GLFWmonitor *monitor, GLFWwindow *share);
void glfwMakeContextCurrent(GLFWwindow *window);
GLFWglproc glfwGetProcAddress(const char *name);
int glfwWindowShouldClose(GLFWwindow *window);
void glfwSetWindowShouldClose(GLFWwindow *window, int value);
void glfwSwapBuffers(GLFWwindow *window);
void glfwPollEvents(void);
int glfwGetKey(GLFWwindow *window, int key);
double glfwGetTime(void);
void glfwSetInputMode(GLFWwindow *window, int mode, int value);
void glfwGetFramebufferSize(GLFWwindow *window, int *width, int *height);
GLFWframebuffersizefun glfwSetFramebufferSizeCallback(GLFWwindow *window,
                                                      GLFWframebuffersizefun fn);
GLFWcursorposfun glfwSetCursorPosCallback(GLFWwindow *window, GLFWcursorposfun fn);
GLFWscrollfun glfwSetScrollCallback(GLFWwindow *window, GLFWscrollfun fn);

/* The TV's size: the examples' SCR_WIDTH and SCR_HEIGHT are set to it. */
unsigned int lglScreenWidth(void);
unsigned int lglScreenHeight(void);

#ifdef __cplusplus
}
#endif

#endif
