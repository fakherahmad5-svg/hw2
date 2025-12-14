#ifndef SPHERE_H
#define SPHERE_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <learnopengl/shader_m.h>

class Sphere {
public:
    Sphere(float radius, int sectors, int stacks);
    ~Sphere();
    
    void draw(Shader& shader, const glm::mat4& model, const glm::vec3& color);
    void drawOrbit(Shader& shader, const glm::vec3& center, float radius, int segments, const glm::vec3& color);
    void drawEllipticalOrbit(Shader& shader, const glm::vec3& center, float semiMajor, float semiMinor, int segments, const glm::vec3& color);
    
private:
    GLuint VAO, VBO, EBO;
    GLuint orbitVAO, orbitVBO;
    int indexCount;
    int orbitIndexCount;
    
    void generateSphere(float radius, int sectors, int stacks);
    void generateOrbitCircle(float radius, int segments);
    void generateEllipticalOrbit(float semiMajor, float semiMinor, int segments);
};

#endif

