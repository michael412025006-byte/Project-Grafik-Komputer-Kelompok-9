# Michael — Lighting & Animation

## Variabel pencahayaan, arah ikan, dan waktu (baris 53–58)

```cpp
bool lightOn = true;
glm::vec3 lightPosition(0.0f, 4.0f, 4.0f);
// Offset arah depan masing-masing model ikan (tekan 1/2 untuk putar 180 derajat, 3/4 untuk 90 derajat).
float fish1YawOffset = PI;
float fish2YawOffset = PI * 0.5f;
float deltaTime = 0.0f, lastFrame = 0.0f;
```

## Kontrol lampu dan arah ikan melalui keyboard (fungsi processInput) (baris 104–158)

```cpp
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

## Vertex shader: posisi dan normal (baris 163–181)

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

## Fragment shader: Phong Lighting (baris 183–223)

```cpp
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
uniform float emissive;
void main(){
    vec3 baseColor = objectColor;
    if(useTexture) baseColor *= texture(texture1, TexCoord * uvScale).rgb;

    // AMBIENT: nuansa biru, intensitas berdenyut perlahan (0.25 - 0.40).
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
```

## Transformasi, kalkulasi sudut hadap, dan penggambaran ikan (baris 495–520)

```cpp
// Menghitung sudut putar sumbu Y dari vektor gerak (dx, dz) di bidang XZ.
float headingYaw(float dx, float dz, float modelForwardOffset) {
    return atan2(-dz, dx) + modelForwardOffset;
}

void drawFish(unsigned int shader, const Mesh& fish, glm::vec3 position,
              float scale, float angle, glm::vec3 color,
              unsigned int texture = 0, bool textured = false) {
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, angle, glm::vec3(0,1,0));
    model = glm::scale(model, glm::vec3(scale));
    setMat4(shader,"model",model);
    setVec3(shader,"objectColor",color);
    glUniform2f(glGetUniformLocation(shader,"uvScale"),1.0f,1.0f);
    glUniform1f(glGetUniformLocation(shader,"emissive"),0.0f);
    glUniform1i(glGetUniformLocation(shader,"useTexture"),textured?1:0);
    if (textured) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,texture);
        glUniform1i(glGetUniformLocation(shader,"texture1"),0);
    }
    fish.Draw();
}
```

## Perhitungan deltaTime dan clamping (baris 594–605)

```cpp
    float animationTime = 0.0f;
    while(!glfwWindowShouldClose(window)){
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        // Clamping mencegah lonjakan gerakan saat aplikasi sempat berhenti.
        if(deltaTime > 0.05f) deltaTime = 0.05f;
        if(deltaTime < 0.0f) deltaTime = 0.0f;
        animationTime += deltaTime;
        processInput(window);
```

## Pengiriman uniform pencahayaan (baris 624–629)

```cpp
        setVec3(shader,"viewPos",cameraPos);
        setVec3(shader,"lightColor",glm::vec3(0.72f,0.88f,1.0f));
        setVec3(shader,"lightPos",lightPosition);
        setFloat(shader,"time",animationTime);
        glUniform1i(glGetUniformLocation(shader,"lightEnabled"),lightOn?1:0);
```

## Animasi kedua ikan (baris 695–732)

```cpp
        // ---- ANIMASI IKAN (berbasis waktu, pola angka 8) ----
        // deltaTime dipakai agar gerakan ikan tidak bergantung pada FPS.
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

            // Ubah 0.65f untuk mengatur ukuran ikan pertama.
            drawFish(shader,fish1,fishPos1,0.65f,angle1,glm::vec3(1.0f),fish1Texture,!fish1TexturePath.empty());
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

            // Ubah 0.48f untuk mengatur ukuran ikan kedua.
            drawFish(shader,fish2,fishPos2,0.48f,angle2,glm::vec3(1.0f),fish2Texture,!fish2TexturePath.empty());
        }
```
