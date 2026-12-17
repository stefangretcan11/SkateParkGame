//
//  main.cpp
//  OpenGL Advances Lighting
//
//  Created by CGIS on 28/11/16.
//  Copyright � 2016 CGIS. All rights reserved.
//

#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"

#include <iostream>

int renderMode = 6;

int glWindowWidth = 1500;
int glWindowHeight = 1300;
int retina_width, retina_height;
GLFWwindow *glWindow = NULL;

const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;


bool presentationMode = false;
double presentationStartTime = 0.0;
bool presentationAnimating = false;


glm::mat4 model;
GLuint modelLoc;
glm::mat4 view;
GLuint viewLoc;
glm::mat4 projection;
GLuint projectionLoc;
glm::mat3 normalMatrix;
GLuint normalMatrixLoc;
glm::mat4 lightRotation;

gps::Shader depthMapShader;

glm::vec3 lightDir;
GLuint lightDirLoc;
glm::vec3 lightColor;
GLuint lightColorLoc;
double lastMouseX = 0.0;
double lastMouseY = 0.0;
bool firstMouseInput = true;
bool lampsOn = false;
gps::Camera myCamera(
    glm::vec3(-5.85f, 1.65f, 6.65f), //pozitia de pornire
    glm::vec3(0.0f, 0.55f, -0.65f),
    glm::vec3(0.0f, 1.0f, 0.0f));
float cameraSpeed = 0.05f;

bool pressedKeys[1024];
float angleY = 0.0f;
GLfloat lightAngle;

gps::Model3D skatepark;
gps::Model3D screenQuad;

gps::Shader myCustomShader;
gps::Shader screenQuadShader;

GLuint shadowMapFBO;
GLuint depthMapTexture;

bool showDepthMap;

bool sitting = false;
glm::vec3 standingPosition(0.0f);

const glm::vec3 benchSeats[] = {
    glm::vec3(-6.40f, 1.20f, -6.22f),
    glm::vec3( 5.75f, 1.20f, -6.25f)
};

bool windOn = false;

glm::vec3 parkTranslation(0.0f);
float parkScale = 1.0f;

glm::mat4 getParkModelMatrix() {
    glm::mat4 matrix(1.0f);

    matrix = glm::translate(matrix, parkTranslation);
    matrix = glm::rotate(matrix, glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::scale(matrix, glm::vec3(parkScale));

    return matrix;
}


struct Obstacle {
    glm::vec2 min;
    glm::vec2 max;
};

// Coordonatele sunt (x, z).
const Obstacle obstacles[] = {
    {{-7.75f, -2.92f}, {-2.85f, -2.28f}}, // bordura lunga
    {{-4.48f, -0.03f}, {-1.82f,  1.13f}}, // platforma joasa
    {{ 4.40f,  3.96f}, { 7.30f,  4.54f}}, // bordura scurta
    {{ 2.52f, -1.15f}, { 7.18f, -0.95f}}, // bara principala
    {{-7.63f,  3.63f}, {-3.97f,  3.83f}}, // bara joasa
    {{-7.45f, -6.56f}, {-5.35f, -6.06f}}, // banca din stanga
    {{ 4.70f, -6.59f}, { 6.80f, -6.09f}}, // banca din dreapta
    {{-11.08f, -7.45f}, {11.08f, -7.01f}}, // zidul din spate
    {{10.70f, -7.23f}, {10.80f, -0.55f}},  // gardul lateral
{{-9.40f, -6.55f}, {-9.00f, -6.15f}}, // stalpul din stanga
{{ 8.70f, -6.75f}, { 9.10f, -6.35f}}, // stalpul din dreapta
{{ 9.82f,  4.30f}, {10.22f,  4.70f}}, // stalpul din fata
{{-10.63f,  -9.23f}, {-10.17f, -8.77f}}, // copacul 1
{{ -4.50f, -10.05f}, { -4.10f, -9.65f}}, // copacul 2
{{  2.36f, -10.39f}, {  2.84f, -9.91f}}, // copacul 3
{{  9.68f, -10.17f}, { 10.12f, -9.73f}}, // copacul 4
{{ 13.30f,  -3.30f}, { 13.70f, -2.90f}}, // copacul 5
{{-13.18f,   0.07f}, {-12.82f,  0.43f}}, // copacul 6
};
#include "SkyBox.hpp"

gps::SkyBox mySkyBox;
gps::Shader skyboxShader;

bool collides(const glm::vec3& position) {
    const float cameraRadius = 0.22f;
    const glm::vec2 center(position.x, position.z);

    for (const Obstacle& obstacle : obstacles) {
        const glm::vec2 closest = glm::clamp(center, obstacle.min, obstacle.max);// ia valoarea intre minim si maxim din cele 3,adica la mijloc
        const glm::vec2 offset = center - closest;

        if (glm::dot(offset, offset) < cameraRadius * cameraRadius) {
            return true;
        }
    }

    return false;
}
void moveCameraWithCollision(gps::MOVE_DIRECTION direction) {
    const glm::vec3 previous = myCamera.getPosition();

    myCamera.move(direction, cameraSpeed);
    const glm::vec3 desired = myCamera.getPosition();

    glm::vec3 allowed = previous;

    const glm::vec3 testX(desired.x, previous.y, previous.z);
    if (!collides(testX)) {
        allowed.x = desired.x;
    }

    const glm::vec3 testZ(allowed.x, previous.y, desired.z);
    if (!collides(testZ)) {
        allowed.z = desired.z;
    }

    myCamera.setPosition(allowed);
}
GLenum glCheckError_(const char *file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
            case GL_INVALID_ENUM: error = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE: error = "INVALID_VALUE";
                break;
            case GL_INVALID_OPERATION: error = "INVALID_OPERATION";
                break;
            case GL_OUT_OF_MEMORY: error = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION";
                break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}

#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow *window, int width, int height) {
    fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
    //TODO
}

void keyboardCallback(GLFWwindow *window, int key, int scancode, int action, int mode) {

    if (key == GLFW_KEY_L && action == GLFW_PRESS) {
        lampsOn = !lampsOn;
    }
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    if (key == GLFW_KEY_M && action == GLFW_PRESS)
        showDepthMap = !showDepthMap;

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS)
            pressedKeys[key] = true;
        else if (action == GLFW_RELEASE)
            pressedKeys[key] = false;
    }

    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        if (sitting) {
            myCamera.setPosition(standingPosition);
            sitting = false;
        } else {
            const glm::mat4 parkModel = getParkModelMatrix();
            const glm::vec3 position = myCamera.getPosition();
            //calculeaza pozitia bancilor pe harta si dupa calculeaza pozitia mea daca distanta e mai mica de 1/7
            //atunci ma pot aseza

            for (const glm::vec3& benchSeat : benchSeats) {
                const glm::vec3 seat = glm::vec3(parkModel * glm::vec4(benchSeat, 1.0f));
                const glm::vec2 offset(position.x - seat.x, position.z - seat.z);
                if (glm::length(offset) <= 1.7f) {
                    standingPosition = position;
                    myCamera.setPosition(seat);
                    sitting = true;
                    break;
                }
            }
        }
    }
        if (key == GLFW_KEY_P && action == GLFW_PRESS && !sitting) {
            presentationMode = !presentationMode;
            presentationStartTime = glfwGetTime();
            if (!presentationMode) {
                presentationAnimating = false;
                parkTranslation = glm::vec3(0.0f);
                parkScale = 1.0f;
                angleY = 0.0f;
            }
        }
    if (action == GLFW_PRESS && key >= GLFW_KEY_3 && key <= GLFW_KEY_6) {
        renderMode = key - GLFW_KEY_3 + 3;
    }

    if (key == GLFW_KEY_T && action == GLFW_PRESS && presentationMode) {
        presentationAnimating = !presentationAnimating;

        if (presentationAnimating) {
            presentationStartTime = glfwGetTime();
        }
    }
    if (key == GLFW_KEY_V && action == GLFW_PRESS) {
        windOn = !windOn;
    }
}

void mouseCallback(GLFWwindow *window, double xpos, double ypos) {
    if (firstMouseInput) {
        lastMouseX = xpos;
        lastMouseY = ypos;
        firstMouseInput = false;
        return;
    }

    const float xOffset = static_cast<float>(xpos - lastMouseX);
    const float yOffset = static_cast<float>(lastMouseY - ypos);
    lastMouseX = xpos;
    lastMouseY = ypos;

    myCamera.rotate(yOffset * 0.1f, xOffset * 0.1f);
}

void processMovement() {
    const float translationStep = 0.05f;
    const float scaleStep = 0.005f;

    parkScale = glm::clamp(parkScale, 0.6f, 1.2f);
    if (presentationMode) {
        if (pressedKeys[GLFW_KEY_LEFT]) {
            parkTranslation.x -= translationStep;
        }
        if (pressedKeys[GLFW_KEY_RIGHT]) {
            parkTranslation.x += translationStep;
        }
        if (pressedKeys[GLFW_KEY_UP]) {
            parkTranslation.z -= translationStep;
        }
        if (pressedKeys[GLFW_KEY_DOWN]) {
            parkTranslation.z += translationStep;
        }

        if (pressedKeys[GLFW_KEY_1]) {
            parkScale -= scaleStep;
        }
        if (pressedKeys[GLFW_KEY_2]) {
            parkScale += scaleStep;
        }

        if (pressedKeys[GLFW_KEY_Q]) {
            angleY -= 1.0f;
        }

        if (pressedKeys[GLFW_KEY_E]) {
            angleY += 1.0f;
        }
    }
    if (pressedKeys[GLFW_KEY_J]) {
        lightAngle -= 1.0f;
    }

    if (pressedKeys[GLFW_KEY_W]) {
        moveCameraWithCollision(gps::MOVE_FORWARD);
    }

    if (pressedKeys[GLFW_KEY_S]) {
        moveCameraWithCollision(gps::MOVE_BACKWARD);
    }

    if (pressedKeys[GLFW_KEY_A]) {
        moveCameraWithCollision(gps::MOVE_LEFT);
    }

    if (pressedKeys[GLFW_KEY_D]) {
       moveCameraWithCollision(gps::MOVE_RIGHT);
    }
    if (presentationMode || sitting) {
        return;
    }


}

bool initOpenGLWindow() {
    if (!glfwInit()) {
        fprintf(stderr, "ERROR: could not start GLFW3\n");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);


    //window scaling for HiDPI displays
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

    //for sRBG framebuffer
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

    //for antialising
    glfwWindowHint(GLFW_SAMPLES, 4);

    glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "OpenGL Shader Example", NULL, NULL);
    if (!glWindow) {
        fprintf(stderr, "ERROR: could not open window with GLFW3\n");
        glfwTerminate();
        return false;
    }

    glfwSetWindowSizeCallback(glWindow, windowResizeCallback);
    glfwSetKeyCallback(glWindow, keyboardCallback);
    glfwSetCursorPosCallback(glWindow, mouseCallback);
    glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwMakeContextCurrent(glWindow);

    glfwSwapInterval(1);

#if not defined (__APPLE__)
    // start GLEW extension handler
    glewExperimental = GL_TRUE;
    glewInit();
#endif

    // get version info
    const GLubyte *renderer = glGetString(GL_RENDERER); // get renderer string
    const GLubyte *version = glGetString(GL_VERSION); // version as a string
    printf("Renderer: %s\n", renderer);
    printf("OpenGL version supported %s\n", version);

    //for RETINA display
    glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

    return true;
}

void initOpenGLState() {
    glClearColor(0.49f, 0.57f, 0.65f, 1.0f);
    glViewport(0, 0, retina_width, retina_height);

    glEnable(GL_DEPTH_TEST); // enable depth-testing
    glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
    glEnable(GL_CULL_FACE); // cull face
    glCullFace(GL_BACK); // cull back face
    glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

    glEnable(GL_FRAMEBUFFER_SRGB);
}

void initObjects() {
    skatepark.LoadModel("objects/skatepark/skatepark.obj");
    screenQuad.LoadModel("objects/quad/quad.obj");
}

void initShaders() {
    myCustomShader.loadShader("shaders/shaderStart.vert", "shaders/shaderStart.frag");
    myCustomShader.useShaderProgram();
    screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag");
    screenQuadShader.useShaderProgram();
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
    skyboxShader.loadShader("shaders/skybox.vert", "shaders/skybox.frag");
}

void initSkybox() {
    std::vector<const GLchar*> faces;
    faces.push_back("skybox/right.png");
    faces.push_back("skybox/left.png");
    faces.push_back("skybox/top.png");
    faces.push_back("skybox/bottom.png");
    faces.push_back("skybox/back.png");
    faces.push_back("skybox/front.png");
    mySkyBox.Load(faces);
}

void initUniforms() {
    myCustomShader.useShaderProgram();

    model = glm::mat4(1.0f);
    modelLoc = glGetUniformLocation(myCustomShader.shaderProgram, "model");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myCustomShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myCustomShader.shaderProgram, "normalMatrix");
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));

    projection = glm::perspective(glm::radians(45.0f), (float) retina_width / (float) retina_height, 0.1f, 1000.0f);
    projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    //set the light direction (direction towards the light)
    lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    lightDirLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightDir");
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

    //set light color
    lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
    lightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));
}

void initFBO() {
    glGenFramebuffers(1, &shadowMapFBO);
    glGenTextures(1, &depthMapTexture);

    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24,
                 SHADOW_WIDTH, SHADOW_HEIGHT, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    const float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Shadow framebuffer is incomplete\n";
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix() {
    const glm::vec3 direction = glm::normalize(glm::mat3(lightRotation) * lightDir);
    //contruieste matricea cu care scena este proiectata din perspectiva luminii
    const glm::mat4 lightView = glm::lookAt(
        direction * 35.0f,
        glm::vec3(0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    const glm::mat4 lightProjection = glm::ortho(
        -24.0f, 24.0f, -24.0f, 24.0f, 0.1f, 75.0f
    );

    return lightProjection * lightView;
}

void drawObjects(gps::Shader shader, bool depthPass) {
    shader.useShaderProgram();

    model = getParkModelMatrix();
    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(model));

    if (!depthPass) {
        normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));

        GLint lampsOnLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lampsOn");
        glUniform1i(lampsOnLoc, lampsOn);
    }

    skatepark.Draw(shader);
}
void renderScene() {

    const float windTime = static_cast<float>(glfwGetTime());

    lightRotation = glm::rotate(
        glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f)
    );
    const glm::mat4 lightSpaceMatrix = computeLightSpaceTrMatrix();

    // Pasul 1 draw din perspectiva luminii
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    depthMapShader.useShaderProgram();
    glUniform1f(glGetUniformLocation(depthMapShader.shaderProgram, "windTime"), windTime);
    glUniform1i(glGetUniformLocation(depthMapShader.shaderProgram, "windOn"), windOn);


    glUniformMatrix4fv(
        glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"),
        1, GL_FALSE, glm::value_ptr(lightSpaceMatrix)
    );
    drawObjects(depthMapShader, true);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, retina_width, retina_height);

    if (showDepthMap) {
        glClear(GL_COLOR_BUFFER_BIT);

        screenQuadShader.useShaderProgram();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, depthMapTexture);
        glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);

        glDisable(GL_DEPTH_TEST);
        screenQuad.Draw(screenQuadShader);
        glEnable(GL_DEPTH_TEST);
        return;
    }

    // Pasul 2 draw la scena din perspectiva camerei
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    myCustomShader.useShaderProgram();
glUniform1f(glGetUniformLocation(myCustomShader.shaderProgram, "windTime"), windTime);
    glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "windOn"), windOn);
    if (presentationMode) {
        const glm::vec3 target(0.0f, 0.55f, -0.65f);
        const glm::vec3 startPosition(15.5f, 15.2f, 25.5f);

        float angle = 0.0f;

        if (presentationAnimating) {
            const float elapsed = static_cast<float>(glfwGetTime() - presentationStartTime);
            angle = glm::radians(10.0f) * elapsed;
        }

        const glm::mat4 orbitRotation = glm::rotate(
            glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f)
        );
        const glm::vec3 position = target + glm::mat3(orbitRotation) * (startPosition - target);

        view = glm::lookAt(position, target, glm::vec3(0.0f, 1.0f, 0.0f));
    } else {
        view = myCamera.getViewMatrix();
    }

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    const glm::vec3 lightDirEye = glm::mat3(view * lightRotation) * lightDir;
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDirEye));

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);

    glUniformMatrix4fv(
        glGetUniformLocation(myCustomShader.shaderProgram, "lightSpaceTrMatrix"),
        1, GL_FALSE, glm::value_ptr(lightSpaceMatrix)
    );
    GLint renderModeLoc = glGetUniformLocation(myCustomShader.shaderProgram, "renderMode");
    glUniform1i(renderModeLoc, renderMode);

    if (renderMode == 4) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    drawObjects(myCustomShader, false);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    mySkyBox.Draw(skyboxShader, view, projection);


}
void cleanup() {
    glDeleteTextures(1, &depthMapTexture);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &shadowMapFBO);
    glfwDestroyWindow(glWindow);
    //close GL context and any other GLFW resources
    glfwTerminate();
}

int main(int argc, const char *argv[]) {
    if (!initOpenGLWindow()) {
        glfwTerminate();
        return 1;
    }

    initOpenGLState();
    initObjects();
    initShaders();
    initSkybox();
    initUniforms();
    initFBO();

    glCheckError();

    while (!glfwWindowShouldClose(glWindow)) {
        processMovement();
        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(glWindow);
    }

    cleanup();

    return 0;
}
