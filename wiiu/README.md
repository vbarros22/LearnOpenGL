# LearnOpenGL on the Wii U

[LearnOpenGL](https://learnopengl.com)'s examples (by Joey de Vries, CC BY-NC 4.0)
built for the Wii U on [gx2gl](https://github.com/vbarros22/gx2gl) (a fork of [ExpansionPak/gx2gl](https://github.com/ExpansionPak/gx2gl)), as a
test suite for it: each example uses a few OpenGL 3.3 features, and
learnopengl.com shows what it should look like. The examples' code is
unchanged; `wiiu/include/GLFW/glfw3.h` stands in for GLFW.

Results on a console: [gx2gl's compatibility page](https://github.com/vbarros22/gx2gl/blob/main/docs/compatibility.md).

## Installing

Copy the contents of `sd` to the root of the SD card (needs Aroma):

    sd:/wiiu/apps/lgl_*.wuhb              one app per example
    sd:/wiiu/apps/learnopengl/<example>/  its shaders, and <example>.log
    sd:/wiiu/apps/learnopengl/resources/  the textures

## Controls

| GamePad | Stands for |
|---|---|
| left stick, D-pad | W A S D (move) |
| right stick | mouse (look around) |
| L / R | scroll wheel (zoom) |
| A | space (the examples' on/off toggles) |
| Y / X | Q / E |
| HOME | quit |
| MINUS | show the example's next 2D texture full screen (texture viewer) |
| PLUS | back to the example's picture |
