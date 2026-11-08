//     Universidade Federal do Rio Grande do Sul
//             Instituto de Informática
//       Departamento de Informática Aplicada
//
//    INF01047 Computação Gráfica e Visualização I
//               Prof. Eduardo Gastal
//
//     CÓDIGO BASE PARA O TRABALHO FINAL
//

// Arquivos "headers" padrões de C podem ser incluídos em um
// programa C++, sendo necessário somente adicionar o caractere
// "c" antes de seu nome, e remover o sufixo ".h". Exemplo:
//    #include <stdio.h> // Em C
//  vira
//    #include <cstdio> // Em C++
//
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Headers abaixo são específicos de C++
#include <set>
#include <map>
#include <stack>
#include <string>
#include <vector>
#include <limits>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

// Headers das bibliotecas OpenGL
#include <glad/glad.h>   // Criação de contexto OpenGL 3.3
#include <GLFW/glfw3.h>  // Criação de janelas do sistema operacional

// Headers da biblioteca GLM: criação de matrizes e vetores.
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

// Headers da biblioteca para carregar modelos obj
#include <tiny_obj_loader.h>

#include <stb_image.h>

// Headers locais, definidos na pasta "include/"
#include "utils.h"
#include "matrices.h"

// Estrutura que representa um modelo geométrico carregado a partir de um
// arquivo ".obj". Veja https://en.wikipedia.org/wiki/Wavefront_.obj_file .
struct ObjModel
{
    tinyobj::attrib_t                 attrib;
    std::vector<tinyobj::shape_t>     shapes;
    std::vector<tinyobj::material_t>  materials;

    // Este construtor lê o modelo de um arquivo utilizando a biblioteca tinyobjloader.
    // Veja: https://github.com/syoyo/tinyobjloader
    ObjModel(const char* filename, const char* basepath = NULL, bool triangulate = true)
    {
        printf("Carregando objetos do arquivo \"%s\"...\n", filename);

        // Se basepath == NULL, então setamos basepath como o dirname do
        // filename, para que os arquivos MTL sejam corretamente carregados caso
        // estejam no mesmo diretório dos arquivos OBJ.
        std::string fullpath(filename);
        std::string dirname;
        if (basepath == NULL)
        {
            auto i = fullpath.find_last_of("/");
            if (i != std::string::npos)
            {
                dirname = fullpath.substr(0, i+1);
                basepath = dirname.c_str();
            }
        }

        std::string warn;
        std::string err;
        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filename, basepath, triangulate);

        if (!err.empty())
            fprintf(stderr, "\n%s\n", err.c_str());

        if (!ret)
            throw std::runtime_error("Erro ao carregar modelo.");

        for (size_t shape = 0; shape < shapes.size(); ++shape)
        {
            if (shapes[shape].name.empty())
            {
                fprintf(stderr,
                        "*********************************************\n"
                        "Erro: Objeto sem nome dentro do arquivo '%s'.\n"
                        "Veja https://www.inf.ufrgs.br/~eslgastal/fcg-faq-etc.html#Modelos-3D-no-formato-OBJ .\n"
                        "*********************************************\n",
                    filename);
                throw std::runtime_error("Objeto sem nome.");
            }
            printf("- Objeto '%s'\n", shapes[shape].name.c_str());
        }

        printf("OK.\n");
    }
};


// Declaração de funções utilizadas para pilha de matrizes de modelagem.
void PushMatrix(glm::mat4 M);
void PopMatrix(glm::mat4& M);

// Declaração de várias funções utilizadas em main().  Essas estão definidas
// logo após a definição de main() neste arquivo.
void BuildTrianglesAndAddToVirtualScene(ObjModel*); // Constrói representação de um ObjModel como malha de triângulos para renderização
void ComputeNormals(ObjModel* model); // Computa normais de um ObjModel, caso não existam.
void LoadShadersFromFiles(); // Carrega os shaders de vértice e fragmento, criando um programa de GPU
void LoadTextureImage(const char* filename); // Função que carrega imagens de textura
void DrawVirtualObject(const char* object_name); // Desenha um objeto armazenado em g_VirtualScene
GLuint LoadShader_Vertex(const char* filename);   // Carrega um vertex shader
GLuint LoadShader_Fragment(const char* filename); // Carrega um fragment shader
void LoadShader(const char* filename, GLuint shader_id); // Função utilizada pelas duas acima
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id); // Cria um programa de GPU
void PrintObjModelInfo(ObjModel*); // Função para debugging

// Declaração de funções auxiliares para renderizar texto dentro da janela
// OpenGL. Estas funções estão definidas no arquivo "textrendering.cpp".
void TextRendering_Init();
float TextRendering_LineHeight(GLFWwindow* window);
float TextRendering_CharWidth(GLFWwindow* window);
void TextRendering_PrintString(GLFWwindow* window, const std::string &str, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrix(GLFWwindow* window, glm::mat4 M, float x, float y, float scale = 1.0f);
void TextRendering_PrintVector(GLFWwindow* window, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProduct(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProductMoreDigits(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);
void TextRendering_PrintMatrixVectorProductDivW(GLFWwindow* window, glm::mat4 M, glm::vec4 v, float x, float y, float scale = 1.0f);

// Declaração de funções do terreno infinito, definidas em "terrain.cpp".
void  Terrain_Init();
void  Terrain_Update(float player_x);
void  Terrain_Draw();
void  Terrain_Reset(unsigned int seed);
float TerrainHeight(float x, float z);
void  TerrainGradient(float x, float z, float* dhdx, float* dhdz);
float TerrainHalfWidth();

void  ResetGame(); // Reinicia a simulação, com um terreno novo
void  UpdatePlayer(float delta_t); // Atualiza velocidade e posição do jogador
void  UpdatePlayerOnGround(float delta_t, bool diving);
void  UpdatePlayerInAir(float delta_t, bool diving);
float PlayerGravity(bool diving);
float PlayerAirGravity(bool diving, float horizontal_speed, float vertical_speed);
float PlayerSlopeAlongHeading(float x, float z);
void  PlacePlayerOnGround();
void  PlayerTargetOrientation(glm::vec4& forward, glm::vec4& up);
void  UpdatePlayerOrientation(float delta_t);
float PlayerDistanceToTerrain(float cx, float cy, float cz, float* contact_x, float* contact_z);

// Funções abaixo renderizam como texto na janela OpenGL algumas matrizes e
// outras informações do programa. Definidas após main().
void TextRendering_ShowModelViewProjection(GLFWwindow* window, glm::mat4 projection, glm::mat4 view, glm::mat4 model, glm::vec4 p_model);
void TextRendering_ShowEulerAngles(GLFWwindow* window);
void TextRendering_ShowProjection(GLFWwindow* window);
void TextRendering_ShowFramesPerSecond(GLFWwindow* window);
void TextRendering_ShowPlayerSpeed(GLFWwindow* window);

// Funções callback para comunicação com o sistema operacional e interação do
// usuário. Veja mais comentários nas definições das mesmas, abaixo.
void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
void ErrorCallback(int error, const char* description);
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mode);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);

// Definimos uma estrutura que armazenará dados necessários para renderizar
// cada objeto da cena virtual.
struct SceneObject
{
    std::string  name;        // Nome do objeto
    size_t       first_index; // Índice do primeiro vértice dentro do vetor indices[] definido em BuildTrianglesAndAddToVirtualScene()
    size_t       num_indices; // Número de índices do objeto dentro do vetor indices[] definido em BuildTrianglesAndAddToVirtualScene()
    GLenum       rendering_mode; // Modo de rasterização (GL_TRIANGLES, GL_TRIANGLE_STRIP, etc.)
    GLuint       vertex_array_object_id; // ID do VAO onde estão armazenados os atributos do modelo
    glm::vec3    bbox_min; // Axis-Aligned Bounding Box do objeto
    glm::vec3    bbox_max;
};

// Abaixo definimos variáveis globais utilizadas em várias funções do código.

// A cena virtual é uma lista de objetos nomeados, guardados em um dicionário
// (map).  Veja dentro da função BuildTrianglesAndAddToVirtualScene() como que são incluídos
// objetos dentro da variável g_VirtualScene, e veja na função main() como
// estes são acessados.
std::map<std::string, SceneObject> g_VirtualScene;

// Pilha que guardará as matrizes de modelagem.
std::stack<glm::mat4>  g_MatrixStack;

// Razão de proporção da janela (largura/altura). Veja função FramebufferSizeCallback().
float g_ScreenRatio = 1.0f;

// Ângulos de Euler que controlam a rotação de um dos cubos da cena virtual
float g_AngleX = 0.0f;
float g_AngleY = 0.0f;
float g_AngleZ = 0.0f;

// "g_LeftMouseButtonPressed = true" se o usuário está com o botão esquerdo do mouse
// pressionado no momento atual. Veja função MouseButtonCallback().
bool g_LeftMouseButtonPressed = false;
bool g_RightMouseButtonPressed = false; // Análogo para botão direito do mouse
bool g_MiddleMouseButtonPressed = false; // Análogo para botão do meio do mouse

// Variáveis que definem a câmera em coordenadas esféricas, controladas pelo
// usuário através do mouse (veja função CursorPosCallback()). A posição
// efetiva da câmera é calculada dentro da função main(), dentro do loop de
// renderização.
float g_CameraTheta = -3.141592f/2; // Ângulo no plano ZX em relação ao eixo Z. Começa atrás do jogador (veja g_PlayerHeading).
float g_CameraPhi = 0.3f;   // Ângulo em relação ao eixo Y
float g_CameraDistance = 10.0f; // Distância da câmera para o jogador

#define CAMERA_FOLLOW_RATE   6.0f  // Sem o botão direito: taxa com que a câmera gira para trás do jogador, por segundo
#define CAMERA_MIN_CLEARANCE 0.5f  // Altura mínima da câmera acima do terreno

// Variáveis que controlam rotação do antebraço
float g_ForearmAngleZ = 0.0f;
float g_ForearmAngleX = 0.0f;

// Variáveis que controlam translação do torso
float g_TorsoPositionX = 0.0f;
float g_TorsoPositionY = 0.0f;

// Estado do jogador, que desliza sobre o terreno ou voa. Veja UpdatePlayer().
#define PLAYER_RADIUS 0.5f  // Raio da esfera que representa o jogador

float g_PlayerX = 0.0f;        // Posição do centro da esfera do jogador. Inicializada em main().
float g_PlayerY = 0.0f;
float g_PlayerZ = 0.0f;
float g_PlayerContactX = 0.0f; // No chão: coordenadas (x,z) do ponto de contato com o terreno
float g_PlayerContactZ = 0.0f;
float g_PlayerHeading = 0.0f;  // Rumo: ângulo, no plano XZ, entre a direção de movimento e o eixo +x. Positivo para a esquerda (-z).
float g_PlayerSpeed = 5.0f; // No chão: velocidade ao longo da superfície do terreno, em unidades por segundo
float g_PlayerVH = 0.0f;    // No ar: componente horizontal da velocidade (na direção do rumo) ...
float g_PlayerVY = 0.0f;    // ... e componente vertical
glm::vec4 g_PlayerForward = glm::vec4(1.0f,0.0f,0.0f,0.0f); // Orientação do modelo do jogador: para onde sua frente aponta ...
glm::vec4 g_PlayerUp      = glm::vec4(0.0f,1.0f,0.0f,0.0f); // ... e para onde seu topo aponta. Veja UpdatePlayerOrientation().
bool  g_PlayerOnGround = true;

#define PLAYER_ORIENTATION_RATE 12.0f // Taxa com que o modelo do jogador gira até a orientação desejada, por segundo

#define PLAYER_MAX_HEADING       1.0471976f // Rumo máximo para cada lado (60 graus): o jogador sempre avança em +x
#define PLAYER_STEER_SENSITIVITY 0.005f     // Radianos de rumo por pixel de movimento do mouse

#define PLAYER_MIN_SPEED   3.0f  // Limite inferior da velocidade: o jogador nunca fica mais lento que isso, nem para, nem anda para trás
#define PLAYER_GRAVITY     16.0f // Aceleração da gravidade. Maior que a real (9.8), para que as descidas acelerem mais o jogador.

// Multiplicadores da gravidade, os mesmos no chão e no ar (veja PlayerGravity())
#define PLAYER_NO_DIVE_GRAVITY_MULT 0.45f  // Sem "dive": no chão, acelera pouco nas descidas; no ar, plana
#define PLAYER_DIVE_GRAVITY_MULT    1.5f  // Com "dive": no chão, acelera muito nas descidas; no ar, mergulha

#define PLAYER_LIFT_COEFFICIENT   0.022f // No ar, sem "dive": sustentação = coeficiente * (velocidade horizontal)²
#define PLAYER_LIFT_MAX_FRACTION  0.8f   // Sustentação máxima, em fração da gravidade ao planar: o jogador sempre cai um pouco

#define PLAYER_TAKEOFF_MIN_EXCESS 0.5f  // Excesso mínimo de velocidade, acima do limite inferior, para decolar

#define PLAYER_MAX_STEP           0.2f  // Deslocamento máximo do jogador em um passo da simulação (veja UpdatePlayer())

#define PLAYER_FALL_RESET_HEIGHT -10.0f // Altura abaixo da qual o jogador, caído da faixa, faz a simulação reiniciar

unsigned int g_TerrainSeed = 0; // Semente do terreno atual. Veja ResetGame().

// Variável que controla o tipo de projeção utilizada: perspectiva ou ortográfica.
bool g_UsePerspectiveProjection = true;

// Variável que controla se o texto informativo será mostrado na tela.
bool g_ShowInfoText = true;

// Variáveis que definem um programa de GPU (shaders). Veja função LoadShadersFromFiles().
GLuint g_GpuProgramID = 0;
GLint g_model_uniform;
GLint g_view_uniform;
GLint g_projection_uniform;
GLint g_object_id_uniform;
GLint g_bbox_min_uniform;
GLint g_bbox_max_uniform;

// Número de texturas carregadas pela função LoadTextureImage()
GLuint g_NumLoadedTextures = 0;

int main(int argc, char* argv[])
{
    // Inicializamos a biblioteca GLFW, utilizada para criar uma janela do
    // sistema operacional, onde poderemos renderizar com OpenGL.
    int success = glfwInit();
    if (!success)
    {
        fprintf(stderr, "ERROR: glfwInit() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos o callback para impressão de erros da GLFW no terminal
    glfwSetErrorCallback(ErrorCallback);

    // Pedimos para utilizar OpenGL versão 3.3 (ou superior)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    #ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

    // Pedimos para utilizar o perfil "core", isto é, utilizaremos somente as
    // funções modernas de OpenGL.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Criamos uma janela do sistema operacional, com 800 colunas e 600 linhas
    // de pixels, e com título "INF01047 ...".
    GLFWwindow* window;
    window = glfwCreateWindow(800, 600, "INF01047 - Seu Cartao - Seu Nome", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        fprintf(stderr, "ERROR: glfwCreateWindow() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos a função de callback que será chamada sempre que o usuário
    // pressionar alguma tecla do teclado ...
    glfwSetKeyCallback(window, KeyCallback);
    // ... ou clicar os botões do mouse ...
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    // ... ou movimentar o cursor do mouse em cima da janela ...
    glfwSetCursorPosCallback(window, CursorPosCallback);
    // ... ou rolar a "rodinha" do mouse.
    glfwSetScrollCallback(window, ScrollCallback);

    // Escondemos e capturamos o cursor do mouse, já que todo movimento do
    // mouse controla a câmera ou o rumo do jogador (veja CursorPosCallback()).
    // Sem isso, o cursor pararia na borda da janela e o movimento seria
    // interrompido.
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Indicamos que as chamadas OpenGL deverão renderizar nesta janela
    glfwMakeContextCurrent(window);

    // Carregamento de todas funções definidas por OpenGL 3.3, utilizando a
    // biblioteca GLAD.
    gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);

    // Definimos a função de callback que será chamada sempre que a janela for
    // redimensionada, por consequência alterando o tamanho do "framebuffer"
    // (região de memória onde são armazenados os pixels da imagem).
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    FramebufferSizeCallback(window, 800, 600); // Forçamos a chamada do callback acima, para definir g_ScreenRatio.

    // Imprimimos no terminal informações sobre a GPU do sistema
    const GLubyte *vendor      = glGetString(GL_VENDOR);
    const GLubyte *renderer    = glGetString(GL_RENDERER);
    const GLubyte *glversion   = glGetString(GL_VERSION);
    const GLubyte *glslversion = glGetString(GL_SHADING_LANGUAGE_VERSION);

    printf("GPU: %s, %s, OpenGL %s, GLSL %s\n", vendor, renderer, glversion, glslversion);

    // Carregamos os shaders de vértices e de fragmentos que serão utilizados
    // para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
    //
    LoadShadersFromFiles();

    // Carregamos duas imagens para serem utilizadas como textura
    LoadTextureImage("../../data/red_brick_diff_1k.jpg");      // TextureImage0
    LoadTextureImage("../../data/rocky_terrain_02_diff_1k.jpg"); // TextureImage1
    LoadTextureImage("../../data/red_texture.png");            // TextureImage2

    // Construímos a representação de objetos geométricos através de malhas de triângulos
    ObjModel redmodel("../../data/red.obj");
    ComputeNormals(&redmodel);
    BuildTrianglesAndAddToVirtualScene(&redmodel);

    ObjModel bunnymodel("../../data/bunny.obj");
    ComputeNormals(&bunnymodel);
    BuildTrianglesAndAddToVirtualScene(&bunnymodel);

    ObjModel planemodel("../../data/plane.obj");
    ComputeNormals(&planemodel);
    BuildTrianglesAndAddToVirtualScene(&planemodel);

    if ( argc > 1 )
    {
        ObjModel model(argv[1]);
        BuildTrianglesAndAddToVirtualScene(&model);
    }

    // Criamos os chunks do terreno infinito. Veja "terrain.cpp".
    Terrain_Init();

    // O jogador começa apoiado sobre o terreno.
    ResetGame();

    float previous_time = (float)glfwGetTime();

    // Inicializamos o código para renderização de texto.
    TextRendering_Init();

    // Habilitamos o Z-buffer. Veja slides 104-116 do documento Aula_09_Projecoes.pdf.
    glEnable(GL_DEPTH_TEST);

    // Habilitamos o Backface Culling. Veja slides 8-13 do documento Aula_02_Fundamentos_Matematicos.pdf, slides 23-34 do documento Aula_13_Clipping_and_Culling.pdf e slides 112-123 do documento Aula_14_Laboratorio_3_Revisao.pdf.
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Ficamos em um loop infinito, renderizando, até que o usuário feche a janela
    while (!glfwWindowShouldClose(window))
    {
        // Aqui executamos as operações de renderização

        // Definimos a cor do "fundo" do framebuffer como branco.  Tal cor é
        // definida como coeficientes RGBA: Red, Green, Blue, Alpha; isto é:
        // Vermelho, Verde, Azul, Alpha (valor de transparência).
        // Conversaremos sobre sistemas de cores nas aulas de Modelos de Iluminação.
        //
        //           R     G     B     A
        glClearColor(0.9f, 0.9f, 1.0f, 1.0f);

        // "Pintamos" todos os pixels do framebuffer com a cor definida acima,
        // e também resetamos todos os pixels do Z-buffer (depth buffer).
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Pedimos para a GPU utilizar o programa de GPU criado acima (contendo
        // os shaders de vértice e fragmentos).
        glUseProgram(g_GpuProgramID);

        // Avançamos o jogador de acordo com o tempo decorrido desde o quadro
        // anterior, de forma que a velocidade não dependa da taxa de quadros.
        float current_time = (float)glfwGetTime();
        float delta_t = current_time - previous_time;
        previous_time = current_time;
        UpdatePlayer(delta_t);
        UpdatePlayerOrientation(delta_t);

        // Atualizamos os chunks do terreno ao redor da posição do jogador.
        Terrain_Update(g_PlayerX);

        // O centro do jogador, usado para desenhá-lo e para posicionar a câmera.
        glm::vec4 player_position = glm::vec4(g_PlayerX, g_PlayerY, g_PlayerZ, 1.0f);

        // Sem o botão direito pressionado, a câmera fica travada atrás do
        // jogador: o ângulo theta tende ao ângulo oposto à direção de
        // movimento. A direção de movimento d = (cos(rumo), 0, -sin(rumo))
        // corresponde a theta = rumo + pi/2 (veja abaixo como x e z são
        // computados a partir de theta), então "atrás" é theta = rumo - pi/2.
        // A aproximação é exponencial, para que a câmera não salte ao
        // pressionar o botão. A diferença de ângulos é reduzida ao intervalo
        // [-pi, pi], para que a câmera gire pelo caminho mais curto.
        if (!g_RightMouseButtonPressed)
        {
            float target_theta = g_PlayerHeading - 3.141592f/2;
            float difference   = remainderf(target_theta - g_CameraTheta, 2.0f*3.141592f);
            g_CameraTheta += difference * std::min(1.0f, CAMERA_FOLLOW_RATE * delta_t);
        }

        // Computamos a posição da câmera utilizando coordenadas esféricas.  As
        // variáveis g_CameraDistance, g_CameraPhi, e g_CameraTheta são
        // controladas pelo mouse do usuário. Veja as funções CursorPosCallback()
        // e ScrollCallback().
        float r = g_CameraDistance;
        float y = r*sin(g_CameraPhi);
        float z = r*cos(g_CameraPhi)*cos(g_CameraTheta);
        float x = r*cos(g_CameraPhi)*sin(g_CameraTheta);

        // Abaixo definimos as varáveis que efetivamente definem a câmera virtual.
        // Veja slides 195-227 e 229-234 do documento Aula_08_Sistemas_de_Coordenadas.pdf.
        // A câmera orbita ao redor do jogador, em vez de ao redor da origem.
        glm::vec4 camera_lookat_l    = player_position; // Ponto "l", para onde a câmera (look-at) estará sempre olhando
        glm::vec4 camera_position_c  = camera_lookat_l + glm::vec4(x,y,z,0.0f); // Ponto "c", centro da câmera

        // A câmera nunca fica abaixo do terreno: atrás de um morro, ela é
        // elevada até ficar acima dele.
        float camera_min_y = TerrainHeight(camera_position_c.x, camera_position_c.z) + CAMERA_MIN_CLEARANCE;
        camera_position_c.y = std::max(camera_position_c.y, camera_min_y);

        glm::vec4 camera_view_vector = camera_lookat_l - camera_position_c; // Vetor "view", sentido para onde a câmera está virada
        glm::vec4 camera_up_vector   = glm::vec4(0.0f,1.0f,0.0f,0.0f); // Vetor "up" fixado para apontar para o "céu" (eito Y global)

        // Computamos a matriz "View" utilizando os parâmetros da câmera para
        // definir o sistema de coordenadas da câmera.  Veja slides 2-14, 184-190 e 236-242 do documento Aula_08_Sistemas_de_Coordenadas.pdf.
        glm::mat4 view = Matrix_Camera_View(camera_position_c, camera_view_vector, camera_up_vector);

        // Agora computamos a matriz de Projeção.
        glm::mat4 projection;

        // Note que, no sistema de coordenadas da câmera, os planos near e far
        // estão no sentido negativo! Veja slides 176-204 do documento Aula_09_Projecoes.pdf.
        float nearplane = -0.1f;  // Posição do "near plane"
        float farplane  = -150.0f; // Posição do "far plane". Deve ficar além do alcance da neblina (veja "shader_fragment.glsl").

        if (g_UsePerspectiveProjection)
        {
            // Projeção Perspectiva.
            // Para definição do field of view (FOV), veja slides 205-215 do documento Aula_09_Projecoes.pdf.
            float field_of_view = 3.141592 / 3.0f;
            projection = Matrix_Perspective(field_of_view, g_ScreenRatio, nearplane, farplane);
        }
        else
        {
            // Projeção Ortográfica.
            // Para definição dos valores l, r, b, t ("left", "right", "bottom", "top"),
            // PARA PROJEÇÃO ORTOGRÁFICA veja slides 219-224 do documento Aula_09_Projecoes.pdf.
            // Para simular um "zoom" ortográfico, computamos o valor de "t"
            // utilizando a variável g_CameraDistance.
            float t = 1.5f*g_CameraDistance/2.5f;
            float b = -t;
            float r = t*g_ScreenRatio;
            float l = -r;
            projection = Matrix_Orthographic(l, r, b, t, nearplane, farplane);
        }

        glm::mat4 model = Matrix_Identity(); // Transformação identidade de modelagem

        // Enviamos as matrizes "view" e "projection" para a placa de vídeo
        // (GPU). Veja o arquivo "shader_vertex.glsl", onde estas são
        // efetivamente aplicadas em todos os pontos.
        glUniformMatrix4fv(g_view_uniform       , 1 , GL_FALSE , glm::value_ptr(view));
        glUniformMatrix4fv(g_projection_uniform , 1 , GL_FALSE , glm::value_ptr(projection));

        #define RED     0
        #define BUNNY   1
        #define PLANE   2
        #define TERRAIN 3

        // Desenhamos o modelo do jogador. As colunas da parte de rotação da
        // matriz são as imagens dos eixos do modelo: +x (frente do modelo)
        // vai para g_PlayerForward, +y (topo) vai para g_PlayerUp e +z
        // (direita) vai para o produto vetorial dos dois. Veja a mudança de
        // coordenadas nos slides do documento Aula_08_Sistemas_de_Coordenadas.pdf.
        // O modelo tem raio 1, como a esfera de colisão de raio PLAYER_RADIUS.
        glm::vec4 f = g_PlayerForward;
        glm::vec4 u = g_PlayerUp;
        glm::vec4 w = crossproduct(f, u);
        model = Matrix(
                    f.x , u.x , w.x , player_position.x ,
                    f.y , u.y , w.y , player_position.y ,
                    f.z , u.z , w.z , player_position.z ,
                    0.0f, 0.0f, 0.0f, 1.0f
                )
              * Matrix_Scale(PLAYER_RADIUS, PLAYER_RADIUS, PLAYER_RADIUS);
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, RED);
        DrawVirtualObject("red");

        // Desenhamos o modelo do coelho, parado sobre o terreno no início da pista
        model = Matrix_Translate(1.0f, TerrainHeight(1.0f, -3.0f) + 1.0f, -3.0f)
              * Matrix_Rotate_Y(g_AngleY + (float)glfwGetTime() * 0.1f);
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, BUNNY);
        DrawVirtualObject("the_bunny");

        // Desenhamos o terreno. Seus vértices já estão em coordenadas
        // globais, então a matriz de modelagem é a identidade.
        model = Matrix_Identity();
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, TERRAIN);
        Terrain_Draw();

        // Imprimimos na tela os ângulos de Euler que controlam a rotação do
        // terceiro cubo.
        TextRendering_ShowEulerAngles(window);

        // Imprimimos na informação sobre a matriz de projeção sendo utilizada.
        TextRendering_ShowProjection(window);

        // Imprimimos na tela a velocidade atual do jogador.
        TextRendering_ShowPlayerSpeed(window);

        // Imprimimos na tela informação sobre o número de quadros renderizados
        // por segundo (frames per second).
        TextRendering_ShowFramesPerSecond(window);

        // O framebuffer onde OpenGL executa as operações de renderização não
        // é o mesmo que está sendo mostrado para o usuário, caso contrário
        // seria possível ver artefatos conhecidos como "screen tearing". A
        // chamada abaixo faz a troca dos buffers, mostrando para o usuário
        // tudo que foi renderizado pelas funções acima.
        // Veja o link: https://en.wikipedia.org/w/index.php?title=Multiple_buffering&oldid=793452829#Double_buffering_in_computer_graphics
        glfwSwapBuffers(window);

        // Verificamos com o sistema operacional se houve alguma interação do
        // usuário (teclado, mouse, ...). Caso positivo, as funções de callback
        // definidas anteriormente usando glfwSet*Callback() serão chamadas
        // pela biblioteca GLFW.
        glfwPollEvents();
    }

    // Finalizamos o uso dos recursos do sistema operacional
    glfwTerminate();

    // Fim do programa
    return 0;
}

// Atualiza a velocidade e a posição do jogador. O jogador está sempre em um
// de dois estados: deslizando sobre o terreno ou voando. Veja
// UpdatePlayerOnGround() e UpdatePlayerInAir().
//
// O jogador se move sempre na direção do seu rumo, d = (cos(rumo), 0,
// -sin(rumo)), controlado pelo mouse (veja CursorPosCallback()). A física é
// computada no plano vertical que contém d: nesse plano, o terreno é uma
// curva, e a velocidade tem uma componente horizontal (ao longo de d) e uma
// vertical.
void UpdatePlayer(float delta_t)
{
    bool diving = g_LeftMouseButtonPressed;

    // Em alta velocidade, o jogador poderia se deslocar mais que o próprio
    // raio em um único quadro e atravessar o terreno sem que a colisão fosse
    // detectada. Por isso dividimos o quadro em passos menores, de forma que
    // cada passo desloque o jogador no máximo PLAYER_MAX_STEP.
    float speed = g_PlayerOnGround ? g_PlayerSpeed : sqrtf(g_PlayerVH*g_PlayerVH + g_PlayerVY*g_PlayerVY);
    int num_steps = std::min(20, std::max(1, (int)ceilf(speed * delta_t / PLAYER_MAX_STEP)));
    float step = delta_t / num_steps;

    for (int k = 0; k < num_steps; ++k)
    {
        if (g_PlayerOnGround)
            UpdatePlayerOnGround(step, diving);
        else
            UpdatePlayerInAir(step, diving);
    }

    // O jogador caiu da faixa: reiniciamos a simulação com um terreno novo.
    if (g_PlayerY < PLAYER_FALL_RESET_HEIGHT)
        ResetGame();
}

// Reinicia a simulação: gera um terreno novo, com a próxima semente, e
// coloca o jogador de volta no início, parado na velocidade mínima e com o
// rumo em +x. A câmera volta para trás do jogador.
void ResetGame()
{
    Terrain_Reset(++g_TerrainSeed);

    g_PlayerContactX  = 0.0f;
    g_PlayerContactZ  = 0.0f;
    g_PlayerHeading   = 0.0f;
    g_PlayerSpeed     = PLAYER_MIN_SPEED;
    g_PlayerVH        = 0.0f;
    g_PlayerVY        = 0.0f;
    g_PlayerOnGround  = true;
    PlacePlayerOnGround();
    PlayerTargetOrientation(g_PlayerForward, g_PlayerUp);

    g_CameraTheta = g_PlayerHeading - 3.141592f/2;
}

// O terreno existe apenas na faixa |z| <= TerrainHalfWidth().
bool TerrainContains(float z)
{
    return fabsf(z) <= TerrainHalfWidth();
}

// Gravidade que age sobre o jogador, a mesma no chão e no ar: com "dive" ela
// é aumentada e, sem "dive", reduzida.
float PlayerGravity(bool diving)
{
    return PLAYER_GRAVITY * (diving ? PLAYER_DIVE_GRAVITY_MULT : PLAYER_NO_DIVE_GRAVITY_MULT);
}

// Aceleração vertical para baixo que age sobre o jogador quando ele está no
// ar: a gravidade de PlayerGravity(). Com "dive", ele cai rápido. Sem
// "dive", ele plana: a gravidade é reduzida e, na descida, ainda é
// parcialmente compensada por uma
// sustentação, como a de uma asa, que cresce com o quadrado da velocidade
// horizontal. Assim, rápido o jogador plana longe, e devagar ele cai pesado.
// Na subida não há sustentação: ela amortece a queda, mas não empurra o
// jogador para cima, o que, em alta velocidade, o levaria alto demais. A
// sustentação é limitada a uma fração da gravidade, para que o jogador nunca
// deixe de cair.
float PlayerAirGravity(bool diving, float horizontal_speed, float vertical_speed)
{
    float gravity = PlayerGravity(diving);

    if (diving || vertical_speed >= 0.0f)
        return gravity;

    float lift    = PLAYER_LIFT_COEFFICIENT * horizontal_speed * horizontal_speed;
    return gravity - std::min(lift, PLAYER_LIFT_MAX_FRACTION * gravity);
}

// Inclinação do terreno no ponto (x,z), na direção do rumo do jogador: a
// derivada direcional do terreno, dh/dd = gradiente · d. Positiva em subidas.
float PlayerSlopeAlongHeading(float x, float z)
{
    float dhdx, dhdz;
    TerrainGradient(x, z, &dhdx, &dhdz);
    return dhdx * cosf(g_PlayerHeading) + dhdz * (-sinf(g_PlayerHeading));
}

// Jogador deslizando sobre o terreno. A gravidade age sempre, acelerando o
// jogador nas descidas e freando nas subidas, mas a velocidade nunca fica
// abaixo de PLAYER_MIN_SPEED. A intensidade da gravidade depende do "dive"
// (botão esquerdo do mouse pressionado), como no ar: veja PlayerGravity().
void UpdatePlayerOnGround(float delta_t, bool diving)
{
    float dir_x =  cosf(g_PlayerHeading);
    float dir_z = -sinf(g_PlayerHeading);

    // Tangente ao terreno na direção de movimento: t = (d.x, slope, d.z)/len,
    // onde slope é a inclinação na direção do rumo.
    float slope = PlayerSlopeAlongHeading(g_PlayerContactX, g_PlayerContactZ);
    float len   = sqrtf(slope*slope + 1.0f);

    // A gravidade g = (0,-G,0) tem uma componente na direção de movimento,
    // g·t = -G*slope/len, que acelera o jogador. O restante é anulado pelo
    // chão (ou, na direção lateral, pelo atrito que mantém o jogador no seu
    // rumo). Ou seja: quanto mais íngreme a descida à frente, maior a
    // aceleração; numa subida, o jogador desacelera.
    float gravity = PlayerGravity(diving);
    float gravity_acceleration = -gravity * slope / len;

    g_PlayerSpeed += gravity_acceleration * delta_t;

    // Nas subidas o jogador desacelera, mas nunca abaixo do limite inferior.
    g_PlayerSpeed = std::max(g_PlayerSpeed, PLAYER_MIN_SPEED);

    // No chão, a velocidade é tangente ao terreno: v = speed * t. Suas
    // componentes horizontal (ao longo de d) e vertical são:
    float vh = g_PlayerSpeed / len;
    float vy = g_PlayerSpeed * slope / len;

    // Decolagem: verificamos onde o centro do jogador estaria no próximo
    // instante se estivesse livre, sujeito apenas à gravidade (trajetória
    // balística). Se nessa posição a esfera não tocar mais o terreno, é porque
    // o terreno se curva para baixo mais rápido do que o jogador cai (topo de
    // um morro em alta velocidade), e ele decola. Equivalentemente: a
    // aceleração centrípeta necessária para acompanhar a curva,
    // speed²*curvatura, supera a gravidade. O teste usa a mesma função de
    // distância que o pouso em UpdatePlayerInAir(), para que os dois sejam
    // consistentes.
    //
    // Além disso, só é possível decolar com embalo: na velocidade mínima o
    // jogador nunca sai do chão. Exigimos uma folga acima do limite inferior,
    // e não apenas velocidade maior que ele, para que uma pequena sobra de
    // velocidade (por exemplo, ao fim de uma subida que quase levou o jogador
    // ao limite) não baste para decolar.
    bool has_momentum = g_PlayerSpeed >= PLAYER_MIN_SPEED + PLAYER_TAKEOFF_MIN_EXCESS;

    float next_x = g_PlayerX + vh*dir_x*delta_t;
    float next_y = g_PlayerY + vy*delta_t - 0.5f*PlayerAirGravity(diving, vh, vy)*delta_t*delta_t;
    float next_z = g_PlayerZ + vh*dir_z*delta_t;
    float unused_contact_x, unused_contact_z;

    if (has_momentum && PlayerDistanceToTerrain(next_x, next_y, next_z, &unused_contact_x, &unused_contact_z) > PLAYER_RADIUS)
    {
        g_PlayerOnGround = false;
        g_PlayerVH = vh;
        g_PlayerVY = vy;
        return;
    }

    // Ainda no chão: o ponto de contato avança pela projeção horizontal da
    // velocidade, e o centro da esfera é reposicionado sobre ele.
    float next_contact_z = g_PlayerContactZ + vh * dir_z * delta_t;

    // Se o ponto de contato sair da faixa, não há mais chão sob o jogador:
    // ele cai pela borda, com a velocidade que tinha.
    if (!TerrainContains(next_contact_z))
    {
        g_PlayerOnGround = false;
        g_PlayerVH = vh;
        g_PlayerVY = vy;
        return;
    }

    g_PlayerContactX += vh * dir_x * delta_t;
    g_PlayerContactZ  = next_contact_z;
    PlacePlayerOnGround();
}

// Computa a orientação desejada para o modelo do jogador, como dois vetores
// unitários e ortogonais entre si: para onde sua frente e seu topo devem
// apontar.
void PlayerTargetOrientation(glm::vec4& forward, glm::vec4& up)
{
    float dir_x =  cosf(g_PlayerHeading);
    float dir_z = -sinf(g_PlayerHeading);

    if (g_PlayerOnGround)
    {
        // No chão, o modelo fica alinhado ao terreno: a frente é a tangente
        // na direção do rumo, t = (d.x, slope, d.z)/len, e o topo é a normal
        // n = (-dh/dx, 1, -dh/dz)/len_n. Os dois são ortogonais, pois
        // slope = dh/dx*d.x + dh/dz*d.z.
        float dhdx, dhdz;
        TerrainGradient(g_PlayerContactX, g_PlayerContactZ, &dhdx, &dhdz);
        float slope = dhdx*dir_x + dhdz*dir_z;

        forward = glm::vec4(dir_x, slope, dir_z, 0.0f);
        up      = glm::vec4(-dhdx, 1.0f, -dhdz, 0.0f);
        forward = forward / norm(forward);
        up      = up / norm(up);
    }
    else
    {
        // No ar, a frente acompanha a direção do voo, e o topo é o vetor
        // ortogonal a ela mais próximo do eixo y global. A direção do voo
        // nunca é vertical, pois a velocidade horizontal nunca fica abaixo do
        // limite inferior.
        forward = glm::vec4(g_PlayerVH*dir_x, g_PlayerVY, g_PlayerVH*dir_z, 0.0f);
        forward = forward / norm(forward);

        glm::vec4 right = crossproduct(forward, glm::vec4(0.0f,1.0f,0.0f,0.0f));
        up = crossproduct(right / norm(right), forward);
    }
}

// Gira o modelo do jogador em direção à orientação desejada. A aproximação é
// exponencial, para que o modelo não salte ao decolar, ao pousar e ao mudar de
// rumo, quando a orientação desejada muda bruscamente. Após a interpolação os
// vetores não são mais unitários nem ortogonais, então são corrigidos
// (ortonormalização de Gram-Schmidt).
void UpdatePlayerOrientation(float delta_t)
{
    glm::vec4 target_forward, target_up;
    PlayerTargetOrientation(target_forward, target_up);

    float amount = std::min(1.0f, PLAYER_ORIENTATION_RATE * delta_t);
    glm::vec4 forward = g_PlayerForward + (target_forward - g_PlayerForward) * amount;
    glm::vec4 up      = g_PlayerUp      + (target_up      - g_PlayerUp)      * amount;

    forward = forward / norm(forward);
    up      = up - forward * dotproduct(up, forward);

    g_PlayerForward = forward;
    g_PlayerUp      = up / norm(up);
}

// Posiciona o centro da esfera do jogador sobre o ponto de contato
// (g_PlayerContactX, g_PlayerContactZ). O centro fica a uma distância igual
// ao raio ao longo da normal do terreno, e não simplesmente acima do ponto de
// contato: nas rampas, deslocar o centro apenas em y faria a esfera
// atravessar o terreno.
void PlacePlayerOnGround()
{
    // A normal de uma superfície y = h(x,z) é (-dh/dx, 1, -dh/dz), normalizada.
    float dhdx, dhdz;
    TerrainGradient(g_PlayerContactX, g_PlayerContactZ, &dhdx, &dhdz);
    float len = sqrtf(dhdx*dhdx + 1.0f + dhdz*dhdz);

    g_PlayerX = g_PlayerContactX + PLAYER_RADIUS * (-dhdx/len);
    g_PlayerY = TerrainHeight(g_PlayerContactX, g_PlayerContactZ) + PLAYER_RADIUS * (1.0f/len);
    g_PlayerZ = g_PlayerContactZ + PLAYER_RADIUS * (-dhdz/len);
}

// Distância do ponto c = (cx,cy,cz) até a superfície do terreno, y = h(x,z).
// Também retorna, em (contact_x, contact_z), a posição do ponto p do terreno
// mais próximo. Quando a distância é menor ou igual ao raio, a esfera
// centrada em c toca o terreno nesse ponto.
float PlayerDistanceToTerrain(float cx, float cy, float cz, float* contact_x, float* contact_z)
{
    // Longe do terreno, a distância vertical já basta: como a inclinação do
    // terreno é limitada (menor que ~1.7), a distância real é maior que
    // ~0.5 vez a vertical, e portanto também é maior que o raio.
    float vertical = cy - TerrainHeight(cx, cz);
    if (vertical > 4.0f * PLAYER_RADIUS)
    {
        *contact_x = cx;
        *contact_z = cz;
        return vertical;
    }

    // No ponto mais próximo p, o vetor c - S(p) é paralelo à normal n(p) da
    // superfície S(p) = (p.x, h(p), p.z). Isto é, c = S(p) + t*n(p), onde t
    // é a distância. Encontramos p por iteração de ponto fixo: dado p,
    // estimamos t = (c - S(p))·n(p), e então p = (c - t*n(p)) projetado em
    // XZ. A iteração converge rapidamente porque o raio de curvatura do
    // terreno (~2.5) é bem maior que as distâncias em questão (~raio da
    // esfera): o erro cai a cerca de 1/5 a cada iteração.
    float px = cx, pz = cz;
    for (int i = 0; i < 30; ++i)
    {
        float dhdx, dhdz;
        TerrainGradient(px, pz, &dhdx, &dhdz);
        float h   = TerrainHeight(px, pz);
        float len = sqrtf(dhdx*dhdx + 1.0f + dhdz*dhdz);
        float nx = -dhdx/len, ny = 1.0f/len, nz = -dhdz/len;

        float t = (cx - px)*nx + (cy - h)*ny + (cz - pz)*nz;

        float new_px = cx - t*nx;
        float new_pz = cz - t*nz;
        bool converged = fabsf(new_px - px) < 1e-6f && fabsf(new_pz - pz) < 1e-6f;
        px = new_px;
        pz = new_pz;
        if (converged)
            break;
    }

    *contact_x = px;
    *contact_z = pz;

    float dx = cx - px;
    float dy = cy - TerrainHeight(px, pz);
    float dz = cz - pz;
    return sqrtf(dx*dx + dy*dy + dz*dz);
}

// Jogador voando. Ele segue uma trajetória balística, com a gravidade
// controlada pelo "dive", até tocar o terreno novamente. Como um pássaro, ele
// pode mudar de rumo também no ar: a componente horizontal da velocidade
// sempre aponta na direção do rumo.
void UpdatePlayerInAir(float delta_t, bool diving)
{
    float dir_x =  cosf(g_PlayerHeading);
    float dir_z = -sinf(g_PlayerHeading);

    // Também no ar o jogador nunca para nem anda para trás.
    g_PlayerVH = std::max(g_PlayerVH, PLAYER_MIN_SPEED);

    // Movimento com aceleração constante: y += vy*dt - g*dt²/2. Usamos a
    // fórmula exata (e não y += vy*dt após atualizar vy) para que a
    // trajetória seja a mesma prevista pelo teste de decolagem em
    // UpdatePlayerOnGround(). Caso contrário, nos topos dos morros o jogador
    // decolaria e pousaria em quadros alternados.
    float g = PlayerAirGravity(diving, g_PlayerVH, g_PlayerVY);
    g_PlayerX += g_PlayerVH * dir_x * delta_t;
    g_PlayerZ += g_PlayerVH * dir_z * delta_t;
    g_PlayerY += g_PlayerVY * delta_t - 0.5f * g * delta_t * delta_t;
    g_PlayerVY -= g * delta_t;

    // Velocidade mostrada na tela
    g_PlayerSpeed = sqrtf(g_PlayerVH*g_PlayerVH + g_PlayerVY*g_PlayerVY);

    // O centro da esfera está abaixo da superfície do terreno?
    bool below_surface = g_PlayerY < TerrainHeight(g_PlayerX, g_PlayerZ);

    // Fora da faixa não existe terreno: o jogador que caiu pela borda
    // continua caindo, mesmo que já esteja abaixo do nível do terreno ao
    // lado (e, portanto, perto dele).
    if (below_surface && fabsf(g_PlayerZ) > TerrainHalfWidth() - PLAYER_RADIUS)
        return;

    float contact_x, contact_z;
    if (below_surface)
    {
        // Dentro da faixa, o centro abaixo da superfície indica que o
        // jogador atravessou o terreno: ele pousa imediatamente, no ponto
        // logo acima.
        contact_x = g_PlayerX;
        contact_z = g_PlayerZ;
    }
    else
    {
        // A esfera ainda não toca o terreno?
        if (PlayerDistanceToTerrain(g_PlayerX, g_PlayerY, g_PlayerZ, &contact_x, &contact_z) > PLAYER_RADIUS
            || !TerrainContains(contact_z))
            return;

        // Só há pouso se o jogador estiver se aproximando do terreno, isto
        // é, se a velocidade tiver componente contra a normal (v·n < 0).
        // Logo após decolar, a esfera ainda está praticamente encostada no
        // terreno, mas se afasta dele.
        float dhdx, dhdz;
        TerrainGradient(contact_x, contact_z, &dhdx, &dhdz);
        float v_dot_n = -g_PlayerVH*dir_x*dhdx + g_PlayerVY - g_PlayerVH*dir_z*dhdz; // v·(-dh/dx, 1, -dh/dz), sem normalizar
        if (v_dot_n >= 0.0f)
            return;
    }

    // Pouso: a velocidade se decompõe em uma componente tangente ao terreno
    // (na direção do rumo), que é mantida, e uma componente na direção da
    // normal, que é absorvida pelo chão. Assim, pousar alinhado com uma
    // descida mantém quase toda a velocidade, enquanto pousar de frente para
    // uma subida a perde.
    float slope = PlayerSlopeAlongHeading(contact_x, contact_z);
    float len   = sqrtf(slope*slope + 1.0f);
    float v_along = (g_PlayerVH + g_PlayerVY*slope) / len; // v·t, com t = (d.x, slope, d.z)/len

    g_PlayerSpeed    = std::max(v_along, PLAYER_MIN_SPEED);
    g_PlayerContactX = contact_x;
    g_PlayerContactZ = contact_z;
    g_PlayerOnGround = true;
    PlacePlayerOnGround();
}

// Função que carrega uma imagem para ser utilizada como textura
void LoadTextureImage(const char* filename)
{
    printf("Carregando imagem \"%s\"... ", filename);

    // Primeiro fazemos a leitura da imagem do disco
    stbi_set_flip_vertically_on_load(true);
    int width;
    int height;
    int channels;
    unsigned char *data = stbi_load(filename, &width, &height, &channels, 3);

    if ( data == NULL )
    {
        fprintf(stderr, "ERROR: Cannot open image file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }

    printf("OK (%dx%d).\n", width, height);

    // Agora criamos objetos na GPU com OpenGL para armazenar a textura
    GLuint texture_id;
    GLuint sampler_id;
    glGenTextures(1, &texture_id);
    glGenSamplers(1, &sampler_id);

    // Veja slides 95-96 do documento Aula_20_Mapeamento_de_Texturas.pdf
    // GL_REPEAT: coordenadas de textura fora de [0,1] repetem a imagem. Isso é
    // necessário para o terreno, cujas coordenadas de textura crescem
    // indefinidamente com a posição no mundo (veja "terrain.cpp").
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glSamplerParameteri(sampler_id, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Parâmetros de amostragem da textura.
    glSamplerParameteri(sampler_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(sampler_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Agora enviamos a imagem lida do disco para a GPU
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);

    GLuint textureunit = g_NumLoadedTextures;
    glActiveTexture(GL_TEXTURE0 + textureunit);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindSampler(textureunit, sampler_id);

    stbi_image_free(data);

    g_NumLoadedTextures += 1;
}

// Função que desenha um objeto armazenado em g_VirtualScene. Veja definição
// dos objetos na função BuildTrianglesAndAddToVirtualScene().
void DrawVirtualObject(const char* object_name)
{
    // "Ligamos" o VAO. Informamos que queremos utilizar os atributos de
    // vértices apontados pelo VAO criado pela função BuildTrianglesAndAddToVirtualScene(). Veja
    // comentários detalhados dentro da definição de BuildTrianglesAndAddToVirtualScene().
    glBindVertexArray(g_VirtualScene[object_name].vertex_array_object_id);

    // Setamos as variáveis "bbox_min" e "bbox_max" do fragment shader
    // com os parâmetros da axis-aligned bounding box (AABB) do modelo.
    glm::vec3 bbox_min = g_VirtualScene[object_name].bbox_min;
    glm::vec3 bbox_max = g_VirtualScene[object_name].bbox_max;
    glUniform4f(g_bbox_min_uniform, bbox_min.x, bbox_min.y, bbox_min.z, 1.0f);
    glUniform4f(g_bbox_max_uniform, bbox_max.x, bbox_max.y, bbox_max.z, 1.0f);

    // Pedimos para a GPU rasterizar os vértices dos eixos XYZ
    // apontados pelo VAO como linhas. Veja a definição de
    // g_VirtualScene[""] dentro da função BuildTrianglesAndAddToVirtualScene(), e veja
    // a documentação da função glDrawElements() em
    // http://docs.gl/gl3/glDrawElements.
    glDrawElements(
        g_VirtualScene[object_name].rendering_mode,
        g_VirtualScene[object_name].num_indices,
        GL_UNSIGNED_INT,
        (void*)(g_VirtualScene[object_name].first_index * sizeof(GLuint))
    );

    // "Desligamos" o VAO, evitando assim que operações posteriores venham a
    // alterar o mesmo. Isso evita bugs.
    glBindVertexArray(0);
}

// Função que carrega os shaders de vértices e de fragmentos que serão
// utilizados para renderização. Veja slides 180-200 do documento Aula_03_Rendering_Pipeline_Grafico.pdf.
//
void LoadShadersFromFiles()
{
    // Note que o caminho para os arquivos "shader_vertex.glsl" e
    // "shader_fragment.glsl" estão fixados, sendo que assumimos a existência
    // da seguinte estrutura no sistema de arquivos:
    //
    //    + FCG_Lab_01/
    //    |
    //    +--+ bin/
    //    |  |
    //    |  +--+ Release/  (ou Debug/ ou Linux/)
    //    |     |
    //    |     o-- main.exe
    //    |
    //    +--+ src/
    //       |
    //       o-- shader_vertex.glsl
    //       |
    //       o-- shader_fragment.glsl
    //
    GLuint vertex_shader_id = LoadShader_Vertex("../../src/shader_vertex.glsl");
    GLuint fragment_shader_id = LoadShader_Fragment("../../src/shader_fragment.glsl");

    // Deletamos o programa de GPU anterior, caso ele exista.
    if ( g_GpuProgramID != 0 )
        glDeleteProgram(g_GpuProgramID);

    // Criamos um programa de GPU utilizando os shaders carregados acima.
    g_GpuProgramID = CreateGpuProgram(vertex_shader_id, fragment_shader_id);

    // Buscamos o endereço das variáveis definidas dentro do Vertex Shader.
    // Utilizaremos estas variáveis para enviar dados para a placa de vídeo
    // (GPU)! Veja arquivo "shader_vertex.glsl" e "shader_fragment.glsl".
    g_model_uniform      = glGetUniformLocation(g_GpuProgramID, "model"); // Variável da matriz "model"
    g_view_uniform       = glGetUniformLocation(g_GpuProgramID, "view"); // Variável da matriz "view" em shader_vertex.glsl
    g_projection_uniform = glGetUniformLocation(g_GpuProgramID, "projection"); // Variável da matriz "projection" em shader_vertex.glsl
    g_object_id_uniform  = glGetUniformLocation(g_GpuProgramID, "object_id"); // Variável "object_id" em shader_fragment.glsl
    g_bbox_min_uniform   = glGetUniformLocation(g_GpuProgramID, "bbox_min");
    g_bbox_max_uniform   = glGetUniformLocation(g_GpuProgramID, "bbox_max");

    // Variáveis em "shader_fragment.glsl" para acesso das imagens de textura
    glUseProgram(g_GpuProgramID);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage0"), 0);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage1"), 1);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage2"), 2);
    glUseProgram(0);
}

// Função que pega a matriz M e guarda a mesma no topo da pilha
void PushMatrix(glm::mat4 M)
{
    g_MatrixStack.push(M);
}

// Função que remove a matriz atualmente no topo da pilha e armazena a mesma na variável M
void PopMatrix(glm::mat4& M)
{
    if ( g_MatrixStack.empty() )
    {
        M = Matrix_Identity();
    }
    else
    {
        M = g_MatrixStack.top();
        g_MatrixStack.pop();
    }
}

// Função que computa as normais de um ObjModel, caso elas não tenham sido
// especificadas dentro do arquivo ".obj"
void ComputeNormals(ObjModel* model)
{
    if ( !model->attrib.normals.empty() )
        return;

    // Primeiro computamos as normais para todos os TRIÂNGULOS.
    // Segundo, computamos as normais dos VÉRTICES através do método proposto
    // por Gouraud, onde a normal de cada vértice vai ser a média das normais de
    // todas as faces que compartilham este vértice e que pertencem ao mesmo "smoothing group".

    // Obtemos a lista dos smoothing groups que existem no objeto
    std::set<unsigned int> sgroup_ids;
    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        assert(model->shapes[shape].mesh.smoothing_group_ids.size() == num_triangles);

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);
            unsigned int sgroup = model->shapes[shape].mesh.smoothing_group_ids[triangle];
            assert(sgroup >= 0);
            sgroup_ids.insert(sgroup);
        }
    }

    size_t num_vertices = model->attrib.vertices.size() / 3;
    model->attrib.normals.reserve( 3*num_vertices );

    // Processamos um smoothing group por vez
    for (const unsigned int & sgroup : sgroup_ids)
    {
        std::vector<int> num_triangles_per_vertex(num_vertices, 0);
        std::vector<glm::vec4> vertex_normals(num_vertices, glm::vec4(0.0f,0.0f,0.0f,0.0f));

        // Acumulamos as normais dos vértices de todos triângulos deste smoothing group
        for (size_t shape = 0; shape < model->shapes.size(); ++shape)
        {
            size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

            for (size_t triangle = 0; triangle < num_triangles; ++triangle)
            {
                unsigned int sgroup_tri = model->shapes[shape].mesh.smoothing_group_ids[triangle];

                if (sgroup_tri != sgroup)
                    continue;

                glm::vec4  vertices[3];
                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                    const float vx = model->attrib.vertices[3*idx.vertex_index + 0];
                    const float vy = model->attrib.vertices[3*idx.vertex_index + 1];
                    const float vz = model->attrib.vertices[3*idx.vertex_index + 2];
                    vertices[vertex] = glm::vec4(vx,vy,vz,1.0);
                }

                const glm::vec4  a = vertices[0];
                const glm::vec4  b = vertices[1];
                const glm::vec4  c = vertices[2];

                const glm::vec4  n = crossproduct(b-a,c-a);

                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                    num_triangles_per_vertex[idx.vertex_index] += 1;
                    vertex_normals[idx.vertex_index] += n;
                }
            }
        }

        // Computamos a média das normais acumuladas
        std::vector<size_t> normal_indices(num_vertices, 0);

        for (size_t vertex_index = 0; vertex_index < vertex_normals.size(); ++vertex_index)
        {
            if (num_triangles_per_vertex[vertex_index] == 0)
                continue;

            glm::vec4 n = vertex_normals[vertex_index] / (float)num_triangles_per_vertex[vertex_index];
            n /= norm(n);

            model->attrib.normals.push_back( n.x );
            model->attrib.normals.push_back( n.y );
            model->attrib.normals.push_back( n.z );

            size_t normal_index = (model->attrib.normals.size() / 3) - 1;
            normal_indices[vertex_index] = normal_index;
        }

        // Escrevemos os índices das normais para os vértices dos triângulos deste smoothing group
        for (size_t shape = 0; shape < model->shapes.size(); ++shape)
        {
            size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

            for (size_t triangle = 0; triangle < num_triangles; ++triangle)
            {
                unsigned int sgroup_tri = model->shapes[shape].mesh.smoothing_group_ids[triangle];

                if (sgroup_tri != sgroup)
                    continue;

                for (size_t vertex = 0; vertex < 3; ++vertex)
                {
                    tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];
                    model->shapes[shape].mesh.indices[3*triangle + vertex].normal_index =
                        normal_indices[ idx.vertex_index ];
                }
            }
        }

    }
}

// Constrói triângulos para futura renderização a partir de um ObjModel.
void BuildTrianglesAndAddToVirtualScene(ObjModel* model)
{
    GLuint vertex_array_object_id;
    glGenVertexArrays(1, &vertex_array_object_id);
    glBindVertexArray(vertex_array_object_id);

    std::vector<GLuint> indices;
    std::vector<float>  model_coefficients;
    std::vector<float>  normal_coefficients;
    std::vector<float>  texture_coefficients;

    for (size_t shape = 0; shape < model->shapes.size(); ++shape)
    {
        size_t first_index = indices.size();
        size_t num_triangles = model->shapes[shape].mesh.num_face_vertices.size();

        // Em 2026-05-18, corrigido bug encontrado pelo aluno Arthur Prediger:
        // std::numeric_limits<float>::min() retorna o menor valor positivo
        // normalizado representável, não o menor valor possível (negativo). Para
        // inicializar o limite máximo da bounding box com um valor "muito
        // pequeno", deve ser usado std::numeric_limits<float>::lowest()
        const float minval = std::numeric_limits<float>::lowest();
        const float maxval = std::numeric_limits<float>::max();

        glm::vec3 bbox_min = glm::vec3(maxval,maxval,maxval);
        glm::vec3 bbox_max = glm::vec3(minval,minval,minval);

        for (size_t triangle = 0; triangle < num_triangles; ++triangle)
        {
            assert(model->shapes[shape].mesh.num_face_vertices[triangle] == 3);

            for (size_t vertex = 0; vertex < 3; ++vertex)
            {
                tinyobj::index_t idx = model->shapes[shape].mesh.indices[3*triangle + vertex];

                indices.push_back(first_index + 3*triangle + vertex);

                const float vx = model->attrib.vertices[3*idx.vertex_index + 0];
                const float vy = model->attrib.vertices[3*idx.vertex_index + 1];
                const float vz = model->attrib.vertices[3*idx.vertex_index + 2];
                //printf("tri %d vert %d = (%.2f, %.2f, %.2f)\n", (int)triangle, (int)vertex, vx, vy, vz);
                model_coefficients.push_back( vx ); // X
                model_coefficients.push_back( vy ); // Y
                model_coefficients.push_back( vz ); // Z
                model_coefficients.push_back( 1.0f ); // W

                bbox_min.x = std::min(bbox_min.x, vx);
                bbox_min.y = std::min(bbox_min.y, vy);
                bbox_min.z = std::min(bbox_min.z, vz);
                bbox_max.x = std::max(bbox_max.x, vx);
                bbox_max.y = std::max(bbox_max.y, vy);
                bbox_max.z = std::max(bbox_max.z, vz);

                // Inspecionando o código da tinyobjloader, o aluno Bernardo
                // Sulzbach (2017/1) apontou que a maneira correta de testar se
                // existem normais e coordenadas de textura no ObjModel é
                // comparando se o índice retornado é -1. Fazemos isso abaixo.

                if ( idx.normal_index != -1 )
                {
                    const float nx = model->attrib.normals[3*idx.normal_index + 0];
                    const float ny = model->attrib.normals[3*idx.normal_index + 1];
                    const float nz = model->attrib.normals[3*idx.normal_index + 2];
                    normal_coefficients.push_back( nx ); // X
                    normal_coefficients.push_back( ny ); // Y
                    normal_coefficients.push_back( nz ); // Z
                    normal_coefficients.push_back( 0.0f ); // W
                }

                if ( idx.texcoord_index != -1 )
                {
                    const float u = model->attrib.texcoords[2*idx.texcoord_index + 0];
                    const float v = model->attrib.texcoords[2*idx.texcoord_index + 1];
                    texture_coefficients.push_back( u );
                    texture_coefficients.push_back( v );
                }
            }
        }

        size_t last_index = indices.size() - 1;

        SceneObject theobject;
        theobject.name           = model->shapes[shape].name;
        theobject.first_index    = first_index; // Primeiro índice
        theobject.num_indices    = last_index - first_index + 1; // Número de indices
        theobject.rendering_mode = GL_TRIANGLES;       // Índices correspondem ao tipo de rasterização GL_TRIANGLES.
        theobject.vertex_array_object_id = vertex_array_object_id;

        theobject.bbox_min = bbox_min;
        theobject.bbox_max = bbox_max;

        g_VirtualScene[model->shapes[shape].name] = theobject;
    }

    GLuint VBO_model_coefficients_id;
    glGenBuffers(1, &VBO_model_coefficients_id);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_model_coefficients_id);
    glBufferData(GL_ARRAY_BUFFER, model_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, model_coefficients.size() * sizeof(float), model_coefficients.data());
    GLuint location = 0; // "(location = 0)" em "shader_vertex.glsl"
    GLint  number_of_dimensions = 4; // vec4 em "shader_vertex.glsl"
    glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(location);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if ( !normal_coefficients.empty() )
    {
        GLuint VBO_normal_coefficients_id;
        glGenBuffers(1, &VBO_normal_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_normal_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, normal_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, normal_coefficients.size() * sizeof(float), normal_coefficients.data());
        location = 1; // "(location = 1)" em "shader_vertex.glsl"
        number_of_dimensions = 4; // vec4 em "shader_vertex.glsl"
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    if ( !texture_coefficients.empty() )
    {
        GLuint VBO_texture_coefficients_id;
        glGenBuffers(1, &VBO_texture_coefficients_id);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_texture_coefficients_id);
        glBufferData(GL_ARRAY_BUFFER, texture_coefficients.size() * sizeof(float), NULL, GL_STATIC_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, texture_coefficients.size() * sizeof(float), texture_coefficients.data());
        location = 2; // "(location = 1)" em "shader_vertex.glsl"
        number_of_dimensions = 2; // vec2 em "shader_vertex.glsl"
        glVertexAttribPointer(location, number_of_dimensions, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(location);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    GLuint indices_id;
    glGenBuffers(1, &indices_id);

    // "Ligamos" o buffer. Note que o tipo agora é GL_ELEMENT_ARRAY_BUFFER.
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indices.size() * sizeof(GLuint), indices.data());
    // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); // XXX Errado!
    //

    // "Desligamos" o VAO, evitando assim que operações posteriores venham a
    // alterar o mesmo. Isso evita bugs.
    glBindVertexArray(0);
}

// Carrega um Vertex Shader de um arquivo GLSL. Veja definição de LoadShader() abaixo.
GLuint LoadShader_Vertex(const char* filename)
{
    // Criamos um identificador (ID) para este shader, informando que o mesmo
    // será aplicado nos vértices.
    GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);

    // Carregamos e compilamos o shader
    LoadShader(filename, vertex_shader_id);

    // Retorna o ID gerado acima
    return vertex_shader_id;
}

// Carrega um Fragment Shader de um arquivo GLSL . Veja definição de LoadShader() abaixo.
GLuint LoadShader_Fragment(const char* filename)
{
    // Criamos um identificador (ID) para este shader, informando que o mesmo
    // será aplicado nos fragmentos.
    GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);

    // Carregamos e compilamos o shader
    LoadShader(filename, fragment_shader_id);

    // Retorna o ID gerado acima
    return fragment_shader_id;
}

// Função auxilar, utilizada pelas duas funções acima. Carrega código de GPU de
// um arquivo GLSL e faz sua compilação.
void LoadShader(const char* filename, GLuint shader_id)
{
    // Lemos o arquivo de texto indicado pela variável "filename"
    // e colocamos seu conteúdo em memória, apontado pela variável
    // "shader_string".
    std::ifstream file;
    try {
        file.exceptions(std::ifstream::failbit);
        file.open(filename);
    } catch ( std::exception& e ) {
        fprintf(stderr, "ERROR: Cannot open file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }
    std::stringstream shader;
    shader << file.rdbuf();
    std::string str = shader.str();
    const GLchar* shader_string = str.c_str();
    const GLint   shader_string_length = static_cast<GLint>( str.length() );

    // Define o código do shader GLSL, contido na string "shader_string"
    glShaderSource(shader_id, 1, &shader_string, &shader_string_length);

    // Compila o código do shader GLSL (em tempo de execução)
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
            output += "ERROR: OpenGL compilation of \"";
            output += filename;
            output += "\" failed.\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }
        else
        {
            output += "WARNING: OpenGL compilation of \"";
            output += filename;
            output += "\".\n";
            output += "== Start of compilation log\n";
            output += log;
            output += "== End of compilation log\n";
        }

        fprintf(stderr, "%s", output.c_str());
    }

    // A chamada "delete" em C++ é equivalente ao "free()" do C
    delete [] log;
}

// Esta função cria um programa de GPU, o qual contém obrigatoriamente um
// Vertex Shader e um Fragment Shader.
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id)
{
    // Criamos um identificador (ID) para este programa de GPU
    GLuint program_id = glCreateProgram();

    // Definição dos dois shaders GLSL que devem ser executados pelo programa
    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);

    // Linkagem dos shaders acima ao programa
    glLinkProgram(program_id);

    // Verificamos se ocorreu algum erro durante a linkagem
    GLint linked_ok = GL_FALSE;
    glGetProgramiv(program_id, GL_LINK_STATUS, &linked_ok);

    // Imprime no terminal qualquer erro de linkagem
    if ( linked_ok == GL_FALSE )
    {
        GLint log_length = 0;
        glGetProgramiv(program_id, GL_INFO_LOG_LENGTH, &log_length);

        // Alocamos memória para guardar o log de compilação.
        // A chamada "new" em C++ é equivalente ao "malloc()" do C.
        GLchar* log = new GLchar[log_length];

        glGetProgramInfoLog(program_id, log_length, &log_length, log);

        std::string output;

        output += "ERROR: OpenGL linking of program failed.\n";
        output += "== Start of link log\n";
        output += log;
        output += "\n== End of link log\n";

        // A chamada "delete" em C++ é equivalente ao "free()" do C
        delete [] log;

        fprintf(stderr, "%s", output.c_str());
    }

    // Os "Shader Objects" podem ser marcados para deleção após serem linkados 
    glDeleteShader(vertex_shader_id);
    glDeleteShader(fragment_shader_id);

    // Retornamos o ID gerado acima
    return program_id;
}

// Definição da função que será chamada sempre que a janela do sistema
// operacional for redimensionada, por consequência alterando o tamanho do
// "framebuffer" (região de memória onde são armazenados os pixels da imagem).
void FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    // Indicamos que queremos renderizar em toda região do framebuffer. A
    // função "glViewport" define o mapeamento das "normalized device
    // coordinates" (NDC) para "pixel coordinates".  Essa é a operação de
    // "Screen Mapping" ou "Viewport Mapping" vista em aula ({+ViewportMapping2+}).
    glViewport(0, 0, width, height);

    // Atualizamos também a razão que define a proporção da janela (largura /
    // altura), a qual será utilizada na definição das matrizes de projeção,
    // tal que não ocorra distorções durante o processo de "Screen Mapping"
    // acima, quando NDC é mapeado para coordenadas de pixels. Veja slides 205-215 do documento Aula_09_Projecoes.pdf.
    //
    // O cast para float é necessário pois números inteiros são arredondados ao
    // serem divididos!
    g_ScreenRatio = (float)width / height;
}

// Variáveis globais que armazenam a última posição do cursor do mouse, para
// que possamos calcular quanto que o mouse se movimentou entre dois instantes
// de tempo. Utilizadas no callback CursorPosCallback() abaixo.
double g_LastCursorPosX, g_LastCursorPosY;

// Função callback chamada sempre que o usuário aperta algum dos botões do mouse
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        // Se o usuário pressionou o botão esquerdo do mouse, guardamos a
        // posição atual do cursor nas variáveis g_LastCursorPosX e
        // g_LastCursorPosY.  Também, setamos a variável
        // g_LeftMouseButtonPressed como true, para saber que o usuário está
        // com o botão esquerdo pressionado.
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_LeftMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        // Quando o usuário soltar o botão esquerdo do mouse, atualizamos a
        // variável abaixo para false.
        g_LeftMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        // Se o usuário pressionou o botão esquerdo do mouse, guardamos a
        // posição atual do cursor nas variáveis g_LastCursorPosX e
        // g_LastCursorPosY.  Também, setamos a variável
        // g_RightMouseButtonPressed como true, para saber que o usuário está
        // com o botão esquerdo pressionado.
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_RightMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE)
    {
        // Quando o usuário soltar o botão esquerdo do mouse, atualizamos a
        // variável abaixo para false.
        g_RightMouseButtonPressed = false;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_PRESS)
    {
        // Se o usuário pressionou o botão esquerdo do mouse, guardamos a
        // posição atual do cursor nas variáveis g_LastCursorPosX e
        // g_LastCursorPosY.  Também, setamos a variável
        // g_MiddleMouseButtonPressed como true, para saber que o usuário está
        // com o botão esquerdo pressionado.
        glfwGetCursorPos(window, &g_LastCursorPosX, &g_LastCursorPosY);
        g_MiddleMouseButtonPressed = true;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE && action == GLFW_RELEASE)
    {
        // Quando o usuário soltar o botão esquerdo do mouse, atualizamos a
        // variável abaixo para false.
        g_MiddleMouseButtonPressed = false;
    }
}

// Função callback chamada sempre que o usuário movimentar o cursor do mouse em
// cima da janela OpenGL.
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    // Todo movimento do mouse é usado, com ou sem botão pressionado (o
    // cursor fica capturado pela janela; veja main()). Computamos quanto que
    // o mouse se movimentou desde o último instante de tempo:
    //   - sem o botão direito, a câmera fica travada atrás do jogador (veja
    //     main()) e o movimento horizontal controla o rumo do jogador;
    //   - com o botão direito, o movimento controla a câmera, que orbita ao
    //     redor do jogador livremente.
    // O botão esquerdo é usado para o "dive" do jogador (veja UpdatePlayer()).

    // No primeiro evento ainda não existe uma posição anterior conhecida.
    static bool first_event = true;
    if (first_event)
    {
        g_LastCursorPosX = xpos;
        g_LastCursorPosY = ypos;
        first_event = false;
        return;
    }

    // Deslocamento do cursor do mouse em x e y de coordenadas de tela!
    float dx = xpos - g_LastCursorPosX;
    float dy = ypos - g_LastCursorPosY;

    // Atualizamos as variáveis globais para armazenar a posição atual do
    // cursor como sendo a última posição conhecida do cursor.
    g_LastCursorPosX = xpos;
    g_LastCursorPosY = ypos;

    if (!g_RightMouseButtonPressed)
    {
        // Mover o mouse para a direita vira o jogador para a direita (+z),
        // o que diminui o rumo. O rumo é limitado, para que o jogador sempre
        // avance em +x.
        g_PlayerHeading -= PLAYER_STEER_SENSITIVITY*dx;
        g_PlayerHeading = std::max(-PLAYER_MAX_HEADING, std::min(g_PlayerHeading, PLAYER_MAX_HEADING));
    }
    else
    {
        // Atualizamos parâmetros da câmera com os deslocamentos
        g_CameraTheta -= 0.01f*dx;
        g_CameraPhi   += 0.01f*dy;

        // Em coordenadas esféricas, o ângulo phi deve ficar entre -pi/2 e +pi/2.
        float phimax = 3.141592f/2;
        float phimin = -phimax;

        if (g_CameraPhi > phimax)
            g_CameraPhi = phimax;

        if (g_CameraPhi < phimin)
            g_CameraPhi = phimin;
    }
}

// Função callback chamada sempre que o usuário movimenta a "rodinha" do mouse.
void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    // Atualizamos a distância da câmera para a origem utilizando a
    // movimentação da "rodinha", simulando um ZOOM.
    g_CameraDistance -= 0.1f*yoffset;

    // Uma câmera look-at nunca pode estar exatamente "em cima" do ponto para
    // onde ela está olhando, pois isto gera problemas de divisão por zero na
    // definição do sistema de coordenadas da câmera. Isto é, a variável abaixo
    // nunca pode ser zero. Versões anteriores deste código possuíam este bug,
    // o qual foi detectado pelo aluno Vinicius Fraga (2017/2).
    const float verysmallnumber = std::numeric_limits<float>::epsilon();
    if (g_CameraDistance < verysmallnumber)
        g_CameraDistance = verysmallnumber;
}

void Correcao_KeyCallback(int key, int action, int mod);

// Definição da função que será chamada sempre que o usuário pressionar alguma
// tecla do teclado. Veja http://www.glfw.org/docs/latest/input_guide.html#input_key
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mod)
{
    // =======================
    // Não modifique esta chamada! Ela é utilizada para correção automatizada dos
    // laboratórios. Deve ser sempre o primeiro comando desta função KeyCallback().
    Correcao_KeyCallback(key, action, mod);
    // =======================

    // Se o usuário pressionar a tecla ESC, fechamos a janela.
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    // O código abaixo implementa a seguinte lógica:
    //   Se apertar tecla X       então g_AngleX += delta;
    //   Se apertar tecla shift+X então g_AngleX -= delta;
    //   Se apertar tecla Y       então g_AngleY += delta;
    //   Se apertar tecla shift+Y então g_AngleY -= delta;
    //   Se apertar tecla Z       então g_AngleZ += delta;
    //   Se apertar tecla shift+Z então g_AngleZ -= delta;

    float delta = 3.141592 / 16; // 22.5 graus, em radianos.

    if (key == GLFW_KEY_X && action == GLFW_PRESS)
    {
        g_AngleX += (mod & GLFW_MOD_SHIFT) ? -delta : delta;
    }

    if (key == GLFW_KEY_Y && action == GLFW_PRESS)
    {
        g_AngleY += (mod & GLFW_MOD_SHIFT) ? -delta : delta;
    }
    if (key == GLFW_KEY_Z && action == GLFW_PRESS)
    {
        g_AngleZ += (mod & GLFW_MOD_SHIFT) ? -delta : delta;
    }

    // Se o usuário apertar a tecla espaço, resetamos os ângulos de Euler para zero.
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
    {
        g_AngleX = 0.0f;
        g_AngleY = 0.0f;
        g_AngleZ = 0.0f;
        g_ForearmAngleX = 0.0f;
        g_ForearmAngleZ = 0.0f;
        g_TorsoPositionX = 0.0f;
        g_TorsoPositionY = 0.0f;
    }

    // Se o usuário apertar a tecla P, utilizamos projeção perspectiva.
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = true;
    }

    // Se o usuário apertar a tecla O, utilizamos projeção ortográfica.
    if (key == GLFW_KEY_O && action == GLFW_PRESS)
    {
        g_UsePerspectiveProjection = false;
    }

    // Se o usuário apertar a tecla H, fazemos um "toggle" do texto informativo mostrado na tela.
    if (key == GLFW_KEY_H && action == GLFW_PRESS)
    {
        g_ShowInfoText = !g_ShowInfoText;
    }

    // Se o usuário apertar a tecla R, recarregamos os shaders dos arquivos "shader_fragment.glsl" e "shader_vertex.glsl".
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        LoadShadersFromFiles();
        fprintf(stdout,"Shaders recarregados!\n");
        fflush(stdout);
    }
}

// Definimos o callback para impressão de erros da GLFW no terminal
void ErrorCallback(int error, const char* description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
}

// Esta função recebe um vértice com coordenadas de modelo p_model e passa o
// mesmo por todos os sistemas de coordenadas armazenados nas matrizes model,
// view, e projection; e escreve na tela as matrizes e pontos resultantes
// dessas transformações.
void TextRendering_ShowModelViewProjection(
    GLFWwindow* window,
    glm::mat4 projection,
    glm::mat4 view,
    glm::mat4 model,
    glm::vec4 p_model
)
{
    if ( !g_ShowInfoText )
        return;

    glm::vec4 p_world = model*p_model;
    glm::vec4 p_camera = view*p_world;
    glm::vec4 p_clip = projection*p_camera;
    glm::vec4 p_ndc = p_clip / p_clip.w;

    float pad = TextRendering_LineHeight(window);

    TextRendering_PrintString(window, " Model matrix             Model     In World Coords.", -1.0f, 1.0f-pad, 1.0f);
    TextRendering_PrintMatrixVectorProduct(window, model, p_model, -1.0f, 1.0f-2*pad, 1.0f);

    TextRendering_PrintString(window, "                                        |  ", -1.0f, 1.0f-6*pad, 1.0f);
    TextRendering_PrintString(window, "                            .-----------'  ", -1.0f, 1.0f-7*pad, 1.0f);
    TextRendering_PrintString(window, "                            V              ", -1.0f, 1.0f-8*pad, 1.0f);

    TextRendering_PrintString(window, " View matrix              World     In Camera Coords.", -1.0f, 1.0f-9*pad, 1.0f);
    TextRendering_PrintMatrixVectorProduct(window, view, p_world, -1.0f, 1.0f-10*pad, 1.0f);

    TextRendering_PrintString(window, "                                        |  ", -1.0f, 1.0f-14*pad, 1.0f);
    TextRendering_PrintString(window, "                            .-----------'  ", -1.0f, 1.0f-15*pad, 1.0f);
    TextRendering_PrintString(window, "                            V              ", -1.0f, 1.0f-16*pad, 1.0f);

    TextRendering_PrintString(window, " Projection matrix        Camera                    In NDC", -1.0f, 1.0f-17*pad, 1.0f);
    TextRendering_PrintMatrixVectorProductDivW(window, projection, p_camera, -1.0f, 1.0f-18*pad, 1.0f);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    glm::vec2 a = glm::vec2(-1, -1);
    glm::vec2 b = glm::vec2(+1, +1);
    glm::vec2 p = glm::vec2( 0,  0);
    glm::vec2 q = glm::vec2(width, height);

    glm::mat4 viewport_mapping = Matrix(
        (q.x - p.x)/(b.x-a.x), 0.0f, 0.0f, (b.x*p.x - a.x*q.x)/(b.x-a.x),
        0.0f, (q.y - p.y)/(b.y-a.y), 0.0f, (b.y*p.y - a.y*q.y)/(b.y-a.y),
        0.0f , 0.0f , 1.0f , 0.0f ,
        0.0f , 0.0f , 0.0f , 1.0f
    );

    TextRendering_PrintString(window, "                                                       |  ", -1.0f, 1.0f-22*pad, 1.0f);
    TextRendering_PrintString(window, "                            .--------------------------'  ", -1.0f, 1.0f-23*pad, 1.0f);
    TextRendering_PrintString(window, "                            V                           ", -1.0f, 1.0f-24*pad, 1.0f);

    TextRendering_PrintString(window, " Viewport matrix           NDC      In Pixel Coords.", -1.0f, 1.0f-25*pad, 1.0f);
    TextRendering_PrintMatrixVectorProductMoreDigits(window, viewport_mapping, p_ndc, -1.0f, 1.0f-26*pad, 1.0f);
}

// Escrevemos na tela os ângulos de Euler definidos nas variáveis globais
// g_AngleX, g_AngleY, e g_AngleZ.
void TextRendering_ShowEulerAngles(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    float pad = TextRendering_LineHeight(window);

    char buffer[80];
    snprintf(buffer, 80, "Euler Angles rotation matrix = Z(%.2f)*Y(%.2f)*X(%.2f)\n", g_AngleZ, g_AngleY, g_AngleX);

    TextRendering_PrintString(window, buffer, -1.0f+pad/10, -1.0f+2*pad/10, 1.0f);
}

// Escrevemos na tela qual matriz de projeção está sendo utilizada.
void TextRendering_ShowProjection(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    if ( g_UsePerspectiveProjection )
        TextRendering_PrintString(window, "Perspective", 1.0f-13*charwidth, -1.0f+2*lineheight/10, 1.0f);
    else
        TextRendering_PrintString(window, "Orthographic", 1.0f-13*charwidth, -1.0f+2*lineheight/10, 1.0f);
}

// Escrevemos na tela a velocidade atual do jogador, separada em suas
// componentes horizontal (na direção do rumo) e vertical, e, na linha
// abaixo, a coordenada y do centro e a altura acima do terreno.
void TextRendering_ShowPlayerSpeed(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    float lineheight = TextRendering_LineHeight(window);

    // No ar, as componentes da velocidade são as próprias variáveis do voo.
    // No chão, a velocidade é tangente ao terreno, e suas componentes são
    // obtidas a partir da inclinação na direção do rumo (veja
    // UpdatePlayerOnGround()).
    float horizontal_speed = g_PlayerVH;
    float vertical_speed   = g_PlayerVY;
    if (g_PlayerOnGround)
    {
        float slope = PlayerSlopeAlongHeading(g_PlayerContactX, g_PlayerContactZ);
        float len   = sqrtf(slope*slope + 1.0f);
        horizontal_speed = g_PlayerSpeed / len;
        vertical_speed   = g_PlayerSpeed * slope / len;
    }

    char buffer[80];
    snprintf(buffer, 80, "VH = %.2f  VY = %+.2f  Heading = %+.0f deg%s%s",
             horizontal_speed, vertical_speed,
             g_PlayerHeading * 180.0f / 3.141592f,
             g_PlayerOnGround ? "" : "  [AIR]",
             g_LeftMouseButtonPressed ? "  [DIVE]" : "");
    TextRendering_PrintString(window, buffer, -1.0f, 1.0f-lineheight, 1.0f);

    // Altura da esfera acima do terreno: a distância do centro até o terreno
    // menos o raio. No chão, é 0 mesmo nas rampas, onde o centro não está
    // exatamente acima do ponto de contato.
    float unused_contact_x, unused_contact_z;
    float height_above_ground = g_PlayerOnGround ? 0.0f
        : PlayerDistanceToTerrain(g_PlayerX, g_PlayerY, g_PlayerZ, &unused_contact_x, &unused_contact_z) - PLAYER_RADIUS;

    snprintf(buffer, 80, "Y = %.2f  Height = %.2f", g_PlayerY, std::max(height_above_ground, 0.0f));
    TextRendering_PrintString(window, buffer, -1.0f, 1.0f-2*lineheight, 1.0f);
}

// Escrevemos na tela o número de quadros renderizados por segundo (frames per
// second).
void TextRendering_ShowFramesPerSecond(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    // Variáveis estáticas (static) mantém seus valores entre chamadas
    // subsequentes da função!
    static float old_seconds = (float)glfwGetTime();
    static int   ellapsed_frames = 0;
    static char  buffer[20] = "?? fps";
    static int   numchars = 7;

    ellapsed_frames += 1;

    // Recuperamos o número de segundos que passou desde a execução do programa
    float seconds = (float)glfwGetTime();

    // Número de segundos desde o último cálculo do fps
    float ellapsed_seconds = seconds - old_seconds;

    if ( ellapsed_seconds > 1.0f )
    {
        numchars = snprintf(buffer, 20, "%.2f fps", ellapsed_frames / ellapsed_seconds);
    
        old_seconds = seconds;
        ellapsed_frames = 0;
    }

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    TextRendering_PrintString(window, buffer, 1.0f-(numchars + 1)*charwidth, 1.0f-lineheight, 1.0f);
}

// Função para debugging: imprime no terminal todas informações de um modelo
// geométrico carregado de um arquivo ".obj".
// Veja: https://github.com/syoyo/tinyobjloader/blob/22883def8db9ef1f3ffb9b404318e7dd25fdbb51/loader_example.cc#L98
void PrintObjModelInfo(ObjModel* model)
{
  const tinyobj::attrib_t                & attrib    = model->attrib;
  const std::vector<tinyobj::shape_t>    & shapes    = model->shapes;
  const std::vector<tinyobj::material_t> & materials = model->materials;

  printf("# of vertices  : %d\n", (int)(attrib.vertices.size() / 3));
  printf("# of normals   : %d\n", (int)(attrib.normals.size() / 3));
  printf("# of texcoords : %d\n", (int)(attrib.texcoords.size() / 2));
  printf("# of shapes    : %d\n", (int)shapes.size());
  printf("# of materials : %d\n", (int)materials.size());

  for (size_t v = 0; v < attrib.vertices.size() / 3; v++) {
    printf("  v[%ld] = (%f, %f, %f)\n", static_cast<long>(v),
           static_cast<const double>(attrib.vertices[3 * v + 0]),
           static_cast<const double>(attrib.vertices[3 * v + 1]),
           static_cast<const double>(attrib.vertices[3 * v + 2]));
  }

  for (size_t v = 0; v < attrib.normals.size() / 3; v++) {
    printf("  n[%ld] = (%f, %f, %f)\n", static_cast<long>(v),
           static_cast<const double>(attrib.normals[3 * v + 0]),
           static_cast<const double>(attrib.normals[3 * v + 1]),
           static_cast<const double>(attrib.normals[3 * v + 2]));
  }

  for (size_t v = 0; v < attrib.texcoords.size() / 2; v++) {
    printf("  uv[%ld] = (%f, %f)\n", static_cast<long>(v),
           static_cast<const double>(attrib.texcoords[2 * v + 0]),
           static_cast<const double>(attrib.texcoords[2 * v + 1]));
  }

  // For each shape
  for (size_t i = 0; i < shapes.size(); i++) {
    printf("shape[%ld].name = %s\n", static_cast<long>(i),
           shapes[i].name.c_str());
    printf("Size of shape[%ld].indices: %lu\n", static_cast<long>(i),
           static_cast<unsigned long>(shapes[i].mesh.indices.size()));

    size_t index_offset = 0;

    assert(shapes[i].mesh.num_face_vertices.size() ==
           shapes[i].mesh.material_ids.size());

    printf("shape[%ld].num_faces: %lu\n", static_cast<long>(i),
           static_cast<unsigned long>(shapes[i].mesh.num_face_vertices.size()));

    // For each face
    for (size_t f = 0; f < shapes[i].mesh.num_face_vertices.size(); f++) {
      size_t fnum = shapes[i].mesh.num_face_vertices[f];

      printf("  face[%ld].fnum = %ld\n", static_cast<long>(f),
             static_cast<unsigned long>(fnum));

      // For each vertex in the face
      for (size_t v = 0; v < fnum; v++) {
        tinyobj::index_t idx = shapes[i].mesh.indices[index_offset + v];
        printf("    face[%ld].v[%ld].idx = %d/%d/%d\n", static_cast<long>(f),
               static_cast<long>(v), idx.vertex_index, idx.normal_index,
               idx.texcoord_index);
      }

      printf("  face[%ld].material_id = %d\n", static_cast<long>(f),
             shapes[i].mesh.material_ids[f]);

      index_offset += fnum;
    }

    printf("shape[%ld].num_tags: %lu\n", static_cast<long>(i),
           static_cast<unsigned long>(shapes[i].mesh.tags.size()));
    for (size_t t = 0; t < shapes[i].mesh.tags.size(); t++) {
      printf("  tag[%ld] = %s ", static_cast<long>(t),
             shapes[i].mesh.tags[t].name.c_str());
      printf(" ints: [");
      for (size_t j = 0; j < shapes[i].mesh.tags[t].intValues.size(); ++j) {
        printf("%ld", static_cast<long>(shapes[i].mesh.tags[t].intValues[j]));
        if (j < (shapes[i].mesh.tags[t].intValues.size() - 1)) {
          printf(", ");
        }
      }
      printf("]");

      printf(" floats: [");
      for (size_t j = 0; j < shapes[i].mesh.tags[t].floatValues.size(); ++j) {
        printf("%f", static_cast<const double>(
                         shapes[i].mesh.tags[t].floatValues[j]));
        if (j < (shapes[i].mesh.tags[t].floatValues.size() - 1)) {
          printf(", ");
        }
      }
      printf("]");

      printf(" strings: [");
      for (size_t j = 0; j < shapes[i].mesh.tags[t].stringValues.size(); ++j) {
        printf("%s", shapes[i].mesh.tags[t].stringValues[j].c_str());
        if (j < (shapes[i].mesh.tags[t].stringValues.size() - 1)) {
          printf(", ");
        }
      }
      printf("]");
      printf("\n");
    }
  }

  for (size_t i = 0; i < materials.size(); i++) {
    printf("material[%ld].name = %s\n", static_cast<long>(i),
           materials[i].name.c_str());
    printf("  material.Ka = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].ambient[0]),
           static_cast<const double>(materials[i].ambient[1]),
           static_cast<const double>(materials[i].ambient[2]));
    printf("  material.Kd = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].diffuse[0]),
           static_cast<const double>(materials[i].diffuse[1]),
           static_cast<const double>(materials[i].diffuse[2]));
    printf("  material.Ks = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].specular[0]),
           static_cast<const double>(materials[i].specular[1]),
           static_cast<const double>(materials[i].specular[2]));
    printf("  material.Tr = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].transmittance[0]),
           static_cast<const double>(materials[i].transmittance[1]),
           static_cast<const double>(materials[i].transmittance[2]));
    printf("  material.Ke = (%f, %f ,%f)\n",
           static_cast<const double>(materials[i].emission[0]),
           static_cast<const double>(materials[i].emission[1]),
           static_cast<const double>(materials[i].emission[2]));
    printf("  material.Ns = %f\n",
           static_cast<const double>(materials[i].shininess));
    printf("  material.Ni = %f\n", static_cast<const double>(materials[i].ior));
    printf("  material.dissolve = %f\n",
           static_cast<const double>(materials[i].dissolve));
    printf("  material.illum = %d\n", materials[i].illum);
    printf("  material.map_Ka = %s\n", materials[i].ambient_texname.c_str());
    printf("  material.map_Kd = %s\n", materials[i].diffuse_texname.c_str());
    printf("  material.map_Ks = %s\n", materials[i].specular_texname.c_str());
    printf("  material.map_Ns = %s\n",
           materials[i].specular_highlight_texname.c_str());
    printf("  material.map_bump = %s\n", materials[i].bump_texname.c_str());
    printf("  material.map_d = %s\n", materials[i].alpha_texname.c_str());
    printf("  material.disp = %s\n", materials[i].displacement_texname.c_str());
    printf("  <<PBR>>\n");
    printf("  material.Pr     = %f\n", materials[i].roughness);
    printf("  material.Pm     = %f\n", materials[i].metallic);
    printf("  material.Ps     = %f\n", materials[i].sheen);
    printf("  material.Pc     = %f\n", materials[i].clearcoat_thickness);
    printf("  material.Pcr    = %f\n", materials[i].clearcoat_thickness);
    printf("  material.aniso  = %f\n", materials[i].anisotropy);
    printf("  material.anisor = %f\n", materials[i].anisotropy_rotation);
    printf("  material.map_Ke = %s\n", materials[i].emissive_texname.c_str());
    printf("  material.map_Pr = %s\n", materials[i].roughness_texname.c_str());
    printf("  material.map_Pm = %s\n", materials[i].metallic_texname.c_str());
    printf("  material.map_Ps = %s\n", materials[i].sheen_texname.c_str());
    printf("  material.norm   = %s\n", materials[i].normal_texname.c_str());
    std::map<std::string, std::string>::const_iterator it(
        materials[i].unknown_parameter.begin());
    std::map<std::string, std::string>::const_iterator itEnd(
        materials[i].unknown_parameter.end());

    for (; it != itEnd; it++) {
      printf("  material.%s = %s\n", it->first.c_str(), it->second.c_str());
    }
    printf("\n");
  }
}

// set makeprg=cd\ ..\ &&\ make\ run\ >/dev/null
// vim: set spell spelllang=pt_br :

