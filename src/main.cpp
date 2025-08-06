#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Configuración de ventana
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

float cameraX = 0.0f, cameraY = -0.5f, cameraZ = 7.0f;
float cameraRoll = 0.0f;

// unsigned int diffuseTexture = createTexture(256, 256, false);
// unsigned int normalMap = createTexture(256, 256, true);

// Vertex Shader para bump mapping
const char *vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBitangent;

out vec2 TexCoord;
out vec3 FragPos;
out vec3 TangentLightPos;
out vec3 TangentViewPos;
out vec3 TangentFragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 lightPos;
uniform vec3 viewPos;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    TexCoord = aTexCoord;
    
    mat3 normalMatrix = transpose(inverse(mat3(model)));
    vec3 T = normalize(normalMatrix * aTangent);
    vec3 N = normalize(normalMatrix * aNormal);
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T);
    
    mat3 TBN = transpose(mat3(T, B, N));
    TangentLightPos = TBN * lightPos;
    TangentViewPos = TBN * viewPos;
    TangentFragPos = TBN * FragPos;
    
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// Fragment Shader para bump mapping
const char *fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 FragPos;
in vec3 TangentLightPos;
in vec3 TangentViewPos;
in vec3 TangentFragPos;

uniform sampler2D diffuseTexture;
uniform sampler2D normalMap;

void main()
{
    // Obtener normal del normal map y convertir de [0,1] a [-1,1]
    vec3 normal = texture(normalMap, TexCoord).rgb;
    normal = normalize(normal * 2.0 - 1.0);
    
    // Si el normal map está en formato típico (donde Y apunta hacia arriba),
    // puedes necesitar invertir Y: normal.y = -normal.y;
    
    // Color de la textura difusa
    vec3 color = texture(diffuseTexture, TexCoord).rgb;
    
    // Ambient lighting
    vec3 ambient = 0.15 * color;
    
    // Diffuse lighting
    vec3 lightColor = vec3(1.0);
    vec3 lightDir = normalize(TangentLightPos - TangentFragPos);
    float diff = max(dot(lightDir, normal), 0.0);
    vec3 diffuse = diff * lightColor * color;
    
    // Specular lighting (Blinn-Phong)
    vec3 viewDir = normalize(TangentViewPos - TangentFragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 32.0);
    vec3 specular = spec * lightColor * 0.5; // Reduce intensity for better effect
    
    // Combine all lighting components
    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
)";

// Prototipo de la función para crear un torus con tangentes calculadas
std::vector<float> createTorus(float majorRadius = 1.5f, float minorRadius = 0.5f, int majorSegments = 48, int minorSegments = 24);
// Prototipo de la función para crear los índices del torus
std::vector<unsigned int> createTorusIndices(int majorSegments, int minorSegments);

std::vector<float> createCube(float size = 1.0f);
std::vector<unsigned int> createCubeIndices();


// Función para crear un torus con tangentes calculadas
std::vector<float> createTorus(float majorRadius, float minorRadius, int majorSegments, int minorSegments)
{
    std::vector<float> vertices;

    for (int i = 0; i <= majorSegments; ++i)
    {
        float u = (float)i / majorSegments * 2.0f * M_PI;
        float cosU = cos(u);
        float sinU = sin(u);

        for (int j = 0; j <= minorSegments; ++j)
        {
            float v = (float)j / minorSegments * 2.0f * M_PI;
            float cosV = cos(v);
            float sinV = sin(v);

            // Posición del vértice
            float x = (majorRadius + minorRadius * cosV) * cosU;
            float y = minorRadius * sinV;
            float z = (majorRadius + minorRadius * cosV) * sinU;

            // Normal del vértice
            float nx = cosV * cosU;
            float ny = sinV;
            float nz = cosV * sinU;

            // Tangente S (dirección del anillo mayor)
            float tx = -sinU;
            float ty = 0.0f;
            float tz = cosU;

            // Tangente T (dirección del anillo menor)
            float bx = -sinV * cosU;
            float by = cosV;
            float bz = -sinV * sinU;

            // Coordenadas de textura
            float s = ((float)i / majorSegments) * 4.0f; // Repite 4 veces
            float t = ((float)j / minorSegments) * 2.0f; // Repite 2 veces

            // Agregar todos los datos del vértice
            vertices.insert(vertices.end(), {
                                                x, y, z,    // Posición
                                                s, t,       // UV
                                                nx, ny, nz, // Normal
                                                tx, ty, tz, // Tangente
                                                bx, by, bz  // Bitangente
                                            });
        }
    }

    return vertices;
}

// Función para crear un cubo con tangentes calculadas
std::vector<float> createCube(float size)
{
    float halfSize = size / 2.0f;
    std::vector<float> vertices;

    // Cada cara tiene 4 vértices con:
    // - Posición (x,y,z)
    // - Coordenadas UV (u,v)
    // - Normal (nx,ny,nz)
    // - Tangente (tx,ty,tz)
    // - Bitangente (bx,by,bz)

    // Cara frontal (Z+)
    vertices.insert(vertices.end(), {
        // Posición          // UV      // Normal      // Tangente    // Bitangente
        -halfSize, -halfSize, halfSize, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,  // Bottom-left
        halfSize, -halfSize, halfSize, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,   // Bottom-right
        halfSize, halfSize, halfSize, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,    // Top-right
        -halfSize, halfSize, halfSize, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f    // Top-left
    });

    // Cara trasera (Z-)
    vertices.insert(vertices.end(), {
        halfSize, -halfSize, -halfSize, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,  // Bottom-left
        -halfSize, -halfSize, -halfSize, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, // Bottom-right
        -halfSize, halfSize, -halfSize, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,  // Top-right
        halfSize, halfSize, -halfSize, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f    // Top-left
    });

    // Cara superior (Y+)
    vertices.insert(vertices.end(), {
        -halfSize, halfSize, halfSize, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f,   // Bottom-left
        halfSize, halfSize, halfSize, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f,    // Bottom-right
        halfSize, halfSize, -halfSize, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f,   // Top-right
        -halfSize, halfSize, -halfSize, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f   // Top-left
    });

    // Cara inferior (Y-)
    vertices.insert(vertices.end(), {
        -halfSize, -halfSize, -halfSize, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, // Bottom-left
        halfSize, -halfSize, -halfSize, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,  // Bottom-right
        halfSize, -halfSize, halfSize, 1.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,   // Top-right
        -halfSize, -halfSize, halfSize, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f   // Top-left
    });

    // Cara derecha (X+)
    vertices.insert(vertices.end(), {
        halfSize, -halfSize, halfSize, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,   // Bottom-left
        halfSize, -halfSize, -halfSize, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,  // Bottom-right
        halfSize, halfSize, -halfSize, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,   // Top-right
        halfSize, halfSize, halfSize, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f     // Top-left
    });

    // Cara izquierda (X-)
    vertices.insert(vertices.end(), {
        -halfSize, -halfSize, -halfSize, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, // Bottom-left
        -halfSize, -halfSize, halfSize, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f,  // Bottom-right
        -halfSize, halfSize, halfSize, 1.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f,   // Top-right
        -halfSize, halfSize, -halfSize, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f   // Top-left
    });

    return vertices;
}

std::vector<unsigned int> createCubeIndices()
{
    std::vector<unsigned int> indices = {
        // Cara frontal
        0, 1, 2,
        2, 3, 0,
        
        // Cara trasera
        4, 5, 6,
        6, 7, 4,
        
        // Cara superior
        8, 9, 10,
        10, 11, 8,
        
        // Cara inferior
        12, 13, 14,
        14, 15, 12,
        
        // Cara derecha
        16, 17, 18,
        18, 19, 16,
        
        // Cara izquierda
        20, 21, 22,
        22, 23, 20
    };
    
    return indices;
}





std::vector<unsigned int> createTorusIndices(int majorSegments = 48, int minorSegments = 24)
{
    std::vector<unsigned int> indices;

    for (int i = 0; i < majorSegments; ++i)
    {
        for (int j = 0; j < minorSegments; ++j)
        {
            int current = i * (minorSegments + 1) + j;
            int next = current + minorSegments + 1;

            // Primer triángulo
            indices.push_back(current);
            indices.push_back(next);
            indices.push_back(current + 1);

            // Segundo triángulo
            indices.push_back(current + 1);
            indices.push_back(next);
            indices.push_back(next + 1);
        }
    }

    return indices;
}

// Clase para cargar texturas básicas (simulada)
unsigned int createTexture(int width, int height, bool isNormalMap = false)
{
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Crear datos de textura procedural
    std::vector<unsigned char> data(width * height * 3);
    for (int i = 0; i < width * height * 3; i += 3)
    {
        if (isNormalMap)
        {
            // Normal map básico (azul con variaciones)
            data[i] = 128 + (rand() % 50 - 25);     // R
            data[i + 1] = 128 + (rand() % 50 - 25); // G
            data[i + 2] = 255;                      // B (apuntando hacia arriba)
        }
        else
        {
            // Textura difusa (patrón de tablero)
            int x = (i / 3) % width;
            int y = (i / 3) / width;
            bool checker = ((x / 32) + (y / 32)) % 2;
            unsigned char color = checker ? 200 : 100;
            data[i] = color;
            data[i + 1] = color;
            data[i + 2] = color;
        }
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return texture;
}

// Crear un plano con tangentes calculadas
std::vector<float> createPlane()
{
    // Vértices del plano con posición, UV, normal, tangente, bitangente
    std::vector<float> vertices = {
        // Posición        // UV     // Normal     // Tangente    // Bitangente
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
        1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
        -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    return vertices;
}

std::vector<unsigned int> createPlaneIndices()
{
    return {0, 1, 2, 2, 3, 0};
}

// Función para crear matriz de identidad 4x4
void setIdentityMatrix(float *matrix)
{
    for (int i = 0; i < 16; i++)
        matrix[i] = 0.0f;
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;
}

// Función para crear matriz de perspectiva
void setPerspectiveMatrix(float *matrix, float fov, float aspect, float near, float far)
{
    setIdentityMatrix(matrix);
    float f = 1.0f / tan(fov * 0.5f);
    matrix[0] = f / aspect;
    matrix[5] = f;
    matrix[10] = (far + near) / (near - far);
    matrix[11] = -1.0f;
    matrix[14] = (2.0f * far * near) / (near - far);
    matrix[15] = 0.0f;
}

// Función para crear matriz de vista
void setViewMatrix(float *matrix, float eyeX, float eyeY, float eyeZ)
{
    setIdentityMatrix(matrix);
    matrix[12] = -eyeX;
    matrix[13] = -eyeY;
    matrix[14] = -eyeZ;
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void processInput(GLFWwindow *window, float &cameraX, float &cameraY, float &cameraZ, float &cameraAngle);

int main()
{
    // Inicializar GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Crear ventana
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Bump Mapping Demo", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Inicializar GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // Habilitar depth testing
    glEnable(GL_DEPTH_TEST);

    // Compilar shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n"
                  << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Crear geometría del cubo
    std::vector<float> vertices = createCube(2.0f);
    std::vector<unsigned int> indices = createCubeIndices();

    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Configurar atributos de vértice
    // Posición
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    // UV
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // Normal
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);
    // Tangente
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);
    // Bitangente
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(11 * sizeof(float)));
    glEnableVertexAttribArray(4);

    // Aquí va el bloque de carga de imágenes:
    // Carga de textura difusa (Texture.png)
    unsigned int diffuseTexture;
    int width, height, channels;

    // Invertir imagen verticalmente para OpenGL
    stbi_set_flip_vertically_on_load(true);

    unsigned char *data = stbi_load("../Texture.png", &width, &height, &channels, 0);
    if (!data)
    {
        std::cout << "Error al cargar Texture.png" << std::endl;
        return -1;
    }
    else
    {
        std::cout << "Texture.png cargada: " << width << "x" << height << " canales: " << channels << std::endl;
    }

    glGenTextures(1, &diffuseTexture);
    glBindTexture(GL_TEXTURE_2D, diffuseTexture);

    // Configuración según el número de canales
    GLenum format = GL_RGB;
    if (channels == 1)
        format = GL_RED;
    else if (channels == 3)
        format = GL_RGB;
    else if (channels == 4)
        format = GL_RGBA;

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);

    // Carga de normal map (Normal Map.png)
    data = stbi_load("../Rock_map.png", &width, &height, &channels, 0);
    if (!data)
    {
        std::cout << "Error al cargar Rock_map.png" << std::endl;
        return -1;
    }
    else
    {
        std::cout << "Rock_map.png cargada: " << width << "x" << height << " canales: " << channels << std::endl;
    }

    unsigned int normalMap;
    glGenTextures(1, &normalMap);
    glBindTexture(GL_TEXTURE_2D, normalMap);

    // Configuración según el número de canales
    format = GL_RGB;
    if (channels == 1)
        format = GL_RED;
    else if (channels == 3)
        format = GL_RGB;
    else if (channels == 4)
        format = GL_RGBA;

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);

    // Resetear flip para futuras cargas
    stbi_set_flip_vertically_on_load(false);

    // Configurar uniforms
    glUseProgram(shaderProgram);
    glUniform1i(glGetUniformLocation(shaderProgram, "diffuseTexture"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "normalMap"), 1);

    // TODO: La camara esta aqui
    //  Matrices
    float view[16], projection[16];
    setViewMatrix(view, 0.0f, -0.5f, 7.0f); // Cámara centrada en Y

    float angle = 60.0f * M_PI / 180.0f; // -60 grados en radianes
    float cosA = cos(angle);
    float sinA = sin(angle);

    // Matriz de rotación X (column-major)
    float rotX[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, cosA, -sinA, 0.0f,
        0.0f, sinA, cosA, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f};

    // Multiplicar rotX * view y guardar en view
    float newView[16];
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 4; ++col)
        {
            newView[col + row * 4] = 0.0f;
            for (int k = 0; k < 4; ++k)
                newView[col + row * 4] += rotX[k + row * 4] * view[col + k * 4];
        }
    for (int i = 0; i < 16; ++i)
        view[i] = newView[i];

    setPerspectiveMatrix(projection, 45.0f * M_PI / 180.0f, (float)SCR_WIDTH / SCR_HEIGHT, 0.1f, 100.0f);

    // Posiciones
    float lightPos[3] = {0.0f, 0.0f, 5.0f}; // Luz más frontal
    float viewPos[3] = {0.0f, 0.0f, 3.0f};

    // Crear matriz de rotación
    static float rotation = 0.0f;
    rotation += 0.01f; // Velocidad de rotación

    float model[16];
    setIdentityMatrix(model);
    // Rotación en Y
    float cosR = cos(rotation);
    float sinR = sin(rotation);
    model[0] = cosR;
    model[2] = sinR;
    model[8] = -sinR;
    model[10] = cosR;

    // Loop de renderizado
    float cameraAngle = 0.0f;
    while (!glfwWindowShouldClose(window))
    {

        processInput(window, cameraX, cameraY, cameraZ, cameraAngle);

        // Calcula la posición de la cámara en círculo alrededor del torus
        float camX = sin(cameraAngle) * cameraZ;
        float camZ = cos(cameraAngle) * cameraZ;
        setViewMatrix(view, camX, cameraY, camZ);

        // Aplicar rotación de roll (alrededor del eje Y)
        float cosRoll = cos(cameraRoll);
        float sinRoll = sin(cameraRoll);

        // Matriz de rotación Y para el roll
        float rollMatrix[16] = {
            cosRoll, 0.0f, sinRoll, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            -sinRoll, 0.0f, cosRoll, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f};

        // Multiplicar rollMatrix * view
        float viewWithRoll[16];
        for (int row = 0; row < 4; ++row)
        {
            for (int col = 0; col < 4; ++col)
            {
                viewWithRoll[col + row * 4] = 0.0f;
                for (int k = 0; k < 4; ++k)
                {
                    viewWithRoll[col + row * 4] += rollMatrix[k + row * 4] * view[col + k * 4];
                }
            }
        }
        // Copiar resultado de vuelta a view
        for (int i = 0; i < 16; ++i)
        {
            view[i] = viewWithRoll[i];
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // Actualizar uniforms
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, model);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, view);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, projection);
        glUniform3fv(glGetUniformLocation(shaderProgram, "lightPos"), 1, lightPos);
        glUniform3fv(glGetUniformLocation(shaderProgram, "viewPos"), 1, viewPos);

        // Bindear texturas
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseTexture);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, normalMap);

        // Renderizar
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Limpiar recursos
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    glDeleteTextures(1, &diffuseTexture);
    glDeleteTextures(1, &normalMap);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window, float &cameraX, float &cameraY, float &cameraZ, float &cameraAngle)
{
    const float moveSpeed = 0.001f;    // Aumentado para mejor respuesta
    const float rotateSpeed = 0.001f;  // Aumentado para mejor respuesta

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // W y S para mover en Y (arriba/abajo)
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraY += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraY -= moveSpeed;

    // A y D para rotar la cámara sobre su eje Y (yaw)
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraAngle -= rotateSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraAngle += rotateSpeed;

    // Q y E para roll alrededor del eje Y
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        cameraRoll += rotateSpeed; // Roll hacia adelante
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        cameraRoll -= rotateSpeed; // Roll hacia atrás

    // Flechas para acercar/alejar y rotación adicional
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        cameraZ -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        cameraZ += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        cameraAngle -= rotateSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        cameraAngle += rotateSpeed;
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}
