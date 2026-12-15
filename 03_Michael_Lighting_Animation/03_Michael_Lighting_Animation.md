# Michael — Lighting & Animation

Cuplikan kode asli `projek UAS.cpp` untuk dokumentasi modul, bukan program mandiri. Nomor baris mengacu pada file asli. Beberapa bagian digunakan bersama modul lain.

## Variabel pencahayaan dan waktu (baris 38–39)

```cpp
bool lightOn = true;
float deltaTime = 0.0f, lastFrame = 0.0f;
```

## Kontrol lampu melalui keyboard (fungsi processInput) (baris 69–97)

```cpp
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

## Vertex shader: posisi dan normal (baris 100–118)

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

## Fragment shader: Phong Lighting (baris 120–150)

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
void main(){
    vec3 baseColor = objectColor;
    if(useTexture) baseColor *= texture(texture1, TexCoord).rgb;
    vec3 ambient = 0.55 * lightColor;
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.25 * spec * lightColor;
    vec3 result;
    if(lightEnabled) result = (ambient + diffuse + specular) * baseColor;
    else result = 0.65 * baseColor;
    FragColor = vec4(result, 1.0);
}
)";
```

## Transformasi dan penggambaran ikan (baris 464–480)

```cpp
void drawFish(unsigned int shader, const Mesh& fish, glm::vec3 position,
              float scale, float angle, glm::vec3 color,
              unsigned int texture = 0, bool textured = false) {
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, angle, glm::vec3(0,1,0));
    model = glm::scale(model, glm::vec3(scale));
    setMat4(shader,"model",model);
    setVec3(shader,"objectColor",color);
    glUniform1i(glGetUniformLocation(shader,"useTexture"),textured?1:0);
    if (textured) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,texture);
        glUniform1i(glGetUniformLocation(shader,"texture1"),0);
    }
    fish.Draw();
}
```

## Perhitungan deltaTime dan clamping (baris 609–618)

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

## Pengiriman uniform pencahayaan (baris 635–638)

```cpp
        setVec3(shader,"viewPos",cameraPos);
        setVec3(shader,"lightColor",glm::vec3(1.0f,1.0f,1.0f));
        setVec3(shader,"lightPos",glm::vec3(0.0f,4.0f,4.0f));
        glUniform1i(glGetUniformLocation(shader,"lightEnabled"),lightOn?1:0);
```

## Animasi kedua ikan (baris 699–716)

```cpp
        // Animasi ikan
        // deltaTime dipakai agar gerakan ikan tidak bergantung pada FPS.
        float t = animationTime;
        if(fish1Loaded){
            glm::vec3 fishPos1(1.8f*sin(t*0.75f),
                               0.15f+0.35f*sin(t*1.4f),-0.55f);
            float angle1 = (cos(t*0.75f)>=0.0f)?0.0f:PI;
            // Ubah 0.65f untuk mengatur ukuran ikan pertama.
            drawFish(shader,fish1,fishPos1,0.65f,angle1,glm::vec3(1.0f),fish1Texture,!fish1TexturePath.empty());
        }
        if(fish2Loaded){
            glm::vec3 fishPos2(1.15f*cos(t*0.55f+PI),
                               0.65f+0.28f*sin(t*1.1f),
                               0.75f*sin(t*0.55f+PI));
            float angle2 = -t*0.55f;
            // Ubah 0.48f untuk mengatur ukuran ikan kedua.
            drawFish(shader,fish2,fishPos2,0.48f,angle2,glm::vec3(1.0f),fish2Texture,!fish2TexturePath.empty());
        }
```

## Ringkasan

- Ambient 0.55, diffuse berdasarkan dot product, dan specular 0.25 dengan eksponen 32.
- Tombol L mengubah status pencahayaan. Saat nonaktif, shader menggunakan 0.65 kali warna dasar.
- deltaTime dibatasi antara 0 dan 0.05 detik dan diakumulasi ke animationTime.
- Kedua ikan bergerak menggunakan fungsi sinus dan cosinus.
- Cuplikan ini belum diuji sebagai program mandiri dan tidak membuktikan riwayat commit individu.
