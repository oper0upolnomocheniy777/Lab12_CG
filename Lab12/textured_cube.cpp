#define _CRT_SECURE_NO_WARNINGS  // Отключаем предупреждения безопасности
#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <fstream>

// Добавляем заголовочный файл для загрузки изображений
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Shaders
const char* vertexShaderSource = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TexCoord = aTexCoord;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D texture1;
uniform vec3 colorInfluence;
uniform float colorIntensity;

void main()
{
    vec4 texColor = texture(texture1, TexCoord);
    vec3 finalColor = texColor.rgb * (1.0 - colorIntensity) + 
                     colorInfluence * colorIntensity;
    FragColor = vec4(finalColor, 1.0);
}
)";

// Cube vertices
float vertices[] = {
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,

    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,

    -0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 0.0f
};

unsigned int indices[] = {
    0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4,
    8, 9, 10, 10, 11, 8, 12, 13, 14, 14, 15, 12,
    16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20
};

GLuint shaderProgram;
GLuint VAO, VBO, EBO;
GLuint texture;

// Variables
float rotation = 0.0f;
float colorIntensity = 0.0f;
float colorInfluence[3] = { 1.0f, 0.5f, 0.2f };

// Key states
bool keyStates[GLFW_KEY_LAST + 1] = { false };

// Matrix functions
void createIdentityMatrix(float* matrix) {
    for (int i = 0; i < 16; ++i) matrix[i] = 0.0f;
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;
}

void createRotationMatrixY(float* matrix, float angle) {
    createIdentityMatrix(matrix);
    float c = cos(angle);
    float s = sin(angle);
    matrix[0] = c;  matrix[2] = s;
    matrix[8] = -s; matrix[10] = c;
}

void createPerspectiveMatrix(float* matrix, float fov, float aspect, float near, float far) {
    for (int i = 0; i < 16; ++i) matrix[i] = 0.0f;
    float f = 1.0f / tan(fov * 3.14159f / 360.0f);
    float rangeInv = 1.0f / (near - far);
    matrix[0] = f / aspect;
    matrix[5] = f;
    matrix[10] = (far + near) * rangeInv;
    matrix[11] = -1.0f;
    matrix[14] = (2.0f * far * near) * rangeInv;
}

void createViewMatrix(float* matrix) {
    createIdentityMatrix(matrix);
    matrix[14] = -3.0f;
}

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation error:\n" << infoLog << std::endl;
    }
    return shader;
}

// Функция проверки существования файла (безопасная версия)
bool fileExists(const char* filename) {
    std::ifstream file(filename);
    return file.good();
}

GLuint loadTextureFromFile(const char* filename) {
    GLuint textureID;
    glGenTextures(1, &textureID);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true); // OpenGL expects 0.0 at bottom

    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);

    if (data) {
        GLenum format;
        if (nrChannels == 1)
            format = GL_RED;
        else if (nrChannels == 3)
            format = GL_RGB;
        else if (nrChannels == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        // Set texture parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        std::cout << "Texture loaded successfully: " << filename << std::endl;
        std::cout << "Size: " << width << "x" << height << ", Channels: " << nrChannels << std::endl;

        stbi_image_free(data);
    }
    else {
        std::cerr << "Failed to load texture: " << filename << std::endl;
        std::cerr << "STB Image error: " << stbi_failure_reason() << std::endl;

        // Create a fallback colored pattern texture (not checkerboard)
        std::cout << "Creating colored pattern texture as fallback..." << std::endl;

        const int size = 256;
        std::vector<unsigned char> pixels(size * size * 3);
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                // Create a colorful pattern
                float fx = (float)x / size;
                float fy = (float)y / size;

                // Colorful gradient pattern
                pixels[(y * size + x) * 3 + 0] = (unsigned char)((sin(fx * 10.0f) * 0.5f + 0.5f) * 255); // R
                pixels[(y * size + x) * 3 + 1] = (unsigned char)((cos(fy * 8.0f) * 0.5f + 0.5f) * 255); // G
                pixels[(y * size + x) * 3 + 2] = (unsigned char)(fx * 255); // B
            }
        }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        std::cout << "Created 256x256 colored pattern texture as fallback" << std::endl;
    }

    return textureID;
}

// Функция для создания текстуры с рисунком (без файла)
GLuint createPatternTexture() {
    GLuint textureID;
    glGenTextures(1, &textureID);

    const int size = 256;
    std::vector<unsigned char> pixels(size * size * 3);

    // Create an interesting pattern
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float fx = (float)x / size;
            float fy = (float)y / size;

            // Create a brick-like pattern with colors
            bool isBrick = ((x / 32) % 2) ^ ((y / 16) % 2);

            if (isBrick) {
                // Brick color (reddish)
                pixels[(y * size + x) * 3 + 0] = 180 + (unsigned char)(sin(fx * 20) * 30);
                pixels[(y * size + x) * 3 + 1] = 80 + (unsigned char)(cos(fy * 15) * 30);
                pixels[(y * size + x) * 3 + 2] = 60 + (unsigned char)(sin((fx + fy) * 10) * 30);
            }
            else {
                // Mortar color (grayish)
                pixels[(y * size + x) * 3 + 0] = 200;
                pixels[(y * size + x) * 3 + 1] = 200;
                pixels[(y * size + x) * 3 + 2] = 200;
            }
        }
    }

    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    std::cout << "Created 256x256 brick pattern texture" << std::endl;
    return textureID;
}

void init() {
    // Compile shaders
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    // Create shader program
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    GLint success;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader program linking error:\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Create buffers
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Try to load texture from image file first
    std::cout << "\nLooking for texture image files..." << std::endl;

    // List of possible texture filenames
    const char* textureFiles[] = {
        "texture.png",
        "texture.jpg",
        "image.png",
        "image.jpg",
        "wood.jpg",
        "brick.jpg",
        "stone.jpg",
        "metal.jpg"
    };

    bool textureLoaded = false;
    int numFiles = sizeof(textureFiles) / sizeof(textureFiles[0]);

    for (int i = 0; i < numFiles; i++) {
        const char* filename = textureFiles[i];

        if (fileExists(filename)) {
            std::cout << "Found texture file: " << filename << std::endl;
            texture = loadTextureFromFile(filename);
            textureLoaded = true;
            break;
        }
    }

    // If no image file found, create a pattern texture
    if (!textureLoaded) {
        std::cout << "\nNo texture image files found." << std::endl;
        std::cout << "Creating pattern texture..." << std::endl;
        texture = createPatternTexture();
    }

    // Set texture unit
    glUseProgram(shaderProgram);
    glUniform1i(glGetUniformLocation(shaderProgram, "texture1"), 0);

    glEnable(GL_DEPTH_TEST);
}

void render(float deltaTime) {
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderProgram);

    // SLOW rotation - 30 degrees per second (independent of FPS)
    rotation += 30.0f * deltaTime;
    if (rotation > 360.0f) rotation -= 360.0f;

    // Matrices
    float model[16], view[16], projection[16];
    createRotationMatrixY(model, rotation * 3.14159f / 180.0f);
    createViewMatrix(view);
    createPerspectiveMatrix(projection, 45.0f, 800.0f / 600.0f, 0.1f, 100.0f);

    // Set uniforms
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, model);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, projection);
    glUniform3fv(glGetUniformLocation(shaderProgram, "colorInfluence"), 1, colorInfluence);
    glUniform1f(glGetUniformLocation(shaderProgram, "colorIntensity"), colorIntensity);

    // Draw
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
}

void clearConsole() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void updateColorDisplay() {
    clearConsole();

    std::cout << "==================================================" << std::endl;
    std::cout << "       TEXTURED CUBE (FROM IMAGE FILE)            " << std::endl;
    std::cout << "==================================================" << std::endl;
    std::cout << "\nTexture loaded from image file or generated pattern" << std::endl;
    std::cout << "ROTATION: 30 degrees per second (very slow)" << std::endl;
    std::cout << "\n=== CONTROLS ===" << std::endl;
    std::cout << "UP/DOWN arrows   - Increase/decrease color intensity" << std::endl;
    std::cout << "1/2              - Increase/decrease RED component" << std::endl;
    std::cout << "3/4              - Increase/decrease GREEN component" << std::endl;
    std::cout << "5/6              - Increase/decrease BLUE component" << std::endl;
    std::cout << "R/G/B            - Set color to Red/Green/Blue" << std::endl;
    std::cout << "C/M/Y            - Set color to Cyan/Magenta/Yellow" << std::endl;
    std::cout << "SPACE            - Reset to default (orange, 0% intensity)" << std::endl;
    std::cout << "ESC              - Exit" << std::endl;
    std::cout << "\n=== CURRENT SETTINGS ===" << std::endl;
    std::cout << "Color intensity: " << (colorIntensity * 100) << "%" << std::endl;
    std::cout << "Color influence: R=" << colorInfluence[0]
        << " G=" << colorInfluence[1]
        << " B=" << colorInfluence[2] << std::endl;
    std::cout << "\n[0% = pure texture, 100% = pure color]" << std::endl;
    std::cout << "==================================================" << std::endl;
}

bool checkKeyPress(GLFWwindow* window, int key) {
    if (glfwGetKey(window, key) == GLFW_PRESS) {
        if (!keyStates[key]) {
            keyStates[key] = true;
            return true;
        }
    }
    else {
        keyStates[key] = false;
    }
    return false;
}

bool checkKeyHold(GLFWwindow* window, int key) {
    return glfwGetKey(window, key) == GLFW_PRESS;
}

void processInput(GLFWwindow* window) {
    // ESC to exit
    if (checkKeyPress(window, GLFW_KEY_ESCAPE)) {
        std::cout << "Exiting program..." << std::endl;
        glfwSetWindowShouldClose(window, true);
        return;
    }

    bool changed = false;

    // Color intensity - UP/DOWN
    if (checkKeyHold(window, GLFW_KEY_UP)) {
        colorIntensity += 0.01f;
        if (colorIntensity > 1.0f) colorIntensity = 1.0f;
        changed = true;
    }
    if (checkKeyHold(window, GLFW_KEY_DOWN)) {
        colorIntensity -= 0.01f;
        if (colorIntensity < 0.0f) colorIntensity = 0.0f;
        changed = true;
    }

    // RGB components
    if (checkKeyHold(window, GLFW_KEY_1)) {
        colorInfluence[0] += 0.01f;
        if (colorInfluence[0] > 1.0f) colorInfluence[0] = 1.0f;
        changed = true;
    }
    if (checkKeyHold(window, GLFW_KEY_2)) {
        colorInfluence[0] -= 0.01f;
        if (colorInfluence[0] < 0.0f) colorInfluence[0] = 0.0f;
        changed = true;
    }
    if (checkKeyHold(window, GLFW_KEY_3)) {
        colorInfluence[1] += 0.01f;
        if (colorInfluence[1] > 1.0f) colorInfluence[1] = 1.0f;
        changed = true;
    }
    if (checkKeyHold(window, GLFW_KEY_4)) {
        colorInfluence[1] -= 0.01f;
        if (colorInfluence[1] < 0.0f) colorInfluence[1] = 0.0f;
        changed = true;
    }
    if (checkKeyHold(window, GLFW_KEY_5)) {
        colorInfluence[2] += 0.01f;
        if (colorInfluence[2] > 1.0f) colorInfluence[2] = 1.0f;
        changed = true;
    }
    if (checkKeyHold(window, GLFW_KEY_6)) {
        colorInfluence[2] -= 0.01f;
        if (colorInfluence[2] < 0.0f) colorInfluence[2] = 0.0f;
        changed = true;
    }

    // Preset colors
    if (checkKeyPress(window, GLFW_KEY_R)) {
        colorInfluence[0] = 1.0f;
        colorInfluence[1] = 0.0f;
        colorInfluence[2] = 0.0f;
        changed = true;
    }
    if (checkKeyPress(window, GLFW_KEY_G)) {
        colorInfluence[0] = 0.0f;
        colorInfluence[1] = 1.0f;
        colorInfluence[2] = 0.0f;
        changed = true;
    }
    if (checkKeyPress(window, GLFW_KEY_B)) {
        colorInfluence[0] = 0.0f;
        colorInfluence[1] = 0.0f;
        colorInfluence[2] = 1.0f;
        changed = true;
    }
    if (checkKeyPress(window, GLFW_KEY_C)) {
        colorInfluence[0] = 0.0f;
        colorInfluence[1] = 1.0f;
        colorInfluence[2] = 1.0f;
        changed = true;
    }
    if (checkKeyPress(window, GLFW_KEY_M)) {
        colorInfluence[0] = 1.0f;
        colorInfluence[1] = 0.0f;
        colorInfluence[2] = 1.0f;
        changed = true;
    }
    if (checkKeyPress(window, GLFW_KEY_Y)) {
        colorInfluence[0] = 1.0f;
        colorInfluence[1] = 1.0f;
        colorInfluence[2] = 0.0f;
        changed = true;
    }

    // Reset - SPACE
    if (checkKeyPress(window, GLFW_KEY_SPACE)) {
        colorIntensity = 0.0f;
        colorInfluence[0] = 1.0f;
        colorInfluence[1] = 0.5f;
        colorInfluence[2] = 0.2f;
        changed = true;
    }

    // Update display if anything changed
    if (changed) {
        updateColorDisplay();
    }
}

int main() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    GLFWwindow* window = glfwCreateWindow(800, 600, "Textured Cube with Image Texture", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Initialize GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;

    init();
    updateColorDisplay();

    // Enable sticky keys
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GLFW_TRUE);

    // Time management for FPS-independent rotation
    double lastTime = glfwGetTime();
    double currentTime = 0.0;
    double deltaTime = 0.0;

    std::cout << "\nInstructions:" << std::endl;
    std::cout << "1. Place a texture image (PNG/JPG) in the program folder" << std::endl;
    std::cout << "2. Supported names: texture.png, texture.jpg, image.png, image.jpg" << std::endl;
    std::cout << "3. Click on the window to give it focus" << std::endl;
    std::cout << "4. Use controls to adjust color influence" << std::endl;

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time
        currentTime = glfwGetTime();
        deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        // Cap delta time to prevent large jumps
        if (deltaTime > 0.1) deltaTime = 0.1;

        processInput(window);
        render((float)deltaTime);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteTextures(1, &texture);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    std::cout << "\nProgram terminated. Goodbye!" << std::endl;
    return 0;
}