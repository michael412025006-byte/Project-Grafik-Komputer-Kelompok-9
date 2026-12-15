# Juan — Camera & Projection

Cuplikan kode asli `projek UAS.cpp` untuk dokumentasi modul; bukan program mandiri. Nomor baris mengacu pada file asli.

## Variabel kamera (baris 24–37)

```cpp
const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 700;
const float PI = 3.14159265359f;

// Kamera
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

## Callback dan kontrol input (termasuk toggle lampu bersama) (baris 41–97)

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
    float sensitivity = 0.10f;
    xoffset *= sensitivity; yoffset *= sensitivity;
    yaw += xoffset; pitch += yoffset;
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
    // Kecepatan kamera. Angka lebih besar membuat gerakan lebih cepat.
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

## Vertex shader dan transformasi (baris 99–118)

```cpp
// Shader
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

## Inisialisasi callback (baris 554–560)

```cpp
    glfwSetFramebufferSizeCallback(window,framebuffer_size_callback);
    glfwSetCursorPosCallback(window,mouse_callback);
    glfwSetScrollCallback(window,scroll_callback);
    glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ std::cout << "Gagal menginisialisasi GLAD\n"; glfwTerminate(); return -1; }
    glEnable(GL_DEPTH_TEST); // Objek yang dekat menutupi objek di belakangnya.
```

## Render loop: viewport, depth, view dan projection (baris 618–635)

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
        if(usePerspective) projection = glm::perspective(glm::radians(fov),aspect,0.1f,100.0f);
        else projection = glm::ortho(-5.5f*aspect,5.5f*aspect,-4.0f,4.0f,0.1f,100.0f);
        setMat4(shader,"view",view);
        setMat4(shader,"projection",projection);
        setVec3(shader,"viewPos",cameraPos);
```

