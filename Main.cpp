#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>
#include <learnopengl/shader_m.h>
#include <learnopengl/camera.h>
#include "stb_image.h"

using namespace std;
using namespace glm;

int SCR_WIDTH = 1280;
int SCR_HEIGHT = 720;

Camera camera(vec3(0.0f, 5.0f, 15.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float animationSpeed = 1.0f;
float timeAccumulator = 0.0f;

const float EARTH_ORBIT_PERIOD = 365.0f;
const float MOON_ORBIT_PERIOD = 5.3f;
const float EARTH_ROTATION_PERIOD = 2.0f;
const float MARS_ORBIT_PERIOD = 687.0f;
const float MARS_ORBIT_SEMI_MAJOR = 12.0f;
const float MERCURY_ORBIT_PERIOD = EARTH_ORBIT_PERIOD / 1.6f;
const float VENUS_ORBIT_PERIOD = 225.0f;


enum EclipseState {
    NORMAL,
    SOLAR_ECLIPSE,
    LUNAR_ECLIPSE
};
EclipseState eclipseState = NORMAL;
bool eclipseKeyPressed[3] = { false, false, false };


struct Sphere {
    unsigned int VAO, VBO, EBO;
    unsigned int textureID;
    int indexCount;
    float radius;
    vec3 color;

    Sphere() : VAO(0), VBO(0), EBO(0), textureID(0), indexCount(0), radius(1.0f) {}
};

struct Planet {
    Sphere sphere;
    float orbitRadius;
    float orbitSemiMinor;
    float orbitSpeed;
    float rotationSpeed;
    bool reverseRotation;
    bool reverseOrbit;
    float orbitPhaseOffset;
    vec3 scale;
    vec3 color;
    float currentAngle;
    float rotationAngle;

    Planet(float radius, float speed, float rotSpeed, bool reverse, vec3 scl, vec3 col)
        : orbitRadius(radius), orbitSemiMinor(0.0f), orbitSpeed(speed),
        rotationSpeed(rotSpeed), reverseRotation(reverse), reverseOrbit(false),
        orbitPhaseOffset(0.0f), scale(scl),
        color(col), currentAngle(0.0f), rotationAngle(0.0f) {
    }

    Planet(float semiMajor, float semiMinor, float speed, float rotSpeed, bool reverse, vec3 scl, vec3 col)
        : orbitRadius(semiMajor), orbitSemiMinor(semiMinor), orbitSpeed(speed),
        rotationSpeed(rotSpeed), reverseRotation(reverse), reverseOrbit(false),
        orbitPhaseOffset(0.0f), scale(scl),
        color(col), currentAngle(0.0f), rotationAngle(0.0f) {
    }

    Planet(float semiMajor, float semiMinor, float speed, float rotSpeed, bool reverse, bool revOrbit, float phaseOffset, vec3 scl, vec3 col)
        : orbitRadius(semiMajor), orbitSemiMinor(semiMinor), orbitSpeed(speed),
        rotationSpeed(rotSpeed), reverseRotation(reverse), reverseOrbit(revOrbit),
        orbitPhaseOffset(phaseOffset), scale(scl),
        color(col), currentAngle(phaseOffset), rotationAngle(0.0f) {
    }
};

// Function declarations
void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void renderOrbit(Shader& shader, float radius, int segments = 100);
void renderEllipticalOrbit(Shader& shader, float semiMajor, float semiMinor, int segments = 100, float phaseOffset = 0.0f);
void renderMoonOrbit(Shader& shader, const vec3& earthPos, float radius, int segments = 100);
void renderStarfield(Shader& shader);
void setupPointLights(Shader& shader, const vec3& sunPos, const vec3& moonPos);
Sphere createSphere(float radius, int segments = 32);
unsigned int createPlanetTexture(int width, int height, vec3 baseColor, const string& pattern);
void renderSphere(Shader& shader, const Sphere& sphere);

vector<vec3> starfieldVertices;
unsigned int starfieldVAO, starfieldVBO;

Sphere createSphere(float radius, int segments)
{
    Sphere sphere;
    sphere.radius = radius;

    vector<float> vertices;
    vector<unsigned int> indices;

    for (int y = 0; y <= segments; ++y)
    {
        for (int x = 0; x <= segments; ++x)
        {
            float xSegment = (float)x / (float)segments;
            float ySegment = (float)y / (float)segments;
            float xPos = cos(xSegment * 2.0f * 3.14159f) * sin(ySegment * 3.14159f);
            float yPos = cos(ySegment * 3.14159f);
            float zPos = sin(xSegment * 2.0f * 3.14159f) * sin(ySegment * 3.14159f);

            vertices.push_back(xPos * radius);
            vertices.push_back(yPos * radius);
            vertices.push_back(zPos * radius);

            vertices.push_back(xPos);
            vertices.push_back(yPos);
            vertices.push_back(zPos);

            vertices.push_back(xSegment);
            vertices.push_back(ySegment);
        }
    }

    bool oddRow = false;
    for (int y = 0; y < segments; ++y)
    {
        if (!oddRow)
        {
            for (int x = 0; x <= segments; ++x)
            {
                indices.push_back(y * (segments + 1) + x);
                indices.push_back((y + 1) * (segments + 1) + x);
            }
        }
        else
        {
            for (int x = segments; x >= 0; --x)
            {
                indices.push_back((y + 1) * (segments + 1) + x);
                indices.push_back(y * (segments + 1) + x);
            }
        }
        oddRow = !oddRow;
    }
    sphere.indexCount = indices.size();

    glGenVertexArrays(1, &sphere.VAO);
    glGenBuffers(1, &sphere.VBO);
    glGenBuffers(1, &sphere.EBO);

    glBindVertexArray(sphere.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, sphere.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphere.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    glBindVertexArray(0);

    return sphere;
}

unsigned int createPlanetTexture(int width, int height, vec3 baseColor, const string& pattern)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    vector<unsigned char> data(width * height * 3);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int index = (y * width + x) * 3;
            vec3 color = baseColor;

            if (pattern == "sun")
            {
                float noise = (sin(x * 0.1f) * cos(y * 0.1f) + 1.0f) * 0.5f;
                color = vec3(1.0f, 0.7f + noise * 0.3f, 0.2f + noise * 0.2f);
            }
            else if (pattern == "earth")
            {
                float u = (float)x / width;
                float v = (float)y / height;
                float continent = sin(u * 10.0f) * sin(v * 8.0f) * 0.3f + 0.7f;
                if (continent > 0.85f)
                    color = vec3(0.1f, 0.6f, 0.2f);
                else
                    color = vec3(0.1f, 0.3f, 0.8f);
            }
            else if (pattern == "mars")
            {
                float noise = (sin(x * 0.05f) * cos(y * 0.05f) + 1.0f) * 0.5f;
                color = vec3(0.7f + noise * 0.3f, 0.2f, 0.1f);
            }
            else if (pattern == "mercury")
            {
                float dist = sqrt((x - width / 2.0f) * (x - width / 2.0f) + (y - height / 2.0f) * (y - height / 2.0f));
                float crater = sin(dist * 0.2f) * 0.3f + 0.7f;
                color = vec3(0.5f * crater, 0.5f * crater, 0.5f * crater);
            }
            else if (pattern == "venus")
            {
                float cloud = (sin(x * 0.08f) * cos(y * 0.08f) + 1.0f) * 0.5f;
                color = vec3(0.9f, 0.5f + cloud * 0.3f, 0.1f);
            }
            else if (pattern == "moon")
            {
                float u = (float)x / width;
                float v = (float)y / height;
                float crater = sin(u * 15.0f) * sin(v * 15.0f) * 0.2f + 0.8f;
                color = vec3(0.6f * crater, 0.6f * crater, 0.6f * crater);
            }
            else
            {
                color = baseColor;
            }

            data[index] = (unsigned char)(color.r * 255);
            data[index + 1] = (unsigned char)(color.g * 255);
            data[index + 2] = (unsigned char)(color.b * 255);
        }
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return textureID;
}

void renderSphere(Shader& shader, const Sphere& sphere)
{
    GLint textureLoc = glGetUniformLocation(shader.ID, "textureSample");
    if (textureLoc != -1)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sphere.textureID);
        shader.setInt("textureSample", 0);
    }

    glBindVertexArray(sphere.VAO);
    glDrawElements(GL_TRIANGLE_STRIP, sphere.indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Solar System", NULL, NULL);
    if (window == NULL)
    {
        cout << "Failed to create GLFW window" << endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD" << endl;
        return -1;
    }
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.05f, 1.0f);

    Shader planetShader("./shaders/vs/L5.vs", "./shaders/fs/HW-model.fs");
    Shader orbitShader("./shaders/vs/L5.vs", "./shaders/fs/LightSource.fs");

    float earthOrbitSpeed = (2.0f * 3.14159f) / EARTH_ORBIT_PERIOD;
    float earthRotationSpeed = (2.0f * 3.14159f) / EARTH_ROTATION_PERIOD;
    float moonOrbitSpeed = (2.0f * 3.14159f) / MOON_ORBIT_PERIOD;
    float marsOrbitSpeed = (2.0f * 3.14159f) / MARS_ORBIT_PERIOD;
    float mercuryOrbitSpeed = (2.0f * 3.14159f) / MERCURY_ORBIT_PERIOD;
    float venusOrbitSpeed = (2.0f * 3.14159f) / VENUS_ORBIT_PERIOD;

    Planet sun(0.0f, 0.0f, 0.01f, false, vec3(1.5f), vec3(1.0f, 0.9f, 0.7f));
    sun.sphere = createSphere(1.0f, 32);
    sun.sphere.textureID = createPlanetTexture(512, 512, sun.color, "sun");

    Planet mercury(3.0f, 2.7f, mercuryOrbitSpeed, 0.02f, false, vec3(0.3f), vec3(0.7f, 0.7f, 0.7f));
    mercury.sphere = createSphere(1.0f, 24);
    mercury.sphere.textureID = createPlanetTexture(256, 256, mercury.color, "mercury");

    Planet venus(4.5f, 4.05f, venusOrbitSpeed, 0.015f, true, true, 0.0f, vec3(0.4f), vec3(1.0f, 0.6f, 0.2f));
    venus.sphere = createSphere(1.0f, 24);
    venus.sphere.textureID = createPlanetTexture(256, 256, venus.color, "venus");

    Planet earth(6.0f, 5.4f, earthOrbitSpeed, earthRotationSpeed, false, vec3(0.5f), vec3(0.2f, 0.4f, 0.8f));
    earth.sphere = createSphere(1.0f, 32);
    earth.sphere.textureID = createPlanetTexture(512, 512, earth.color, "earth");

    Planet mars(MARS_ORBIT_SEMI_MAJOR, MARS_ORBIT_SEMI_MAJOR * 0.9f, marsOrbitSpeed, 0.018f, false, false, 0.785f, vec3(0.25f), vec3(0.8f, 0.2f, 0.2f));
    mars.sphere = createSphere(1.0f, 24);
    mars.sphere.textureID = createPlanetTexture(256, 256, mars.color, "mars");

    Planet moon(0.0f, moonOrbitSpeed, 0.0f, false, vec3(0.15f), vec3(0.8f, 0.8f, 0.9f));
    moon.sphere = createSphere(1.0f, 20);
    moon.sphere.textureID = createPlanetTexture(256, 256, moon.color, "moon");

    srand(42);
    for (int i = 0; i < 1000; i++)
    {
        float x = (rand() % 2000 - 1000) / 10.0f;
        float y = (rand() % 2000 - 1000) / 10.0f;
        float z = (rand() % 2000 - 1000) / 10.0f;
        starfieldVertices.push_back(vec3(x, y, z));
    }

    glGenVertexArrays(1, &starfieldVAO);
    glGenBuffers(1, &starfieldVBO);
    glBindVertexArray(starfieldVAO);
    glBindBuffer(GL_ARRAY_BUFFER, starfieldVBO);
    glBufferData(GL_ARRAY_BUFFER, starfieldVertices.size() * sizeof(vec3), &starfieldVertices[0], GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
    glBindVertexArray(0);

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        timeAccumulator += deltaTime * animationSpeed;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        mat4 projection = perspective(radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 200.0f);
        mat4 view = camera.GetViewMatrix();

        orbitShader.use();
        orbitShader.setMat4("projection", projection);
        orbitShader.setMat4("view", view);
        orbitShader.setVec3("objectColor", vec3(1.0f, 1.0f, 1.0f));
        glBindVertexArray(starfieldVAO);
        mat4 starModel = mat4(1.0f);
        for (size_t i = 0; i < starfieldVertices.size(); i++)
        {
            starModel = translate(mat4(1.0f), starfieldVertices[i]);
            starModel = scale(starModel, vec3(0.01f));
            orbitShader.setMat4("model", starModel);
            glDrawArrays(GL_POINTS, 0, 1);
        }
        glBindVertexArray(0);

        planetShader.use();
        planetShader.setMat4("projection", projection);
        planetShader.setMat4("view", view);
        planetShader.setVec3("viewPos", camera.Position);

        vec3 sunPos = vec3(0.0f);

        if (eclipseState == SOLAR_ECLIPSE)
        {
            earth.currentAngle = 0.0f;
            moon.currentAngle = 3.14159f;
            animationSpeed = 3.0f;
        }
        else if (eclipseState == LUNAR_ECLIPSE)
        {
            earth.currentAngle = 0.0f;
            moon.currentAngle = 0.0f;
            animationSpeed = 3.0f;
        }
        else
        {
            animationSpeed = 1.0f;
            mercury.currentAngle += mercury.orbitSpeed * deltaTime;
            venus.currentAngle += venus.orbitSpeed * deltaTime * (venus.reverseOrbit ? -1.0f : 1.0f);
            earth.currentAngle += earth.orbitSpeed * deltaTime;
            mars.currentAngle += mars.orbitSpeed * deltaTime;
            moon.currentAngle += moon.orbitSpeed * deltaTime;
        }
        sun.rotationAngle += sun.rotationSpeed * deltaTime;
        mercury.rotationAngle += mercury.rotationSpeed * deltaTime * (mercury.reverseRotation ? -1.0f : 1.0f);
        venus.rotationAngle += venus.rotationSpeed * deltaTime * (venus.reverseRotation ? -1.0f : 1.0f);
        earth.rotationAngle += earth.rotationSpeed * deltaTime;
        mars.rotationAngle += mars.rotationSpeed * deltaTime;
        float earthAngle = earth.currentAngle + earth.orbitPhaseOffset;
        vec3 earthPos = vec3(
            cos(earthAngle) * earth.orbitRadius,
            0.0f,
            sin(earthAngle) * earth.orbitSemiMinor
        );
        vec3 moonPos = earthPos + vec3(
            cos(moon.currentAngle) * 1.0f,
            0.0f,
            sin(moon.currentAngle) * 1.0f
        );
        setupPointLights(planetShader, sunPos, moonPos);

        orbitShader.use();
        orbitShader.setMat4("projection", projection);
        orbitShader.setMat4("view", view);
        orbitShader.setVec3("objectColor", vec3(0.3f, 0.3f, 0.5f));
        renderEllipticalOrbit(orbitShader, mercury.orbitRadius, mercury.orbitSemiMinor, 100, mercury.orbitPhaseOffset);
        renderEllipticalOrbit(orbitShader, venus.orbitRadius, venus.orbitSemiMinor, 100, venus.orbitPhaseOffset);
        renderEllipticalOrbit(orbitShader, earth.orbitRadius, earth.orbitSemiMinor, 100, earth.orbitPhaseOffset);
        renderEllipticalOrbit(orbitShader, mars.orbitRadius, mars.orbitSemiMinor, 100, mars.orbitPhaseOffset);

        renderMoonOrbit(orbitShader, earthPos, 1.0f);

        {
            orbitShader.use();
            orbitShader.setMat4("projection", projection);
            orbitShader.setMat4("view", view);
            mat4 sunModel = mat4(1.0f);
            sunModel = translate(sunModel, sunPos);
            sunModel = rotate(sunModel, sun.rotationAngle, vec3(0.0f, 1.0f, 0.0f));
            sunModel = scale(sunModel, sun.scale);
            orbitShader.setMat4("model", sunModel);
            orbitShader.setVec3("objectColor", vec3(1.0f, 0.9f, 0.6f));
            renderSphere(orbitShader, sun.sphere);
        }

        planetShader.use();
        planetShader.setMat4("projection", projection);
        planetShader.setMat4("view", view);
        planetShader.setVec3("viewPos", camera.Position);
        setupPointLights(planetShader, sunPos, moonPos);

        {
            float angle = mercury.currentAngle + mercury.orbitPhaseOffset;
            vec3 mercuryPos = vec3(
                cos(angle) * mercury.orbitRadius,
                0.0f,
                sin(angle) * mercury.orbitSemiMinor
            );
            mat4 mercuryModel = mat4(1.0f);
            mercuryModel = translate(mercuryModel, mercuryPos);
            mercuryModel = rotate(mercuryModel, mercury.rotationAngle, vec3(0.0f, 1.0f, 0.0f));
            mercuryModel = scale(mercuryModel, mercury.scale);
            planetShader.setMat4("model", mercuryModel);
            planetShader.setVec3("objectColor", mercury.color);
            renderSphere(planetShader, mercury.sphere);
        }

        {
            float angle = venus.currentAngle + venus.orbitPhaseOffset;
            vec3 venusPos = vec3(
                cos(angle) * venus.orbitRadius,
                0.0f,
                sin(angle) * venus.orbitSemiMinor
            );
            mat4 venusModel = mat4(1.0f);
            venusModel = translate(venusModel, venusPos);
            venusModel = rotate(venusModel, venus.rotationAngle, vec3(0.0f, 1.0f, 0.0f));
            venusModel = scale(venusModel, venus.scale);
            planetShader.setMat4("model", venusModel);
            planetShader.setVec3("objectColor", venus.color);
            renderSphere(planetShader, venus.sphere);
        }

        {
            mat4 earthModel = mat4(1.0f);
            earthModel = translate(earthModel, earthPos);
            earthModel = rotate(earthModel, earth.rotationAngle, vec3(0.0f, 1.0f, 0.0f));
            earthModel = scale(earthModel, earth.scale);
            planetShader.setMat4("model", earthModel);

            vec3 earthColor = earth.color;
            if (eclipseState == SOLAR_ECLIPSE)
            {
                earthColor *= 0.2f;
            }
            planetShader.setVec3("objectColor", earthColor);
            renderSphere(planetShader, earth.sphere);
        }
        {
            mat4 moonModel = mat4(1.0f);
            moonModel = translate(moonModel, moonPos);
            moonModel = scale(moonModel, moon.scale);
            planetShader.setMat4("model", moonModel);
            vec3 moonColor = moon.color;
            if (eclipseState == LUNAR_ECLIPSE)
            {
                moonColor *= 0.15f;
                moonColor = vec3(moonColor.r * 1.5f, moonColor.g * 0.3f, moonColor.b * 0.3f);
            }
            planetShader.setVec3("objectColor", moonColor);
            renderSphere(planetShader, moon.sphere);
        }
        {
            float angle = mars.currentAngle + mars.orbitPhaseOffset;
            vec3 marsPos = vec3(
                cos(angle) * mars.orbitRadius,
                0.0f,
                sin(angle) * mars.orbitSemiMinor
            );
            mat4 marsModel = mat4(1.0f);
            marsModel = translate(marsModel, marsPos);
            marsModel = rotate(marsModel, mars.rotationAngle, vec3(0.0f, 1.0f, 0.0f));
            marsModel = scale(marsModel, mars.scale);
            planetShader.setMat4("model", marsModel);
            planetShader.setVec3("objectColor", mars.color);
            renderSphere(planetShader, mars.sphere);
        }
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &starfieldVAO);
    glDeleteBuffers(1, &starfieldVBO);

    glDeleteVertexArrays(1, &sun.sphere.VAO);
    glDeleteBuffers(1, &sun.sphere.VBO);
    glDeleteBuffers(1, &sun.sphere.EBO);
    glDeleteTextures(1, &sun.sphere.textureID);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);

    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !eclipseKeyPressed[0])
    {
        eclipseState = SOLAR_ECLIPSE;
        eclipseKeyPressed[0] = true;
        cout << "Solar Eclipse Mode - Moon between Earth and Sun" << endl;
    }
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE)
        eclipseKeyPressed[0] = false;
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !eclipseKeyPressed[1])
    {
        eclipseState = LUNAR_ECLIPSE;
        eclipseKeyPressed[1] = true;
        cout << "Lunar Eclipse Mode - Earth between Sun and Moon" << endl;
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE)
        eclipseKeyPressed[1] = false;

    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS && !eclipseKeyPressed[2])
    {
        eclipseState = NORMAL;
        eclipseKeyPressed[2] = true;
        cout << "Normal Motion" << endl;
    }
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_RELEASE)
        eclipseKeyPressed[2] = false;
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
}

void renderOrbit(Shader& shader, float radius, int segments)
{
    vector<vec3> orbitPoints;
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * 3.14159f * i / segments;
        orbitPoints.push_back(vec3(cos(angle) * radius, 0.0f, sin(angle) * radius));
    }

    unsigned int orbitVAO, orbitVBO;
    glGenVertexArrays(1, &orbitVAO);
    glGenBuffers(1, &orbitVBO);
    glBindVertexArray(orbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, orbitVBO);
    glBufferData(GL_ARRAY_BUFFER, orbitPoints.size() * sizeof(vec3), &orbitPoints[0], GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);

    mat4 orbitModel = mat4(1.0f);
    shader.setMat4("model", orbitModel);
    glDrawArrays(GL_LINE_LOOP, 0, orbitPoints.size());

    glDeleteVertexArrays(1, &orbitVAO);
    glDeleteBuffers(1, &orbitVBO);
}

void renderEllipticalOrbit(Shader& shader, float semiMajor, float semiMinor, int segments, float phaseOffset)
{
    vector<vec3> orbitPoints;
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * 3.14159f * i / segments + phaseOffset;
        orbitPoints.push_back(vec3(cos(angle) * semiMajor, 0.0f, sin(angle) * semiMinor));
    }

    unsigned int orbitVAO, orbitVBO;
    glGenVertexArrays(1, &orbitVAO);
    glGenBuffers(1, &orbitVBO);
    glBindVertexArray(orbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, orbitVBO);
    glBufferData(GL_ARRAY_BUFFER, orbitPoints.size() * sizeof(vec3), &orbitPoints[0], GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);

    mat4 orbitModel = mat4(1.0f);
    shader.setMat4("model", orbitModel);
    glDrawArrays(GL_LINE_LOOP, 0, orbitPoints.size());

    glDeleteVertexArrays(1, &orbitVAO);
    glDeleteBuffers(1, &orbitVBO);
}

void renderMoonOrbit(Shader& shader, const vec3& earthPos, float radius, int segments)
{
    vector<vec3> orbitPoints;
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * 3.14159f * i / segments;
        vec3 point = earthPos + vec3(cos(angle) * radius, 0.0f, sin(angle) * radius);
        orbitPoints.push_back(point);
    }

    unsigned int orbitVAO, orbitVBO;
    glGenVertexArrays(1, &orbitVAO);
    glGenBuffers(1, &orbitVBO);
    glBindVertexArray(orbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, orbitVBO);
    glBufferData(GL_ARRAY_BUFFER, orbitPoints.size() * sizeof(vec3), &orbitPoints[0], GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);

    mat4 orbitModel = mat4(1.0f);
    shader.setMat4("model", orbitModel);
    glDrawArrays(GL_LINE_LOOP, 0, orbitPoints.size());

    glDeleteVertexArrays(1, &orbitVAO);
    glDeleteBuffers(1, &orbitVBO);
}

void setupPointLights(Shader& shader, const vec3& sunPos, const vec3& moonPos)
{

    shader.setVec3("pointLights[0].position", sunPos);
    shader.setFloat("pointLights[0].constant", 1.0f);
    shader.setFloat("pointLights[0].quadratic", 0.0007f);
    shader.setVec3("pointLights[0].ambient", vec3(0.3f, 0.25f, 0.2f));
    shader.setVec3("pointLights[0].diffuse", vec3(2.0f, 1.8f, 1.5f));
    shader.setVec3("pointLights[0].specular", vec3(1.5f, 1.5f, 1.3f));

    shader.setVec3("pointLights[1].position", moonPos);
    shader.setFloat("pointLights[1].constant", 1.0f);
    shader.setFloat("pointLights[1].linear", 0.09f);
    shader.setFloat("pointLights[1].quadratic", 0.032f);
    shader.setVec3("pointLights[1].ambient", vec3(0.05f, 0.05f, 0.08f));
    shader.setVec3("pointLights[1].diffuse", vec3(0.15f, 0.15f, 0.2f));
    shader.setVec3("pointLights[1].specular", vec3(0.1f, 0.1f, 0.15f));
}
