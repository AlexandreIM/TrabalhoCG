#version 330 core

// Vertex Shader da passada de sombras (shadow map). A cena é desenhada do
// ponto de vista do sol, e só a profundidade de cada fragmento interessa:
// ela fica guardada na textura de profundidade do shadow map (veja
// ShadowMap_Init() e DrawShadowMap() em "main.cpp").

// Posição do vértice no sistema de coordenadas do modelo
layout (location = 0) in vec4 model_coefficients;

// Matriz de modelagem do objeto, a mesma usada na passada normal
uniform mat4 model;

// Projeção ortográfica * matriz de câmera do sol: leva um ponto em
// coordenadas globais para as coordenadas do shadow map
uniform mat4 light_space_matrix;

void main()
{
    gl_Position = light_space_matrix * model * model_coefficients;
}
