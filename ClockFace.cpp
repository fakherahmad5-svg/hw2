#include <glad/glad.h>
#include <vector>
#include <learnopengl/shader_m.h>
#include <glm/glm.hpp>
#include <cmath>

struct ClockVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

class ClockFace {
public:
    ClockFace(float radius, glm::vec3 color, int segments = 64) {
        this->color = color;
        model = glm::mat4(1.0f);
        
        // Create circle vertices with normals
        std::vector<ClockVertex> vertices;
        
        // Center vertex
        ClockVertex center;
        center.position = glm::vec3(0.0f, 0.0f, 0.0f);
        center.normal = glm::vec3(0.0f, 0.0f, 1.0f);
        center.texCoord = glm::vec2(0.5f, 0.5f);
        vertices.push_back(center);
        
        // Circle vertices
        for (int i = 0; i <= segments; i++) {
            float angle = 2.0f * 3.14159265359f * i / segments;
            ClockVertex v;
            v.position = glm::vec3(radius * cos(angle), radius * sin(angle), 0.0f);
            v.normal = glm::vec3(0.0f, 0.0f, 1.0f);
            v.texCoord = glm::vec2(0.5f + 0.5f * cos(angle), 0.5f + 0.5f * sin(angle));
            vertices.push_back(v);
        }
        
        vertexCount = static_cast<int>(vertices.size());
        
        // Setup VAO, VBO
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(ClockVertex), &vertices[0], GL_STATIC_DRAW);
        
        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ClockVertex), (void*)0);
        glEnableVertexAttribArray(0);
        
        // Normal attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ClockVertex), (void*)offsetof(ClockVertex, normal));
        glEnableVertexAttribArray(1);
        
        // Texture coordinate attribute
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(ClockVertex), (void*)offsetof(ClockVertex, texCoord));
        glEnableVertexAttribArray(2);
        
        glBindVertexArray(0);
    }
    
    void transformation(glm::mat4 t) {
        model = t;
    }
    
    void draw(Shader &shader) {
        shader.setVec3("objectColor", color);
        shader.setMat4("model", model);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, vertexCount);
        glBindVertexArray(0);
    }
    
    void deleteBuffers() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
    
private:
    glm::vec3 color;
    glm::mat4 model;
    GLuint VAO, VBO;
    int vertexCount;
};

class ClockHand {
public:
    ClockHand(float length, float width, glm::vec3 color) {
        this->color = color;
        model = glm::mat4(1.0f);
        
        std::vector<ClockVertex> vertices;
        
        // Create a rectangle for the hand
        // Bottom left
        ClockVertex v1;
        v1.position = glm::vec3(-width/2, 0.0f, 0.01f);
        v1.normal = glm::vec3(0.0f, 0.0f, 1.0f);
        v1.texCoord = glm::vec2(0.0f, 0.0f);
        vertices.push_back(v1);
        
        // Bottom right
        ClockVertex v2;
        v2.position = glm::vec3(width/2, 0.0f, 0.01f);
        v2.normal = glm::vec3(0.0f, 0.0f, 1.0f);
        v2.texCoord = glm::vec2(1.0f, 0.0f);
        vertices.push_back(v2);
        
        // Top right
        ClockVertex v3;
        v3.position = glm::vec3(width/2, length, 0.01f);
        v3.normal = glm::vec3(0.0f, 0.0f, 1.0f);
        v3.texCoord = glm::vec2(1.0f, 1.0f);
        vertices.push_back(v3);
        
        // Top left
        ClockVertex v4;
        v4.position = glm::vec3(-width/2, length, 0.01f);
        v4.normal = glm::vec3(0.0f, 0.0f, 1.0f);
        v4.texCoord = glm::vec2(0.0f, 1.0f);
        vertices.push_back(v4);
        
        vertexCount = 4;
        
        // Setup VAO, VBO
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(ClockVertex), &vertices[0], GL_STATIC_DRAW);
        
        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ClockVertex), (void*)0);
        glEnableVertexAttribArray(0);
        
        // Normal attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ClockVertex), (void*)offsetof(ClockVertex, normal));
        glEnableVertexAttribArray(1);
        
        // Texture coordinate attribute
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(ClockVertex), (void*)offsetof(ClockVertex, texCoord));
        glEnableVertexAttribArray(2);
        
        glBindVertexArray(0);
    }
    
    void transformation(glm::mat4 t) {
        model = t;
    }
    
    void draw(Shader &shader) {
        shader.setVec3("objectColor", color);
        shader.setMat4("model", model);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, vertexCount);
        glBindVertexArray(0);
    }
    
    void deleteBuffers() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
    
private:
    glm::vec3 color;
    glm::mat4 model;
    GLuint VAO, VBO;
    int vertexCount;
};

