// Proyek UAS: Akuarium 3D (Kelompok 9 - Akuarium Terumbu Karang)
// Kontrol:
//   W A S D        : gerak kamera
//   Space / L-Ctrl : naik / turun
//   Mouse          : arah pandang (pitch dibatasi +-89 derajat)
//   Scroll         : zoom (FOV pada Perspective, area pandang pada Orthographic)
//   P / O          : proyeksi Perspective / Orthographic
//   L              : lampu utama ON/OFF
//   Panah          : gerakkan lampu pada sumbu X/Z
//   PageUp/PageDown: gerakkan lampu naik/turun (sumbu Y)
//   M              : lepas/tangkap kursor mouse
//   1 / 2          : putar arah ikan 1 / 2 sebesar 180 derajat
//   3 / 4          : putar arah ikan 1 / 2 sebesar 90 derajat
//   ESC            : keluar

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <system_error>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 700;
const float PI = 3.14159265359f;

// ---------------------------------------------------------------------------
// Kamera
// ---------------------------------------------------------------------------
glm::vec3 cameraPos(0.0f, 0.65f, 9.5f);
glm::vec3 cameraFront(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);
float yaw = -90.0f, pitch = 0.0f;
float lastX = SCR_WIDTH / 2.0f, lastY = SCR_HEIGHT / 2.0f;
float fov = 45.0f;
bool firstMouse = true;
bool mouseCaptured = true;
bool usePerspective = true;
bool lightOn = true;
float deltaTime = 0.0f, lastFrame = 0.0f;

// Posisi lampu utama (bisa digerakkan dengan tombol panah / PageUp / PageDown).
glm::vec3 lightPosition(0.0f, 4.0f, 4.0f);

// ---------------------------------------------------------------------------
// Arah depan model ikan.
// Konvensi: yaw = atan2(-dz, dx) + offset  (offset 0 = kepala model di +X).
// Jika salah satu ikan terlihat berenang mundur, ubah offset ikan tersebut:
//   - tambah/kurangi PI (putar 180 derajat).
// ---------------------------------------------------------------------------
// Nilai awal bisa diubah saat program berjalan:
//   Tombol 1 / 2 : putar ikan 1 / ikan 2 sebesar 180 derajat (jika berenang mundur)
//   Tombol 3 / 4 : putar ikan 1 / ikan 2 sebesar 90 derajat (jika menyamping)
// Nilai offset terbaru dicetak di konsol; salin ke baris di bawah agar permanen.
float fish1YawOffset = PI;         // kepala model ikan 1 di -X
float fish2YawOffset = PI * 0.5f;  // kepala model ikan 2 di +Z

float headingYaw(float dx, float dz, float offset) {
    return atan2(-dz, dx) + offset;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (!mouseCaptured) return;
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos; lastY = (float)ypos;
    float sensitivity = 0.10f; //mengubah sesitivity kamera mouse
    xoffset *= sensitivity; yoffset *= sensitivity;
    yaw += xoffset; pitch += yoffset;
    // Clamping pitch agar kamera tidak terbalik (gimbal flip).
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(direction);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    fov -= (float)yoffset;
    if (fov < 15.0f) fov = 15.0f;
    if (fov > 75.0f) fov = 75.0f;
}

void processInput(GLFWwindow* window) {
    // Kecepatan kamera dikalikan deltaTime agar stabil di berbagai FPS.
    float speed = 4.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) cameraPos.y += speed;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) cameraPos.y -= speed;

    // Penyetelan arah depan model ikan (sekali tekan = satu langkah).
    static bool k1Was = false, k2Was = false, k3Was = false, k4Was = false;
    bool k1 = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
    bool k2 = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;
    bool k3 = glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS;
    bool k4 = glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS;
    bool fishChanged = false;
    if (k1 && !k1Was) { fish1YawOffset += PI;        fishChanged = true; }
    if (k2 && !k2Was) { fish2YawOffset += PI;        fishChanged = true; }
    if (k3 && !k3Was) { fish1YawOffset += PI * 0.5f; fishChanged = true; }
    if (k4 && !k4Was) { fish2YawOffset += PI * 0.5f; fishChanged = true; }
    k1Was = k1; k2Was = k2; k3Was = k3; k4Was = k4;
    if (fishChanged)
        std::cout << "Offset ikan 1 = " << glm::degrees(fish1YawOffset)
                  << " derajat | ikan 2 = " << glm::degrees(fish2YawOffset) << " derajat\n";

    // Gerak lampu utama.
    float ls = 3.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT)      == GLFW_PRESS) lightPosition.x -= ls;
    if (glfwGetKey(window, GLFW_KEY_RIGHT)     == GLFW_PRESS) lightPosition.x += ls;
    if (glfwGetKey(window, GLFW_KEY_UP)        == GLFW_PRESS) lightPosition.z -= ls;
    if (glfwGetKey(window, GLFW_KEY_DOWN)      == GLFW_PRESS) lightPosition.z += ls;
    if (glfwGetKey(window, GLFW_KEY_PAGE_UP)   == GLFW_PRESS) lightPosition.y += ls;
    if (glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) lightPosition.y -= ls;

    static bool pWasDown = false, oWasDown = false, lWasDown = false, mWasDown = false;
    bool pDown = glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS;
    bool oDown = glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS;
    bool lDown = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
    bool mDown = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
    if (pDown && !pWasDown) usePerspective = true;
    if (oDown && !oWasDown) usePerspective = false;
    if (lDown && !lWasDown) lightOn = !lightOn;
    if (mDown && !mWasDown) {
        mouseCaptured = !mouseCaptured;
        glfwSetInputMode(window, GLFW_CURSOR, mouseCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        firstMouse = true;
    }
    pWasDown = pDown; oWasDown = oDown; lWasDown = lDown; mWasDown = mDown;
}

// ---------------------------------------------------------------------------
// Shader (Phong Lighting: Ambient + Diffuse + Specular di Fragment Shader)
// ---------------------------------------------------------------------------
const char* vertexShaderSource = R"(
#version 330 core
layout (location=0) in vec3 aPos;
layout (location=1) in vec3 aNormal;
layout (location=2) in vec2 aTexCoord;
out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main(){
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;
    gl_Position = projection * view * worldPos;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform bool lightEnabled;
uniform bool useTexture;
uniform sampler2D texture1;
uniform float time;
uniform vec2 uvScale;
uniform float emissive; // cahaya tambahan agar objek (mis. panel identitas) tetap terbaca
void main(){
    vec3 baseColor = objectColor;
    if(useTexture) baseColor *= texture(texture1, TexCoord * uvScale).rgb;

    // AMBIENT: nuansa biru, intensitas berdenyut perlahan (0.25 - 0.40).
    // Ambient tidak ikut mati saat lampu utama OFF supaya akuarium tetap terlihat.
    float ambientPulse = 0.25 + 0.15 * (0.5 + 0.5 * sin(time * 2.0));
    vec3 ambient = ambientPulse * vec3(0.42, 0.68, 1.0);

    // DIFFUSE: bergantung sudut antara normal permukaan dan arah ke lampu.
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = 0.8 * diff * lightColor;

    // SPECULAR: pantulan mengkilap bergantung arah pandang kamera.
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.25 * spec * lightColor;

    // Tombol L hanya mengatur komponen diffuse + specular dari lampu utama.
    vec3 result = ambient * baseColor;
    if(lightEnabled) result += (diffuse + specular) * baseColor;
    result += emissive * baseColor;
    FragColor = vec4(clamp(result, 0.0, 1.0), 1.0);
}
)";

unsigned int createShaderProgram() {
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertexShaderSource, NULL);
    glCompileShader(vs);
    int success; char infoLog[1024];
    glGetShaderiv(vs, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(vs, 1024, NULL, infoLog); std::cout << "Vertex shader error: " << infoLog << std::endl; }

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragmentShaderSource, NULL);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(fs, 1024, NULL, infoLog); std::cout << "Fragment shader error: " << infoLog << std::endl; }

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) { glGetProgramInfoLog(program, 1024, NULL, infoLog); std::cout << "Program link error: " << infoLog << std::endl; }
    glDeleteShader(vs); glDeleteShader(fs);
    return program;
}

void setMat4(unsigned int shader, const std::string& name, const glm::mat4& value) {
    glUniformMatrix4fv(glGetUniformLocation(shader, name.c_str()), 1, GL_FALSE, glm::value_ptr(value));
}
void setVec3(unsigned int shader, const std::string& name, const glm::vec3& value) {
    glUniform3fv(glGetUniformLocation(shader, name.c_str()), 1, glm::value_ptr(value));
}

// ---------------------------------------------------------------------------
// Data dan pembacaan model OBJ
// ---------------------------------------------------------------------------
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO = 0, VBO = 0, EBO = 0;

    Mesh() {}
    Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds) {
        vertices = verts; indices = inds; setupMesh();
    }
    void setupMesh() {
        glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO); glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
        glBindVertexArray(0);
    }
    void Draw() const {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
    void Destroy() {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (EBO) glDeleteBuffers(1, &EBO);
        VAO = VBO = EBO = 0;
    }
};

// Membaca titik, koordinat tekstur, normal, dan sisi dari file OBJ.
bool loadObj(const std::string& path, Mesh& result) {
    std::ifstream file(path);
    if (!file.is_open()) { std::cout << "Tidak dapat membuka model: " << path << std::endl; return false; }
    std::vector<glm::vec3> positions, normals;
    std::vector<glm::vec2> texcoords;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::map<std::string, unsigned int> uniqueVertices;
    std::string line;

    auto resolveIndex = [](int index, int count) { return index > 0 ? index - 1 : count + index; };
    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string type; stream >> type;
        if (type == "v") {
            glm::vec3 p; stream >> p.x >> p.y >> p.z; positions.push_back(p);
        } else if (type == "vt") {
            glm::vec2 t; stream >> t.x >> t.y; texcoords.push_back(t);
        } else if (type == "vn") {
            glm::vec3 n; stream >> n.x >> n.y >> n.z; normals.push_back(n);
        } else if (type == "f") {
            std::vector<unsigned int> face;
            std::string token;
            while (stream >> token) {
                auto found = uniqueVertices.find(token);
                if (found != uniqueVertices.end()) { face.push_back(found->second); continue; }
                int vi = 0, ti = 0, ni = 0;
                size_t first = token.find('/');
                size_t second = first == std::string::npos ? std::string::npos : token.find('/', first + 1);
                try {
                    if (first == std::string::npos) vi = std::stoi(token);
                    else {
                        vi = std::stoi(token.substr(0, first));
                        if (second == std::string::npos) {
                            std::string part = token.substr(first + 1); if (!part.empty()) ti = std::stoi(part);
                        } else {
                            std::string tpart = token.substr(first + 1, second - first - 1);
                            std::string npart = token.substr(second + 1);
                            if (!tpart.empty()) ti = std::stoi(tpart);
                            if (!npart.empty()) ni = std::stoi(npart);
                        }
                    }
                } catch (...) { continue; }
                vi = resolveIndex(vi, (int)positions.size());
                if (vi < 0 || vi >= (int)positions.size()) continue;
                Vertex v{}; v.Position = positions[vi];
                v.Normal = glm::vec3(0.0f); v.TexCoords = glm::vec2(0.0f);
                if (ti != 0) { ti = resolveIndex(ti, (int)texcoords.size()); if (ti >= 0 && ti < (int)texcoords.size()) v.TexCoords = texcoords[ti]; }
                if (ni != 0) { ni = resolveIndex(ni, (int)normals.size()); if (ni >= 0 && ni < (int)normals.size()) v.Normal = normals[ni]; }
                unsigned int newIndex = (unsigned int)vertices.size();
                vertices.push_back(v); uniqueVertices[token] = newIndex; face.push_back(newIndex);
            }
            // Triangulasi polygon menggunakan triangle fan.
            for (size_t i = 1; i + 1 < face.size(); ++i) {
                indices.push_back(face[0]); indices.push_back(face[i]); indices.push_back(face[i + 1]);
            }
        }
    }
    if (vertices.empty() || indices.empty()) { std::cout << "Model OBJ kosong/tidak terbaca: " << path << std::endl; return false; }

    // Hitung normal untuk vertex yang tidak memiliki vn di file OBJ.
    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        Vertex& a = vertices[indices[i]]; Vertex& b = vertices[indices[i + 1]]; Vertex& c = vertices[indices[i + 2]];
        glm::vec3 cr = glm::cross(b.Position - a.Position, c.Position - a.Position);
        if (glm::length(cr) < 1e-8f) continue; // segitiga degenerate, hindari NaN
        glm::vec3 n = glm::normalize(cr);
        if (glm::length(a.Normal) < 0.001f) a.Normal += n;
        if (glm::length(b.Normal) < 0.001f) b.Normal += n;
        if (glm::length(c.Normal) < 0.001f) c.Normal += n;
    }
    for (auto& v : vertices) {
        if (glm::length(v.Normal) > 0.001f) v.Normal = glm::normalize(v.Normal);
        else v.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
    }

    // Pusatkan dan samakan ukuran model agar OBJ dari sumber berbeda mudah ditempatkan.
    glm::vec3 minPoint(1e9f), maxPoint(-1e9f);
    for (const auto& v : vertices) { minPoint = glm::min(minPoint, v.Position); maxPoint = glm::max(maxPoint, v.Position); }
    glm::vec3 center = (minPoint + maxPoint) * 0.5f;
    glm::vec3 size = maxPoint - minPoint;
    float largest = glm::max(size.x, glm::max(size.y, size.z));
    if (largest > 0.0001f) {
        for (auto& v : vertices) v.Position = (v.Position - center) * (2.0f / largest);
    }
    result = Mesh(vertices, indices);
    std::cout << "Model berhasil dimuat: " << path << " (" << vertices.size() << " vertex, "
              << indices.size() / 3 << " face)" << std::endl;
    return true;
}

// ---------------------------------------------------------------------------
// Memuat tekstur
// Gambar SELALU dibaca sebagai RGBA (4 kanal) agar aman untuk PNG grayscale,
// grayscale+alpha, palette, atau transparan.
// flattenOnBackground = true : piksel transparan digabung dengan warna (fbR,fbG,fbB),
//                              dipakai untuk gambar identitas.
// ---------------------------------------------------------------------------
unsigned int loadTexture(const char* path, unsigned char fbR = 180, unsigned char fbG = 180, unsigned char fbB = 180,
                         bool flattenOnBackground = false) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    int width = 0, height = 0, channels = 0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &channels, 4);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (data) {
        if (flattenOnBackground) {
            for (int i = 0; i < width * height; ++i) {
                float a = data[i * 4 + 3] / 255.0f;
                data[i * 4 + 0] = (unsigned char)(data[i * 4 + 0] * a + fbR * (1.0f - a));
                data[i * 4 + 1] = (unsigned char)(data[i * 4 + 1] * a + fbG * (1.0f - a));
                data[i * 4 + 2] = (unsigned char)(data[i * 4 + 2] * a + fbB * (1.0f - a));
                data[i * 4 + 3] = 255;
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << "Tekstur berhasil dimuat: " << path << " (" << width << "x" << height
                  << ", kanal asli: " << channels << ")" << std::endl;
    } else {
        // Tekstur warna polos sebagai cadangan jika gambar belum tersedia.
        unsigned char fallback[] = {fbR, fbG, fbB, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
        glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << "Tekstur tidak ditemukan, memakai warna cadangan: " << path << std::endl;
        // Info diagnosa: alasan dari stb_image dan apakah file benar-benar ada di folder kerja.
        std::error_code ec;
        std::cout << "  alasan stb_image : " << stbi_failure_reason() << "\n"
                  << "  file ada?        : " << (std::filesystem::exists(path, ec) ? "YA (file ada tapi gagal dibaca)" : "TIDAK") << "\n"
                  << "  path lengkap     : " << std::filesystem::absolute(path, ec).string() << std::endl;
    }
    stbi_image_free(data);
    // Wrapping GL_REPEAT untuk tiling; filtering trilinear (mipmap) saat mengecil, linear saat membesar.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return textureID;
}

// ---------------------------------------------------------------------------
// Mencari file gambar identitas secara otomatis di folder textures/.
// Tidak peduli huruf besar/kecil dan ekstensi (png/jpg/jpeg/bmp). Nama file cukup
// mengandung kata "identity" atau "identitas" (mis. Identity.png, identity.png.png).
// ---------------------------------------------------------------------------
std::string toLowerStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

std::string findIdentityTexturePath() {
    namespace fs = std::filesystem;
    const char* folders[] = { "textures", "../textures", "../../textures", "." };
    for (const char* folder : folders) {
        std::error_code ec;
        if (!fs::exists(folder, ec) || !fs::is_directory(folder, ec)) continue;
        for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            std::string stem = toLowerStr(it->path().stem().string());
            std::string ext = toLowerStr(it->path().extension().string());
            bool nameOk = stem.find("identity") != std::string::npos || stem.find("identitas") != std::string::npos;
            bool extOk = (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp");
            if (nameOk && extOk) return it->path().string();
        }
    }
    return "";
}

// ---------------------------------------------------------------------------
// Bentuk dasar (kubus & panel) untuk lantai, dinding, tanaman, dan identitas
// ---------------------------------------------------------------------------
struct Shape { unsigned int VAO = 0, VBO = 0; int vertexCount = 0; };

Shape createShape(const std::vector<float>& data) {
    Shape shape; shape.vertexCount = (int)data.size() / 8;
    glGenVertexArrays(1, &shape.VAO); glGenBuffers(1, &shape.VBO);
    glBindVertexArray(shape.VAO); glBindBuffer(GL_ARRAY_BUFFER, shape.VBO);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0); return shape;
}

void addTriangle(std::vector<float>& d, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                 glm::vec2 ta, glm::vec2 tb, glm::vec2 tc) {
    glm::vec3 n = glm::normalize(glm::cross(b-a, c-a));
    glm::vec3 p[3] = {a,b,c}; glm::vec2 uv[3] = {ta,tb,tc};
    for (int i=0;i<3;i++) { d.push_back(p[i].x); d.push_back(p[i].y); d.push_back(p[i].z);
        d.push_back(n.x); d.push_back(n.y); d.push_back(n.z); d.push_back(uv[i].x); d.push_back(uv[i].y); }
}

Shape createCube() {
    std::vector<float> d;
    glm::vec3 p[8] = {{-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},{0.5f,0.5f,-0.5f},{-0.5f,0.5f,-0.5f},
                      {-0.5f,-0.5f,0.5f},{0.5f,-0.5f,0.5f},{0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f}};
    int faces[6][4]={{0,1,2,3},{5,4,7,6},{4,0,3,7},{1,5,6,2},{3,2,6,7},{4,5,1,0}};
    for(int f=0;f<6;f++){
        int* q=faces[f];
        // Urutan titik dibalik (counter-clockwise dilihat dari luar) agar normal
        // menghadap KELUAR kubus.
        addTriangle(d,p[q[0]],p[q[2]],p[q[1]],{0,0},{1,1},{1,0});
        addTriangle(d,p[q[0]],p[q[3]],p[q[2]],{0,0},{0,1},{1,1});
    }
    return createShape(d);
}

// Panel datar 1x1 pada bidang XY, menghadap +Z, UV normal (0,0 kiri-bawah -> 1,1 kanan-atas).
// Dipakai untuk menampilkan gambar identitas tanpa ter-mirror.
Shape createQuad() {
    std::vector<float> d;
    glm::vec3 a(-0.5f,-0.5f,0.0f), b(0.5f,-0.5f,0.0f), c(0.5f,0.5f,0.0f), e(-0.5f,0.5f,0.0f);
    addTriangle(d, a, b, c, {0,0}, {1,0}, {1,1});
    addTriangle(d, a, c, e, {0,0}, {1,1}, {0,1});
    return createShape(d);
}

void drawShape(unsigned int shader, const Shape& shape, const glm::mat4& model,
               const glm::vec3& color, unsigned int texture=0, bool textured=false,
               const glm::vec2& uvScale=glm::vec2(1.0f)) {
    setMat4(shader,"model",model); setVec3(shader,"objectColor",color);
    glUniform2f(glGetUniformLocation(shader,"uvScale"),uvScale.x,uvScale.y);
    glUniform1i(glGetUniformLocation(shader,"useTexture"),textured?1:0);
    if(textured){ glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,texture); glUniform1i(glGetUniformLocation(shader,"texture1"),0); }
    glBindVertexArray(shape.VAO); glDrawArrays(GL_TRIANGLES,0,shape.vertexCount); glBindVertexArray(0);
}

// ---------------------------------------------------------------------------
// Mencari gambar warna (map_Kd) yang dipakai oleh material MTL pada file OBJ.
// ---------------------------------------------------------------------------
std::string findDiffuseTextureForObj(const std::string& objFile) {
    namespace fs = std::filesystem;
    fs::path objPath(objFile);
    std::ifstream obj(objPath);
    if (!obj.is_open()) return "";

    std::string mtlName, line;
    while (std::getline(obj, line)) {
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key == "mtllib") {
            std::getline(row, mtlName);
            if (!mtlName.empty() && mtlName[0] == ' ') mtlName.erase(0, 1);
            break;
        }
    }

    std::vector<fs::path> mtlCandidates;
    if (!mtlName.empty()) mtlCandidates.push_back(objPath.parent_path() / mtlName);
    if (mtlCandidates.empty() || !fs::exists(mtlCandidates.front())) {
        try {
            for (const auto& entry : fs::directory_iterator(objPath.parent_path())) {
                if (entry.is_regular_file() && entry.path().extension() == ".mtl")
                    mtlCandidates.push_back(entry.path());
            }
        } catch (...) {}
    }

    for (const auto& mtlPath : mtlCandidates) {
        std::ifstream mtl(mtlPath);
        if (!mtl.is_open()) continue;
        while (std::getline(mtl, line)) {
            std::istringstream row(line);
            std::string key;
            row >> key;
            if (key == "map_Kd") {
                std::string item, lastItem;
                while (row >> item) lastItem = item; // nama file berada di akhir baris map_Kd
                if (!lastItem.empty()) {
                    if (lastItem.size() >= 2 && lastItem.front() == '\"' && lastItem.back() == '\"')
                        lastItem = lastItem.substr(1, lastItem.size() - 2);
                    fs::path texturePath = mtlPath.parent_path() / lastItem;
                    if (fs::exists(texturePath)) return texturePath.string();
                }
            }
        }
    }

    // Fallback: pilih gambar warna biasa, bukan normal/roughness/metallic map.
    try {
        for (const auto& entry : fs::recursive_directory_iterator(objPath.parent_path())) {
            if (!entry.is_regular_file()) continue;
            std::string ext = toLowerStr(entry.path().extension().string());
            std::string lower = toLowerStr(entry.path().filename().string());
            if ((ext == ".jpg" || ext == ".jpeg" || ext == ".png") &&
                lower.find("normal") == std::string::npos &&
                lower.find("roughness") == std::string::npos &&
                lower.find("metallic") == std::string::npos)
                return entry.path().string();
        }
    } catch (...) {}
    return "";
}

void drawModel(unsigned int shader, const Mesh& mesh, const glm::vec3& position,
               const glm::vec3& scale, float angle, const glm::vec3& color,
               unsigned int texture = 0, bool textured = false) {
    // Urutan transformasi: Translate -> Rotate -> Scale (lokal -> dunia).
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, angle, glm::vec3(0, 1, 0));
    model = glm::scale(model, scale);
    setMat4(shader, "model", model);
    setVec3(shader, "objectColor", color);
    glUniform2f(glGetUniformLocation(shader, "uvScale"), 1.0f, 1.0f);
    glUniform1i(glGetUniformLocation(shader, "useTexture"), textured ? 1 : 0);
    if (textured) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(glGetUniformLocation(shader, "texture1"), 0);
    }
    mesh.Draw();
}

void drawFish(unsigned int shader, const Mesh& fish, glm::vec3 position,
              float scale, float angle, glm::vec3 color,
              unsigned int texture = 0, bool textured = false) {
    drawModel(shader, fish, position, glm::vec3(scale), angle, color, texture, textured);
}

// ---------------------------------------------------------------------------
// MAIN
// ---------------------------------------------------------------------------
int main() {
    std::cout << "==============================================\n";
    std::cout << "       INTERACTIVE 3D AQUARIUM\n";
    std::cout << "WASD: gerak kamera | Mouse: lihat sekitar\n";
    std::cout << "P: Perspective | O: Orthographic | Scroll: Zoom\n";
    std::cout << "L: Lampu ON/OFF | Panah/PgUp/PgDn: gerak lampu\n";
    std::cout << "1/2: balik arah ikan 1/2 | 3/4: putar 90 derajat | M: mouse | ESC: keluar\n";
    std::cout << "==============================================\n";

    std::cout << "Folder kerja: " << std::filesystem::current_path().string()
              << "  (folder textures/ dan models/ harus ada di sini)\n";
    if (!glfwInit()) { std::cout << "Gagal menginisialisasi GLFW\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH,SCR_HEIGHT,"Interactive 3D Aquarium",NULL,NULL);
    if(!window){ std::cout << "Gagal membuat window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window,framebuffer_size_callback);
    glfwSetCursorPosCallback(window,mouse_callback);
    glfwSetScrollCallback(window,scroll_callback);
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ std::cout << "Gagal menginisialisasi GLAD\n"; glfwTerminate(); return -1; }
    glEnable(GL_DEPTH_TEST); // Objek yang dekat menutupi objek di belakangnya.
    glDisable(GL_CULL_FACE); // Sisi model OBJ tetap terlihat meskipun urutan face berbeda.

    unsigned int shader = createShaderProgram();
    Shape cube = createCube();
    Shape quad = createQuad();

    // TEKSTUR: gunakan gambar Base Color/Diffuse, bukan Normal atau Metallic.
    unsigned int sandTexture = loadTexture("textures/sand.jpg", 194, 178, 128);
    unsigned int coralTexture = loadTexture("models/coral.obj/coral-reef-cluster_body_basecolor.jpg");
    unsigned int rockTexture = loadTexture("models/reef-rock/reef-rock-cluster_body_basecolor.jpg");
    unsigned int chestTexture = loadTexture("models/treasure-chest/underwater-treasure-trove_body_basecolor.jpg");

    // Tekstur identitas kelompok (Nomor Kelompok + NIM) di textures/Identity.png.
    // File dicari otomatis (huruf besar/kecil tidak masalah). Warna cadangan = biru dinding.
    std::string identityPath = findIdentityTexturePath();
    bool identityFound = !identityPath.empty();
    if (identityFound) std::cout << "File identitas ditemukan: " << identityPath << std::endl;
    else std::cout << "PERINGATAN: file identitas (mis. textures/Identity.png) TIDAK ditemukan.\n";
    unsigned int identityTexture = loadTexture(
        identityFound ? identityPath.c_str() : "textures/Identity.png", 31, 107, 148, true);

    // MEMUAT MODEL OBJ.
    Mesh fish1, fish2, coralMesh, rockMesh, chestMesh;

    bool fish1Loaded = loadObj(
        "models/fish1.obj/source/model_936327512498/fish1.obj", fish1);
    bool fish2Loaded = loadObj(
        "models/fish2.obj/source/TropicalFish_obj/TropicalFish_obj/fish2.obj", fish2);
    bool coralLoaded = loadObj("models/coral.obj/coral-reef-cluster.obj", coralMesh);
    bool rockLoaded = loadObj("models/reef-rock/reef-rock-cluster.obj", rockMesh);
    bool chestLoaded = loadObj("models/treasure-chest/underwater-treasure-trove.obj", chestMesh);

    // Ambil tekstur warna dari material kedua ikan.
    std::string fish1TexturePath = findDiffuseTextureForObj(
        "models/fish1.obj/source/model_936327512498/fish1.obj");
    std::string fish2TexturePath = findDiffuseTextureForObj(
        "models/fish2.obj/source/TropicalFish_obj/TropicalFish_obj/fish2.obj");
    unsigned int fish1Texture = 0;
    unsigned int fish2Texture = 0;
    if (!fish1TexturePath.empty()) fish1Texture = loadTexture(fish1TexturePath.c_str());
    else std::cout << "Tekstur warna ikan 1 tidak ditemukan dari file MTL.\n";
    if (!fish2TexturePath.empty()) fish2Texture = loadTexture(fish2TexturePath.c_str());
    else std::cout << "Tekstur warna ikan 2 tidak ditemukan dari file MTL.\n";
    std::cout << "Tekstur ikan 1: " << (fish1TexturePath.empty() ? "TIDAK ADA" : fish1TexturePath) << std::endl;
    std::cout << "Tekstur ikan 2: " << (fish2TexturePath.empty() ? "TIDAK ADA" : fish2TexturePath) << std::endl;

    std::cout << "\nStatus model:\n"
              << "Ikan 1: " << (fish1Loaded ? "BERHASIL" : "GAGAL") << "\n"
              << "Ikan 2: " << (fish2Loaded ? "BERHASIL" : "GAGAL") << "\n"
              << "Terumbu karang: " << (coralLoaded ? "BERHASIL" : "GAGAL") << "\n"
              << "Batu: " << (rockLoaded ? "BERHASIL" : "GAGAL") << "\n"
              << "Peti: " << (chestLoaded ? "BERHASIL" : "GAGAL") << "\n"
              << "Identitas: " << (identityFound ? "BERHASIL" : "GAGAL (file tidak ditemukan)") << "\n\n";

    float animationTime = 0.0f;
    while(!glfwWindowShouldClose(window)){
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        // Clamping anti-frame spike: mencegah lonjakan gerakan saat aplikasi sempat berhenti
        // dan menjaga kecepatan tetap stabil saat V-Sync ON/OFF.
        if(deltaTime > 0.05f) deltaTime = 0.05f;
        if(deltaTime < 0.0f) deltaTime = 0.0f;
        animationTime += deltaTime;
        processInput(window);

        int displayWidth, displayHeight;
        glfwGetFramebufferSize(window,&displayWidth,&displayHeight);
        if(displayHeight == 0) displayHeight = 1;
        glViewport(0,0,displayWidth,displayHeight);
        glClearColor(0.025f,0.18f,0.28f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader);
        glm::mat4 view = glm::lookAt(cameraPos,cameraPos+cameraFront,cameraUp);
        float aspect = (float)displayWidth/(float)displayHeight;
        glm::mat4 projection;
        if(usePerspective) {
            projection = glm::perspective(glm::radians(fov),aspect,0.1f,100.0f);
        } else {
            float z = fov / 45.0f; // scroll tetap berfungsi sebagai zoom di mode Orthographic
            projection = glm::ortho(-5.5f*aspect*z,5.5f*aspect*z,-4.0f*z,4.0f*z,0.1f,100.0f);
        }
        setMat4(shader,"view",view);
        setMat4(shader,"projection",projection);
        setVec3(shader,"viewPos",cameraPos);
        setVec3(shader,"lightColor",glm::vec3(0.72f,0.88f,1.0f));
        setVec3(shader,"lightPos",lightPosition);
        glUniform1f(glGetUniformLocation(shader,"time"),animationTime);
        glUniform1i(glGetUniformLocation(shader,"lightEnabled"),lightOn?1:0);
        glUniform1f(glGetUniformLocation(shader,"emissive"),0.0f);

        // ---- OBJEK DI DALAM AKUARIUM ----
        // Lantai pasir (UV di-tiling 4x3 dengan GL_REPEAT).
        glm::mat4 floorModel(1.0f);
        floorModel=glm::translate(floorModel,glm::vec3(0.0f,-1.55f,0.0f));
        floorModel=glm::scale(floorModel,glm::vec3(8.0f,0.12f,5.0f));
        drawShape(shader,cube,floorModel,glm::vec3(1.0f),sandTexture,true,
                  glm::vec2(4.0f,3.0f));

        // Dinding belakang (polos biru). Gambar identitas ditempel terpisah di panel di depannya.
        glm::mat4 back(1.0f);
        back=glm::translate(back,glm::vec3(0.0f,0.25f,-2.45f));
        back=glm::scale(back,glm::vec3(8.0f,3.7f,0.08f));
        drawShape(shader,cube,back,glm::vec3(0.12f,0.42f,0.58f));

        // PANEL IDENTITAS (Nomor Kelompok + NIM) tepat di depan dinding belakang.
        // Permukaan depan dinding ada di z = -2.45 + 0.04 = -2.41, panel digeser ke -2.40.
        // emissive membuat gambar tetap terang walau lampu OFF / ambient redup.
        glm::mat4 identityModel(1.0f);      
        identityModel=glm::translate(identityModel,glm::vec3(0.0f,0.25f,-2.40f));
        identityModel=glm::scale(identityModel,glm::vec3(7.92f,3.7f,1.0f));
        glUniform1f(glGetUniformLocation(shader,"emissive"),0.20f);
        drawShape(shader,quad,identityModel,glm::vec3(1.0f),identityTexture,true,
                  glm::vec2(1.0f,1.0f));
        glUniform1f(glGetUniformLocation(shader,"emissive"),0.0f);

        glm::mat4 leftWall(1.0f);
        leftWall=glm::translate(leftWall,glm::vec3(-4.0f,0.25f,0.0f));
        leftWall=glm::scale(leftWall,glm::vec3(0.08f,3.7f,4.9f));
        drawShape(shader,cube,leftWall,glm::vec3(0.10f,0.35f,0.48f));
        glm::mat4 rightWall(1.0f);
        rightWall=glm::translate(rightWall,glm::vec3(4.0f,0.25f,0.0f));
        rightWall=glm::scale(rightWall,glm::vec3(0.08f,3.7f,4.9f));
        drawShape(shader,cube,rightWall,glm::vec3(0.10f,0.35f,0.48f));

        // Batu karang OBJ: dua posisi agar dasar akuarium lebih terisi.
        if (rockLoaded) {
            drawModel(shader,rockMesh,glm::vec3(-2.75f,-1.02f,-1.55f),
                      glm::vec3(0.95f,0.72f,0.85f),0.25f,
                      glm::vec3(1.0f),rockTexture,true);
            drawModel(shader,rockMesh,glm::vec3(2.75f,-1.05f,-1.55f),
                      glm::vec3(0.78f,0.62f,0.72f),-0.45f,
                      glm::vec3(1.0f),rockTexture,true);
        }

        // Terumbu karang OBJ. Posisi ke-2 digeser agar tidak menabrak tanaman/batu.
        if (coralLoaded) {
            drawModel(shader,coralMesh,glm::vec3(-1.75f,-0.62f,-1.55f),
                      glm::vec3(0.85f,0.95f,0.85f),0.0f,
                      glm::vec3(1.0f),coralTexture,true);
            drawModel(shader,coralMesh,glm::vec3(1.2f,-0.72f,-1.35f),
                      glm::vec3(0.68f,0.75f,0.68f),0.65f,
                      glm::vec3(1.0f),coralTexture,true);
        }

        // Peti harta karun OBJ.
        if (chestLoaded) {
            drawModel(shader,chestMesh,glm::vec3(0.15f,-1.02f,0.65f),
                      glm::vec3(0.72f,0.58f,0.72f),-0.25f,
                      glm::vec3(1.0f),chestTexture,true);
        }

        // Tanaman air sederhana.
        for(int i=0;i<6;i++){
            float x=-1.6f+i*0.62f;
            glm::mat4 plant(1.0f);
            plant=glm::translate(plant,glm::vec3(x,-0.55f,-2.3f));
            plant=glm::rotate(plant,glm::radians((float)(i%2==0?-12:12)),glm::vec3(0,0,1));
            plant=glm::scale(plant,glm::vec3(0.10f,0.9f+(i%3)*0.22f,0.10f));
            drawShape(shader,cube,plant,glm::vec3(0.10f,0.55f,0.28f));
        }

        // ---- ANIMASI IKAN (berbasis waktu, pola angka 8) ----
        float t = animationTime;

        if(fish1Loaded){
            float speed1 = 0.48f;
            float phase1 = t * speed1;

            glm::vec3 fishPos1(
                1.45f * sin(phase1),
                0.15f + 0.18f * sin(phase1 * 2.0f),
                -0.70f + 0.75f * sin(phase1) * cos(phase1)
            );
            // Turunan posisi terhadap waktu = arah gerak; kepala ikan mengikuti arah ini.
            float dx1 = 1.45f * speed1 * cos(phase1);
            float dz1 = 0.75f * speed1 * cos(2.0f * phase1);
            float angle1 = headingYaw(dx1, dz1, fish1YawOffset);

            drawFish(shader,fish1,fishPos1,0.65f,angle1,
                     glm::vec3(1.0f),fish1Texture,!fish1TexturePath.empty());
        }

        if(fish2Loaded){
            float speed2 = 0.38f;
            float phase2 = t * speed2 + PI;

            glm::vec3 fishPos2(
                1.15f * sin(phase2),
                0.95f + 0.16f * sin(phase2 * 2.0f),
                0.85f * sin(phase2) * cos(phase2)
            );
            float dx2 = 1.15f * speed2 * cos(phase2);
            float dz2 = 0.85f * speed2 * cos(2.0f * phase2);
            float angle2 = headingYaw(dx2, dz2, fish2YawOffset);

            drawFish(shader,fish2,fishPos2,0.48f,angle2,
                     glm::vec3(1.0f),fish2Texture,!fish2TexturePath.empty());
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Pembersihan memori GPU.
    glDeleteVertexArrays(1,&cube.VAO);
    glDeleteBuffers(1,&cube.VBO);
    glDeleteVertexArrays(1,&quad.VAO);
    glDeleteBuffers(1,&quad.VBO);
    fish1.Destroy(); fish2.Destroy(); coralMesh.Destroy(); rockMesh.Destroy(); chestMesh.Destroy();
    glDeleteTextures(1,&sandTexture);
    glDeleteTextures(1,&coralTexture);
    glDeleteTextures(1,&rockTexture);
    glDeleteTextures(1,&chestTexture);
    glDeleteTextures(1,&identityTexture);
    if (fish1Texture != 0) glDeleteTextures(1,&fish1Texture);
    if (fish2Texture != 0) glDeleteTextures(1,&fish2Texture);
    glDeleteProgram(shader);
    glfwTerminate();
    return 0;
}
