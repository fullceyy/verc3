#version 460 core

// Attribute-less full-screen triangle: ids 0,1,2 -> clip (-1,-1), (3,-1), (-1,3).
void main()
{
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
