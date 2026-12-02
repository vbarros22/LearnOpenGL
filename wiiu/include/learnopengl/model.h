// Wii U replacement for LearnOpenGL's model.h: the real one loads models with
// assimp, which isn't built for the Wii U here. This one reads Wavefront OBJ
// files (with their MTL materials), which is what every model the examples
// load is, and keeps the same interface: Model(path), Draw(shader), meshes,
// textures_loaded.
//
// Like the real loader's aiProcess_* flags it triangulates faces, flips the
// texture coordinates' V, makes smooth normals where the file has none, and
// works out tangents. Textures bigger than 2048 px are halved until they
// fit: the backpack's are 4096x4096, 64 MB each once decoded.
#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>

#include <learnopengl/mesh.h>
#include <learnopengl/shader.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <unordered_map>
#include <vector>
using namespace std;

static unsigned char *lglHalveImage(const unsigned char *src, int &width, int &height,
                                    int channels) {
    int w = width > 1 ? width / 2 : 1, h = height > 1 ? height / 2 : 1;
    unsigned char *dst = (unsigned char *)malloc((size_t)w * h * channels);
    if (!dst) return NULL;
    for (int y = 0; y < h; ++y) {
        const unsigned char *r0 = src + (size_t)(2 * y) * width * channels;
        const unsigned char *r1 = src + (size_t)(2 * y + (height > 1 ? 1 : 0)) * width * channels;
        for (int x = 0; x < w; ++x) {
            int x0 = 2 * x * channels, x1 = (2 * x + (width > 1 ? 1 : 0)) * channels;
            for (int c = 0; c < channels; ++c)
                dst[((size_t)y * w + x) * channels + c] =
                    (unsigned char)((r0[x0 + c] + r0[x1 + c] + r1[x0 + c] + r1[x1 + c] + 2) / 4);
        }
    }
    width = w;
    height = h;
    return dst;
}

static unsigned int TextureFromFile(const char *path, const string &directory, bool gamma = false) {
    (void)gamma;
    string filename = directory + '/' + string(path);

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (data) {
        while (width > 2048 || height > 2048) {
            unsigned char *smaller = lglHalveImage(data, width, height, nrComponents);
            if (!smaller) break;
            stbi_image_free(data);
            data = smaller;
        }
        GLenum format = nrComponents == 1 ? GL_RED : nrComponents == 3 ? GL_RGB : GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        free(data); /* stb_image allocates with malloc too */
    } else {
        std::cout << "Texture failed to load at path: " << filename << std::endl;
    }

    return textureID;
}

class Model {
public:
    vector<Texture> textures_loaded;
    vector<Mesh> meshes;
    string directory;
    bool gammaCorrection;

    Model(string const &path, bool gamma = false) : gammaCorrection(gamma) {
        loadModel(path);
    }

    void Draw(Shader &shader) {
        for (unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }

private:
    struct Material {
        string diffuse, specular, normal, height;
    };

    static bool readFile(const string &path, vector<char> &out) {
        FILE *f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        out.resize((size_t)(size > 0 ? size : 0) + 1);
        size_t got = size > 0 ? fread(out.data(), 1, (size_t)size, f) : 0;
        out[got] = '\0';
        fclose(f);
        return true;
    }

    // The last word of a line (map_* options such as "-bm 1.0" come first).
    static string lastWord(const char *p, const char *end) {
        while (end > p && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) --end;
        const char *start = end;
        while (start > p && start[-1] != ' ' && start[-1] != '\t') --start;
        return string(start, end);
    }

    void loadMaterials(const string &path, map<string, Material> &materials) {
        vector<char> text;
        if (!readFile(path, text)) {
            cout << "ERROR::OBJ:: can't read " << path << endl;
            return;
        }
        Material *current = NULL;
        for (char *line = text.data(); *line;) {
            char *end = strchr(line, '\n');
            if (!end) end = line + strlen(line);
            while (*line == ' ' || *line == '\t') ++line;
            if (!strncmp(line, "newmtl", 6)) {
                current = &materials[lastWord(line + 6, end)];
            } else if (current && !strncmp(line, "map_Kd", 6)) {
                current->diffuse = lastWord(line + 6, end);
            } else if (current && !strncmp(line, "map_Ks", 6)) {
                current->specular = lastWord(line + 6, end);
            } else if (current && (!strncmp(line, "map_Bump", 8) || !strncmp(line, "map_bump", 8))) {
                current->normal = lastWord(line + 8, end);
            } else if (current && (!strncmp(line, "bump", 4) || !strncmp(line, "norm", 4))) {
                current->normal = lastWord(line + 4, end);
            } else if (current && !strncmp(line, "map_Ka", 6)) {
                current->height = lastWord(line + 6, end);
            }
            line = *end ? end + 1 : end;
        }
    }

    Texture texture(const string &file, const char *type) {
        for (const Texture &t : textures_loaded)
            if (t.path == file) {
                Texture copy = t;
                copy.type = type;
                return copy;
            }
        Texture t;
        t.id = TextureFromFile(file.c_str(), directory);
        t.type = type;
        t.path = file;
        textures_loaded.push_back(t);
        return t;
    }

    struct Group {
        string material;
        vector<Vertex> vertices;
        vector<unsigned int> indices;
        unordered_map<unsigned long long, unsigned int> lookup;
    };

    void loadModel(string const &path) {
        directory = path.substr(0, path.find_last_of('/'));

        vector<char> text;
        if (!readFile(path, text)) {
            cout << "ERROR::OBJ:: can't read " << path << endl;
            return;
        }

        vector<glm::vec3> positions, normals;
        vector<glm::vec2> texcoords;
        map<string, Material> materials;
        vector<Group> groups(1);
        bool any_normals = false;

        for (char *line = text.data(); *line;) {
            char *end = strchr(line, '\n');
            if (!end) end = line + strlen(line);
            char saved = *end;
            *end = '\0';
            while (*line == ' ' || *line == '\t') ++line;

            if (line[0] == 'v' && line[1] == ' ') {
                char *p = line + 2;
                float x = strtof(p, &p), y = strtof(p, &p), z = strtof(p, &p);
                positions.push_back(glm::vec3(x, y, z));
            } else if (line[0] == 'v' && line[1] == 't') {
                char *p = line + 2;
                float u = strtof(p, &p), v = strtof(p, &p);
                texcoords.push_back(glm::vec2(u, 1.0f - v)); /* aiProcess_FlipUVs */
            } else if (line[0] == 'v' && line[1] == 'n') {
                char *p = line + 2;
                float x = strtof(p, &p), y = strtof(p, &p), z = strtof(p, &p);
                normals.push_back(glm::vec3(x, y, z));
            } else if (line[0] == 'f' && line[1] == ' ') {
                Group &g = groups.back();
                unsigned int corner[64];
                int count = 0;
                char *p = line + 2;
                while (*p && count < 64) {
                    while (*p == ' ' || *p == '\t' || *p == '\r') ++p;
                    if (!*p) break;
                    long vi = strtol(p, &p, 10), ti = 0, ni = 0;
                    if (*p == '/') {
                        ++p;
                        if (*p != '/') ti = strtol(p, &p, 10);
                        if (*p == '/') { ++p; ni = strtol(p, &p, 10); }
                    }
                    if (vi < 0) vi += (long)positions.size() + 1;
                    if (ti < 0) ti += (long)texcoords.size() + 1;
                    if (ni < 0) ni += (long)normals.size() + 1;
                    if (vi <= 0 || vi > (long)positions.size()) break;
                    if (ti < 0 || ti > (long)texcoords.size()) ti = 0;
                    if (ni < 0 || ni > (long)normals.size()) ni = 0;

                    unsigned long long key = ((unsigned long long)vi << 42) |
                                             ((unsigned long long)ti << 21) |
                                             (unsigned long long)ni;
                    auto found = g.lookup.find(key);
                    if (found != g.lookup.end()) {
                        corner[count++] = found->second;
                        continue;
                    }
                    Vertex vertex;
                    memset(&vertex, 0, sizeof(vertex));
                    vertex.Position = positions[vi - 1];
                    if (ti) vertex.TexCoords = texcoords[ti - 1];
                    if (ni) {
                        vertex.Normal = normals[ni - 1];
                        any_normals = true;
                    }
                    unsigned int index = (unsigned int)g.vertices.size();
                    g.vertices.push_back(vertex);
                    g.lookup.emplace(key, index);
                    corner[count++] = index;
                }
                for (int i = 1; i + 1 < count; ++i) { /* triangle fan */
                    g.indices.push_back(corner[0]);
                    g.indices.push_back(corner[i]);
                    g.indices.push_back(corner[i + 1]);
                }
            } else if (!strncmp(line, "usemtl", 6)) {
                string name = lastWord(line + 6, line + strlen(line));
                if (!groups.back().indices.empty()) groups.push_back(Group());
                groups.back().material = name;
            } else if (!strncmp(line, "mtllib", 6)) {
                loadMaterials(directory + '/' + lastWord(line + 6, line + strlen(line)), materials);
            }

            *end = saved;
            line = saved ? end + 1 : end;
        }

        for (Group &g : groups) {
            if (g.indices.empty()) continue;
            finishVertices(g.vertices, g.indices, !any_normals);

            vector<Texture> textures;
            auto m = materials.find(g.material);
            if (m != materials.end()) {
                if (!m->second.diffuse.empty()) textures.push_back(texture(m->second.diffuse, "texture_diffuse"));
                if (!m->second.specular.empty()) textures.push_back(texture(m->second.specular, "texture_specular"));
                if (!m->second.normal.empty()) textures.push_back(texture(m->second.normal, "texture_normal"));
                if (!m->second.height.empty()) textures.push_back(texture(m->second.height, "texture_height"));
            }
            meshes.push_back(Mesh(g.vertices, g.indices, textures));
        }
        cout << "OBJ " << path << ": " << meshes.size() << " meshes, "
             << positions.size() << " positions, " << textures_loaded.size() << " textures" << endl;
    }

    // Smooth normals where the file has none, and tangents, per vertex.
    static void finishVertices(vector<Vertex> &vertices, const vector<unsigned int> &indices,
                               bool make_normals) {
        for (Vertex &v : vertices) {
            v.Tangent = glm::vec3(0.0f);
            v.Bitangent = glm::vec3(0.0f);
            if (make_normals) v.Normal = glm::vec3(0.0f);
        }
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            Vertex &a = vertices[indices[i]], &b = vertices[indices[i + 1]], &c = vertices[indices[i + 2]];
            glm::vec3 e1 = b.Position - a.Position, e2 = c.Position - a.Position;
            if (make_normals) {
                glm::vec3 n = glm::cross(e1, e2);
                a.Normal += n; b.Normal += n; c.Normal += n;
            }
            glm::vec2 d1 = b.TexCoords - a.TexCoords, d2 = c.TexCoords - a.TexCoords;
            float det = d1.x * d2.y - d2.x * d1.y;
            if (det != 0.0f) {
                float r = 1.0f / det;
                glm::vec3 t = (e1 * d2.y - e2 * d1.y) * r;
                glm::vec3 bt = (e2 * d1.x - e1 * d2.x) * r;
                a.Tangent += t; b.Tangent += t; c.Tangent += t;
                a.Bitangent += bt; b.Bitangent += bt; c.Bitangent += bt;
            }
        }
        for (Vertex &v : vertices) {
            if (glm::length(v.Normal) > 0.0f) v.Normal = glm::normalize(v.Normal);
            if (glm::length(v.Tangent) > 0.0f) v.Tangent = glm::normalize(v.Tangent);
            if (glm::length(v.Bitangent) > 0.0f) v.Bitangent = glm::normalize(v.Bitangent);
            for (int k = 0; k < MAX_BONE_INFLUENCE; ++k) {
                v.m_BoneIDs[k] = -1;
                v.m_Weights[k] = 0.0f;
            }
        }
    }
};

#endif
