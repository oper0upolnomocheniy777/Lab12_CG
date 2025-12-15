//#define GLEW_STATIC
//#include <GL/glew.h>
//#include <GLFW/glfw3.h>
//#include <iostream>
//#include <cmath>
//
//// Shaders
//const char* vertexShaderSource = R"(
//#version 330 core
//layout(location = 0) in vec3 aPos;
//layout(location = 1) in vec3 aColor;
//
//out vec3 vertexColor;
//
//uniform mat4 model;
//uniform mat4 view;
//uniform mat4 projection;
//
//void main()
//{
//    gl_Position = projection * view * model * vec4(aPos, 1.0);
//    vertexColor = aColor;
//}
//)";
//
//const char* fragmentShaderSource = R"(
//#version 330 core
//in vec3 vertexColor;
//out vec4 FragColor;
//
//void main()
//{
//    FragColor = vec4(vertexColor, 1.0);
//}
//)";
//
//// Tetrahedron vertices
//float vertices[] = {
//    // Positions           // Colors
//     0.0f,  0.5f,  0.0f,    1.0f, 0.0f, 0.0f,  // Top - RED
//    -0.5f, -0.5f,  0.5f,    0.0f, 1.0f, 0.0f,  // Front left - GREEN
//     0.5f, -0.5f,  0.5f,    0.0f, 0.0f, 1.0f,  // Front right - BLUE
//     0.0f, -0.5f, -0.5f,    1.0f, 1.0f, 0.0f,  // Back - YELLOW
//};
//
//unsigned int indices[] = {
//    0, 1, 2,  // Front face
//    0, 2, 3,  // Right face
//    0, 3, 1,  // Left face
//    1, 3, 2   // Bottom face
//};
//
//GLuint shaderProgram;
//GLuint VAO, VBO, EBO;
//float translation[3] = { 0.0f, 0.0f, 0.0f };
//float rotation = 0.0f;
//
//// Matrix multiplication
//void multiplyMatrices(float* result, const float* a, const float* b) {
//    for (int i = 0; i < 4; ++i) {
//        for (int j = 0; j < 4; ++j) {
//            result[i * 4 + j] = 0.0f;
//            for (int k = 0; k < 4; ++k) {
//                result[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
//            }
//        }
//    }
//}
//
//// Create identity matrix
//void createIdentityMatrix(float* matrix) {
//    for (int i = 0; i < 16; ++i) matrix[i] = 0.0f;
//    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;
//}
//
//// Create translation matrix
//void createTranslationMatrix(float* matrix, float x, float y, float z) {
//    createIdentityMatrix(matrix);
//    matrix[12] = x;
//    matrix[13] = y;
//    matrix[14] = z;
//}
//
//// Create rotation matrix around Y axis
//void createRotationMatrixY(float* matrix, float angle) {
//    createIdentityMatrix(matrix);
//    float c = cos(angle);
//    float s = sin(angle);
//    matrix[0] = c;  matrix[2] = s;
//    matrix[8] = -s; matrix[10] = c;
//}
//
//// Create perspective projection matrix
//void createPerspectiveMatrix(float* matrix, float fov, float aspect, float near, float far) {
//    for (int i = 0; i < 16; ++i) matrix[i] = 0.0f;
//
//    float f = 1.0f / tan(fov * 3.14159f / 360.0f);
//    float rangeInv = 1.0f / (near - far);
//
//    matrix[0] = f / aspect;
//    matrix[5] = f;
//    matrix[10] = (far + near) * rangeInv;
//    matrix[11] = -1.0f;
//    matrix[14] = (2.0f * far * near) * rangeInv;
//}
//
//// Create view matrix
//void createViewMatrix(float* matrix) {
//    createIdentityMatrix(matrix);
//    // Camera at (0, 0, 3) looking at (0, 0, 0), up is (0, 1, 0)
//    matrix[14] = -3.0f; // Move camera back
//}
//
//GLuint compileShader(GLenum type, const char* source) {
//    GLuint shader = glCreateShader(type);
//    glShaderSource(shader, 1, &source, nullptr);
//    glCompileShader(shader);
//
//    GLint success;
//    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
//    if (!success) {
//        char infoLog[512];
//        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
//        std::cerr << "Shader compilation error:\n" << infoLog << std::endl;
//    }
//    return shader;
//}
//
//void init() {
//    // Compile shaders
//    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
//    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
//
//    // Create shader program
//    shaderProgram = glCreateProgram();
//    glAttachShader(shaderProgram, vertexShader);
//    glAttachShader(shaderProgram, fragmentShader);
//    glLinkProgram(shaderProgram);
//
//    GLint success;
//    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
//    if (!success) {
//        char infoLog[512];
//        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
//        std::cerr << "Shader program linking error:\n" << infoLog << std::endl;
//    }
//
//    glDeleteShader(vertexShader);
//    glDeleteShader(fragmentShader);
//
//    // Create VBO and VAO
//    glGenVertexArrays(1, &VAO);
//    glGenBuffers(1, &VBO);
//    glGenBuffers(1, &EBO);
//
//    glBindVertexArray(VAO);
//
//    glBindBuffer(GL_ARRAY_BUFFER, VBO);
//    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
//
//    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
//    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
//
//    // Positions
//    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
//    glEnableVertexAttribArray(0);
//
//    // Colors
//    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
//    glEnableVertexAttribArray(1);
//
//    glBindVertexArray(0);
//
//    glEnable(GL_DEPTH_TEST);
//}
//
//void render() {
//    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);  // Темно-синий фон
//    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
//
//    glUseProgram(shaderProgram);
//
//    // Update rotation
//    rotation += 0.5f;
//    if (rotation > 360.0f) rotation -= 360.0f;
//
//    // Create matrices
//    float model[16], view[16], projection[16];
//    float rotationMatrix[16], translationMatrix[16], temp[16];
//
//    // Create individual transformation matrices
//    createRotationMatrixY(rotationMatrix, rotation * 3.14159f / 180.0f);
//    createTranslationMatrix(translationMatrix, translation[0], translation[1], translation[2]);
//
//    // Combine: model = translation * rotation
//    multiplyMatrices(temp, translationMatrix, rotationMatrix);
//
//    // Copy to model matrix
//    for (int i = 0; i < 16; ++i) model[i] = temp[i];
//
//    // Create view matrix (camera at 0,0,3 looking at origin)
//    createViewMatrix(view);
//
//    // Create perspective projection
//    createPerspectiveMatrix(projection,
//        45.0f,               // field of view
//        800.0f / 600.0f,    // aspect ratio
//        0.1f,               // near plane
//        100.0f              // far plane
//    );
//
//    // Set uniform variables
//    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
//    GLint viewLoc = glGetUniformLocation(shaderProgram, "view");
//    GLint projLoc = glGetUniformLocation(shaderProgram, "projection");
//
//    if (modelLoc != -1) glUniformMatrix4fv(modelLoc, 1, GL_FALSE, model);
//    if (viewLoc != -1) glUniformMatrix4fv(viewLoc, 1, GL_FALSE, view);
//    if (projLoc != -1) glUniformMatrix4fv(projLoc, 1, GL_FALSE, projection);
//
//    // Draw tetrahedron
//    glBindVertexArray(VAO);
//
//    // Solid fill
//    glDrawElements(GL_TRIANGLES, 12, GL_UNSIGNED_INT, 0);
//
//    // Wireframe overlay (black)
//    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
//    glLineWidth(2.0f);
//
//    // Temporarily use different color for wireframe
//    const char* wireframeFS = R"(
//    #version 330 core
//    out vec4 FragColor;
//    void main() {
//        FragColor = vec4(0.0, 0.0, 0.0, 1.0); // Black wireframe
//    }
//    )";
//
//    GLuint wireShader = compileShader(GL_FRAGMENT_SHADER, wireframeFS);
//    if (wireShader) {
//        GLuint tempProgram = glCreateProgram();
//        GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
//        glAttachShader(tempProgram, vs);
//        glAttachShader(tempProgram, wireShader);
//        glLinkProgram(tempProgram);
//        glUseProgram(tempProgram);
//
//        // Set matrices for wireframe
//        if (modelLoc != -1) glUniformMatrix4fv(glGetUniformLocation(tempProgram, "model"), 1, GL_FALSE, model);
//        if (viewLoc != -1) glUniformMatrix4fv(glGetUniformLocation(tempProgram, "view"), 1, GL_FALSE, view);
//        if (projLoc != -1) glUniformMatrix4fv(glGetUniformLocation(tempProgram, "projection"), 1, GL_FALSE, projection);
//
//        glDrawElements(GL_TRIANGLES, 12, GL_UNSIGNED_INT, 0);
//
//        glDeleteProgram(tempProgram);
//        glDeleteShader(vs);
//        glDeleteShader(wireShader);
//    }
//
//    // Restore polygon mode
//    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
//    glUseProgram(shaderProgram);
//}
//
//void processInput(GLFWwindow* window) {
//    static bool keys[GLFW_KEY_LAST] = { false };
//
//    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
//        glfwSetWindowShouldClose(window, true);
//
//    float speed = 0.05f;
//
//    // W/S - Up/Down
//    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
//        translation[1] += speed;
//        std::cout << "Position: Y = " << translation[1] << std::endl;
//    }
//    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
//        translation[1] -= speed;
//        std::cout << "Position: Y = " << translation[1] << std::endl;
//    }
//
//    // A/D - Left/Right
//    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
//        translation[0] -= speed;
//        std::cout << "Position: X = " << translation[0] << std::endl;
//    }
//    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
//        translation[0] += speed;
//        std::cout << "Position: X = " << translation[0] << std::endl;
//    }
//
//    // Q/E - Forward/Backward
//    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
//        translation[2] -= speed;
//        std::cout << "Position: Z = " << translation[2] << std::endl;
//    }
//    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
//        translation[2] += speed;
//        std::cout << "Position: Z = " << translation[2] << std::endl;
//    }
//
//    // R - Reset
//    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !keys[GLFW_KEY_R]) {
//        translation[0] = translation[1] = translation[2] = 0.0f;
//        std::cout << "Position reset to (0, 0, 0)" << std::endl;
//    }
//
//    // Update key states
//    keys[GLFW_KEY_R] = (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS);
//}
//
//void printInstructions() {
//    std::cout << "\n=== GRADIENT TETRAHEDRON ===\n";
//    std::cout << "Controls:\n";
//    std::cout << "W/S - move up/down\n";
//    std::cout << "A/D - move left/right\n";
//    std::cout << "Q/E - move forward/backward\n";
//    std::cout << "R - reset position\n";
//    std::cout << "ESC - exit\n";
//    std::cout << "============================\n";
//    std::cout << "Current position: ("
//        << translation[0] << ", "
//        << translation[1] << ", "
//        << translation[2] << ")\n";
//}
//
//int main() {
//    // Initialize GLFW
//    if (!glfwInit()) {
//        std::cerr << "Failed to initialize GLFW" << std::endl;
//        return -1;
//    }
//
//    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
//    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
//    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
//
//    // Create window
//    GLFWwindow* window = glfwCreateWindow(800, 600, "Misha mishenka medved nauchi menya perdet", NULL, NULL);
//    if (!window) {
//        std::cerr << "Failed to create GLFW window" << std::endl;
//        glfwTerminate();
//        return -1;
//    }
//
//    glfwMakeContextCurrent(window);
//
//    // Initialize GLEW
//    glewExperimental = GL_TRUE;
//    if (glewInit() != GLEW_OK) {
//        std::cerr << "Failed to initialize GLEW" << std::endl;
//        return -1;
//    }
//
//    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;
//
//    init();
//    printInstructions();
//
//    // Enable key repeat
//    glfwSetInputMode(window, GLFW_STICKY_KEYS, GLFW_TRUE);
//
//    // Main loop
//    while (!glfwWindowShouldClose(window)) {
//        processInput(window);
//        render();
//        glfwSwapBuffers(window);
//        glfwPollEvents();
//    }
//
//    // Cleanup
//    glDeleteVertexArrays(1, &VAO);
//    glDeleteBuffers(1, &VBO);
//    glDeleteBuffers(1, &EBO);
//    glDeleteProgram(shaderProgram);
//
//    glfwTerminate();
//    return 0;
//}