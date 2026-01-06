#include "../common/objloader.hpp"
#include "../common/texture.hpp"
#include <GL/glew.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <glm/glm.hpp>
#include <unordered_map>
#include <cctype>
#include <memory>
#include <filesystem>

// Helper function
static inline void glClearError() {
    while (glGetError() != GL_NO_ERROR) {}
}

// Create a simple white texture as fallback
static unsigned int createWhiteTexture() {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    unsigned char white[] = {255, 255, 255, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    return textureID;
}

static std::string trim(const std::string& str) {
    size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    size_t end = str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }
    return str.substr(start, end - start);
}

static std::string resolvePath(const std::string& baseDir, const std::string& relative) {
    if (relative.empty()) {
        return relative;
    }
    if (relative.size() > 1 && (relative[0] == '/' || relative[1] == ':')) {
        return relative;
    }
    return baseDir + "/" + relative;
}

static std::string toLower(const std::string& str) {
    std::string out = str;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

static std::string resolveTexturePath(const std::string& baseDir, const std::string& texPath) {
    namespace fs = std::filesystem;
    std::string resolved = resolvePath(baseDir, texPath);
    if (fs::exists(resolved)) {
        return resolved;
    }

    fs::path searchDir = fs::path(baseDir) / ".." / "textures";
    if (!fs::exists(searchDir)) {
        return resolved;
    }

    std::string targetStem = toLower(fs::path(texPath).stem().string());
    for (const auto& entry : fs::recursive_directory_iterator(searchDir)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        if (toLower(entry.path().stem().string()) == targetStem) {
            return entry.path().string();
        }
    }

    return resolved;
}

struct MaterialInfo {
    glm::vec3 diffuse = glm::vec3(1.0f);
    std::string texturePath;
    std::string metallicPath;
    std::string roughnessPath;
};

static std::unordered_map<std::string, MaterialInfo> parseMTL(const std::string& mtlPath) {
    std::unordered_map<std::string, MaterialInfo> materialInfo;
    std::ifstream file(mtlPath);
    if (!file.is_open()) {
        return materialInfo;
    }

    std::string line;
    std::string currentMaterial;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;
        if (cmd == "newmtl") {
            iss >> currentMaterial;
            if (!currentMaterial.empty() && materialInfo.find(currentMaterial) == materialInfo.end()) {
                materialInfo[currentMaterial] = MaterialInfo{};
            }
        } else if (cmd == "map_Kd") {
            std::string rest;
            std::getline(iss, rest);
            std::string texPath = trim(rest);
            if (!currentMaterial.empty() && !texPath.empty()) {
                materialInfo[currentMaterial].texturePath = texPath;
            }
        } else if (cmd == "map_Pm") {
            std::string rest;
            std::getline(iss, rest);
            std::string texPath = trim(rest);
            if (!currentMaterial.empty() && !texPath.empty()) {
                materialInfo[currentMaterial].metallicPath = texPath;
            }
        } else if (cmd == "map_Pr") {
            std::string rest;
            std::getline(iss, rest);
            std::string texPath = trim(rest);
            if (!currentMaterial.empty() && !texPath.empty()) {
                materialInfo[currentMaterial].roughnessPath = texPath;
            }
        } else if (cmd == "Kd") {
            float r = 1.0f, g = 1.0f, b = 1.0f;
            iss >> r >> g >> b;
            if (!currentMaterial.empty()) {
                materialInfo[currentMaterial].diffuse = glm::vec3(r, g, b);
            }
        }
    }

    return materialInfo;
}

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::string materialName;
    unsigned int textureID;
    glm::vec3 baseColor;
    bool hasTexture;
    glm::vec2 uvScale;
    unsigned int metallicID;
    unsigned int roughnessID;
    bool hasMetallic;
    bool hasRoughness;
    bool alphaTest;
    float alphaCutoff;
};

static std::vector<std::unique_ptr<Texture>> g_textureStore;

Mesh::Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID)
    : vertices(verts), indices(inds), textureID(texID), baseColor(1.0f), hasTexture(true),
      uvScale(1.0f),
      metallicID(0), roughnessID(0), hasMetallic(false), hasRoughness(false),
      alphaTest(false), alphaCutoff(0.5f),
      VAO(0), VBO(0), EBO(0) {
    setupMesh();
}

Mesh::Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID,
           const glm::vec3& color, bool textured)
    : vertices(verts), indices(inds), textureID(texID), baseColor(color), hasTexture(textured),
      uvScale(1.0f),
      metallicID(0), roughnessID(0), hasMetallic(false), hasRoughness(false),
      alphaTest(false), alphaCutoff(0.5f),
      VAO(0), VBO(0), EBO(0) {
    setupMesh();
}

Mesh::Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID,
           const glm::vec3& color, bool textured, const glm::vec2& uvScaleIn)
    : vertices(verts), indices(inds), textureID(texID), baseColor(color), hasTexture(textured),
      uvScale(uvScaleIn),
      metallicID(0), roughnessID(0), hasMetallic(false), hasRoughness(false),
      alphaTest(false), alphaCutoff(0.5f),
      VAO(0), VBO(0), EBO(0) {
    setupMesh();
}

Mesh::Mesh(const std::vector<Vertex>& verts, const std::vector<unsigned int>& inds, unsigned int texID,
           const glm::vec3& color, bool textured, const glm::vec2& uvScaleIn,
           unsigned int metallicTexID, bool hasMetallicTex,
           unsigned int roughnessTexID, bool hasRoughnessTex,
           bool alphaTestEnabled, float alphaCutoffValue)
    : vertices(verts), indices(inds), textureID(texID), baseColor(color), hasTexture(textured),
      uvScale(uvScaleIn),
      metallicID(metallicTexID), roughnessID(roughnessTexID),
      hasMetallic(hasMetallicTex), hasRoughness(hasRoughnessTex),
      alphaTest(alphaTestEnabled), alphaCutoff(alphaCutoffValue),
      VAO(0), VBO(0), EBO(0) {
    setupMesh();
}
Mesh::~Mesh() {
    if (VAO != 0) glDeleteVertexArrays(1, &VAO);
    if (VBO != 0) glDeleteBuffers(1, &VBO);
    if (EBO != 0) glDeleteBuffers(1, &EBO);
}

void Mesh::setupMesh() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    if (VAO == 0 || VBO == 0 || EBO == 0) {
        std::cerr << "ERROR: Failed to generate buffers!" << std::endl;
        return;
    }

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

    // Position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    // Normal attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // TexCoord attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "OpenGL error in setupMesh: " << err << std::endl;
    }
}

void Mesh::draw(unsigned int shaderID) const {
    if (indices.empty() || VAO == 0) {
        return;
    }

    GLenum err;
    
    // Clear previous errors
    while (glGetError() != GL_NO_ERROR) {}
    
    GLint baseColorLoc = glGetUniformLocation(shaderID, "baseColor");
    if (baseColorLoc >= 0) {
        glUniform3fv(baseColorLoc, 1, &baseColor[0]);
    }

    GLint hasTextureLoc = glGetUniformLocation(shaderID, "hasTexture");
    if (hasTextureLoc >= 0) {
        glUniform1i(hasTextureLoc, hasTexture ? 1 : 0);
    }

    GLint uvScaleLoc = glGetUniformLocation(shaderID, "uvScale");
    if (uvScaleLoc >= 0) {
        glUniform2fv(uvScaleLoc, 1, &uvScale[0]);
    }

    GLint hasMetallicLoc = glGetUniformLocation(shaderID, "hasMetallic");
    if (hasMetallicLoc >= 0) {
        glUniform1i(hasMetallicLoc, hasMetallic ? 1 : 0);
    }
    GLint hasRoughnessLoc = glGetUniformLocation(shaderID, "hasRoughness");
    if (hasRoughnessLoc >= 0) {
        glUniform1i(hasRoughnessLoc, hasRoughness ? 1 : 0);
    }

    GLint alphaTestLoc = glGetUniformLocation(shaderID, "alphaTest");
    if (alphaTestLoc >= 0) {
        glUniform1i(alphaTestLoc, alphaTest ? 1 : 0);
    }
    GLint alphaCutoffLoc = glGetUniformLocation(shaderID, "alphaCutoff");
    if (alphaCutoffLoc >= 0) {
        glUniform1f(alphaCutoffLoc, alphaCutoff);
    }

    glActiveTexture(GL_TEXTURE0);
    if (hasTexture) {
        glBindTexture(GL_TEXTURE_2D, textureID);
    } else {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glActiveTexture(GL_TEXTURE1);
    if (hasMetallic) {
        glBindTexture(GL_TEXTURE_2D, metallicID);
    } else {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glActiveTexture(GL_TEXTURE2);
    if (hasRoughness) {
        glBindTexture(GL_TEXTURE_2D, roughnessID);
    } else {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glBindVertexArray(VAO);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        return;
    }
    
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void ObjLoader::loadOBJ(const std::string& filename, std::vector<Mesh>& meshes) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open: " << filename << std::endl;
        return;
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> texCoords;
    std::vector<MeshData> pendingMeshes;
    std::vector<Vertex> currentVertices;
    std::vector<unsigned int> currentIndices;

    std::string line;
    int lineCount = 0;
    int faceCount = 0;
    std::string mtlFilename;
    std::unordered_map<std::string, MaterialInfo> materialInfo;
    std::unordered_map<std::string, unsigned int> textureCache;
    unsigned int currentTextureID = createWhiteTexture();
    unsigned int currentMetallicID = 0;
    unsigned int currentRoughnessID = 0;
    std::string currentMaterial;
    glm::vec3 currentBaseColor(1.0f);
    bool currentHasTexture = false;
    glm::vec2 currentUvScale(1.0f);
    bool currentHasMetallic = false;
    bool currentHasRoughness = false;
    bool currentAlphaTest = false;
    float currentAlphaCutoff = 0.5f;
    std::string basePath = ".";
    size_t lastSlash = filename.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        basePath = filename.substr(0, lastSlash);
    }
    
    while (std::getline(file, line)) {
        lineCount++;
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "mtllib") {
            iss >> mtlFilename;
            if (!mtlFilename.empty()) {
                std::string mtlPath = resolvePath(basePath, mtlFilename);
                materialInfo = parseMTL(mtlPath);
            }
        } else if (cmd == "usemtl") {
            std::string materialName;
            iss >> materialName;
            if (!currentVertices.empty() && !currentIndices.empty()) {
                pendingMeshes.push_back({currentVertices, currentIndices, currentMaterial, currentTextureID, currentBaseColor, currentHasTexture, currentUvScale,
                                         currentMetallicID, currentRoughnessID, currentHasMetallic, currentHasRoughness,
                                         currentAlphaTest, currentAlphaCutoff});
                currentVertices.clear();
                currentIndices.clear();
            }
            currentMaterial = materialName;
            std::string lowerMaterial = toLower(materialName);
            auto matIt = materialInfo.find(materialName);
            if (matIt != materialInfo.end()) {
                currentBaseColor = matIt->second.diffuse;
            } else {
                currentBaseColor = glm::vec3(1.0f);
            }

            // Default UV scale, tweak per material family
            currentUvScale = glm::vec2(1.0f);
            if (lowerMaterial.find("grass") != std::string::npos || lowerMaterial == "green") {
                currentUvScale = glm::vec2(0.25f);
            } else if (lowerMaterial.find("road_marking") != std::string::npos) {
                currentUvScale = glm::vec2(1.5f);
            }

            currentHasTexture = false;
            currentHasMetallic = false;
            currentHasRoughness = false;
            currentAlphaTest = false;
            currentAlphaCutoff = 0.5f;
            if (matIt != materialInfo.end() && !matIt->second.texturePath.empty()) {
                std::string texPath = resolveTexturePath(basePath, matIt->second.texturePath);
                if (std::filesystem::exists(texPath)) {
                    auto cacheIt = textureCache.find(texPath);
                    if (cacheIt != textureCache.end()) {
                        currentTextureID = cacheIt->second;
                        currentHasTexture = true;
                    } else {
                        g_textureStore.emplace_back(std::make_unique<Texture>(texPath));
                        currentTextureID = g_textureStore.back()->ID;
                        textureCache[texPath] = currentTextureID;
                        currentHasTexture = true;
                    }
                } else {
                    currentTextureID = createWhiteTexture();
                    currentHasTexture = false;
                }
            } else {
                currentTextureID = createWhiteTexture();
                currentHasTexture = false;
            }

            if (matIt != materialInfo.end() && !matIt->second.metallicPath.empty()) {
                std::string texPath = resolveTexturePath(basePath, matIt->second.metallicPath);
                if (std::filesystem::exists(texPath)) {
                    auto cacheIt = textureCache.find(texPath);
                    if (cacheIt != textureCache.end()) {
                        currentMetallicID = cacheIt->second;
                        currentHasMetallic = true;
                    } else {
                        g_textureStore.emplace_back(std::make_unique<Texture>(texPath));
                        currentMetallicID = g_textureStore.back()->ID;
                        textureCache[texPath] = currentMetallicID;
                        currentHasMetallic = true;
                    }
                }
            }

            if (matIt != materialInfo.end() && !matIt->second.roughnessPath.empty()) {
                std::string texPath = resolveTexturePath(basePath, matIt->second.roughnessPath);
                if (std::filesystem::exists(texPath)) {
                    auto cacheIt = textureCache.find(texPath);
                    if (cacheIt != textureCache.end()) {
                        currentRoughnessID = cacheIt->second;
                        currentHasRoughness = true;
                    } else {
                        g_textureStore.emplace_back(std::make_unique<Texture>(texPath));
                        currentRoughnessID = g_textureStore.back()->ID;
                        textureCache[texPath] = currentRoughnessID;
                        currentHasRoughness = true;
                    }
                }
            }

            if (lowerMaterial.find("trees_sheet") != std::string::npos ||
                lowerMaterial.find("tree") != std::string::npos) {
                currentAlphaTest = true;
                currentAlphaCutoff = 0.3f;
            }
        } else if (cmd == "v") {
            float x, y, z;
            iss >> x >> y >> z;
            positions.push_back(glm::vec3(x, y, z));
        } else if (cmd == "vn") {
            float x, y, z;
            iss >> x >> y >> z;
            normals.push_back(glm::normalize(glm::vec3(x, y, z)));
        } else if (cmd == "vt") {
            float u, v;
            iss >> u >> v;
            texCoords.push_back(glm::vec2(u, v));
        } else if (cmd == "f") {
            faceCount++;
            std::string vertex;
            std::vector<Vertex> faceVertices;
            
            while (iss >> vertex) {
                Vertex v;
                v.position = glm::vec3(0.0f);
                v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
                v.texCoord = glm::vec2(0.0f);

                size_t pos1 = vertex.find('/');
                size_t pos2 = (pos1 != std::string::npos) ? vertex.find('/', pos1 + 1) : std::string::npos;

                try {
                    // Position index
                    int rawPosIdx = std::stoi(vertex.substr(0, pos1 != std::string::npos ? pos1 : vertex.length()));
                    int posIdx = (rawPosIdx < 0) ? (int)positions.size() + rawPosIdx : rawPosIdx - 1;
                    if (posIdx >= 0 && posIdx < (int)positions.size()) {
                        v.position = positions[posIdx];
                    }

                    // Texture coord index
                    if (pos1 != std::string::npos && pos2 != std::string::npos) {
                        std::string texStr = vertex.substr(pos1 + 1, pos2 - pos1 - 1);
                        if (!texStr.empty()) {
                            int rawTexIdx = std::stoi(texStr);
                            int texIdx = (rawTexIdx < 0) ? (int)texCoords.size() + rawTexIdx : rawTexIdx - 1;
                            if (texIdx >= 0 && texIdx < (int)texCoords.size()) {
                                v.texCoord = texCoords[texIdx];
                            }
                        }
                    }

                    // Normal index
                    if (pos2 != std::string::npos) {
                        int rawNormIdx = std::stoi(vertex.substr(pos2 + 1));
                        int normIdx = (rawNormIdx < 0) ? (int)normals.size() + rawNormIdx : rawNormIdx - 1;
                        if (normIdx >= 0 && normIdx < (int)normals.size()) {
                            v.normal = normals[normIdx];
                        }
                    }

                    faceVertices.push_back(v);
                } catch (const std::exception& e) {
                    std::cerr << "Error parsing vertex: " << vertex << " - " << e.what() << std::endl;
                }
            }

            if (faceVertices.size() >= 3) {
                for (size_t i = 1; i + 1 < faceVertices.size(); ++i) {
                    currentVertices.push_back(faceVertices[0]);
                    currentIndices.push_back(currentVertices.size() - 1);

                    currentVertices.push_back(faceVertices[i]);
                    currentIndices.push_back(currentVertices.size() - 1);

                    currentVertices.push_back(faceVertices[i + 1]);
                    currentIndices.push_back(currentVertices.size() - 1);
                }
            }
        }
    }

    file.close();

    if (!currentVertices.empty() && !currentIndices.empty()) {
        pendingMeshes.push_back({currentVertices, currentIndices, currentMaterial, currentTextureID, currentBaseColor, currentHasTexture, currentUvScale,
                                 currentMetallicID, currentRoughnessID, currentHasMetallic, currentHasRoughness,
                                 currentAlphaTest, currentAlphaCutoff});
    }

    if (!pendingMeshes.empty()) {
        glm::vec3 minBounds(1e9f), maxBounds(-1e9f);
        for (const auto& meshData : pendingMeshes) {
            for (const auto& v : meshData.vertices) {
                minBounds = glm::min(minBounds, v.position);
                maxBounds = glm::max(maxBounds, v.position);
            }
        }
        glm::vec3 center = (minBounds + maxBounds) * 0.5f;

        for (auto& meshData : pendingMeshes) {
            for (auto& v : meshData.vertices) {
                v.position -= center;
            }
            Mesh mesh(meshData.vertices, meshData.indices, meshData.textureID,
                                  meshData.baseColor, meshData.hasTexture, meshData.uvScale,
                                  meshData.metallicID, meshData.hasMetallic,
                                  meshData.roughnessID, meshData.hasRoughness,
                                  meshData.alphaTest, meshData.alphaCutoff);
            mesh.materialName = meshData.materialName;
            meshes.push_back(std::move(mesh));
        }
    } else {
        std::cerr << "Failed to load OBJ - no vertices or indices!" << std::endl;
    }
}
