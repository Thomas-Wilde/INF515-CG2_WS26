#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "load_stb.hh"
#include "shader.hh"

// ------------------------------------------------------------------------ //
/* Settings keeps global app information. */
struct Settings {
  std::string const title         = "INF515-LightCasters";
  int               window_width  = 800;
  int               window_height = 800;
  GLFWwindow*       window        = nullptr;
  int               buffer_width  = -1;
  int               buffer_height = -1;
  // --- settings for the scene and interaction
  int  render_mode = 0;
  bool press_r     = false;
  bool press_s     = false;
  bool press_m     = false;
  int  shot_count  = 0;
};

// ------------------------------------------------------------------------ //
/* A simple struct to define colors in RGB mode in [0,255] or [0,1] interval.*/
struct Color {
  Color(int r, int g, int b)
    : r(r / 255.f)
    , g(g / 255.f)
    , b(b / 255.f) {}

  Color(float r, float g, float b)
    : r(r)
    , g(g)
    , b(b){};

  float r = 0;
  float g = 0;
  float b = 0;
};

// ------------------------------------------------------------------------ //
/** Initialize the GL framework. */
bool
initGLFW() {
  if (!glfwInit()) {
    std::cout << "GLFW initilization failed!";
    glfwTerminate();
    return false;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);   // OpenGL min version
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);   // OpenGL max version
  // core profile -> do not allow backward compatability
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  // core profile -> do allow foward compatability
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
  return true;
}

// ------------------------------------------------------------------------ //
bool
initGLFWWindow(Settings& s) {
  // --- create window
  s.window = glfwCreateWindow(
    s.window_width, s.window_height, s.title.c_str(), NULL, NULL);
  if (!s.window) {
    std::cout << "Window creation failed!" << std::endl;
    return false;
  }
  // --- read frame buffer size
  glfwGetFramebufferSize(s.window, &s.buffer_width, &s.buffer_height);
  // --- set context for GLFW to use
  glfwMakeContextCurrent(s.window);
  std::cout << "window created" << std::endl;
  return true;
}

// ------------------------------------------------------------------------ //
void
resizeWindow(GLFWwindow* window, int width, int height) {
  glViewport(0, 0, width, height);
}

// ------------------------------------------------------------------------ //
bool
initGLEW() {
  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK) {
    std::cout << "GLEW initialization failed!" << std::endl;
    return false;
  }
  std::cout << "GLEW initialized" << std::endl;
  return true;
}


// ------------------------------------------------------------------------ //
/** Load an image file into a new texture object and return its ID. */
unsigned int
loadTexture(std::string const& filename) {
  // --- load the image from file
  unsigned int texture = 0;
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);

  // set the texture wrapping parameters
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

  // set texture filtering parameters
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  // load and flip image, create texture and generate mipmaps
  int width       = -1;
  int height      = -1;
  int nr_channels = -1;
  // flip loaded texture's on the y-axis.
  stbi_set_flip_vertically_on_load(true);
  unsigned char* data =
    stbi_load(filename.c_str(), &width, &height, &nr_channels, 0);

  if (data) {
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGBA,
                 width,
                 height,
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 data);
    glGenerateMipmap(GL_TEXTURE_2D);
    std::cout << "Loaded texture: " << filename << std::endl;
  } else {
    std::cout << "Failed to load texture" << std::endl;
  }
  stbi_image_free(data);
  return texture;
}

// ------------------------------------------------------------------------ //
/* Positions of the crates and the point lights in world space. */
glm::vec3 const cube_positions[] = {
  glm::vec3( 0.0f,  0.0f,  0.0f), glm::vec3( 2.0f,  4.0f, -12.0f),
  glm::vec3(-1.5f, -2.2f, -2.5f), glm::vec3(-3.8f, -2.0f, -10.0f),
  glm::vec3( 2.4f, -0.4f, -3.5f), glm::vec3(-1.7f,  3.0f,  -7.5f),
  glm::vec3( 1.3f, -2.0f, -2.5f), glm::vec3( 1.5f,  2.0f,  -2.5f),
  glm::vec3( 1.5f,  0.2f, -1.5f), glm::vec3(-1.3f,  1.0f,  -1.5f)
};

int const       NR_POINT_LIGHTS = 4;
glm::vec3 const point_light_positions[NR_POINT_LIGHTS] = {
  glm::vec3( 0.7f,  0.2f,  2.0f), glm::vec3( 2.3f, -3.3f, -4.0f),
  glm::vec3(-4.0f,  2.0f, -8.0f), glm::vec3( 0.0f,  0.0f, -3.0f)
};

// ------------------------------------------------------------------------ //
/** Create a cube with positions, normals and texture coordinates. The same
 *  vertex buffer is used twice: for the crates (VAO) and the lamps
 *  (lamp_VAO, positions only). */
void
createScene(unsigned int* VAO, unsigned int* lamp_VAO, unsigned int* VBO) {
  Color cc{ 10, 10, 12 };   // clear color
  glClearColor(cc.r, cc.g, cc.b, 1.0f);

  // clang-format off
  float vertices[] = {
    // positions          // normals           // texture coords
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,

    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
  };
  // clang-format on

  glGenBuffers(1, VBO);
  glBindBuffer(GL_ARRAY_BUFFER, *VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  // --- crates: position, normal, texture coordinates (stride = 8 floats)
  glGenVertexArrays(1, VAO);
  glBindVertexArray(*VAO);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(
    1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(
    2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);

  // --- lamps: same buffer, positions only
  glGenVertexArrays(1, lamp_VAO);
  glBindVertexArray(*lamp_VAO);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
  glEnableVertexAttribArray(0);

  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  glEnable(GL_DEPTH_TEST);
}

// ------------------------------------------------------------------------ //
void
takeScreenshot(Settings& setup) {
  int width, height;
  glfwGetWindowSize(setup.window, &width, &height);
  GLubyte* screen = new GLubyte[width * height * 4];
  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, screen);
  // --- flip the image upside down
  GLubyte* screen2 = new GLubyte[width * height * 4];
  for (int x = 0; x < width; ++x)
    for (int y = 0; y < height; ++y)
      for (int z = 0; z < 4; ++z) {
        screen2[z + x * 4 + (height - y - 1) * width * 4] =
          screen[z + x * 4 + y * width * 4];
      }
  // --- generate filename
  std::string filename = "screenshot";
  if (setup.shot_count < 100) {
    filename.append("0");
  }
  if (setup.shot_count < 10) {
    filename.append("0");
  }
  filename += std::to_string(setup.shot_count++) + std::string(".png");
  // --- save the file
  stbi_write_png(filename.c_str(), width, height, 4, screen2, 0);
  std::cout << "saved image to: " << filename << std::endl;
  delete[] screen;
  delete[] screen2;
}

// ------------------------------------------------------------------------ //
void
handleKeyboardEvents(Settings& setup, Shader& shader) {
  // --- ESC -> close window ---//
  if (glfwGetKey(setup.window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
    return glfwSetWindowShouldClose(setup.window, true);
  }

  // ==========================================================================
  // --- M -> switch rendermode ---//
  if (glfwGetKey(setup.window, GLFW_KEY_M) == GLFW_PRESS && !setup.press_m) {
    setup.press_m = true;
    setup.render_mode += 1;
    shader.setInt("render_mode", setup.render_mode);
    return;
  }
  if (glfwGetKey(setup.window, GLFW_KEY_M) == GLFW_RELEASE && setup.press_m) {
    setup.press_m = false;
    return;
  }

  // ==========================================================================
  // --- R -> reload shader ---//
  if ((glfwGetKey(setup.window, GLFW_KEY_R) == GLFW_PRESS) && !setup.press_r) {
    setup.press_r = true;
    shader.reload();
    setup.render_mode = 0;
    shader.setInt("render_mode", 0);
    std::cout << "reload shader" << std::endl;
    return;
  }
  if ((glfwGetKey(setup.window, GLFW_KEY_R) == GLFW_RELEASE) && setup.press_r) {
    setup.press_r = false;
    return;
  }

  // ==========================================================================
  // --- S -> take screenshot ---//
  if (glfwGetKey(setup.window, GLFW_KEY_S) == GLFW_PRESS && !setup.press_s) {
    setup.press_s = true;
    takeScreenshot(setup);
    return;
  }
  if (glfwGetKey(setup.window, GLFW_KEY_S) == GLFW_RELEASE && setup.press_s) {
    setup.press_s = false;
    return;
  }
}


// ------------------------------------------------------------------------ //
/** The camera circles slowly around the scene and looks at the center of
 *  the crates. The flashlight (spotlight) is attached to the camera. */
void
updateCamera(Settings const& setup, glm::vec3* eye, glm::vec3* front) {
  float const     t      = 0.25f * (float)glfwGetTime();
  float const     radius = 9.0f;
  glm::vec3 const target = glm::vec3(0.0f, 0.0f, -4.0f);
  *eye   = target + glm::vec3(radius * sin(t), 1.5f, radius * cos(t));
  *front = glm::normalize(target - *eye);
}

// ------------------------------------------------------------------------ //
/** Send material and light properties to the lighting shader. */
void
setLightUniforms(Shader const&    shader,
                 glm::vec3 const& eye,
                 glm::vec3 const& front) {
  shader.setVec3("view_pos", eye);

  // --- ToDo: material
  // --- - material.diffuse  -> texture unit 0
  // --- - material.specular -> texture unit 1
  // --- - material.shininess = 32

  // --- ToDo: directional light
  // --- direction (-0.2, -1.0, -0.3), weak white light

  // --- ToDo: point lights (loop over point_light_positions)
  // --- the lights should cover a distance of about 50 units

  // --- ToDo: spotlight = flashlight of the camera
  // --- position = eye, direction = front
  // --- inner cone 12.5 degree, outer cone 17.5 degree (send the cosine!)
}

// ------------------------------------------------------------------------ //
void
renderLoop(Settings& setup) {
  Shader shader      = Shader{ "vertex_shader.vs", "fragment_shader.fs" };
  Shader lamp_shader = Shader{ "lamp_vertex_shader.vs", "lamp_fragment_shader.fs" };

  unsigned int VAO      = 0;
  unsigned int lamp_VAO = 0;
  unsigned int VBO      = 0;
  createScene(&VAO, &lamp_VAO, &VBO);
  unsigned int const diffuse_map  = loadTexture("container_diffuse.png");
  unsigned int const specular_map = loadTexture("container_specular.png");

  // --- render loop
  while (!glfwWindowShouldClose(setup.window)) {
    // --- poll for and process events like mouse input --- //
    glfwPollEvents();
    handleKeyboardEvents(setup, shader);

    // --- clear the window --- //
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // --- camera and projection
    glm::vec3 eye{};
    glm::vec3 front{};
    updateCamera(setup, &eye, &front);
    glm::mat4 view = glm::lookAt(eye, eye + front, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 projection =
      glm::perspective(glm::radians(45.0f),
                       (float)setup.buffer_width / (float)setup.buffer_height,
                       0.1f,
                       100.0f);

    // --- crates with lighting
    shader.use();
    shader.setInt("render_mode", setup.render_mode);
    shader.setMat4fv("view", glm::value_ptr(view));
    shader.setMat4fv("projection", glm::value_ptr(projection));
    setLightUniforms(shader, eye, front);
    // --- ToDo: bind diffuse_map to texture unit 0 and specular_map to unit 1
    glBindVertexArray(VAO);
    for (int i = 0; i < 10; ++i) {
      glm::mat4 model = glm::translate(glm::mat4(1.0f), cube_positions[i]);
      model           = glm::rotate(
        model, glm::radians(20.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
      shader.setMat4fv("model", glm::value_ptr(model));
      glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    // --- lamps as small white cubes
    lamp_shader.use();
    lamp_shader.setVec3("lamp_color", 1.0f, 1.0f, 1.0f);
    lamp_shader.setMat4fv("view", glm::value_ptr(view));
    lamp_shader.setMat4fv("projection", glm::value_ptr(projection));
    glBindVertexArray(lamp_VAO);
    for (int i = 0; i < NR_POINT_LIGHTS; ++i) {
      glm::mat4 model = glm::translate(glm::mat4(1.0f), point_light_positions[i]);
      model           = glm::scale(model, glm::vec3(0.2f));
      lamp_shader.setMat4fv("model", glm::value_ptr(model));
      glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    // --- swap front and back buffers (we use double buffering) ---//
    glfwSwapBuffers(setup.window);
  }
  glDeleteVertexArrays(1, &VAO);
  glDeleteVertexArrays(1, &lamp_VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteTextures(1, &diffuse_map);
  glDeleteTextures(1, &specular_map);
  glDeleteProgram(shader.program_ID);
  glDeleteProgram(lamp_shader.program_ID);
}

// ------------------------------------------------------------------------ //
int
main(void) {
  std::cout << "Computer Graphics Tutorial" << std::endl;
  std::cout << "==========================" << std::endl;
  std::cout << "Press M   to change render mode." << std::endl;
  std::cout << "          (all lights / directional / point / spot)" << std::endl;
  std::cout << "Press R   to reload the shader." << std::endl;
  std::cout << "Press S   to take a screenshot." << std::endl;
  std::cout << "Press ESC to exit the program." << std::endl;
  std::cout << "==========================" << std::endl;

  Settings settings;
  // --- setup GLFW
  if (!initGLFW() || !initGLFWWindow(settings)) {
    glfwTerminate();
    return -1;
  };

  // --- setup GLEW
  if (!initGLEW()) {
    glfwDestroyWindow(settings.window);
    glfwTerminate();
    return -1;
  }

  // --- setup viewport size
  glViewport(0, 0, settings.buffer_width, settings.buffer_height);
  glfwSetFramebufferSizeCallback(settings.window, resizeWindow);

  // --- render
  renderLoop(settings);
  //--- clean up before close
  // glfw: terminate, clearing all previously allocated GLFW resources.
  glfwTerminate();
  return 0;
}