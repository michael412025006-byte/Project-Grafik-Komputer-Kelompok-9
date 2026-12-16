# Elfrido — Model Loading & Texture Mapping

Cuplikan kode asli `projek UAS.cpp` untuk dokumentasi modul sesuai pembagian tugas kelompok. Bukan program mandiri atau bukti penulis commit.

## Struktur Vertex, Mesh dan parser OBJ

```cpp
// Data dan pembacaan model OBJ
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
        glm::vec3 n = glm::normalize(glm::cross(b.Position - a.Position, c.Position - a.Position));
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
    std::cout << "Model berhasil dimuat: " << path << " (" << vertices.size() << " vertex)" << std::endl;
    return true;
}
```

## Pemuatan tekstur (4 kanal RGBA, alpha flattening, & fallback)

```cpp
// Memuat tekstur
// Selalu minta 4 kanal (RGBA) agar aman untuk PNG grayscale, grayscale+alpha,
// maupun RGB biasa (menghindari tampilan rusak atau hitam).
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
        std::cout << "Tekstur berhasil dimuat: " << path
                  << " (" << width << "x" << height << ", kanal asli=" << channels << ")\n";
    } else {
        // Tekstur warna polos sebagai cadangan jika gambar belum tersedia.
        unsigned char fallback[] = {fbR, fbG, fbB, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
        glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << "Tekstur gagal dimuat: " << path
                  << " | alasan: " << (stbi_failure_reason() ? stbi_failure_reason() : "tidak diketahui") << "\n";
    }
    stbi_image_free(data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return textureID;
}
```

## Geometri dasar dan koordinat UV

```cpp
// Bentuk dasar akuarium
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
    for(int f=0;f<6;f++){ int* q=faces[f]; addTriangle(d,p[q[0]],p[q[1]],p[q[2]],{0,0},{1,0},{1,1}); addTriangle(d,p[q[0]],p[q[2]],p[q[3]],{0,0},{1,1},{0,1}); }
    return createShape(d);
}

// Bidang datar 1 sisi menghadap +Z (dipakai untuk panel identitas kelompok).
Shape createQuad() {
    std::vector<float> d;
    addTriangle(d, {-0.5f,-0.5f,0.0f}, {0.5f,-0.5f,0.0f}, {0.5f,0.5f,0.0f}, {0,0}, {1,0}, {1,1});
    addTriangle(d, {-0.5f,-0.5f,0.0f}, {0.5f,0.5f,0.0f}, {-0.5f,0.5f,0.0f}, {0,0}, {1,1}, {0,1});
    return createShape(d);
}

Shape createSphere(int stacks=18, int slices=24) {
    std::vector<float> d;
    for(int i=0;i<stacks;i++){
        float v0=(float)i/stacks, v1=(float)(i+1)/stacks;
        float phi0=v0*PI, phi1=v1*PI;
        for(int j=0;j<slices;j++){
            float u0=(float)j/slices, u1=(float)(j+1)/slices;
            float th0=u0*2*PI, th1=u1*2*PI;
            auto point=[](float ph,float th){return glm::vec3(sin(ph)*cos(th),cos(ph),sin(ph)*sin(th));};
            glm::vec3 a=point(phi0,th0), b=point(phi1,th0), c=point(phi1,th1), e=point(phi0,th1);
            addTriangle(d,a,b,c,{u0,v0},{u0,v1},{u1,v1}); addTriangle(d,a,c,e,{u0,v0},{u1,v1},{u1,v0});
        }
    }
    return createShape(d);
}

void drawShape(unsigned int shader, const Shape& shape, const glm::mat4& model,
               const glm::vec3& color, unsigned int texture=0, bool textured=false,
               glm::vec2 uvScale = glm::vec2(1.0f), float emissive = 0.0f) {
    setMat4(shader,"model",model); setVec3(shader,"objectColor",color);
    glUniform2f(glGetUniformLocation(shader,"uvScale"),uvScale.x,uvScale.y);
    glUniform1f(glGetUniformLocation(shader,"emissive"),emissive);
    glUniform1i(glGetUniformLocation(shader,"useTexture"),textured?1:0);
    if(textured){ glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,texture); glUniform1i(glGetUniformLocation(shader,"texture1"),0); }
    glBindVertexArray(shape.VAO); glDrawArrays(GL_TRIANGLES,0,shape.vertexCount); glBindVertexArray(0);
}
```

## Pencarian tekstur diffuse dari MTL dan tekstur identitas

```cpp
// Mencari gambar warna yang dipakai oleh material MTL pada file OBJ.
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
    // Beberapa paket OBJ menyimpan MTL di folder yang sama dengan nama berbeda.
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
                    // Hilangkan tanda kutip jika nama file ditulis dengan kutip.
                    if (lastItem.size() >= 2 && lastItem.front() == '"' && lastItem.back() == '"')
                        lastItem = lastItem.substr(1, lastItem.size() - 2);
                    fs::path texturePath = mtlPath.parent_path() / lastItem;
                    if (fs::exists(texturePath)) return texturePath.string();
                }
            }
        }
    }

    // Fallback untuk aset yang MTL-nya tidak menyebut map_Kd secara benar.
    // Pilih gambar warna biasa, bukan normal map.
    try {
        for (const auto& entry : fs::recursive_directory_iterator(objPath.parent_path())) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                           [](unsigned char c) { return (char)std::tolower(c); });
            std::string name = entry.path().filename().string();
            std::string lower = name;
            std::transform(lower.begin(), lower.end(), lower.begin(),
                           [](unsigned char c) { return (char)std::tolower(c); });
            if ((ext == ".jpg" || ext == ".jpeg" || ext == ".png") &&
                lower.find("normal") == std::string::npos &&
                lower.find("roughness") == std::string::npos &&
                lower.find("metallic") == std::string::npos)
                return entry.path().string();
        }
    } catch (...) {}
    return "";
}

// Mencari file gambar identitas di folder textures tanpa peduli huruf besar/kecil atau ekstensi.
std::string findIdentityTexturePath() {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::exists("textures", ec) || !fs::is_directory("textures", ec)) return "";
    for (const auto& entry : fs::directory_iterator("textures", ec)) {
        if (!entry.is_regular_file(ec)) continue;
        std::string stem = entry.path().stem().string();
        std::transform(stem.begin(), stem.end(), stem.begin(),
                       [](unsigned char c) { return (char)std::tolower(c); });
        if (stem == "identitas" || stem == "identity" || stem.find("identitas") != std::string::npos) {
            return entry.path().string();
        }
    }
    return "";
}
```

## Rendering model dan fungsi pencarian OBJ (fungsi bersama)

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

void drawModel(unsigned int shader, const Mesh& mesh, const glm::vec3& position,
               const glm::vec3& scale, float angle, const glm::vec3& color,
               unsigned int texture = 0, bool textured = false) {
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, angle, glm::vec3(0, 1, 0));
    model = glm::scale(model, scale);
    setMat4(shader, "model", model);
    setVec3(shader, "objectColor", color);
    glUniform2f(glGetUniformLocation(shader, "uvScale"), 1.0f, 1.0f);
    glUniform1f(glGetUniformLocation(shader, "emissive"), 0.0f);
    glUniform1i(glGetUniformLocation(shader, "useTexture"), textured ? 1 : 0);
    if (textured) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(glGetUniformLocation(shader, "texture1"), 0);
    }
    mesh.Draw();
}
```

## Inisialisasi aset dalam main

```cpp
    unsigned int shader = createShaderProgram();
    Shape cube = createCube();
    Shape quad = createQuad();

    // TEKSTUR: gunakan gambar Base Color/Diffuse, bukan Normal atau Metallic.
    unsigned int sandTexture = loadTexture("textures/sand.jpg");
    unsigned int coralTexture = loadTexture("models/coral.obj/coral-reef-cluster_body_basecolor.jpg");
    unsigned int rockTexture = loadTexture("models/reef-rock/reef-rock-cluster_body_basecolor.jpg");
    unsigned int chestBodyTexture = loadTexture("models/treasure-chest/underwater-treasure-trove_body_basecolor.jpg");
    unsigned int chestLidTexture = loadTexture("models/treasure-chest/underwater-treasure-trove_lid_basecolor.jpg");
    std::string identityPath = findIdentityTexturePath();
    std::cout << "File identitas terdeteksi: " << (identityPath.empty() ? "TIDAK ADA" : identityPath) << "\n";
    // Warna latar panel identitas mengikuti warna dinding biru (0.12, 0.42, 0.58) -> RGB(31, 107, 148).
    unsigned int identityTexture = identityPath.empty()
        ? loadTexture("textures/identitas.png", 31, 107, 148, true)
        : loadTexture(identityPath.c_str(), 31, 107, 148, true);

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
```

## Penerapan tekstur pada lantai, panel identitas, dan objek

```cpp
        // 7. MENGGAMBAR OBJEK DI DALAM AKUARIUM
        // Lantai pasir (UV diulang 4x3 agar butiran pasir tampak tajam).
        glm::mat4 floorModel(1.0f);
        floorModel=glm::translate(floorModel,glm::vec3(0.0f,-1.55f,0.0f));
        floorModel=glm::scale(floorModel,glm::vec3(8.0f,0.12f,5.0f));
        drawShape(shader,cube,floorModel,glm::vec3(1.0f),sandTexture,true,glm::vec2(4.0f,3.0f));

        // DINDING AKUARIUM SEDERHANA.
        glm::mat4 back(1.0f);
        back=glm::translate(back,glm::vec3(0.0f,0.25f,-2.45f));
        back=glm::scale(back,glm::vec3(8.0f,3.7f,0.08f));
        drawShape(shader,cube,back,glm::vec3(0.12f,0.42f,0.58f));

        // PANEL IDENTITAS KELOMPOK (menampilkan nama & NIM anggota di dinding belakang).
        glm::mat4 idPanel(1.0f);
        idPanel=glm::translate(idPanel,glm::vec3(0.0f,0.25f,-2.40f));
        idPanel=glm::scale(idPanel,glm::vec3(4.2f,2.6f,1.0f));
        drawShape(shader,quad,idPanel,glm::vec3(1.0f),identityTexture,true,glm::vec2(1.0f,1.0f),0.20f);

        glm::mat4 leftWall(1.0f);
        leftWall=glm::translate(leftWall,glm::vec3(-4.0f,0.25f,0.0f));
        leftWall=glm::scale(leftWall,glm::vec3(0.08f,3.7f,4.9f));
        drawShape(shader,cube,leftWall,glm::vec3(0.10f,0.35f,0.48f));
        glm::mat4 rightWall(1.0f);
        rightWall=glm::translate(rightWall,glm::vec3(4.0f,0.25f,0.0f));
        rightWall=glm::scale(rightWall,glm::vec3(0.08f,3.7f,4.9f));
        drawShape(shader,cube,rightWall,glm::vec3(0.10f,0.35f,0.48f));

        // BATU KARANG OBJ: dua posisi agar dasar akuarium lebih terisi.
        if (rockLoaded) {
            drawModel(shader,rockMesh,glm::vec3(-2.75f,-1.02f,-1.55f),
                      glm::vec3(0.95f,0.72f,0.85f),0.25f,
                      glm::vec3(1.0f),rockTexture,true);
            drawModel(shader,rockMesh,glm::vec3(2.75f,-1.05f,-1.55f),
                      glm::vec3(0.78f,0.62f,0.72f),-0.45f,
                      glm::vec3(1.0f),rockTexture,true);
        }

        // TERUMBU KARANG OBJ.
        if (coralLoaded) {
            drawModel(shader,coralMesh,glm::vec3(-1.75f,-0.62f,-1.55f),
                      glm::vec3(0.85f,0.95f,0.85f),0.0f,
                      glm::vec3(1.0f),coralTexture,true);
            drawModel(shader,coralMesh,glm::vec3(1.2f,-0.72f,-1.35f),
                      glm::vec3(0.68f,0.75f,0.68f),0.65f,
                      glm::vec3(1.0f),coralTexture,true);
        }

        // PETI HARTA KARUN OBJ.
        if (chestLoaded) {
            drawModel(shader,chestMesh,glm::vec3(0.15f,-1.02f,0.65f),
                      glm::vec3(0.72f,0.58f,0.72f),-0.25f,
                      glm::vec3(1.0f),chestBodyTexture,true);
        }
```
