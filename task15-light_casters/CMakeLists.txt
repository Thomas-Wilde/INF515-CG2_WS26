# Projects Settings
cmake_minimum_required (VERSION 3.5)
# The main executable
add_executable(Task15-LightCasters
  light_casters.cc
  shader.cc
)

set_property(TARGET Task15-LightCasters PROPERTY CXX_STANDARD 17)
target_compile_options(Task15-LightCasters PRIVATE -Wall)
configure_file(fragment_shader.fs fragment_shader.fs COPYONLY)
configure_file(vertex_shader.vs vertex_shader.vs COPYONLY)
configure_file(lamp_vertex_shader.vs lamp_vertex_shader.vs COPYONLY)
configure_file(lamp_fragment_shader.fs lamp_fragment_shader.fs COPYONLY)
configure_file(container_diffuse.png container_diffuse.png COPYONLY)
configure_file(container_specular.png container_specular.png COPYONLY)

target_link_libraries(
Task15-LightCasters
  PRIVATE glfw
  PRIVATE libglew_static
  PRIVATE glm
)
