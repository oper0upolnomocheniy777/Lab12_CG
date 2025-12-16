#define _CRT_SECURE_NO_WARNINGS

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <fstream>

// Для загрузки изображений
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Shaders
const char* vertexShaderSource = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"layout(location = 1) in vec2 aTexCoord;\n"
"out vec2 TexCoord;\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"    gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
"    TexCoord = vec2(aTexCoord.x, 1.0 - aTexCoord.y);\n"
"}\n";

const char* fragmentShaderSource = "#version 330 core\n"
"in vec2 TexCoord;\n"
"out vec4 FragColor;\n"
"uniform sampler2D texture1;\n"
"uniform sampler2D texture2;\n"
"uniform float mixRatio;\n"
"void main()\n"
"{\n"
"    vec4 texColor1 = texture(texture1, TexCoord);\n"
"    vec4 texColor2 = texture(texture2, TexCoord);\n"
"    FragColor = mix(texColor1, texColor2, mixRatio);\n"
"}\n";

// Cube vertices with texture coordinates
float vertices[] = {
    // positions          // texture coords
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
    0, 1, 2,  2, 3, 0,
    4, 5, 6,  6, 7, 4,
    8, 9, 10, 10, 11, 8,
    12, 13, 14, 14, 15, 12,
    16, 17, 18, 18, 19, 16,
    20, 21, 22, 22, 23, 20
};

// Global variables
GLuint shaderProgram;
GLuint VAO, VBO, EBO;
GLuint texture1, texture2;

float rotation = 0.0f;
float mixRatio = 0.5f;
bool autoRotate = true;
GLint mixRatioLocation = -1;

// Function to create a simple colored texture
GLuint createColorTexture(float r, float g, float b, const char* label) {
    GLuint textureID;
    glGenTextures(1, &textureID);

    const int size = 256;
    std::vector<unsigned char> pixels(size * size * 3);

    // Create solid color with pattern
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            // Checkerboard pattern for visibility
            bool isDark = ((x / 32) % 2) ^ ((y / 32) % 2);
            float factor = isDark ? 0.8f : 1.0f;

            pixels[(y * size + x) * 3 + 0] = (unsigned char)(r * 255 * factor);
            pixels[(y * size + x) * 3 + 1] = (unsigned char)(g * 255 * factor);
            pixels[(y * size + x) * 3 + 2] = (unsigned char)(b * 255 * factor);
        }
    }

    // Add label in center
    int centerX = size / 2;
    int centerY = size / 2;
    for (int dy = -20; dy <= 20; dy++) {
        for (int dx = -40; dx <= 40; dx++) {
            int x = centerX + dx;
            int y = centerY + dy;
            if (x >= 0 && x < size && y >= 0 && y < size) {
                if (abs(dx) < 35 && abs(dy) < 15) {
                    pixels[(y * size + x) * 3 + 0] = 255;
                    pixels[(y * size + x) * 3 + 1] = 255;
                    pixels[(y * size + x) * 3 + 2] = 255;
                }
            }
        }
    }

    // Draw text
    if (strcmp(label, "TEX1") == 0) {
        // Draw "TEX1" - red text
        for (int x = centerX - 30; x <= centerX + 30; x++) {
            for (int y = centerY - 10; y <= centerY - 8; y++) {
                pixels[(y * size + x) * 3] = 255;
                pixels[(y * size + x) * 3 + 1] = 0;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
            for (int y = centerY + 8; y <= centerY + 10; y++) {
                pixels[(y * size + x) * 3] = 255;
                pixels[(y * size + x) * 3 + 1] = 0;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
        }
        for (int y = centerY - 10; y <= centerY + 10; y++) {
            for (int x = centerX - 30; x <= centerX - 28; x++) {
                pixels[(y * size + x) * 3] = 255;
                pixels[(y * size + x) * 3 + 1] = 0;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
            for (int x = centerX + 28; x <= centerX + 30; x++) {
                pixels[(y * size + x) * 3] = 255;
                pixels[(y * size + x) * 3 + 1] = 0;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
        }
    }
    else {
        // Draw "TEX2" - green text
        for (int x = centerX - 30; x <= centerX + 30; x++) {
            for (int y = centerY - 10; y <= centerY - 8; y++) {
                pixels[(y * size + x) * 3] = 0;
                pixels[(y * size + x) * 3 + 1] = 255;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
            for (int y = centerY; y <= centerY + 2; y++) {
                pixels[(y * size + x) * 3] = 0;
                pixels[(y * size + x) * 3 + 1] = 255;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
            for (int y = centerY + 8; y <= centerY + 10; y++) {
                pixels[(y * size + x) * 3] = 0;
                pixels[(y * size + x) * 3 + 1] = 255;
                pixels[(y * size + x) * 3 + 2] = 0;
            }
        }
    }

    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    std::cout << "Created texture: " << label << " (RGB: " << r << "," << g << "," << b << ")" << std::endl;
    return textureID;
}

// Load texture from file
GLuint loadTexture(const char* path, const char* fallbackName, float r, float g, float b) {
    GLuint textureID;
    glGenTextures(1, &textureID);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format;
        if (nrChannels == 1) format = GL_RED;
        else if (nrChannels == 3) format = GL_RGB;
        else if (nrChannels == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        std::cout << "Loaded texture from: " << path << " (" << width << "x" << height << ")" << std::endl;
        stbi_image_free(data);
    }
    else {
        std::cout << "Failed to load texture: " << path << " - creating fallback" << std::endl;
        textureID = createColorTexture(r, g, b, fallbackName);
    }

    return textureID;
}

// Initialize OpenGL
void init() {
    // Compile shaders
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Create shader program
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Setup cube VAO, VBO, EBO
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    // Load textures
    std::cout << "\n=== LOADING TEXTURES ===" << std::endl;

    // Try to load texture files, create colored ones if not found
    texture1 = loadTexture("texture1.jpg", "TEX1", 1.0f, 0.0f, 0.0f);  // Red
    texture2 = loadTexture("texture2.jpg", "TEX2", 0.0f, 1.0f, 0.0f);  // Green

    // Also try other common names
    if (texture1 == 0) texture1 = loadTexture("texture1.png", "TEX1", 1.0f, 0.0f, 0.0f);
    if (texture1 == 0) texture1 = loadTexture("tex1.jpg", "TEX1", 1.0f, 0.0f, 0.0f);
    if (texture1 == 0) texture1 = loadTexture("tex1.png", "TEX1", 1.0f, 0.0f, 0.0f);
    if (texture1 == 0) texture1 = loadTexture("image1.jpg", "TEX1", 1.0f, 0.0f, 0.0f);

    if (texture2 == 0) texture2 = loadTexture("texture2.png", "TEX2", 0.0f, 1.0f, 0.0f);
    if (texture2 == 0) texture2 = loadTexture("tex2.jpg", "TEX2", 0.0f, 1.0f, 0.0f);
    if (texture2 == 0) texture2 = loadTexture("tex2.png", "TEX2", 0.0f, 1.0f, 0.0f);
    if (texture2 == 0) texture2 = loadTexture("image2.jpg", "TEX2", 0.0f, 1.0f, 0.0f);

    // Get uniform locations
    glUseProgram(shaderProgram);
    glUniform1i(glGetUniformLocation(shaderProgram, "texture1"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "texture2"), 1);

    mixRatioLocation = glGetUniformLocation(shaderProgram, "mixRatio");
    glUniform1f(mixRatioLocation, mixRatio);

    glEnable(GL_DEPTH_TEST);
}

// Render function
void render(float deltaTime) {
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(shaderProgram);

    // МЕДЛЕННОЕ вращение - 10 градусов в секунду
    if (autoRotate) {
        rotation += 10.0f * deltaTime; // Медленно: 10 градусов/сек
        if (rotation > 360.0f) rotation -= 360.0f;
    }

    // Create matrices
    float angle = rotation * 3.14159f / 180.0f;
    float model[16] = {
        cos(angle), 0.0f, sin(angle), 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        -sin(angle), 0.0f, cos(angle), 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    float view[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, -3.0f, 1.0f
    };

    float projection[16];
    float fov = 45.0f;
    float aspect = 800.0f / 600.0f;
    float near = 0.1f;
    float far = 100.0f;
    float tanHalfFOV = tan(fov / 2.0f * 3.14159f / 180.0f);

    for (int i = 0; i < 16; i++) projection[i] = 0.0f;
    projection[0] = 1.0f / (aspect * tanHalfFOV);
    projection[5] = 1.0f / tanHalfFOV;
    projection[10] = -(far + near) / (far - near);
    projection[11] = -1.0f;
    projection[14] = -(2.0f * far * near) / (far - near);

    // Set matrices
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, model);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, projection);

    // Bind textures
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, texture2);

    // Draw cube
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// Update display
void updateDisplay() {
    // Clear console for Windows
    system("cls");

    std::cout << "=============================================" << std::endl;
    std::cout << "    3D CUBE WITH MIXED TEXTURES             " << std::endl;
    std::cout << "=============================================" << std::endl;
    std::cout << "CONTROLS:" << std::endl;
    std::cout << "  LEFT/RIGHT arrows - Adjust mix ratio" << std::endl;
    std::cout << "  1 / 2 / 3         - Set to 0% / 50% / 100%" << std::endl;
    std::cout << "  R                 - Reset to 50%" << std::endl;
    std::cout << "  SPACE             - Toggle rotation" << std::endl;
    std::cout << "  ESC               - Exit" << std::endl;
    std::cout << std::endl;
    std::cout << "CURRENT MIX RATIO: " << (mixRatio * 100) << "%" << std::endl;
    std::cout << "Texture 1: " << ((1.0f - mixRatio) * 100) << "%" << std::endl;
    std::cout << "Texture 2: " << (mixRatio * 100) << "%" << std::endl;
    std::cout << "Rotation: " << (autoRotate ? "ON (10\260/sec)" : "OFF") << std::endl;
    std::cout << std::endl;

    // Visual bar
    std::cout << "[";
    int bars = 40;
    int tex1Bars = (int)((1.0f - mixRatio) * bars);
    for (int i = 0; i < tex1Bars; i++) std::cout << "#";
    for (int i = tex1Bars; i < bars; i++) std::cout << "-";
    std::cout << "]" << std::endl;

    std::cout << "Texture1";
    for (int i = 0; i < bars - 15; i++) std::cout << " ";
    std::cout << "Texture2" << std::endl;
    std::cout << "=============================================" << std::endl;
}

// Process input
void processInput(GLFWwindow* window) {
    static bool keys[1024] = { false };

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    bool changed = false;

    // Adjust mix ratio
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        mixRatio -= 0.01f;
        if (mixRatio < 0.0f) mixRatio = 0.0f;
        changed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        mixRatio += 0.01f;
        if (mixRatio > 1.0f) mixRatio = 1.0f;
        changed = true;
    }

    // Presets
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && !keys[GLFW_KEY_1]) {
        mixRatio = 0.0f;
        changed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && !keys[GLFW_KEY_2]) {
        mixRatio = 0.5f;
        changed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && !keys[GLFW_KEY_3]) {
        mixRatio = 1.0f;
        changed = true;
    }

    // Reset
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !keys[GLFW_KEY_R]) {
        mixRatio = 0.5f;
        changed = true;
    }

    // Toggle rotation
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !keys[GLFW_KEY_SPACE]) {
        autoRotate = !autoRotate;
        std::cout << "Auto-rotation: " << (autoRotate ? "ON" : "OFF") << std::endl;
    }

    // Update uniform if changed
    if (changed) {
        glUseProgram(shaderProgram);
        glUniform1f(mixRatioLocation, mixRatio);
        updateDisplay();
    }

    // Update key states
    for (int i = 0; i < 1024; i++) {
        keys[i] = (glfwGetKey(window, i) == GLFW_PRESS);
    }
}

int main() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // Configure GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    GLFWwindow* window = glfwCreateWindow(800, 600, "Mixed Textures Cube", NULL, NULL);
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

    // Initialize OpenGL
    init();
    updateDisplay();

    // Instructions
    std::cout << "\nINSTRUCTIONS:" << std::endl;
    std::cout << "1. Place your texture images in the same folder as the executable" << std::endl;
    std::cout << "2. Name them: texture1.jpg, texture2.jpg (or .png)" << std::endl;
    std::cout << "3. Use LEFT/RIGHT arrows to mix the textures" << std::endl;
    std::cout << "4. Current textures: Red (TEX1) and Green (TEX2) checkered patterns" << std::endl;
    std::cout << "5. Rotation speed: 10 degrees per second (very slow)" << std::endl;

    // For delta time calculation
    double lastTime = glfwGetTime();
    double currentTime;
    float deltaTime;

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time for smooth rotation
        currentTime = glfwGetTime();
        deltaTime = (float)(currentTime - lastTime);
        lastTime = currentTime;

        // Cap delta time to prevent large jumps
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        processInput(window);
        render(deltaTime);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteTextures(1, &texture1);
    glDeleteTextures(1, &texture2);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}