# Juan — Camera & Projection

Cuplikan kode asli `projek UAS.cpp` untuk dokumentasi modul; bukan program mandiri. Nomor baris mengacu pada file asli terbaru.

## Variabel kamera (baris 37–51)

```cpp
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
```

## Callback dan kontrol input (termasuk toggle proyeksi, kursor, & lampu) (baris 74–158)

```cpp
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
```

## Vertex shader dan transformasi (baris 163–181)

```cpp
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
```

## Inisialisasi callback & konfigurasi depth/culling (baris 461–470)

```cpp
    glfwSetFramebufferSizeCallback(window,framebuffer_size_callback);
    glfwSetCursorPosCallback(window,mouse_callback);
    glfwSetScrollCallback(window,scroll_callback);
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ std::cout << "Gagal menginisialisasi GLAD\n"; glfwTerminate(); return -1; }
    glEnable(GL_DEPTH_TEST); // Objek yang dekat menutupi objek di belakangnya.
    glDisable(GL_CULL_FACE); // Sisi model OBJ tetap terlihat meskipun urutan face berbeda.
```

## Render loop: viewport, depth, view dan projection (baris 529–550)

```cpp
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
```
