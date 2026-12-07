#version 330 core
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_tex_coord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 v_frag_pos;   // fragment position in world space
out vec3 v_normal;     // normal in world space
out vec2 v_tex_coord;

void main() {
  v_frag_pos  = vec3(model * vec4(a_pos, 1.0));
  // normal matrix: keeps the normal perpendicular to the surface
  v_normal    = mat3(transpose(inverse(model))) * a_normal;
  v_tex_coord = a_tex_coord;
  gl_Position = projection * view * vec4(v_frag_pos, 1.0);
}
