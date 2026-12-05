#version 330 core

// Fragment Shader da passada de sombras (shadow map). Não há cor a calcular:
// o framebuffer do shadow map só tem a textura de profundidade, e o OpenGL
// grava nela a profundidade de cada fragmento automaticamente (o teste de
// profundidade mantém a do fragmento mais próximo do sol).

void main()
{
}
