// The examples built for the Wii U include model.h without loading models;
// the real one needs assimp, which isn't built for the Wii U here. Its other
// includes, and its `using namespace std`, are what the examples rely on.
#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>

#include <learnopengl/mesh.h>
#include <learnopengl/shader.h>

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>
using namespace std;

#endif
