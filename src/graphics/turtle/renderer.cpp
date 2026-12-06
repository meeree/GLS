#include "renderer.hpp"
#include "shaders.hpp"
#include "../../lsys.hpp"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <png.h>

namespace {

struct Turtle
{
    glm::vec3 pos{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
};

struct Scene
{
    std::vector<glm::vec4> ends; // Two texels per capsule, with the radius in w.
    float ground;
};

Scene BuildScene (const LSystem& lsys)
{
    Scene scene{};
    Turtle turtle;
    std::vector<Turtle> stack;
    lsys.ForEachSymbol([&](const std::vector<std::string>& names, const float* params)
    {
        const auto& name = names.front();
        if (name == "Push") stack.push_back(turtle);
        else if (name == "Pop")
        {
            if (stack.empty()) throw std::runtime_error("Turtle Pop without a matching Push.");
            turtle = stack.back();
            stack.pop_back();
        }
        else if (names.size() > 1 && std::isfinite(params[0]))
        {
            const float value = params[0];
            if (name == "Forward" || name == "Move")
            {
                const glm::vec3 next = turtle.pos + turtle.rotation * glm::vec3(0, value, 0);
                const float radius = names.size() > 2 ? params[1] : std::abs(value) * 0.055f;
                if (name == "Forward" && value != 0 && std::isfinite(radius) && radius > 0)
                {
                    scene.ends.emplace_back(turtle.pos, radius);
                    scene.ends.emplace_back(next, radius);
                }
                turtle.pos = next;
            }
            else if (name == "RotX" || name == "RotY" || name == "RotZ")
            {
                glm::vec3 axis(0);
                axis[name.back() - 'X'] = 1;
                turtle.rotation = glm::normalize(turtle.rotation * glm::angleAxis(value, axis));
            }
        }
    });
    if (!stack.empty()) throw std::runtime_error("Turtle Push without a matching Pop.");
    if (scene.ends.empty()) throw std::runtime_error("No drawable Forward commands in this generation.");

    glm::vec3 low(scene.ends.front()), high(low);
    for (const auto& end : scene.ends)
    {
        low = glm::min(low, glm::vec3(end) - end.w);
        high = glm::max(high, glm::vec3(end) + end.w);
    }
    const glm::vec3 center = (low + high) * 0.5f;
    const float scale = glm::length(high - low) * 0.5f;
    if (!std::isfinite(scale) || scale <= 0) throw std::runtime_error("Invalid turtle scene bounds.");
    for (auto& end : scene.ends)
        end = (end - glm::vec4(center, 0)) / scale;
    scene.ground = (low.y - center.y) / scale;
    return scene;
}

GLuint MakeProgram ()
{
    const GLuint program = glCreateProgram();
    for (GLenum type : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER})
    {
        const GLuint shader = glCreateShader(type);
        const char* source = type == GL_VERTEX_SHADER ? turtleVertex : turtleFragment;
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[2048]{};
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            throw std::runtime_error(log);
        }
        glAttachShader(program, shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[2048]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw std::runtime_error(log);
    }
    return program;
}

struct Orbit
{
    float yaw = 0.65f, pitch = 0.22f, distance = 2.75f;
};

void SaveFrame (const char* output, int width, int height)
{
    std::vector<png_byte> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = width;
    image.height = height;
    image.format = PNG_FORMAT_RGB;
    // A negative stride tells libpng that OpenGL supplies the bottom row first.
    if (!png_image_write_to_file(&image, output, 0, pixels.data(), -3 * width, nullptr))
        throw std::runtime_error(std::string("Could not save ") + output + ": " + image.message);
    std::cout << "Saved " << output << '\n';
}

} // namespace

void RenderTurtle (const LSystem& lsys, const char* output)
{
    const Scene scene = BuildScene(lsys);
    if (!glfwInit()) throw std::runtime_error("Could not initialize GLFW.");
    struct GlfwSession { ~GlfwSession() { glfwTerminate(); } } session;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    if (output) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(1040, 800, "GLS Turtle", nullptr, nullptr);
    if (!window) throw std::runtime_error("Could not create an OpenGL 3.3 window.");
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) throw std::runtime_error("Could not initialize GLEW.");

    Orbit view;
    glfwSetWindowUserPointer(window, &view);
    glfwSetKeyCallback(window, [](GLFWwindow* window, int key, int, int action, int)
    {
        if (action == GLFW_RELEASE) return;
        auto& view = *static_cast<Orbit*>(glfwGetWindowUserPointer(window));
        switch (key)
        {
            case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
            case GLFW_KEY_LEFT: view.yaw -= 0.1f; break;
            case GLFW_KEY_RIGHT: view.yaw += 0.1f; break;
            case GLFW_KEY_UP: view.pitch = glm::min(view.pitch + 0.08f, 1.3f); break;
            case GLFW_KEY_DOWN: view.pitch = glm::max(view.pitch - 0.08f, -0.25f); break;
        }
    });
    glfwSetScrollCallback(window, [](GLFWwindow* window, double, double scroll)
    {
        auto& view = *static_cast<Orbit*>(glfwGetWindowUserPointer(window));
        view.distance = glm::clamp(view.distance * std::exp(-0.12f * static_cast<float>(scroll)), 1.15f, 8.0f);
    });

    GLint textureLimit;
    glGetIntegerv(GL_MAX_TEXTURE_BUFFER_SIZE, &textureLimit);
    if (scene.ends.size() > static_cast<size_t>(textureLimit))
        throw std::runtime_error("Turtle scene exceeds the GPU texture buffer limit.");

    GLuint vao, buffer, texture;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_TEXTURE_BUFFER, buffer);
    glBufferData(GL_TEXTURE_BUFFER, scene.ends.size() * sizeof(glm::vec4), scene.ends.data(), GL_STATIC_DRAW);
    glGenTextures(1, &texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_BUFFER, texture);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, buffer);

    const GLuint program = MakeProgram();
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "segments"), 0);
    glUniform1i(glGetUniformLocation(program, "segmentCount"), scene.ends.size() / 2);
    glUniform1f(glGetUniformLocation(program, "ground"), scene.ground);
    const GLint resolution = glGetUniformLocation(program, "resolution");
    const GLint eye = glGetUniformLocation(program, "eye");

    while (!glfwWindowShouldClose(window))
    {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (output && (width <= 0 || height <= 0))
            throw std::runtime_error("Could not create a framebuffer for PNG export.");
        if (width > 0 && height > 0)
        {
            const float flat = view.distance * std::cos(view.pitch);
            glViewport(0, 0, width, height);
            glUniform2f(resolution, width, height);
            glUniform3f(eye, flat * std::sin(view.yaw), view.distance * std::sin(view.pitch), flat * std::cos(view.yaw));
            glDrawArrays(GL_TRIANGLES, 0, 3);
            if (output)
            {
                SaveFrame(output, width, height);
                break;
            }
            glfwSwapBuffers(window);
        }
        glfwWaitEvents();
    }

    glDeleteProgram(program);
    glDeleteTextures(1, &texture);
    glDeleteBuffers(1, &buffer);
    glDeleteVertexArrays(1, &vao);
}
