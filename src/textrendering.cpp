// Based on http://hamelot.io/visualization/opengl-text-without-any-external-libraries/
//   and on https://github.com/rougier/freetype-gl
#include <string>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

#include "utils.h"
#include "dejavufont.h"

GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id); // Função definida em main.cpp

const GLchar* const textvertexshader_source = ""
"#version 330\n"
"layout (location = 0) in vec4 position;\n"
"out vec2 texCoords;\n"
"void main()\n"
"{\n"
    "gl_Position = vec4(position.xy, 0, 1);\n"
    "texCoords = position.zw;\n"
"}\n"
"\0";

const GLchar* const textfragmentshader_source = ""
"#version 330\n"
"uniform sampler2D tex;\n"
"uniform vec3 text_color;\n" // Alterado do código base: a cor do texto, antes fixa em preto, agora é um uniform (veja TextRendering_SetColor())
"in vec2 texCoords;\n"
"out vec4 fragColor;\n"
"void main()\n"
"{\n"
    "fragColor = vec4(text_color, texture(tex, texCoords).r);\n"
"}\n"
"\0";

void TextRendering_LoadShader(const GLchar* const shader_string, GLuint shader_id)
{
    // Define o código do shader, contido na string "shader_string"
    glShaderSource(shader_id, 1, &shader_string, NULL);

    // Compila o código do shader (em tempo de execução)
    glCompileShader(shader_id);

    // Verificamos se ocorreu algum erro ou "warning" durante a compilação
    GLint compiled_ok;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compiled_ok);

    GLint log_length = 0;
    glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);

    // Alocamos memória para guardar o log de compilação.
    // A chamada "new" em C++ é equivalente ao "malloc()" do C.
    GLchar* log = new GLchar[log_length];
    glGetShaderInfoLog(shader_id, log_length, &log_length, log);

    // Imprime no terminal qualquer erro ou "warning" de compilação
    if ( log_length != 0 )
    {
        std::string  output;

        if ( !compiled_ok )
        {
            output += "ERROR: OpenGL compilation failed.\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }
        else
        {
            output += "ERROR: OpenGL compilation failed.\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }

        fprintf(stderr, "%s", output.c_str());
    }

    // A chamada "delete" em C++ é equivalente ao "free()" do C
    delete [] log;
}

GLuint textVAO;
GLuint textVBO;
GLuint textprogram_id;
GLuint texttexture_id;
GLint  texttextcolor_uniform; // Variável "text_color" do shader de texto (adicionada ao código base)

// Adicionada ao código base: define a cor (RGB, de 0 a 1) usada por todas as
// chamadas seguintes de TextRendering_PrintString(). A cor padrão é preto,
// definida em TextRendering_Init(); quem trocar a cor deve voltar para preto
// depois, para não afetar o resto do texto da tela.
void TextRendering_SetColor(float r, float g, float b)
{
    glUseProgram(textprogram_id);
    glUniform3f(texttextcolor_uniform, r, g, b);
    glUseProgram(0);
}

void TextRendering_Init()
{
    GLuint sampler;

    glGenBuffers(1, &textVBO);
    glGenVertexArrays(1, &textVAO);
    glGenTextures(1, &texttexture_id);
    glGenSamplers(1, &sampler);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glCheckError();

    GLuint textvertexshader_id = glCreateShader(GL_VERTEX_SHADER);
    TextRendering_LoadShader(textvertexshader_source, textvertexshader_id);
    glCheckError();

    GLuint textfragmentshader_id = glCreateShader(GL_FRAGMENT_SHADER);
    TextRendering_LoadShader(textfragmentshader_source, textfragmentshader_id);
    glCheckError();

    textprogram_id = CreateGpuProgram(textvertexshader_id, textfragmentshader_id);
    glLinkProgram(textprogram_id);
    glCheckError();

    GLuint texttex_uniform;
    texttex_uniform = glGetUniformLocation(textprogram_id, "tex");
    glCheckError();

    GLuint textureunit = 31;
    glActiveTexture(GL_TEXTURE0 + textureunit);
    glBindTexture(GL_TEXTURE_2D, texttexture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, dejavufont.tex_width, dejavufont.tex_height, 0, GL_RED, GL_UNSIGNED_BYTE, dejavufont.tex_data);
    glBindSampler(textureunit, sampler);
    glCheckError();

    glBindVertexArray(textVAO);

    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glCheckError();

    texttextcolor_uniform = glGetUniformLocation(textprogram_id, "text_color");

    glUseProgram(textprogram_id);
    glUniform1i(texttex_uniform, textureunit);
    glUniform3f(texttextcolor_uniform, 0.0f, 0.0f, 0.0f); // Cor padrão: preto, como no código base
    glUseProgram(0);
    glCheckError();

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glCheckError();
}

float textscale = 1.5f;

void TextRendering_PrintString(GLFWwindow* window, const std::string &str, float x, float y, float scale = 1.0f)
{
    scale *= textscale;
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    float sx = scale / width;
    float sy = scale / height;

    for (size_t i = 0; i < str.size(); i++)
    {
        // Find the glyph for the character we are looking for
        texture_glyph_t *glyph = 0;
        for (size_t j = 0; j < dejavufont.glyphs_count; ++j)
        {
            if (dejavufont.glyphs[j].codepoint == (uint32_t)str[i])
            {
                glyph = &dejavufont.glyphs[j];
                break;
            }
        }
        if (!glyph) {
            continue;
        }
        x += glyph->kerning[0].kerning;
        float x0 = (float) (x + glyph->offset_x * sx);
        float y0 = (float) (y + glyph->offset_y * sy);
        float x1 = (float) (x0 + glyph->width * sx);
        float y1 = (float) (y0 - glyph->height * sy);

        float s0 = glyph->s0 - 0.5f/dejavufont.tex_width;
        float t0 = glyph->t0 - 0.5f/dejavufont.tex_height;
        float s1 = glyph->s1 - 0.5f/dejavufont.tex_width;
        float t1 = glyph->t1 - 0.5f/dejavufont.tex_height;

        struct {float x, y, s, t;} data[6] = {
            { x0, y0, s0, t0 },
            { x0, y1, s0, t1 },
            { x1, y1, s1, t1 },
            { x0, y0, s0, t0 },
            { x1, y1, s1, t1 },
            { x1, y0, s1, t0 }
        };

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDepthFunc(GL_ALWAYS);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, 24 * sizeof(float), data);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glUseProgram(textprogram_id);
        glBindVertexArray(textVAO);

        glDrawArrays(GL_TRIANGLES, 0, 6);

        glBindVertexArray(0);
        glUseProgram(0);
        glDepthFunc(GL_LESS);

        glDisable(GL_BLEND);

        x += (glyph->advance_x * sx);
    }
}

float TextRendering_LineHeight(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return dejavufont.height / height * textscale;
}

float TextRendering_CharWidth(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return dejavufont.glyphs[32].advance_x / width * textscale;
}

void TextRendering_PrintMatrix(GLFWwindow* window, glm::mat4 M, float x, float y, float scale = 1.0f)
{
    char buffer[40];
    float lineheight = TextRendering_LineHeight(window) * scale;

    snprintf(buffer, 40, "[%+0.2f %+0.2f %+0.2f %+0.2f]", M[0][0], M[1][0], M[2][0], M[3][0]);
    TextRendering_PrintString(window, buffer, x, y, scale);
    snprintf(buffer, 40, "[%+0.2f %+0.2f %+0.2f %+0.2f]", M[0][1], M[1][1], M[2][1], M[3][1]);
    TextRendering_PrintString(window, buffer, x, y - lineheight, scale);
    snprintf(buffer, 40, "[%+0.2f %+0.2f %+0.2f %+0.2f]", M[0][2], M[1][2], M[2][2], M[3][2]);
    TextRendering_PrintString(window, buffer, x, y - 2*lineheight, scale);
    snprintf(buffer, 40, "[%+0.2f %+0.2f %+0.2f %+0.2f]", M[0][3], M[1][3], M[2][3], M[3][3]);
    TextRendering_PrintString(window, buffer, x, y - 3*lineheight, scale);
}

void TextRendering_PrintVector(GLFWwindow* window, glm::vec4 v, float x, float y, float scale = 1.0f)
{
    char buffer[10];
    float lineheight = TextRendering_LineHeight(window) * scale;

    snprintf(buffer, 10, "[%+0.2f]", v.x);
    TextRendering_PrintString(window, buffer, x, y, scale);
    snprintf(buffer, 10, "[%+0.2f]", v.y);
    TextRendering_PrintString(window, buffer, x, y - lineheight, scale);
    snprintf(buffer, 10, "[%+0.2f]", v.z);
    TextRendering_PrintString(window, buffer, x, y - 2*lineheight, scale);
    snprintf(buffer, 10, "[%+0.2f]", v.w);
    TextRendering_PrintString(window, buffer, x, y - 3*lineheight, scale);
}

void TextRendering_PrintMatrixVectorProduct(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f)
{
    char buffer[70];
    float lineheight = TextRendering_LineHeight(window) * scale;

    auto r = M*v;
    snprintf(buffer, 70, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f]     [%+0.2f]\n", M[0][0], M[1][0], M[2][0], M[3][0], v[0], r[0]);
    TextRendering_PrintString(window, buffer, x, y, scale);
    snprintf(buffer, 70, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f]     [%+0.2f]\n", M[0][1], M[1][1], M[2][1], M[3][1], v[1], r[1]);
    TextRendering_PrintString(window, buffer, x, y - lineheight, scale);
    snprintf(buffer, 70, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f] --> [%+0.2f]\n", M[0][2], M[1][2], M[2][2], M[3][2], v[2], r[2]);
    TextRendering_PrintString(window, buffer, x, y - 2*lineheight, scale);
    snprintf(buffer, 70, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f]     [%+0.2f]\n", M[0][3], M[1][3], M[2][3], M[3][3], v[3], r[3]);
    TextRendering_PrintString(window, buffer, x, y - 3*lineheight, scale);
}

void TextRendering_PrintMatrixVectorProductMoreDigits(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f)
{
    char buffer[70];
    float lineheight = TextRendering_LineHeight(window) * scale;

    auto r = M*v;
    snprintf(buffer, 70, "[%5.1f %5.1f %5.1f %5.1f][%5.2f]     [%+6.1f]\n", M[0][0], M[1][0], M[2][0], M[3][0], v[0], r[0]);
    TextRendering_PrintString(window, buffer, x, y, scale);
    snprintf(buffer, 70, "[%5.1f %5.1f %5.1f %5.1f][%5.2f]     [%+6.1f]\n", M[0][1], M[1][1], M[2][1], M[3][1], v[1], r[1]);
    TextRendering_PrintString(window, buffer, x, y - lineheight, scale);
    snprintf(buffer, 70, "[%5.1f %5.1f %5.1f %5.1f][%5.2f] --> [%+6.1f]\n", M[0][2], M[1][2], M[2][2], M[3][2], v[2], r[2]);
    TextRendering_PrintString(window, buffer, x, y - 2*lineheight, scale);
    snprintf(buffer, 70, "[%5.1f %5.1f %5.1f %5.1f][%5.2f]     [%+6.1f]\n", M[0][3], M[1][3], M[2][3], M[3][3], v[3], r[3]);
    TextRendering_PrintString(window, buffer, x, y - 3*lineheight, scale);
}

void TextRendering_PrintMatrixVectorProductDivW(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f)
{
    auto r = M*v;
    auto w = r[3];

    char buffer[90];
    float lineheight = TextRendering_LineHeight(window) * scale;

    snprintf(buffer, 90, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f]     [%+0.2f]        [%+0.2f]\n", M[0][0], M[1][0], M[2][0], M[3][0], v[0], r[0], r[0]/w);
    TextRendering_PrintString(window, buffer, x, y, scale);
    snprintf(buffer, 90, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f]     [%+0.2f] div. w [%+0.2f]\n", M[0][1], M[1][1], M[2][1], M[3][1], v[1], r[1], r[1]/w);
    TextRendering_PrintString(window, buffer, x, y - lineheight, scale);
    snprintf(buffer, 90, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f] --> [%+0.2f] -----> [%+0.2f]\n", M[0][2], M[1][2], M[2][2], M[3][2], v[2], r[2], r[2]/w);
    TextRendering_PrintString(window, buffer, x, y - 2*lineheight, scale);
    snprintf(buffer, 90, "[%+0.2f %+0.2f %+0.2f %+0.2f][%+0.2f]     [%+0.2f]        [%+0.2f]\n", M[0][3], M[1][3], M[2][3], M[3][3], v[3], r[3], r[3]/w);
    TextRendering_PrintString(window, buffer, x, y - 3*lineheight, scale);
}

// ---------------------------------------------------------------------------
// Fonte de destaque (adicionada ao código base)
//
// Além da fonte DejaVu embutida acima, usada no texto informativo, o jogo
// usa uma fonte TrueType (arquivo .ttf) para a distância percorrida, a
// pontuação. A biblioteca stb_truetype rasteriza, uma única vez, os
// caracteres ASCII imprimíveis (32 a 126) em uma textura de um só canal
// (GL_R8), no mesmo formato da textura da DejaVu. Assim, o mesmo par de
// shaders de texto (textprogram_id) desenha as duas fontes: basta trocar a
// textura ligada à unidade de textura do shader.
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <cstdio>
#include <vector>

#define DISPLAYFONT_PIXEL_HEIGHT 96.0f // Altura (em pixels) em que os caracteres são rasterizados na textura
#define DISPLAYFONT_TEX_WIDTH    1024
#define DISPLAYFONT_TEX_HEIGHT   1024
#define DISPLAYFONT_FIRST_CHAR   32
#define DISPLAYFONT_NUM_CHARS    95

static stbtt_bakedchar displayfont_chars[DISPLAYFONT_NUM_CHARS];
static GLuint displayfont_texture_id = 0;
static bool   displayfont_loaded = false;

// Carrega o arquivo .ttf e cria a textura com os caracteres. Deve ser
// chamada depois de TextRendering_Init(). Retorna false se o arquivo não
// puder ser lido; nesse caso, TextRendering_PrintDisplayString() usa a
// fonte DejaVu.
bool TextRendering_LoadDisplayFont(const char* filename)
{
    FILE* file = fopen(filename, "rb");
    if (!file)
    {
        fprintf(stderr, "ERRO: não foi possível abrir a fonte \"%s\".\n", filename);
        return false;
    }
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    std::vector<unsigned char> ttf(size);
    size_t read = fread(ttf.data(), 1, size, file);
    fclose(file);
    if (read != (size_t)size)
        return false;

    std::vector<unsigned char> bitmap(DISPLAYFONT_TEX_WIDTH * DISPLAYFONT_TEX_HEIGHT);
    int result = stbtt_BakeFontBitmap(ttf.data(), 0, DISPLAYFONT_PIXEL_HEIGHT,
                                      bitmap.data(), DISPLAYFONT_TEX_WIDTH, DISPLAYFONT_TEX_HEIGHT,
                                      DISPLAYFONT_FIRST_CHAR, DISPLAYFONT_NUM_CHARS, displayfont_chars);
    if (result == 0)
    {
        fprintf(stderr, "ERRO: a fonte \"%s\" não é válida.\n", filename);
        return false;
    }

    // As linhas do bitmap da stb_truetype têm exatamente a largura da
    // textura (1024 bytes, múltiplo de 4), então o alinhamento padrão serve.
    glGenTextures(1, &displayfont_texture_id);
    glActiveTexture(GL_TEXTURE0 + 31);
    glBindTexture(GL_TEXTURE_2D, displayfont_texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, DISPLAYFONT_TEX_WIDTH, DISPLAYFONT_TEX_HEIGHT, 0, GL_RED, GL_UNSIGNED_BYTE, bitmap.data());
    // Voltamos a textura da DejaVu para a unidade usada pelo shader de texto.
    glBindTexture(GL_TEXTURE_2D, texttexture_id);
    glCheckError();

    displayfont_loaded = true;
    return true;
}

// Largura, em coordenadas da tela (-1 a 1), de um texto escrito com a fonte
// de destaque com caracteres de pixel_height pixels de altura.
float TextRendering_DisplayStringWidth(GLFWwindow* window, const std::string &str, float pixel_height)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    if (!displayfont_loaded)
        return str.size() * TextRendering_CharWidth(window) * pixel_height / (dejavufont.height * textscale);

    float s = pixel_height / DISPLAYFONT_PIXEL_HEIGHT; // Escala da textura para a tela
    float advance = 0.0f;
    for (char c : str)
    {
        int index = (unsigned char)c - DISPLAYFONT_FIRST_CHAR;
        if (index >= 0 && index < DISPLAYFONT_NUM_CHARS)
            advance += displayfont_chars[index].xadvance;
    }
    return advance * s * 2.0f / width;
}

// Escreve um texto com a fonte de destaque, com a linha de base dos
// caracteres na altura y e começando em x (coordenadas da tela, de -1 a 1).
// Os caracteres têm pixel_height pixels de altura, independente do tamanho
// da janela. A cor é a definida por TextRendering_SetColor().
void TextRendering_PrintDisplayString(GLFWwindow* window, const std::string &str, float x, float y, float pixel_height)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);

    if (!displayfont_loaded)
    {
        TextRendering_PrintString(window, str, x, y, pixel_height / (dejavufont.height * textscale));
        return;
    }

    // stbtt_GetBakedQuad() devolve os vértices em pixels da textura, com o
    // eixo y para baixo. Convertemos para coordenadas da tela: cada pixel
    // mede 2/width em x e 2/height em y, e o y é invertido.
    float s  = pixel_height / DISPLAYFONT_PIXEL_HEIGHT;
    float sx = s * 2.0f / width;
    float sy = s * 2.0f / height;

    std::vector<float> data;
    data.reserve(str.size() * 24);
    float pen_x = 0.0f, pen_y = 0.0f; // Posição da "caneta", em pixels da textura
    for (char c : str)
    {
        int index = (unsigned char)c - DISPLAYFONT_FIRST_CHAR;
        if (index < 0 || index >= DISPLAYFONT_NUM_CHARS)
            continue;

        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(displayfont_chars, DISPLAYFONT_TEX_WIDTH, DISPLAYFONT_TEX_HEIGHT, index, &pen_x, &pen_y, &q, 1);

        float x0 = x + q.x0 * sx, x1 = x + q.x1 * sx;
        float y0 = y - q.y0 * sy, y1 = y - q.y1 * sy;
        float quad[24] = {
            x0, y0, q.s0, q.t0,
            x0, y1, q.s0, q.t1,
            x1, y1, q.s1, q.t1,
            x0, y0, q.s0, q.t0,
            x1, y1, q.s1, q.t1,
            x1, y0, q.s1, q.t0,
        };
        data.insert(data.end(), quad, quad + 24);
    }
    if (data.empty())
        return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDepthFunc(GL_ALWAYS);

    // Todos os caracteres vão em um único buffer e em uma única chamada de
    // desenho (o VBO da DejaVu só tem espaço para um caractere).
    static GLuint displayVBO = 0, displayVAO = 0;
    if (displayVAO == 0)
    {
        glGenVertexArrays(1, &displayVAO);
        glGenBuffers(1, &displayVBO);
        glBindVertexArray(displayVAO);
        glBindBuffer(GL_ARRAY_BUFFER, displayVBO);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(0);
    }
    glBindVertexArray(displayVAO);
    glBindBuffer(GL_ARRAY_BUFFER, displayVBO);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glActiveTexture(GL_TEXTURE0 + 31);
    glBindTexture(GL_TEXTURE_2D, displayfont_texture_id);

    glUseProgram(textprogram_id);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(data.size() / 4));
    glUseProgram(0);

    glBindTexture(GL_TEXTURE_2D, texttexture_id); // Volta a textura da DejaVu
    glBindVertexArray(0);
    glDepthFunc(GL_LESS);
    glDisable(GL_BLEND);
}
