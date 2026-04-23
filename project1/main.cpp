#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// الشادرز
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos; layout (location = 1) in vec2 aTexCoord;\n"
"uniform mat4 model; uniform mat4 view; uniform mat4 projection;\n"
"out vec2 TexCoord; void main() { gl_Position = projection * view * model * vec4(aPos, 1.0); TexCoord = aTexCoord; }";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor; in vec2 TexCoord; uniform sampler2D texture1; uniform vec3 objectColor; uniform bool useTex;\n"
"void main() { vec4 t = texture(texture1, TexCoord); if(useTex) FragColor = t * vec4(objectColor, 1.0); else FragColor = vec4(objectColor, 1.0); }";

// متغيرات اللعبة
glm::vec3 cameraPos = glm::vec3(0.0f, 0.5f, 20.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float vY = 0.0f; bool jumping = false;
float dt = 0.0f; float lastF = 0.0f;
bool win = false;
int score = 0;

struct Obs { glm::vec3 p; glm::vec3 c; };
std::vector<Obs> obstacles;
std::vector<glm::vec3> coins;

void initLevel() {
    for (int i = 0; i < 20; i++) {
        obstacles.push_back({ glm::vec3(0, 0, 15 - (i * 6)), glm::vec3(1.0f, 0.2f, 0.2f) });
        coins.push_back(glm::vec3(0, 0.6f, 12 - (i * 6)));
    }
}

void processInput(GLFWwindow* window) {
    if (win) return;
    float s = 7.0f * dt;
    glm::vec3 nextPos = cameraPos;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) nextPos.z -= s;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) nextPos.z += s;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !jumping) { vY = 7.0f; jumping = true; }

    // تطبيق الجاذبية والقفز
    vY -= 18.0f * dt;
    nextPos.y += vY * dt;
    if (nextPos.y <= 0.5f) { nextPos.y = 0.5f; vY = 0.0f; jumping = false; }

    // 1. منطق التصادم (Collision Detection)
    bool collided = false;
    for (auto& o : obstacles) {
        // إذا كان اللاعب قريباً جداً من العائق ولم يقفز فوقه
        if (abs(nextPos.z - o.p.z) < 0.8f && abs(nextPos.x - o.p.x) < 0.8f && nextPos.y < 1.0f) {
            collided = true;
            break;
        }
    }
    if (!collided) cameraPos = nextPos; // السماح بالحركة فقط إذا لم يحدث تصادم

    // 2. منطق جمع العملات (Coin Collection)
    for (int i = 0; i < coins.size(); i++) {
        if (glm::distance(cameraPos, coins[i]) < 0.7f) {
            coins.erase(coins.begin() + i);
            score++;
            std::cout << "Collected! Score: " << score << std::endl;
        }
    }

    if (cameraPos.z < -100.0f) win = true;
}

unsigned int loadTexture(const char* path) {
    unsigned int id; glGenTextures(1, &id);
    int w, h, c; stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &c, 0);
    if (data) {
        GLenum f = (c == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, f, w, h, 0, f, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data); return id;
    }
    return 0;
}

int main() {
    glfwInit();
    GLFWwindow* window = glfwCreateWindow(1000, 700, "Final Runner Pro", NULL, NULL);
    glfwMakeContextCurrent(window);
    glewInit();
    glEnable(GL_DEPTH_TEST);
    initLevel();

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vs, 1, &vertexShaderSource, NULL); glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fs, 1, &fragmentShaderSource, NULL); glCompileShader(fs);
    unsigned int prog = glCreateProgram(); glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);

    float vertices[] = {
        -0.5f,-0.5f,-0.5f,0,0,  0.5f,-0.5f,-0.5f,1,0,  0.5f, 0.5f,-0.5f,1,1,  0.5f, 0.5f,-0.5f,1,1, -0.5f, 0.5f,-0.5f,0,1, -0.5f,-0.5f,-0.5f,0,0,
        -0.5f,-0.5f, 0.5f,0,0,  0.5f,-0.5f, 0.5f,1,0,  0.5f, 0.5f, 0.5f,1,1,  0.5f, 0.5f, 0.5f,1,1, -0.5f, 0.5f, 0.5f,0,1, -0.5f,-0.5f, 0.5f,0,0,
        -0.5f, 0.5f, 0.5f,1,0, -0.5f, 0.5f,-0.5f,1,1, -0.5f,-0.5f,-0.5f,0,1, -0.5f,-0.5f,-0.5f,0,1, -0.5f,-0.5f, 0.5f,0,0, -0.5f, 0.5f, 0.5f,1,0,
         0.5f, 0.5f, 0.5f,1,0,  0.5f, 0.5f,-0.5f,1,1,  0.5f,-0.5f,-0.5f,0,1,  0.5f,-0.5f,-0.5f,0,1,  0.5f,-0.5f, 0.5f,0,0,  0.5f, 0.5f, 0.5f,1,0,
        -0.5f,-0.5f,-0.5f,0,1,  0.5f,-0.5f,-0.5f,1,1,  0.5f,-0.5f, 0.5f,1,0,  0.5f,-0.5f, 0.5f,1,0, -0.5f,-0.5f, 0.5f,0,0, -0.5f,-0.5f,-0.5f,0,1,
        -0.5f, 0.5f,-0.5f,0,1,  0.5f, 0.5f,-0.5f,1,1,  0.5f, 0.5f, 0.5f,1,0,  0.5f, 0.5f, 0.5f,1,0, -0.5f, 0.5f, 0.5f,0,0, -0.5f, 0.5f,-0.5f,0,1
    };

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO);
    glBindVertexArray(VAO); glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);

    unsigned int wTex = loadTexture("assets/wall.jpg");
    unsigned int cTex = loadTexture("assets/coin.png");

    while (!glfwWindowShouldClose(window)) {
        float now = glfwGetTime(); dt = now - lastF; lastF = now;
        processInput(window);
        glClearColor(0.53f, 0.81f, 0.92f, 1.0f); // سماء سماوية
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(prog);
        glm::mat4 p = glm::perspective(glm::radians(45.0f), 1000.0f / 700.0f, 0.1f, 100.0f);
        glm::mat4 v = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glUniformMatrix4fv(glGetUniformLocation(prog, "projection"), 1, GL_FALSE, glm::value_ptr(p));
        glUniformMatrix4fv(glGetUniformLocation(prog, "view"), 1, GL_FALSE, glm::value_ptr(v));

        glBindVertexArray(VAO);

        // رسم العوائق
        glBindTexture(GL_TEXTURE_2D, wTex);
        glUniform1i(glGetUniformLocation(prog, "useTex"), wTex != 0);
        for (auto& o : obstacles) {
            glUniform3fv(glGetUniformLocation(prog, "objectColor"), 1, glm::value_ptr(o.c));
            glm::mat4 m = glm::translate(glm::mat4(1.0f), o.p);
            glUniformMatrix4fv(glGetUniformLocation(prog, "model"), 1, GL_FALSE, glm::value_ptr(m));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        // رسم العملات
        glBindTexture(GL_TEXTURE_2D, cTex);
        glUniform1i(glGetUniformLocation(prog, "useTex"), cTex != 0);
        glUniform3f(glGetUniformLocation(prog, "objectColor"), 1.0f, 1.0f, 0.0f);
        for (auto& cp : coins) {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), cp);
            m = glm::scale(m, glm::vec3(0.4f));
            m = glm::rotate(m, now * 2.5f, glm::vec3(0, 1, 0));
            glUniformMatrix4fv(glGetUniformLocation(prog, "model"), 1, GL_FALSE, glm::value_ptr(m));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        // 3. عرض جملة الفوز (WIN)
        if (win) {
            glUniform1i(glGetUniformLocation(prog, "useTex"), false);
            glUniform3f(glGetUniformLocation(prog, "objectColor"), sin(now * 10), 1.0f, 0.0f);

            // رسم المكعبات لتشكيل كلمة "WIN" أو إطار فوز ضخم
            for (float i = -1.5f; i <= 1.5f; i += 0.5f) {
                glm::mat4 m = glm::translate(glm::mat4(1.0f), cameraPos + cameraFront * 1.5f + glm::vec3(i, 0, 0));
                m = glm::scale(m, glm::vec3(0.2f));
                glUniformMatrix4fv(glGetUniformLocation(prog, "model"), 1, GL_FALSE, glm::value_ptr(m));
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
            // طباعة صريحة للتأكيد
            static bool once = false; if (!once) { std::cout << "--- CONGRATULATIONS! YOU WIN ---" << std::endl; once = true; }
        }

        glfwSwapBuffers(window); glfwPollEvents();
    }
    glfwTerminate(); return 0;
}