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
#include <cstring>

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
void TextRendering_ShowSunPosition(GLFWwindow* window);
void TextRendering_ShowDistance(GLFWwindow* window);
void TextRendering_ShowClock(GLFWwindow* window);
float SunTimeRate(); // Taxa com que o sol avança para oeste, que cresce com o tempo de partida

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

// Campo de visão (FOV) vertical da câmera, que aumenta com a velocidade do
// jogador, para reforçar a sensação de velocidade. Veja main().
#define CAMERA_FOV_MIN       1.0471976f // 60 graus: velocidade baixa
#define CAMERA_FOV_MAX       1.4835299f // 85 graus: velocidade alta
#define CAMERA_FOV_SPEED_MIN 8.0f       // Até esta velocidade, o FOV é o mínimo ...
#define CAMERA_FOV_SPEED_MAX 25.0f      // ... e a partir desta, o máximo
#define CAMERA_FOV_RATE      3.0f       // Taxa com que o FOV se aproxima do valor desejado, por segundo

float g_CameraFieldOfView = CAMERA_FOV_MIN; // FOV atual, suavizado

// Pause e câmera livre. Com o jogo pausado (tecla ESC), a simulação congela
// e a câmera passa a ser uma câmera livre, de primeira pessoa: o mouse gira
// a direção de visão (yaw e pitch) e o teclado move a câmera (WASD, Espaço e
// Shift). Ela é a segunda câmera do jogo, bem diferente da câmera que segue o
// jogador (look-at). Ao pausar, ela começa exatamente onde a câmera de
// seguir estava; ao continuar, a câmera volta suavemente para trás do
// jogador. Veja EnterPause(), UpdateFreeCamera() e main().
#define FREE_CAMERA_SPEED       10.0f  // Velocidade de deslocamento da câmera livre, em unidades por segundo
#define FREE_CAMERA_SENSITIVITY 0.003f // Radianos de rotação por pixel de movimento do mouse
#define FREE_CAMERA_MAX_PITCH   (3.141592f/2 - 0.15f) // Limite do pitch: olhar exatamente para cima ou para baixo geraria NaN (veja g_CameraPhi)
#define FREE_CAMERA_MAX_RADIUS  40.0f  // Distância máxima até o jogador: o terreno e as sombras só existem perto dele
#define CAMERA_RESUME_TIME      0.5f   // Duração da volta da câmera para trás do jogador, em segundos

bool      g_Paused = false;
glm::vec4 g_FreeCameraPosition = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
float     g_FreeCameraYaw   = 0.0f; // Ângulo no plano XZ, a partir do eixo +z (como g_CameraTheta)
float     g_FreeCameraPitch = 0.0f; // Ângulo acima do plano XZ
float     g_CameraResumeBlend = 0.0f; // 1 logo após continuar o jogo, diminuindo até 0: mistura da câmera livre com a de seguir

// Posição e direção da câmera no último quadro, para a câmera livre começar
// exatamente onde a câmera estava ao pausar.
glm::vec4 g_LastCameraPosition = glm::vec4(0.0f, 0.0f, 10.0f, 1.0f);
glm::vec4 g_LastCameraView     = glm::vec4(0.0f, 0.0f, -1.0f, 0.0f);

void      EnterPause();
void      LeavePause();
glm::vec4 FreeCameraDirection();
void      UpdateFreeCamera(GLFWwindow* window, float delta_t, glm::vec4 player_position);
void      TextRendering_ShowPause(GLFWwindow* window);

// Variáveis que controlam rotação do antebraço
float g_ForearmAngleZ = 0.0f;
float g_ForearmAngleX = 0.0f;

// Variáveis que controlam translação do torso
float g_TorsoPositionX = 0.0f;
float g_TorsoPositionY = 0.0f;

// Estado do jogador, que desliza sobre o terreno ou voa. Veja UpdatePlayer().
#define PLAYER_BASE_RADIUS 0.5f // Raio normal da esfera que representa o jogador

// Raio atual do jogador: PLAYER_BASE_RADIUS, ou maior enquanto dura o efeito
// do Bomb (veja UpdatePowerUps()). Tanto o modelo desenhado quanto a esfera
// de colisão usam este raio.
float g_PlayerRadius = PLAYER_BASE_RADIUS;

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

#define PLAYER_MIN_SPEED   3.0f  // Velocidade base: limite inferior da velocidade. O jogador nunca fica mais lento que isso, nem para, nem anda para trás
float g_PlayerMinSpeed = PLAYER_MIN_SPEED; // Limite inferior atual: maior que PLAYER_MIN_SPEED durante o efeito do Chuck (veja UpdatePowerUps())
#define PLAYER_GRAVITY     16.0f // Aceleração da gravidade. Maior que a real (9.8), para que as descidas acelerem mais o jogador.

// Multiplicadores da gravidade, os mesmos no chão e no ar (veja PlayerGravity())
#define PLAYER_NO_DIVE_GRAVITY_MULT 0.45f  // Sem "dive": no chão, acelera pouco nas descidas; no ar, plana
#define PLAYER_DIVE_GRAVITY_MULT    1.5f  // Com "dive": no chão, acelera muito nas descidas; no ar, mergulha

#define PLAYER_LIFT_COEFFICIENT   0.022f // No ar, sem "dive": sustentação = coeficiente * (velocidade horizontal)²
#define PLAYER_LIFT_MAX_FRACTION  0.8f   // Sustentação máxima, em fração da gravidade ao planar: o jogador sempre cai um pouco

#define PLAYER_TAKEOFF_MIN_EXCESS 0.5f  // Excesso mínimo de velocidade, acima do limite inferior, para decolar

#define PLAYER_MAX_STEP           0.2f  // Deslocamento máximo do jogador em um passo da simulação (veja UpdatePlayer())

// Oceano sob o terreno: um plano horizontal nesta altura, abaixo do ponto
// mais baixo da faixa. O jogador que cai da faixa e toca a água perde o jogo.
// As paredes de terra das bordas da faixa descem até abaixo dele (veja
// TERRAIN_WALL_BOTTOM em "terrain.cpp").
#define OCEAN_LEVEL     -10.0f
#define OCEAN_HALF_SIZE 150.0f // Meia largura do plano do oceano, que acompanha o jogador

// Estado do sol. Ele se move no plano vertical que contém o eixo x, e sua
// posição é dada por um único ângulo: 0 é o horizonte leste (-x, atrás do
// jogador), pi/2 é o pico (+y) e pi é o horizonte oeste (+x, para onde o
// jogador avança), onde o sol se põe, à frente do jogador, e o jogo acaba.
// Com o passar do tempo o sol avança para oeste, descendo à frente do
// jogador, e cada unidade que o jogador percorre em +x, perseguindo o sol, o
// traz de volta para leste. Isto é, o tempo de dia que resta, pi - ângulo,
// diminui com o tempo e aumenta com a distância percorrida. Veja UpdateSun()
// e SunDirection().
#define SUN_START_ANGLE    1.0471976f // Ângulo inicial (60 graus): começo da "manhã"
#define SUN_ANGLE_PER_UNIT 0.015f     // Radianos que o sol volta para leste a cada unidade percorrida pelo jogador em +x

// O sol avança para oeste cada vez mais rápido à medida que o tempo de
// partida passa, para que o jogo fique gradualmente mais difícil. As
// taxas são definidas pela "velocidade de equilíbrio": a velocidade em +x na
// qual o jogador mantém o sol parado (taxa = velocidade * SUN_ANGLE_PER_UNIT).
// A taxa cresce linearmente com o tempo até um limite, para que sempre
// exista uma velocidade alcançável que traga o sol de volta para leste.
#define SUN_START_EQUILIBRIUM_SPEED 10.0f   // No início: o sol fica parado a 10 unidades/s em +x
#define SUN_MAX_EQUILIBRIUM_SPEED   28.0f   // Limite: o sol nunca exige mais que 28 unidades/s em +x para ficar parado
#define SUN_RAMP_TIME               120.0f  // Tempo de partida, em segundos, no qual a dificuldade chega ao limite
#define SUN_START_TIME_RATE (SUN_START_EQUILIBRIUM_SPEED * SUN_ANGLE_PER_UNIT) // 0.15 radianos por segundo
#define SUN_MAX_TIME_RATE   (SUN_MAX_EQUILIBRIUM_SPEED   * SUN_ANGLE_PER_UNIT) // 0.42 radianos por segundo
#define SUN_MIN_ANGLE      0.1f       // O sol não volta para antes de ~6 graus acima do horizonte leste: limita a "reserva" de dia que o jogador acumula
#define SUN_SET_ANGLE   3.141592f  // Ângulo do pôr do sol, que encerra o jogo
#define SUN_TILT_Z      0.2f       // Inclinação do plano do sol para +z, para que o relevo não fique sem sombreamento quando o sol estiver no pico
#define SUN_DISTANCE    120.0f     // Distância do sol desenhado até a câmera. Deve ser menor que a do far plane.
#define SUN_DRAW_RADIUS 6.0f       // Raio do sol desenhado

float g_SunAngle = SUN_START_ANGLE;
float g_SunPreviousPlayerX = 0.0f; // Posição x do jogador no quadro anterior, para medir quanto ele avançou. Veja UpdateSun().
float g_DistanceTraveled   = 0.0f; // Distância total percorrida em +x desde o início da partida: a pontuação
float g_ElapsedTime        = 0.0f; // Tempo de partida, em segundos (para no fim de jogo). Controla a dificuldade e o relógio do HUD.
bool  g_GameOver = false;          // O sol se pôs ou o jogador caiu da faixa: a simulação fica parada até o jogador pressionar R. Veja UpdateSun() e UpdatePlayer().
const char* g_GameOverMessage = ""; // Mensagem principal da tela de fim de jogo, que depende de como o jogo acabou
bool  g_PlayerSleeping = false;    // O jogo acabou pelo pôr do sol: o jogador "dorme", e letras Z saem da sua cabeça. Veja DrawSleepingZs().
float g_SleepStartTime = 0.0f;     // Instante (glfwGetTime()) em que o jogador começou a dormir

// Letras Z que saem da cabeça do jogador quando ele dorme. Cada uma é um
// billboard: um quadrado sempre virado para a câmera, com a letra desenhada
// por uma textura procedural (veja "shader_fragment.glsl"). Elas nascem logo
// acima da cabeça, sobem oscilando para os lados, crescem e desaparecem, e o
// ciclo se repete. As letras são defasadas, para que sempre haja alguma subindo.
#define ZZZ_COUNT       3     // Quantas letras existem ao mesmo tempo
#define ZZZ_PERIOD      3.0f  // Duração do ciclo de cada letra, em segundos
#define ZZZ_RISE        2.0f  // Quanto cada letra sobe ao longo do ciclo
#define ZZZ_SWAY        0.3f  // Amplitude da oscilação lateral
#define ZZZ_MIN_SIZE    0.15f // Meia largura da letra ao nascer ...
#define ZZZ_MAX_SIZE    0.45f // ... e ao desaparecer
#define ZZZ_HEAD_OFFSET 0.3f  // Altura do nascimento das letras acima do topo do jogador

void DrawSleepingZs(glm::mat4 view, glm::vec4 player_position); // Desenha as letras Z acima do jogador

GLint g_billboard_alpha_uniform;

// Sombras do sol, por shadow mapping. A cada quadro, a cena é desenhada uma
// vez do ponto de vista do sol, com uma projeção ortográfica (a luz do sol é
// direcional: seus raios são paralelos), guardando apenas a profundidade de
// cada pixel em uma textura, o shadow map. Na passada normal, cada fragmento
// é levado para as coordenadas do shadow map: se estiver mais longe do sol
// que a profundidade guardada ali, algum objeto está entre ele e o sol, e o
// fragmento está na sombra. Veja DrawShadowMap() e "shader_fragment.glsl".
#define SHADOW_MAP_SIZE       2048    // Resolução do shadow map, em pixels (quadrado)
#define SHADOW_HALF_SIZE      45.0f   // Meia largura da região coberta pelo shadow map, em unidades do mundo
#define SHADOW_FORWARD_OFFSET 15.0f   // A região é centrada este tanto à frente do jogador (em +x), onde a câmera olha
#define SHADOW_DEPTH_RANGE    100.0f  // Alcance da projeção do sol, para cada lado do centro, na direção da luz
#define SHADOW_TEXTURE_UNIT   30      // Unidade de textura do shadow map (a 31 é usada pelo texto, as primeiras pelas imagens)

GLuint g_ShadowFramebuffer   = 0; // Framebuffer da passada de sombras, que só tem a textura de profundidade
GLuint g_ShadowDepthTexture  = 0; // O shadow map
GLuint g_ShadowGpuProgramID  = 0; // Programa de GPU da passada de sombras
GLint  g_shadow_model_uniform;       // Variável "model" em shader_shadow_vertex.glsl
GLint  g_shadow_light_space_uniform; // Variável "light_space_matrix" em shader_shadow_vertex.glsl
GLint  g_light_space_uniform;        // Variável "light_space_matrix" em shader_fragment.glsl

void      ShadowMap_Init();
glm::mat4 ComputeLightSpaceMatrix(glm::vec4 center, glm::vec4 sun_direction);
void      DrawShadowMap(GLFWwindow* window, glm::mat4 light_space_matrix);
glm::mat4 PlayerModelMatrix();

void TextRendering_ShowGameOver(GLFWwindow* window); // Texto de fim de jogo no centro da tela
void TextRendering_SetColor(float r, float g, float b); // Cor do texto, definida em "textrendering.cpp"
void TextRendering_PrintStringWithShadow(GLFWwindow* window, const std::string &str, float x, float y, float scale); // Texto branco com sombra preta
bool  TextRendering_LoadDisplayFont(const char* filename); // Fonte TrueType da distância, definida em "textrendering.cpp"
float TextRendering_DisplayStringWidth(GLFWwindow* window, const std::string &str, float pixel_height);
void  TextRendering_PrintDisplayString(GLFWwindow* window, const std::string &str, float x, float y, float pixel_height);

// Funções de áudio, definidas em "audio.cpp" (biblioteca miniaudio)
bool Audio_Init();
bool Audio_LoadSound(int id, const char* filename);
void Audio_PlaySound(int id);
bool Audio_PlayMusic(const char* filename, float volume);
void Audio_SetMusicSpeed(float speed);
void Audio_Shutdown();
void UpdateMusic(float delta_t); // Velocidade da música acompanha a velocidade do jogador

// A música toca a MUSIC_MIN_RATE da velocidade original quando o jogador está
// na velocidade mínima, e a 1x quando ele atinge MUSIC_FULL_PLAYER_SPEED (ou
// mais rápido). A altura das notas e o volume não mudam.
#define MUSIC_MIN_RATE          0.5f
#define MUSIC_VOLUME            0.35f
#define MUSIC_FULL_PLAYER_SPEED 30.0f
#define MUSIC_SMOOTHING_RATE    4.0f // Taxa, por segundo, com que a música acompanha mudanças de velocidade
float g_MusicLevel = 0.0f; // 0 = música lenta, 1 = velocidade normal

void UpdateSun(float delta_t);                     // Atualiza o ângulo do sol de acordo com a velocidade do jogador
glm::vec4 SunDirection();                         // Vetor unitário que aponta para o sol
void SunColors(glm::vec3* sky_srgb, glm::vec3* sun_color_linear, float* light_intensity); // Cores que dependem da altura do sol

GLint g_light_direction_uniform;
GLint g_sun_color_uniform;
GLint g_light_intensity_uniform;
GLint g_sky_color_uniform;

unsigned int g_TerrainSeed = 0; // Semente do terreno atual. Veja ResetGame().

// Porcos e pássaros: coletáveis especiais que flutuam sobre o terreno, indo
// e voltando ao longo de uma curva de Bézier cúbica. Os porcos ficam
// pendurados em balões; os pássaros (Chuck e Bomb) voam sozinhos, mais
// alto, e dão efeitos especiais. Cada tipo tem parâmetros diferentes (veja
// g_PigKinds abaixo). Para cada
// tipo, há um porco em cada "vaga" de comprimento "spacing" ao longo de x.
// Assim como o terreno, cada porco é calculado a partir da semente, do seu
// tipo e do número da sua vaga, sem nada guardado na memória. Veja
// PigControlPoints(), PigModelMatrix() e BalloonModelMatrix().
struct PigKind
{
    const char* model_name;     // Nome do objeto em g_VirtualScene
    int         object_id;      // Valor de "object_id" no shader (veja os #define em main() e em shader_fragment.glsl)
    unsigned    layer;          // Diferencia os sorteios de cada tipo
    float       radius;         // Raio do porco desenhado (os modelos têm raio 1)
    float       spacing;        // Distância média em x entre um porco e o seguinte
    float       curve_length;   // Distância entre as pontas da curva de cada porco
    float       min_hover;      // Faixa de alturas dos pontos de controle acima do terreno
    float       max_hover;
    float       min_clearance;  // Folga mínima entre a base do porco e o terreno, ao longo de toda a curva
    float       min_period;     // Faixa de duração de uma ida e volta, em segundos
    float       max_period;
    int         balloon_count;  // Quantos balões o porco carrega
    float       balloon_scale;  // Escala do modelo do balão
    float       balloon_attach; // Altura do ponto onde os fios se prendem, no modelo do porco (de raio 1)
    float       balloon_splay;  // Inclinação de cada balão para fora, em radianos, quando há mais de um
    glm::vec3   balloon_color;  // Cor dos balões, no espaço sRGB
    float       speed_boost;    // Velocidade ganha pelo jogador ao coletar o porco, em unidades por segundo
    int         effect;         // Efeito especial ao ser coletado (EFFECT_*, abaixo)
};

// Efeitos especiais dos coletáveis (veja UpdatePowerUps())
#define EFFECT_NONE  0
#define EFFECT_SPEED 1 // Chuck: aumenta a velocidade base do jogador por um tempo, com os cantos da tela em amarelo
#define EFFECT_BIG   2 // Bomb: o jogador fica maior por um tempo, com a esfera de colisão proporcionalmente maior

#define SMALL_PIG      0
#define BIG_PIG        1
#define CHUCK          2
#define BOMB           3
#define NUM_PIG_KINDS  4

// Faixa de alturas comum a todos os coletáveis: os pontos de controle da
// curva de cada um ficam entre MIN e MAX_HOVER acima do terreno (além do
// raio), e a curva inteira mantém pelo menos MIN_CLEARANCE de folga.
#define COLLECTIBLE_MIN_HOVER     1.5f
#define COLLECTIBLE_MAX_HOVER     8.0f
#define COLLECTIBLE_MIN_CLEARANCE 1.0f

const PigKind g_PigKinds[NUM_PIG_KINDS] =
{
    // Todos os tipos voam na mesma faixa de alturas (COLLECTIBLE_*_HOVER e
    // COLLECTIBLE_MIN_CLEARANCE); o que muda entre eles é a raridade
    // (spacing), além do tamanho, dos balões e do efeito.
    //
    // Porco pequeno: o mais comum, com um balão vermelho
    { "pig",     6, 1, 0.6f,  25.0f,  8.0f, COLLECTIBLE_MIN_HOVER, COLLECTIBLE_MAX_HOVER, COLLECTIBLE_MIN_CLEARANCE, 5.0f,  8.0f, 1, 1.0f,  0.75f, 0.0f, glm::vec3(0.95f, 0.20f, 0.20f), 3.0f, EFFECT_NONE },
    // Porco grande: mais raro, com três balões azuis
    { "leonard", 8, 2, 1.1f,  90.0f, 12.0f, COLLECTIBLE_MIN_HOVER, COLLECTIBLE_MAX_HOVER, COLLECTIBLE_MIN_CLEARANCE, 7.0f, 10.0f, 3, 1.15f, 0.70f, 0.5f, glm::vec3(0.20f, 0.45f, 0.95f), 6.0f, EFFECT_NONE },
    // Chuck: raro, sem balões. Dá um impulso imediato e, por um tempo,
    // aumenta a velocidade base do jogador.
    { "chuck",  10, 3, 0.7f, 140.0f, 18.0f, COLLECTIBLE_MIN_HOVER, COLLECTIBLE_MAX_HOVER, COLLECTIBLE_MIN_CLEARANCE, 4.0f,  6.0f, 0, 1.0f,  0.0f,  0.0f, glm::vec3(0.0f), 2.0f, EFFECT_SPEED },
    // Bomb: o mais raro, sem balões. Deixa o jogador maior por um tempo.
    { "bomb",   11, 4, 0.9f, 170.0f, 14.0f, COLLECTIBLE_MIN_HOVER, COLLECTIBLE_MAX_HOVER, COLLECTIBLE_MIN_CLEARANCE, 6.0f,  9.0f, 0, 1.0f,  0.0f,  0.0f, glm::vec3(0.0f), 0.0f, EFFECT_BIG },
};

#define PIG_EDGE_MARGIN   3.0f   // Distância mínima entre a curva e a borda da faixa
#define PIG_TURN_WIDTH    0.3f   // Largura da virada nas pontas da curva (veja PigModelMatrix())
#define PIGS_BEHIND       40.0f  // Desenhamos os porcos até esta distância atrás do jogador ...
#define PIGS_AHEAD        100.0f // ... e até esta distância à frente (além da neblina)

// Efeitos especiais ativos (veja UpdatePowerUps())
#define CHUCK_DURATION     8.0f  // Duração do efeito do Chuck, em segundos
#define CHUCK_SPEED_MARGIN 5.0f  // Durante o efeito do Chuck, a velocidade base vira a velocidade na coleta mais esta margem ...
#define CHUCK_NO_GAIN_SPEED 40.0f // ... que diminui linearmente com a velocidade na coleta, chegando a zero nesta velocidade
#define CHUCK_RAMP_RATE    3.0f  // Taxa (1/s) com que a velocidade base sobe até a do Chuck
#define CHUCK_GLOW_FADE    1.0f  // Nos últimos segundos do efeito, o amarelo dos cantos da tela desaparece
#define BOMB_DURATION      10.0f // Duração do efeito do Bomb, em segundos
#define BOMB_SCALE         3.0f  // Fator de aumento do raio do jogador durante o efeito do Bomb
#define BOMB_GROW_RATE     4.0f  // Taxa (1/s) com que o raio se aproxima do raio desejado

float g_ChuckTimeLeft = 0.0f; // Tempo restante do efeito do Chuck (0 se inativo)
float g_ChuckMinSpeed  = 0.0f; // Velocidade base desejada durante o efeito do Chuck (veja CollectPigs())
float g_BombTimeLeft  = 0.0f; // Tempo restante do efeito do Bomb (0 se inativo)

void UpdatePowerUps(float delta_t);
void DrawSpeedGlow();

// Indicador da posição do sol no HUD, no estilo cartoon: um "arco do dia"
// (o caminho do sol no céu, do horizonte leste, à direita, ao oeste, à
// esquerda) com o sol desenhado sobre ele. É um quadrado desenhado direto
// nas coordenadas da tela, como DrawSpeedGlow(), e todo o desenho é uma
// textura procedural no fragment shader (veja HUD_SUN em "shader_fragment.glsl").
#define HUD_SUN          14     // object_id do indicador em shader_fragment.glsl
#define HUD_SUN_SIZE     100.0f // Lado do quadrado do indicador, em pixels
#define HUD_SUN_MARGIN   24.0f  // Distância até a borda esquerda da tela, em pixels

void DrawSunHUD(GLFWwindow* window);
GLint g_hud_sun_angle_uniform; // Variável "hud_sun_angle" em shader_fragment.glsl

// Partículas de terra: enquanto o jogador dá dash no chão (dive, com o botão
// esquerdo do mouse, apoiado no terreno), torrões de terra são jogados para
// trás e para cima a partir do ponto de contato. Cada partícula é um ponto
// com velocidade, que cai sob a gravidade, e é desenhada como um billboard
// redondo que encolhe e desaparece ao fim da vida. Veja UpdateDirtParticles()
// e DrawDirtParticles().
#define DIRT_MAX_PARTICLES   400
#define DIRT_BASE_RATE       20.0f // Partículas emitidas por segundo, parado ...
#define DIRT_RATE_PER_SPEED  2.0f  // ... mais estas por unidade de velocidade
#define DIRT_GRAVITY         14.0f
#define DIRT_MIN_LIFETIME    0.5f
#define DIRT_MAX_LIFETIME    0.9f

struct DirtParticle
{
    glm::vec4 position;
    glm::vec4 velocity;
    float     age;       // Tempo desde a emissão, em segundos
    float     lifetime;  // Tempo total de vida
    float     size;      // Meia largura do billboard ao nascer
};

std::vector<DirtParticle> g_DirtParticles;
float g_DirtEmitAccumulator = 0.0f; // Fração de partícula ainda não emitida (a taxa não é inteira por quadro)

#define LANDING_DUST_BASE       8     // Partículas levantadas por qualquer pouso ...
#define LANDING_DUST_PER_IMPACT 2.0f  // ... mais estas por unidade/s de velocidade de impacto (contra o chão)
#define LANDING_DUST_MAX        60

void UpdateDirtParticles(float delta_t);
void DrawDirtParticles(glm::mat4 view);
void EmitLandingDust(float contact_x, float contact_z, float impact_speed);

float g_CollectibleTime = 0.0f; // Tempo que controla o movimento dos coletáveis. Para no fim de jogo, como o resto da simulação.

// Porcos já coletados nesta partida, como pares (tipo, vaga). Como os porcos
// não ficam guardados na memória (são recalculados a cada quadro), é este
// conjunto que faz um porco coletado sumir. Veja CollectPigs().
std::set< std::pair<int,int> > g_CollectedPigs;

#define PIG_HIT_FRACTION    0.8f  // Raio de colisão do porco, em fração do raio desenhado (o modelo não preenche toda a esfera que o contém)
#define BALLOON_BODY_CENTER 1.70f // Altura do centro do corpo do balão, no modelo do balão
#define BALLOON_HIT_RADIUS  0.5f  // Raio de colisão do balão, no modelo do balão: vale para o corpo e também para o fio

// Balões presos em cima dos porcos (data/balloon.obj, com a origem no ponto
// onde o fio se prende). Veja BalloonModelMatrix().
#define BALLOON_DRAG          0.05f // Inclinação do balão, em radianos, por unidade de velocidade do porco
#define BALLOON_WOBBLE        0.06f // Amplitude do balanço do balão, em radianos
#define BALLOON_MAX_TILT      0.7f  // Inclinação máxima do balão, em radianos

GLint g_time_uniform; // Variável "time" em shader_fragment.glsl: anima o pulso do amarelo do Chuck
GLint g_object_color_uniform; // Variável "object_color_srgb" em shader_fragment.glsl: cor dos objetos sem textura

float     PigRandom(const PigKind& kind, int pig, int k);
void      PigControlPoints(const PigKind& kind, int pig, glm::vec4 P[4]);
glm::vec4 CubicBezier(const glm::vec4 P[4], float t);
glm::vec4 CubicBezierDerivative(const glm::vec4 P[4], float t);
float     PigCurveParameter(const PigKind& kind, int pig, float* dt_dtime, float* phase);
glm::mat4 PigModelMatrix(const PigKind& kind, int pig);
glm::mat4 BalloonModelMatrix(const PigKind& kind, int pig, int balloon);
void      VisiblePigs(const PigKind& kind, int* first, int* last);
void      DrawPigs(bool shadow_pass);
bool      PigCollected(int kind_index, int pig);
float     PointSegmentDistance(glm::vec4 p, glm::vec4 a, glm::vec4 b);
float     SegmentSegmentDistance(glm::vec4 p1, glm::vec4 q1, glm::vec4 p2, glm::vec4 q2);
void      CollectPigs(glm::vec4 previous_position);
void      DrawVirtualObjectGeometry(const char* object_name);

// Variável que controla o tipo de projeção utilizada: perspectiva ou ortográfica.
bool g_UsePerspectiveProjection = true;

// Variável que controla se o texto informativo (velocidades, barra do sol,
// FPS, ...) será mostrado na tela: só enquanto a tecla TAB estiver
// pressionada. Sem ele, a tela mostra apenas a distância percorrida, que é a
// pontuação do jogo (veja TextRendering_ShowDistance()).
bool g_ShowInfoText = false;

// Posição e tamanho da janela antes de entrar em tela cheia, para que ela
// volte ao mesmo lugar ao sair. Veja ToggleFullscreen().
int g_WindowedX = 0, g_WindowedY = 0, g_WindowedWidth = 800, g_WindowedHeight = 600;

void ToggleFullscreen(GLFWwindow* window);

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
    LoadTextureImage("../../data/pig_texture.png");            // TextureImage3
    LoadTextureImage("../../data/leonard_texture.png");        // TextureImage4
    LoadTextureImage("../../data/chuck_texture.png");          // TextureImage5
    LoadTextureImage("../../data/bomb_texture.png");           // TextureImage6

    // Construímos a representação de objetos geométricos através de malhas de triângulos
    ObjModel redmodel("../../data/red.obj");
    ComputeNormals(&redmodel);
    BuildTrianglesAndAddToVirtualScene(&redmodel);

    ObjModel pigmodel("../../data/pig.obj");
    ComputeNormals(&pigmodel);
    BuildTrianglesAndAddToVirtualScene(&pigmodel);

    ObjModel bigpigmodel("../../data/leonard.obj");
    ComputeNormals(&bigpigmodel);
    BuildTrianglesAndAddToVirtualScene(&bigpigmodel);

    ObjModel chuckmodel("../../data/chuck.obj");
    ComputeNormals(&chuckmodel);
    BuildTrianglesAndAddToVirtualScene(&chuckmodel);

    ObjModel bombmodel("../../data/bomb.obj");
    ComputeNormals(&bombmodel);
    BuildTrianglesAndAddToVirtualScene(&bombmodel);

    ObjModel balloonmodel("../../data/balloon.obj"); // Dois objetos: "balloon" e "balloon_string"
    ComputeNormals(&balloonmodel);
    BuildTrianglesAndAddToVirtualScene(&balloonmodel);


    ObjModel planemodel("../../data/plane.obj");
    ComputeNormals(&planemodel);
    BuildTrianglesAndAddToVirtualScene(&planemodel);

    ObjModel spheremodel("../../data/sphere.obj"); // Usada para desenhar o sol
    ComputeNormals(&spheremodel);
    BuildTrianglesAndAddToVirtualScene(&spheremodel);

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
    TextRendering_LoadDisplayFont("../../data/feast_of_flesh.ttf");

    // Inicializamos o áudio: um efeito sonoro por tipo de coletável (o slot
    // de cada som é o índice do tipo em g_PigKinds) e a música de fundo.
    if (Audio_Init())
    {
        Audio_LoadSound(SMALL_PIG, "../../data/sounds/small_pig.mp3");
        Audio_LoadSound(BIG_PIG,   "../../data/sounds/big_pig.mp3");
        Audio_LoadSound(CHUCK,     "../../data/sounds/chuck.mp3");
        Audio_LoadSound(BOMB,      "../../data/sounds/bomb.mp3");
        Audio_PlayMusic("../../data/sounds/music.mp3", MUSIC_VOLUME);
    }

    // Criamos o framebuffer e a textura do shadow map.
    ShadowMap_Init();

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

        // Avançamos o jogador e o sol de acordo com o tempo decorrido desde o
        // quadro anterior, de forma que a velocidade não dependa da taxa de
        // quadros.
        float current_time = (float)glfwGetTime();
        float delta_t = current_time - previous_time;
        previous_time = current_time;
        // Após o pôr do sol (fim de jogo), a simulação fica congelada até o
        // jogador pressionar R. A cena continua sendo desenhada, e a câmera
        // continua respondendo ao mouse. Com o jogo pausado, a simulação
        // também fica congelada.
        if (!g_GameOver && !g_Paused)
        {
            glm::vec4 previous_position = glm::vec4(g_PlayerX, g_PlayerY, g_PlayerZ, 1.0f);
            UpdatePlayer(delta_t);
            UpdatePlayerOrientation(delta_t);
            UpdateDirtParticles(delta_t);
            g_CollectibleTime += delta_t;
            g_ElapsedTime     += delta_t;
            CollectPigs(previous_position);

            // Se o jogador acabou de cair da faixa, o jogo já acabou neste
            // quadro, e o sol não deve mais se mover (nem trocar a mensagem).
            if (!g_GameOver)
                UpdateSun(delta_t);
        }
        UpdateMusic(delta_t);

        // As cores do céu e da luz dependem da altura do sol (veja SunColors()).
        glm::vec3 sky_color, sun_color;
        float light_intensity;
        SunColors(&sky_color, &sun_color, &light_intensity);

        // Definimos a cor do "fundo" do framebuffer como a cor do céu.  Tal cor é
        // definida como coeficientes RGBA: Red, Green, Blue, Alpha; isto é:
        // Vermelho, Verde, Azul, Alpha (valor de transparência).
        // Conversaremos sobre sistemas de cores nas aulas de Modelos de Iluminação.
        glClearColor(sky_color.r, sky_color.g, sky_color.b, 1.0f);

        // "Pintamos" todos os pixels do framebuffer com a cor definida acima,
        // e também resetamos todos os pixels do Z-buffer (depth buffer).
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Pedimos para a GPU utilizar o programa de GPU criado acima (contendo
        // os shaders de vértice e fragmentos).
        glUseProgram(g_GpuProgramID);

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

        if (g_Paused)
        {
            // Jogo pausado: usamos a câmera livre no lugar da câmera de seguir.
            UpdateFreeCamera(window, delta_t, player_position);
            camera_position_c  = g_FreeCameraPosition;
            camera_view_vector = FreeCameraDirection();
        }
        else if (g_CameraResumeBlend > 0.0f)
        {
            // Logo após continuar o jogo, a câmera volta suavemente da posição
            // da câmera livre para trás do jogador. Interpolamos a posição da
            // câmera e o ponto para onde ela olha entre as duas câmeras. O
            // ponto da câmera livre fica à frente dela, na direção de visão.
            // O peso s começa em 1 (só a câmera livre) e cai até 0 (só a câmera
            // de seguir) em CAMERA_RESUME_TIME segundos, com smoothstep()
            // para que a câmera comece e termine o movimento devagar.
            g_CameraResumeBlend = std::max(0.0f, g_CameraResumeBlend - delta_t / CAMERA_RESUME_TIME);
            float b = g_CameraResumeBlend;
            float s = b * b * (3.0f - 2.0f * b);

            glm::vec4 free_lookat = g_FreeCameraPosition + FreeCameraDirection() * g_CameraDistance;
            glm::vec4 position = camera_position_c + (g_FreeCameraPosition - camera_position_c) * s;
            glm::vec4 lookat   = camera_lookat_l   + (free_lookat          - camera_lookat_l)   * s;

            camera_position_c  = position;
            camera_view_vector = lookat - position;
        }

        // Guardamos a câmera deste quadro: se o jogo for pausado, a câmera
        // livre começa daqui (veja EnterPause()).
        g_LastCameraPosition = camera_position_c;
        g_LastCameraView     = camera_view_vector;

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
            //
            // O FOV aumenta com a velocidade do jogador: em alta velocidade,
            // a câmera mostra mais da cena, e os objetos próximos parecem
            // passar mais rápido pelas bordas da tela. O valor desejado vai do
            // FOV mínimo ao máximo conforme a velocidade vai de
            // CAMERA_FOV_SPEED_MIN a CAMERA_FOV_SPEED_MAX, com uma curva
            // suave (smoothstep) nas pontas. O FOV usado se aproxima dele
            // exponencialmente, para que uma mudança brusca de velocidade
            // (um pouso, um porco coletado) não cause um salto na imagem.
            float speed_fraction = (g_PlayerSpeed - CAMERA_FOV_SPEED_MIN) / (CAMERA_FOV_SPEED_MAX - CAMERA_FOV_SPEED_MIN);
            speed_fraction = std::max(0.0f, std::min(1.0f, speed_fraction));
            speed_fraction = speed_fraction * speed_fraction * (3.0f - 2.0f * speed_fraction);
            float target_fov = CAMERA_FOV_MIN + (CAMERA_FOV_MAX - CAMERA_FOV_MIN) * speed_fraction;
            g_CameraFieldOfView += (target_fov - g_CameraFieldOfView) * std::min(1.0f, CAMERA_FOV_RATE * delta_t);

            projection = Matrix_Perspective(g_CameraFieldOfView, g_ScreenRatio, nearplane, farplane);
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

        // Primeira passada: desenhamos o shadow map, vendo a cena do sol. A
        // região coberta é centrada um pouco à frente do jogador, para onde
        // a câmera olha. Depois voltamos ao programa de GPU principal.
        glm::vec4 sun_direction = SunDirection();
        glm::vec4 shadow_center = player_position + glm::vec4(SHADOW_FORWARD_OFFSET, 0.0f, 0.0f, 0.0f);
        glm::mat4 light_space_matrix = ComputeLightSpaceMatrix(shadow_center, sun_direction);
        DrawShadowMap(window, light_space_matrix);
        glUseProgram(g_GpuProgramID);

        // Enviamos para a GPU a matriz do sol, usada para encontrar cada
        // fragmento no shadow map. Veja "shader_fragment.glsl".
        glUniformMatrix4fv(g_light_space_uniform, 1 , GL_FALSE , glm::value_ptr(light_space_matrix));

        // Enviamos as matrizes "view" e "projection" para a placa de vídeo
        // (GPU). Veja o arquivo "shader_vertex.glsl", onde estas são
        // efetivamente aplicadas em todos os pontos.
        glUniformMatrix4fv(g_view_uniform       , 1 , GL_FALSE , glm::value_ptr(view));
        glUniformMatrix4fv(g_projection_uniform , 1 , GL_FALSE , glm::value_ptr(projection));

        #define RED     0
        #define BUNNY   1
        #define PLANE   2
        #define TERRAIN 3
        #define SUN     4
        #define ZZZ     5
        #define PIG     6
        #define BALLOON 7
        #define BIG_PIG_OBJECT 8
        #define OCEAN   9
        #define CHUCK_OBJECT 10
        #define BOMB_OBJECT  11
        #define SPEED_GLOW   12

        // Enviamos para a GPU a direção da luz do sol e as cores que
        // dependem da sua altura. Veja "shader_fragment.glsl".
        glUniform4f(g_light_direction_uniform, sun_direction.x, sun_direction.y, sun_direction.z, 0.0f);
        glUniform3f(g_sun_color_uniform, sun_color.r, sun_color.g, sun_color.b);
        glUniform1f(g_light_intensity_uniform, light_intensity);
        glUniform3f(g_sky_color_uniform, sky_color.r, sky_color.g, sky_color.b);

        // Desenhamos o sol. Como o jogador avança indefinidamente em +x, um
        // sol parado no mundo seria alcançado e ultrapassado. Por isso ele é
        // posicionado em relação à câmera, a uma distância fixa na direção da
        // luz, como se estivesse infinitamente longe: ele não muda de tamanho
        // nem de posição na tela quando a câmera se desloca, só quando gira.
        // Ele é desenhado antes de todos os outros objetos e sem escrever no
        // Z-buffer, para que fique sempre atrás deles (o terreno ao longe o
        // encobre, como um morro no horizonte). Na projeção ortográfica não
        // há sensação de distância, então ele não é desenhado.
        if (g_UsePerspectiveProjection)
        {
            glm::vec4 sun_position = camera_position_c + SUN_DISTANCE * sun_direction;
            model = Matrix_Translate(sun_position.x, sun_position.y, sun_position.z)
                  * Matrix_Scale(SUN_DRAW_RADIUS, SUN_DRAW_RADIUS, SUN_DRAW_RADIUS);
            glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
            glUniform1i(g_object_id_uniform, SUN);
            glDepthMask(GL_FALSE);
            DrawVirtualObject("the_sphere");
            glDepthMask(GL_TRUE);
        }

        // Desenhamos o modelo do jogador (veja PlayerModelMatrix()).
        model = PlayerModelMatrix();
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, RED);
        DrawVirtualObject("red");

        // Desenhamos os porcos próximos do jogador, com seus balões
        DrawPigs(false);

        // Desenhamos o terreno. Seus vértices já estão em coordenadas
        // globais, então a matriz de modelagem é a identidade.
        model = Matrix_Identity();
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, TERRAIN);
        Terrain_Draw();

        // Desenhamos o oceano: o plano "the_plane" (quadrado de lado 2 no
        // plano XZ, com normal +y) escalado e posicionado na altura
        // OCEAN_LEVEL, centrado no jogador para que nunca acabe. Suas bordas
        // ficam além da neblina, então não são vistas.
        model = Matrix_Translate(g_PlayerX, OCEAN_LEVEL, g_PlayerZ)
              * Matrix_Scale(OCEAN_HALF_SIZE, 1.0f, OCEAN_HALF_SIZE);
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1i(g_object_id_uniform, OCEAN);
        DrawVirtualObject("the_plane");

        // Desenhamos as letras Z do jogador dormindo. Por serem
        // transparentes, elas são desenhadas depois de todos os objetos opacos.
        if (g_PlayerSleeping)
            DrawSleepingZs(view, player_position);

        // Desenhamos as partículas de terra do dash no chão, também
        // transparentes.
        DrawDirtParticles(view);

        // Desenhamos o amarelo nos cantos da tela durante o efeito do Chuck,
        // por cima de toda a cena. Por último, pois troca as matrizes view e
        // projection pela identidade.
        DrawSpeedGlow();

        // Desenhamos o indicador da posição do sol no canto superior
        // esquerdo. Também usa matrizes view e projection identidade.
        DrawSunHUD(window);

        // Imprimimos na tela os ângulos de Euler que controlam a rotação do
        // terceiro cubo.
        TextRendering_ShowEulerAngles(window);

        // Imprimimos na informação sobre a matriz de projeção sendo utilizada.
        TextRendering_ShowProjection(window);

        // Imprimimos na tela a velocidade atual do jogador.
        TextRendering_ShowPlayerSpeed(window);

        // Imprimimos no centro inferior da tela a posição do sol.
        TextRendering_ShowSunPosition(window);

        // Imprimimos no centro superior da tela a distância percorrida, a
        // pontuação do jogo.
        TextRendering_ShowDistance(window);

        // Imprimimos no canto superior direito o tempo de partida.
        TextRendering_ShowClock(window);

        // Na tela de fim de jogo, imprimimos a mensagem no centro da tela.
        if (g_GameOver)
            TextRendering_ShowGameOver(window);

        // Na tela de pause, imprimimos o título e os controles.
        if (g_Paused)
            TextRendering_ShowPause(window);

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
    Audio_Shutdown();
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

    // Efeitos do Chuck e do Bomb
    UpdatePowerUps(delta_t);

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

    // O jogador caiu da faixa e tocou o oceano: o jogo acaba, com a mesma tela de fim de jogo
    // do pôr do sol, mas com outra mensagem. A simulação congela até o
    // jogador pressionar R, que reinicia com um terreno novo.
    if (g_PlayerY - g_PlayerRadius < OCEAN_LEVEL)
    {
        g_GameOver = true;
        g_GameOverMessage = "Tomou banho";
        g_PlayerSleeping  = false;
    }
}

// Reinicia a simulação: gera um terreno novo, com a próxima semente, e
// coloca o jogador de volta no início, parado na velocidade mínima e com o
// rumo em +x. A câmera volta para trás do jogador.
// Ajusta a música de acordo com a velocidade do jogador: mais devagar quando
// ele está lento, normal quando ele está rápido. O nível é
// suavizado para que pequenas oscilações de velocidade não sejam audíveis.
void UpdateMusic(float delta_t)
{
    float target = (g_PlayerSpeed - PLAYER_MIN_SPEED) / (MUSIC_FULL_PLAYER_SPEED - PLAYER_MIN_SPEED);
    target = std::max(0.0f, std::min(target, 1.0f));

    g_MusicLevel += (target - g_MusicLevel) * (1.0f - expf(-MUSIC_SMOOTHING_RATE * delta_t));

    float rate = MUSIC_MIN_RATE + (1.0f - MUSIC_MIN_RATE) * g_MusicLevel;
    Audio_SetMusicSpeed(rate);
}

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

    g_SunAngle = SUN_START_ANGLE;
    g_SunPreviousPlayerX = g_PlayerX; // O jogador voltou ao início: isso não conta como recuo
    g_DistanceTraveled   = 0.0f;
    g_ElapsedTime        = 0.0f;      // A dificuldade e o relógio também voltam ao início
    g_GameOver           = false;
    g_PlayerSleeping     = false;
    g_CollectedPigs.clear();             // Os porcos voltam a aparecer
    g_ChuckTimeLeft = 0.0f;              // Os efeitos especiais acabam
    g_PlayerMinSpeed = PLAYER_MIN_SPEED;
    g_BombTimeLeft  = 0.0f;
    g_PlayerRadius  = PLAYER_BASE_RADIUS;
    g_DirtParticles.clear();
}

// Taxa com que o sol avança para oeste, em radianos por segundo. Cresce
// linearmente com o tempo de partida, de SUN_START_TIME_RATE até
// SUN_MAX_TIME_RATE, e fica constante depois de SUN_RAMP_TIME segundos.
float SunTimeRate()
{
    float progress = std::min(1.0f, g_ElapsedTime / SUN_RAMP_TIME);
    return SUN_START_TIME_RATE + (SUN_MAX_TIME_RATE - SUN_START_TIME_RATE) * progress;
}

// Matriz de modelagem do jogador. As colunas da parte de rotação da matriz
// são as imagens dos eixos do modelo: +x (frente do modelo) vai para
// g_PlayerForward, +y (topo) vai para g_PlayerUp e +z (direita) vai para o
// produto vetorial dos dois. Veja a mudança de coordenadas nos slides do
// documento Aula_08_Sistemas_de_Coordenadas.pdf. O modelo tem raio 1, como a
// esfera de colisão de raio g_PlayerRadius. Usada tanto na passada normal
// quanto na passada de sombras, para que a sombra coincida com o objeto.
glm::mat4 PlayerModelMatrix()
{
    glm::vec4 f = g_PlayerForward;
    glm::vec4 u = g_PlayerUp;
    glm::vec4 w = crossproduct(f, u);
    return Matrix(
               f.x , u.x , w.x , g_PlayerX ,
               f.y , u.y , w.y , g_PlayerY ,
               f.z , u.z , w.z , g_PlayerZ ,
               0.0f, 0.0f, 0.0f, 1.0f
           )
         * Matrix_Scale(g_PlayerRadius, g_PlayerRadius, g_PlayerRadius);
}

// Número pseudoaleatório em [0,1], porém determinístico, associado ao porco
// "pig" do tipo "kind" e à semente do terreno. "k" diferencia os sorteios de
// cada propriedade do porco (posição, direção, altura, ...).
float PigRandom(const PigKind& kind, int pig, int k)
{
    unsigned int h = (unsigned int)pig * 2654435761u + (unsigned int)k * 2246822519u
                   + g_TerrainSeed * 3266489917u + kind.layer * 668265263u;
    h = (h ^ (h >> 15)) * 2246822519u;
    h = (h ^ (h >> 13)) * 3266489917u;
    h = h ^ (h >> 16);
    return (h & 0xFFFF) / 65535.0f;
}

// Curva de Bézier cúbica: B(t) = (1-t)³P0 + 3t(1-t)²P1 + 3t²(1-t)P2 + t³P3.
// Veja o documento Aula_16_Curvas_e_Superficies.pdf.
glm::vec4 CubicBezier(const glm::vec4 P[4], float t)
{
    float s = 1.0f - t;
    return s*s*s*P[0] + 3.0f*t*s*s*P[1] + 3.0f*t*t*s*P[2] + t*t*t*P[3];
}

// Derivada da curva de Bézier cúbica em relação a t, que dá a direção
// tangente à curva: B'(t) = 3(1-t)²(P1-P0) + 6t(1-t)(P2-P1) + 3t²(P3-P2).
glm::vec4 CubicBezierDerivative(const glm::vec4 P[4], float t)
{
    float s = 1.0f - t;
    return 3.0f*s*s*(P[1]-P[0]) + 6.0f*t*s*(P[2]-P[1]) + 3.0f*t*t*(P[3]-P[2]);
}

// Pontos de controle da curva de Bézier cúbica do porco "pig" do tipo "kind".
//
// As pontas P0 e P3 ficam a "curve_length" de distância uma da outra, em uma
// direção horizontal sorteada, ao redor de um centro sorteado dentro da vaga
// do porco. P1 e P2 ficam a 1/3 e a 2/3 do caminho entre elas, deslocados
// lateralmente por valores sorteados: é isso que encurva a trajetória. Como
// uma curva de Bézier fica sempre dentro do fecho convexo dos seus pontos de
// controle, mantendo os quatro dentro da faixa, a curva inteira fica dentro
// dela.
//
// Cada ponto de controle fica a uma altura sorteada acima do terreno
// embaixo dele. Mesmo assim, entre os pontos o terreno pode subir (um morro
// no meio do caminho). Por isso amostramos a curva, medimos a menor folga
// entre o porco e o terreno, e, se ela for menor que "min_clearance",
// elevamos os quatro pontos igualmente. Isso eleva a curva inteira, pois
// deslocar todos os pontos de controle desloca a curva do mesmo tanto.
void PigControlPoints(const PigKind& kind, int pig, glm::vec4 P[4])
{
    float half_width = TerrainHalfWidth() - PIG_EDGE_MARGIN;
    float L = kind.curve_length;

    float center_x = kind.spacing * (pig + 0.5f*(PigRandom(kind, pig, 0) - 0.5f));
    float center_z = (2.0f*PigRandom(kind, pig, 1) - 1.0f) * (half_width - L);
    float angle    = 2.0f * 3.141592f * PigRandom(kind, pig, 2);

    glm::vec4 center = glm::vec4(center_x, 0.0f, center_z, 1.0f);
    glm::vec4 chord  = glm::vec4(cosf(angle), 0.0f, sinf(angle), 0.0f); // Direção de P0 para P3
    glm::vec4 side   = glm::vec4(-chord.z, 0.0f, chord.x, 0.0f);        // Direção lateral, perpendicular

    P[0] = center - chord * (L/2.0f);
    P[3] = center + chord * (L/2.0f);
    P[1] = P[0] + chord * (L/3.0f) + side * ((2.0f*PigRandom(kind, pig, 3) - 1.0f) * L/2.0f);
    P[2] = P[3] - chord * (L/3.0f) + side * ((2.0f*PigRandom(kind, pig, 4) - 1.0f) * L/2.0f);

    for (int k = 0; k < 4; ++k)
    {
        float hover = kind.min_hover + (kind.max_hover - kind.min_hover) * PigRandom(kind, pig, 5 + k);
        P[k].y = TerrainHeight(P[k].x, P[k].z) + kind.radius + hover;
    }

    float min_clearance = 1e9f;
    for (int i = 0; i <= 24; ++i)
    {
        glm::vec4 b = CubicBezier(P, i / 24.0f);
        min_clearance = std::min(min_clearance, b.y - kind.radius - TerrainHeight(b.x, b.z));
    }
    if (min_clearance < kind.min_clearance)
        for (int k = 0; k < 4; ++k)
            P[k].y += kind.min_clearance - min_clearance;
}

// Parâmetro t da curva do porco no instante atual. O parâmetro varia com o
// tempo como t = (1 - cos(fase))/2: vai de 0 a 1 e volta a 0 a cada período.
// Também retorna a fase e dt/dtempo, a taxa de variação de t, usada para obter
// a velocidade do porco: v = B'(t) * dt/dtempo.
float PigCurveParameter(const PigKind& kind, int pig, float* dt_dtime, float* phase)
{
    float period = kind.min_period + (kind.max_period - kind.min_period) * PigRandom(kind, pig, 9);
    *phase    = 2.0f * 3.141592f * (g_CollectibleTime / period + PigRandom(kind, pig, 10));
    *dt_dtime = 0.5f * sinf(*phase) * 2.0f * 3.141592f / period;
    return 0.5f - 0.5f * cosf(*phase);
}

// Matriz de modelagem do porco, que vai e volta ao longo da sua curva.
//
// Como dt/dtempo é proporcional a sen(fase), a velocidade diminui suavemente
// até zero nas pontas da curva, onde o porco dá a volta.
//
// O porco olha na direção em que se move: a tangente à curva, B'(t), quando
// t cresce, ou a oposta, quando t decresce. Nas pontas o sentido se inverte;
// para que o porco não vire de uma vez, sua direção horizontal gira 180
// graus gradualmente enquanto sen(fase) está perto de zero, e a inclinação
// (subindo ou descendo a curva) passa por zero no meio da virada.
glm::mat4 PigModelMatrix(const PigKind& kind, int pig)
{
    glm::vec4 P[4];
    PigControlPoints(kind, pig, P);

    float dt_dtime, phase;
    float t = PigCurveParameter(kind, pig, &dt_dtime, &phase);

    // Sentido do movimento, suavizado: +1 quando t cresce, -1 quando t
    // decresce, e passando por 0 nas pontas da curva.
    float x = std::max(-1.0f, std::min(1.0f, sinf(phase) / PIG_TURN_WIDTH));
    float direction = x * (1.5f - 0.5f*x*x); // Suaviza o início e o fim da virada

    glm::vec4 position = CubicBezier(P, t);
    glm::vec4 tangent  = CubicBezierDerivative(P, t);

    // Direção horizontal da tangente, girada em torno do eixo y por um
    // ângulo que vai de 0 (indo) a 180 graus (voltando).
    float horizontal = sqrtf(tangent.x*tangent.x + tangent.z*tangent.z);
    float hx = tangent.x / horizontal;
    float hz = tangent.z / horizontal;
    float turn = 0.5f * 3.141592f * (1.0f - direction);
    float fx =  hx*cosf(turn) + hz*sinf(turn);
    float fz = -hx*sinf(turn) + hz*cosf(turn);

    // Inclinação da tangente, invertida quando o porco volta pela curva
    float pitch = atanf(tangent.y / horizontal) * direction;

    glm::vec4 forward = glm::vec4(cosf(pitch)*fx, sinf(pitch), cosf(pitch)*fz, 0.0f);
    glm::vec4 right   = crossproduct(forward, glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));
    right = right / norm(right);
    glm::vec4 up = crossproduct(right, forward);

    // Como na matriz do jogador, as colunas da rotação são as imagens dos
    // eixos do modelo: +x (frente) vai para forward, +y (topo) para up e
    // +z para o produto vetorial dos dois.
    glm::vec4 w = crossproduct(forward, up);
    return Matrix(
               forward.x , up.x , w.x , position.x ,
               forward.y , up.y , w.y , position.y ,
               forward.z , up.z , w.z , position.z ,
               0.0f      , 0.0f , 0.0f, 1.0f
           )
         * Matrix_Scale(kind.radius, kind.radius, kind.radius);
}

// Matriz de modelagem do balão número "balloon" do porco.
//
// Os balões ficam presos em cima do porco, mas não giram com ele: seu eixo
// vertical parte do eixo y global e se inclina um pouco. A inclinação tem
// três partes:
//   - quando há mais de um balão, cada um se abre para fora, em direções
//     igualmente espaçadas ao redor do ponto onde os fios se prendem, para
//     que não fiquem um dentro do outro;
//   - o arrasto do ar, que empurra o topo do balão para trás,
//     proporcionalmente à velocidade horizontal do porco;
//   - um balanço lento, diferente para cada balão, para que ele não pareça
//     rígido.
// O resultado é um vetor horizontal d (a direção e o tamanho da inclinação,
// em radianos). Girar em torno do eixo y × d inclina o topo do balão na
// direção de d (regra da mão direita; veja Matrix_Rotate()).
glm::mat4 BalloonModelMatrix(const PigKind& kind, int pig, int balloon)
{
    // Ponto onde os fios se prendem: em cima do porco, nas coordenadas do modelo
    glm::vec4 attach = PigModelMatrix(kind, pig) * glm::vec4(0.0f, kind.balloon_attach, 0.0f, 1.0f);

    glm::vec4 P[4];
    PigControlPoints(kind, pig, P);
    float dt_dtime, phase;
    float t = PigCurveParameter(kind, pig, &dt_dtime, &phase);
    glm::vec4 velocity = CubicBezierDerivative(P, t) * dt_dtime;

    float splay_angle = 2.0f * 3.141592f * ((float)balloon / kind.balloon_count + PigRandom(kind, pig, 11));
    float splay = (kind.balloon_count > 1) ? kind.balloon_splay : 0.0f;

    float wobble_x = BALLOON_WOBBLE * sinf(1.3f*g_CollectibleTime + 6.0f*PigRandom(kind, pig, 12 + 2*balloon));
    float wobble_z = BALLOON_WOBBLE * sinf(1.1f*g_CollectibleTime + 6.0f*PigRandom(kind, pig, 13 + 2*balloon));

    glm::vec4 tilt = glm::vec4(splay*cosf(splay_angle) - velocity.x*BALLOON_DRAG + wobble_x, 0.0f,
                               splay*sinf(splay_angle) - velocity.z*BALLOON_DRAG + wobble_z, 0.0f);

    glm::mat4 model = Matrix_Translate(attach.x, attach.y, attach.z);
    float angle = norm(tilt);
    if (angle > 1e-4f)
    {
        glm::vec4 axis = crossproduct(glm::vec4(0.0f, 1.0f, 0.0f, 0.0f), tilt);
        model = model * Matrix_Rotate(std::min(angle, BALLOON_MAX_TILT), axis);
    }
    return model * Matrix_Scale(kind.balloon_scale, kind.balloon_scale, kind.balloon_scale);
}

// Intervalo de porcos do tipo "kind" (números das vagas) próximos do
// jogador, que devem ser desenhados.
void VisiblePigs(const PigKind& kind, int* first, int* last)
{
    *first = (int)floorf((g_PlayerX - PIGS_BEHIND) / kind.spacing);
    *last  = (int)floorf((g_PlayerX + PIGS_AHEAD) / kind.spacing);
}

// Indica se o porco da vaga "pig", do tipo de índice "kind_index", já foi
// coletado nesta partida.
bool PigCollected(int kind_index, int pig)
{
    return g_CollectedPigs.count(std::make_pair(kind_index, pig)) > 0;
}

// Distância do ponto p ao segmento de reta de a até b: projetamos p na reta,
// limitamos a projeção ao segmento e medimos a distância até esse ponto.
float PointSegmentDistance(glm::vec4 p, glm::vec4 a, glm::vec4 b)
{
    glm::vec4 ab = b - a;
    float length2 = dotproduct(ab, ab);
    float t = (length2 > 0.0f) ? std::max(0.0f, std::min(1.0f, dotproduct(p - a, ab) / length2)) : 0.0f;
    return norm(p - (a + ab * t));
}

// Menor distância entre os segmentos p1q1 e p2q2. Escrevemos os pontos dos
// segmentos como p1 + s*d1 e p2 + t*d2, com s e t em [0,1], e minimizamos a
// distância entre eles: primeiro sem limites (sistema linear 2x2), depois
// limitando s e t ao intervalo e recalculando o outro parâmetro.
float SegmentSegmentDistance(glm::vec4 p1, glm::vec4 q1, glm::vec4 p2, glm::vec4 q2)
{
    const float eps = 1e-8f;
    glm::vec4 d1 = q1 - p1;
    glm::vec4 d2 = q2 - p2;
    glm::vec4 r  = p1 - p2;
    float a = dotproduct(d1, d1);
    float e = dotproduct(d2, d2);
    float f = dotproduct(d2, r);
    float s, t;

    if (a <= eps && e <= eps)
        return norm(r);

    if (a <= eps)
    {
        s = 0.0f;
        t = std::max(0.0f, std::min(1.0f, f / e));
    }
    else
    {
        float c = dotproduct(d1, r);
        if (e <= eps)
        {
            t = 0.0f;
            s = std::max(0.0f, std::min(1.0f, -c / a));
        }
        else
        {
            float b = dotproduct(d1, d2);
            float denom = a*e - b*b; // zero quando os segmentos são paralelos
            s = (denom > eps) ? std::max(0.0f, std::min(1.0f, (b*f - c*e) / denom)) : 0.0f;
            t = (b*s + f) / e;
            if (t < 0.0f)
            {
                t = 0.0f;
                s = std::max(0.0f, std::min(1.0f, -c / a));
            }
            else if (t > 1.0f)
            {
                t = 1.0f;
                s = std::max(0.0f, std::min(1.0f, (b - c) / a));
            }
        }
    }

    return norm((p1 + d1*s) - (p2 + d2*t));
}

// Coleta os porcos que o jogador tocou neste quadro: o próprio porco ou um
// dos seus balões (corpo ou fio). O porco some e o jogador ganha velocidade.
//
// O jogador e as partes do porco são tratados como esferas: há colisão
// quando a distância entre os centros é menor que a soma dos raios. Em vez de
// testar só a posição atual do jogador, testamos o segmento percorrido por
// ele desde o quadro anterior: em alta velocidade o jogador anda quase meia
// unidade por quadro, e poderia atravessar um porco sem nunca estar dentro
// dele em um quadro.
//
// A velocidade ganha vai para a velocidade ao longo do terreno, se o jogador
// está no chão, ou para a componente horizontal da velocidade, se está no ar
// (veja UpdatePlayerOnGround() e UpdatePlayerInAir()).
void CollectPigs(glm::vec4 previous_position)
{
    glm::vec4 position = glm::vec4(g_PlayerX, g_PlayerY, g_PlayerZ, 1.0f);

    for (int k = 0; k < NUM_PIG_KINDS; ++k)
    {
        const PigKind& kind = g_PigKinds[k];
        int first, last;
        VisiblePigs(kind, &first, &last);

        for (int pig = first; pig <= last; ++pig)
        {
            if (PigCollected(k, pig))
                continue;

            glm::vec4 pig_center = PigModelMatrix(kind, pig) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
            bool hit = PointSegmentDistance(pig_center, previous_position, position)
                     < g_PlayerRadius + PIG_HIT_FRACTION * kind.radius;

            for (int balloon = 0; balloon < kind.balloon_count && !hit; ++balloon)
            {
                // O balão inteiro, fio e corpo, é uma cápsula: o segmento que
                // vai do ponto onde o fio se prende até o centro do corpo,
                // engrossado pelo raio do corpo. Assim, encostar no fio
                // conta tanto quanto encostar no balão.
                glm::mat4 balloon_model  = BalloonModelMatrix(kind, pig, balloon);
                glm::vec4 string_bottom  = balloon_model * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
                glm::vec4 balloon_center = balloon_model * glm::vec4(0.0f, BALLOON_BODY_CENTER, 0.0f, 1.0f);
                hit = SegmentSegmentDistance(string_bottom, balloon_center, previous_position, position)
                    < g_PlayerRadius + BALLOON_HIT_RADIUS * kind.balloon_scale;
            }

            if (!hit)
                continue;

            g_CollectedPigs.insert(std::make_pair(k, pig));
            Audio_PlaySound(k);

            // Velocidade no momento da coleta: ao longo do terreno, no chão,
            // ou horizontal, no ar (as mesmas limitadas pela velocidade base)
            float speed_at_collection = g_PlayerOnGround ? g_PlayerSpeed : g_PlayerVH;

            if (g_PlayerOnGround)
                g_PlayerSpeed += kind.speed_boost;
            else
                g_PlayerVH += kind.speed_boost;

            // Efeitos especiais: coletar outro do mesmo tipo reinicia o tempo
            if (kind.effect == EFFECT_SPEED)
            {
                // A base desejada é relativa: a velocidade na coleta mais
                // uma margem (nunca menor que a de um Chuck ainda ativo).
                // A base atual parte da velocidade na coleta, para que o
                // jogador seja empurrado logo, sem esperar ela subir de 3.
                //
                // A margem diminui com a velocidade (retornos decrescentes):
                // é cheia perto da velocidade mínima e zero a partir de
                // CHUCK_NO_GAIN_SPEED. Assim, pegar Chucks em sequência não
                // faz a velocidade crescer sem limite.
                float gain_fraction = 1.0f - speed_at_collection / CHUCK_NO_GAIN_SPEED;
                gain_fraction = std::max(0.0f, std::min(gain_fraction, 1.0f));
                float target = speed_at_collection + CHUCK_SPEED_MARGIN * gain_fraction;
                g_ChuckMinSpeed  = (g_ChuckTimeLeft > 0.0f) ? std::max(g_ChuckMinSpeed, target) : target;
                g_PlayerMinSpeed = std::max(g_PlayerMinSpeed, speed_at_collection);
                g_ChuckTimeLeft  = CHUCK_DURATION;
            }
            else if (kind.effect == EFFECT_BIG)
                g_BombTimeLeft = BOMB_DURATION;
        }
    }
}

// Desenha os porcos próximos do jogador, de todos os tipos, com seus balões.
// Na passada de sombras (veja DrawShadowMap()), usa o programa de GPU das
// sombras, que só precisa da matriz de modelagem e da geometria.
void DrawPigs(bool shadow_pass)
{
    GLint model_uniform = shadow_pass ? g_shadow_model_uniform : g_model_uniform;

    for (int k = 0; k < NUM_PIG_KINDS; ++k)
    {
        const PigKind& kind = g_PigKinds[k];
        int first, last;
        VisiblePigs(kind, &first, &last);

        for (int pig = first; pig <= last; ++pig)
        {
            if (PigCollected(k, pig))
                continue;

            glm::mat4 model = PigModelMatrix(kind, pig);
            glUniformMatrix4fv(model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
            if (shadow_pass)
                DrawVirtualObjectGeometry(kind.model_name);
            else
            {
                glUniform1i(g_object_id_uniform, kind.object_id);
                DrawVirtualObject(kind.model_name);
            }

            // Os balões: o corpo na cor do tipo de porco, e o fio em branco
            for (int balloon = 0; balloon < kind.balloon_count; ++balloon)
            {
                model = BalloonModelMatrix(kind, pig, balloon);
                glUniformMatrix4fv(model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
                if (shadow_pass)
                {
                    DrawVirtualObjectGeometry("balloon");
                    DrawVirtualObjectGeometry("balloon_string");
                }
                else
                {
                    glUniform1i(g_object_id_uniform, 7); // BALLOON
                    glUniform3f(g_object_color_uniform, kind.balloon_color.r, kind.balloon_color.g, kind.balloon_color.b);
                    DrawVirtualObject("balloon");
                    glUniform3f(g_object_color_uniform, 0.92f, 0.92f, 0.90f);
                    DrawVirtualObject("balloon_string");
                }
            }
        }
    }
}

// Cria o shadow map: uma textura de profundidade e um framebuffer que a usa
// como Z-buffer, sem nenhuma textura de cor. Desenhando nesse framebuffer, a
// GPU grava em cada pixel da textura a profundidade do objeto mais próximo
// do sol.
void ShadowMap_Init()
{
    glGenTextures(1, &g_ShadowDepthTexture);
    glActiveTexture(GL_TEXTURE0 + SHADOW_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_2D, g_ShadowDepthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

    // Sem interpolação: cada amostra lê a profundidade de exatamente um
    // pixel. A suavização da borda da sombra é feita no shader, pela média
    // de várias amostras vizinhas (PCF).
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // Fora da região coberta pelo shadow map, a textura devolve a cor da
    // borda: profundidade 1, a máxima. Assim nada fora dela fica na sombra.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border_color[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border_color);

    glGenFramebuffers(1, &g_ShadowFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, g_ShadowFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, g_ShadowDepthTexture, 0);
    glDrawBuffer(GL_NONE); // Não há textura de cor para desenhar
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        fprintf(stderr, "ERROR: Framebuffer do shadow map incompleto.\n");
        std::exit(EXIT_FAILURE);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0); // Voltamos a desenhar na janela
}

// Computa a matriz que leva um ponto em coordenadas globais para as
// coordenadas do shadow map: light_space_matrix = Projeção * View, como na
// câmera normal, mas vista do sol.
//  - View: uma câmera que olha na direção dos raios do sol (-sun_direction),
//    com o vetor "up" no eixo y. Ela fica na origem; a posição da região é
//    escolhida na projeção, abaixo. Como o sol nunca está exatamente no pico
//    (veja SUN_TILT_Z), "up" e a direção de visão nunca são paralelos.
//  - Projeção: ortográfica, porque os raios do sol são paralelos. A caixa de
//    visão é um quadrado de lado 2*SHADOW_HALF_SIZE em volta de "center" e
//    vai de SHADOW_DEPTH_RANGE antes até SHADOW_DEPTH_RANGE depois dele,
//    na direção da luz.
// O centro da caixa é arredondado para um múltiplo do tamanho de um pixel do
// shadow map. Sem isso, como a caixa acompanha o jogador, as bordas das
// sombras "tremeriam" a cada quadro, pois cada objeto cairia em uma posição
// diferente dentro dos pixels do shadow map.
glm::mat4 ComputeLightSpaceMatrix(glm::vec4 center, glm::vec4 sun_direction)
{
    glm::vec4 origin = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    glm::vec4 up     = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    glm::mat4 view   = Matrix_Camera_View(origin, -sun_direction, up);

    // Centro da região nas coordenadas da câmera do sol.
    glm::vec4 c = view * center;

    float texel = 2.0f * SHADOW_HALF_SIZE / SHADOW_MAP_SIZE;
    float cx = floorf(c.x / texel) * texel;
    float cy = floorf(c.y / texel) * texel;

    // Como na câmera normal, os planos near e far estão no sentido negativo
    // de z (à frente da câmera): o near fica mais perto do sol que o centro,
    // e o far, mais longe.
    glm::mat4 projection = Matrix_Orthographic(
        cx - SHADOW_HALF_SIZE, cx + SHADOW_HALF_SIZE,
        cy - SHADOW_HALF_SIZE, cy + SHADOW_HALF_SIZE,
        c.z + SHADOW_DEPTH_RANGE, c.z - SHADOW_DEPTH_RANGE);

    return projection * view;
}

// Desenha os triângulos de um objeto de g_VirtualScene, como
// DrawVirtualObject(), mas sem enviar as variáveis bbox_min e bbox_max, que
// só existem no programa de GPU principal (o da passada de sombras não as tem).
void DrawVirtualObjectGeometry(const char* object_name)
{
    glBindVertexArray(g_VirtualScene[object_name].vertex_array_object_id);
    glDrawElements(
        g_VirtualScene[object_name].rendering_mode,
        g_VirtualScene[object_name].num_indices,
        GL_UNSIGNED_INT,
        (void*)(g_VirtualScene[object_name].first_index * sizeof(GLuint))
    );
    glBindVertexArray(0);
}

// Primeira passada de cada quadro: desenha no shadow map os objetos que
// projetam sombra (jogador, coelho e terreno, que também faz sombra sobre si
// mesmo: um morro pode encobrir o vale atrás dele). O sol e as letras Z não
// fazem sombra.
//
// Para evitar "shadow acne" (manchas de sombra em superfícies que deveriam
// estar iluminadas, porque cada uma compara sua profundidade com a dela mesma
// guardada com precisão limitada), as profundidades gravadas são empurradas
// um pouco para longe do sol com glPolygonOffset(), mais nas superfícies
// inclinadas em relação à luz. O shader ainda soma um pequeno bias.
void DrawShadowMap(GLFWwindow* window, glm::mat4 light_space_matrix)
{
    glBindFramebuffer(GL_FRAMEBUFFER, g_ShadowFramebuffer);
    glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
    glClear(GL_DEPTH_BUFFER_BIT);

    glUseProgram(g_ShadowGpuProgramID);
    glUniformMatrix4fv(g_shadow_light_space_uniform, 1, GL_FALSE, glm::value_ptr(light_space_matrix));

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);

    glm::mat4 model = PlayerModelMatrix();
    glUniformMatrix4fv(g_shadow_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
    DrawVirtualObjectGeometry("red");

    DrawPigs(true);

    model = Matrix_Identity();
    glUniformMatrix4fv(g_shadow_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
    Terrain_Draw();

    glDisable(GL_POLYGON_OFFSET_FILL);

    // Voltamos a desenhar na janela, com o viewport do tamanho dela.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);
}

// Desenha as letras Z que saem da cabeça do jogador dormindo, como
// billboards: quadrados sempre virados para a câmera.
//
// Usamos o modelo "the_plane": um quadrado de lado 2 no plano XZ, com a
// normal (face da frente) em +y e a coordenada de textura V crescendo em -z.
// A matriz de modelagem leva os eixos do modelo para os eixos da câmera:
//   +x (largura)    -> u, a direita da câmera
//   +y (normal)     -> w, o sentido de onde a câmera olha (de volta para ela)
//   +z              -> -v, para baixo na tela (assim V cresce para cima)
// Os vetores u, v e w são as três primeiras linhas da matriz view (veja
// Matrix_Camera_View() em "matrices.h"). Como (u, w, -v) é uma base
// ortonormal com a mesma orientação de (x, y, z), a face da frente continua
// virada para a câmera, e o backface culling não a descarta.
//
// A animação de cada letra é definida por sua fase t, de 0 a 1, que avança
// com o tempo real desde que o jogador dormiu (a simulação está congelada,
// mas a animação continua, sempre baseada no tempo). Com t, a letra sobe,
// oscila para os lados em uma senoide, cresce e muda de opacidade: aparece
// suavemente no começo e desaparece suavemente no fim do ciclo.
static float SmoothStep(float edge0, float edge1, float x); // Definida mais abaixo, junto com SunColors()

// Atualiza os efeitos especiais dos coletáveis:
//   - Chuck: enquanto o efeito dura, a velocidade base do jogador (o
//     limite inferior da velocidade, g_PlayerMinSpeed) sobe suavemente até
//     g_ChuckMinSpeed: a velocidade na coleta mais CHUCK_SPEED_MARGIN.
//     Como a velocidade nunca fica abaixo da base, o
//     jogador é puxado para cima dela. Quando o efeito acaba, a base volta
//     a PLAYER_MIN_SPEED, e a velocidade cai naturalmente (subidas, etc.).
//     Veja também DrawSpeedGlow().
//   - Bomb: enquanto o efeito dura, o raio desejado do jogador é
//     BOMB_SCALE vezes o normal. O raio atual se aproxima do desejado
//     exponencialmente, para que o jogador cresça e encolha suavemente.
//     Como g_PlayerRadius é usado tanto no desenho quanto em todos os
//     testes de colisão (terreno, paredes, coletáveis), a esfera de colisão
//     cresce na mesma proporção que o modelo.
void UpdatePowerUps(float delta_t)
{
    if (g_ChuckTimeLeft > 0.0f)
    {
        g_PlayerMinSpeed += (g_ChuckMinSpeed - g_PlayerMinSpeed) * (1.0f - expf(-CHUCK_RAMP_RATE * delta_t));
        g_ChuckTimeLeft = std::max(0.0f, g_ChuckTimeLeft - delta_t);
    }
    else
        g_PlayerMinSpeed = PLAYER_MIN_SPEED;

    float target_radius = PLAYER_BASE_RADIUS;
    if (g_BombTimeLeft > 0.0f)
    {
        target_radius = PLAYER_BASE_RADIUS * BOMB_SCALE;
        g_BombTimeLeft = std::max(0.0f, g_BombTimeLeft - delta_t);
    }
    float previous_radius = g_PlayerRadius;
    g_PlayerRadius += (target_radius - g_PlayerRadius) * (1.0f - expf(-BOMB_GROW_RATE * delta_t));

    // No chão, o centro do jogador fica a um raio do ponto de contato: ao
    // mudar o raio, ele sobe ou desce junto, para continuar apoiado no
    // terreno. No ar, o centro fica onde está.
    if (g_PlayerOnGround && g_PlayerRadius != previous_radius)
        PlacePlayerOnGround();
}

// Durante o efeito do Chuck, desenha um degradê amarelo nos quatro cantos
// da tela, por cima de toda a cena. A intensidade diminui no último segundo
// do efeito, para que ele não desapareça de repente.
//
// Usamos o modelo "the_plane" (quadrado de lado 2 no plano XZ) em
// coordenadas da tela: com as matrizes view e projection iguais à
// identidade, a posição dada pela matriz de modelagem já está em NDC, de -1
// a 1. A matriz de modelagem leva o eixo x do modelo para x da tela e o
// eixo z do modelo para -y da tela, então o quadrado cobre a tela inteira.
// O degradê é calculado no Fragment Shader, a partir da posição do
// fragmento no modelo (veja SPEED_GLOW em "shader_fragment.glsl").
void DrawSpeedGlow()
{
    if (g_ChuckTimeLeft <= 0.0f || g_GameOver)
        return;

    float intensity = std::min(1.0f, g_ChuckTimeLeft / CHUCK_GLOW_FADE);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glm::mat4 identity = Matrix_Identity();
    glm::mat4 model = Matrix(
        1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 0.0f, -1.0f, 0.0f,
        0.0f, 1.0f,  0.0f, 0.0f,
        0.0f, 0.0f,  0.0f, 1.0f
    );
    glUniformMatrix4fv(g_view_uniform,       1 , GL_FALSE , glm::value_ptr(identity));
    glUniformMatrix4fv(g_projection_uniform, 1 , GL_FALSE , glm::value_ptr(identity));
    glUniformMatrix4fv(g_model_uniform,      1 , GL_FALSE , glm::value_ptr(model));
    glUniform1i(g_object_id_uniform, 12); // SPEED_GLOW em shader_fragment.glsl
    glUniform1f(g_billboard_alpha_uniform, intensity);
    glUniform1f(g_time_uniform, (float)glfwGetTime());
    DrawVirtualObject("the_plane");

    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

// Desenha o indicador da posição do sol (o "arco do dia") no canto superior
// esquerdo da tela.
//
// Como em DrawSpeedGlow(), as matrizes view e projection são a identidade,
// então a matriz de modelagem leva o quadrado "the_plane" (lado 2, no plano
// XZ) direto para as coordenadas da tela, que vão de -1 a 1. Ela escala o
// quadrado e o translada para o canto, e leva o eixo z do modelo para -y da
// tela (assim a coordenada de textura V cresce para cima). O tamanho é dado
// em pixels e convertido para a tela dividindo pela largura e pela altura da
// janela, separadamente: assim o quadrado fica quadrado na tela, e o arco
// não sai esticado quando a janela não é quadrada.
//
// O alto do quadrado fica na mesma altura do relógio e da distância (veja
// TextRendering_ShowClock()), descendo com eles quando o texto informativo
// está na tela.
void DrawSunHUD(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);

    float half_w = HUD_SUN_SIZE / width;  // Meia largura na tela: (tamanho/2) * (2/largura)
    float half_h = HUD_SUN_SIZE / height; // Meia altura na tela

    float lineheight = TextRendering_LineHeight(window);
    float top_margin = g_ShowInfoText ? 6.0f * lineheight : 0.03f;

    float center_x = -1.0f + HUD_SUN_MARGIN * 2.0f / width + half_w;
    float center_y =  1.0f - top_margin - half_h;

    glm::mat4 identity = Matrix_Identity();
    glm::mat4 model = Matrix(
        half_w, 0.0f,  0.0f   , center_x,
        0.0f  , 0.0f, -half_h , center_y,
        0.0f  , 1.0f,  0.0f   , 0.0f,
        0.0f  , 0.0f,  0.0f   , 1.0f
    );

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUniformMatrix4fv(g_view_uniform,       1 , GL_FALSE , glm::value_ptr(identity));
    glUniformMatrix4fv(g_projection_uniform, 1 , GL_FALSE , glm::value_ptr(identity));
    glUniformMatrix4fv(g_model_uniform,      1 , GL_FALSE , glm::value_ptr(model));
    glUniform1i(g_object_id_uniform, HUD_SUN);
    glUniform1f(g_hud_sun_angle_uniform, g_SunAngle);
    glUniform1f(g_time_uniform, (float)glfwGetTime());
    DrawVirtualObject("the_plane");

    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

// Pausa o jogo e liga a câmera livre. Para que a imagem não salte, a câmera
// livre começa exatamente onde a câmera estava no último quadro: mesma
// posição e mesma direção de visão. Yaw e pitch são obtidos da direção v
// (normalizada), invertendo as fórmulas de FreeCameraDirection():
// v.y = sin(pitch), e (v.x, v.z) = cos(pitch) * (sin(yaw), cos(yaw)).
void EnterPause()
{
    glm::vec4 v = g_LastCameraView / norm(g_LastCameraView);

    g_FreeCameraPosition = g_LastCameraPosition;
    g_FreeCameraPitch    = asinf(std::max(-1.0f, std::min(1.0f, v.y)));
    g_FreeCameraPitch    = std::max(-FREE_CAMERA_MAX_PITCH, std::min(FREE_CAMERA_MAX_PITCH, g_FreeCameraPitch));
    g_FreeCameraYaw      = atan2f(v.x, v.z);

    g_Paused = true;
}

// Continua o jogo. A câmera volta para trás do jogador em
// CAMERA_RESUME_TIME segundos (veja main()). As variáveis da câmera de
// seguir (g_CameraTheta, g_CameraPhi, g_CameraDistance) não são alteradas
// pela câmera livre, então ela volta exatamente para onde estava.
void LeavePause()
{
    g_Paused = false;
    g_CameraResumeBlend = 1.0f;
}

// Direção de visão da câmera livre, um vetor unitário, em coordenadas
// esféricas: yaw é o ângulo no plano XZ a partir do eixo +z, e pitch é o
// ângulo acima desse plano.
glm::vec4 FreeCameraDirection()
{
    return glm::vec4(cosf(g_FreeCameraPitch) * sinf(g_FreeCameraYaw),
                     sinf(g_FreeCameraPitch),
                     cosf(g_FreeCameraPitch) * cosf(g_FreeCameraYaw),
                     0.0f);
}

// Move a câmera livre de acordo com as teclas seguradas:
//   W/S: para frente e para trás, na direção de visão (inclusive para cima ou
//        para baixo, se a câmera estiver inclinada);
//   A/D: para os lados, na direção "direita" da câmera, d × up;
//   Espaço/Shift esquerdo: para cima e para baixo, no eixo y global.
// Usamos glfwGetKey(), que diz se a tecla está pressionada agora; o
// KeyCallback() só avisa quando ela é pressionada ou solta. O deslocamento é
// FREE_CAMERA_SPEED * delta_t, então a velocidade não depende da taxa de
// quadros. A direção do mouse é tratada em CursorPosCallback().
//
// A câmera é mantida a no máximo FREE_CAMERA_MAX_RADIUS do jogador, pois o
// terreno e o shadow map só existem perto dele, e acima do terreno.
void UpdateFreeCamera(GLFWwindow* window, float delta_t, glm::vec4 player_position)
{
    glm::vec4 forward = FreeCameraDirection();
    glm::vec4 up      = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    glm::vec4 right   = crossproduct(forward, up);
    right = right / norm(right); // Nunca nulo: o pitch é limitado, então forward nunca é paralelo a up

    glm::vec4 move = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)          move += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)          move -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)          move += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)          move -= right;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)      move += up;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) move -= up;

    // Normalizamos, para que andar na diagonal não seja mais rápido.
    float length = norm(move);
    if (length > 0.0f)
        g_FreeCameraPosition += move / length * (FREE_CAMERA_SPEED * delta_t);

    glm::vec4 offset = g_FreeCameraPosition - player_position;
    float distance = norm(offset);
    if (distance > FREE_CAMERA_MAX_RADIUS)
        g_FreeCameraPosition = player_position + offset / distance * FREE_CAMERA_MAX_RADIUS;

    float min_y = TerrainHeight(g_FreeCameraPosition.x, g_FreeCameraPosition.z) + CAMERA_MIN_CLEARANCE;
    g_FreeCameraPosition.y = std::max(g_FreeCameraPosition.y, min_y);
}

// Número pseudoaleatório em [0,1], para as partículas (não precisa ser
// determinístico como o dos porcos).
static float ParticleRandom()
{
    return (float)rand() / (float)RAND_MAX;
}

// Emite e atualiza as partículas de terra.
//
// Emissão: só no chão, com o dive pressionado. A taxa cresce com a
// velocidade, e a parte fracionária acumula de um quadro para o outro. Cada
// partícula nasce perto do ponto de contato, um pouco atrás do jogador, com
// velocidade para trás (uma fração da velocidade do jogador), para cima e
// um pouco para os lados, sorteadas. Assim forma-se um leque de terra atrás
// do jogador.
//
// Movimento: queda livre, x += v*dt e v.y -= g*dt. Uma partícula que
// atravessa o terreno para ali (perde a velocidade) e só desaparece ao fim
// da vida, como terra assentando no chão.
//
// Os pousos também levantam terra (veja EmitLandingDust()).
void UpdateDirtParticles(float delta_t)
{
    bool dashing = g_PlayerOnGround && g_LeftMouseButtonPressed;
    if (dashing)
    {
        float dir_x =  cosf(g_PlayerHeading);
        float dir_z = -sinf(g_PlayerHeading);
        float side_x = -dir_z, side_z = dir_x; // Direção lateral, no plano

        g_DirtEmitAccumulator += (DIRT_BASE_RATE + DIRT_RATE_PER_SPEED * g_PlayerSpeed) * delta_t;
        while (g_DirtEmitAccumulator >= 1.0f)
        {
            g_DirtEmitAccumulator -= 1.0f;
            if ((int)g_DirtParticles.size() >= DIRT_MAX_PARTICLES)
                continue;

            float back    = g_PlayerRadius * (0.3f + 0.5f * ParticleRandom());
            float lateral = g_PlayerRadius * (ParticleRandom() - 0.5f);
            float x = g_PlayerContactX - dir_x * back + side_x * lateral;
            float z = g_PlayerContactZ - dir_z * back + side_z * lateral;

            DirtParticle particle;
            particle.position = glm::vec4(x, TerrainHeight(x, z) + 0.05f, z, 1.0f);

            float backward_speed = g_PlayerSpeed * (0.15f + 0.25f * ParticleRandom());
            float up_speed       = 2.5f + 3.0f * ParticleRandom();
            float side_speed     = 3.0f * (ParticleRandom() - 0.5f);
            particle.velocity = glm::vec4(-dir_x * backward_speed + side_x * side_speed,
                                          up_speed,
                                          -dir_z * backward_speed + side_z * side_speed, 0.0f);
            // A partícula herda parte do movimento do jogador, para não
            // ficar para trás de uma vez em alta velocidade.
            particle.velocity += glm::vec4(dir_x, 0.0f, dir_z, 0.0f) * (0.3f * g_PlayerSpeed);

            particle.age      = 0.0f;
            particle.lifetime = DIRT_MIN_LIFETIME + (DIRT_MAX_LIFETIME - DIRT_MIN_LIFETIME) * ParticleRandom();
            particle.size     = (0.045f + 0.035f * ParticleRandom()) * (g_PlayerRadius / PLAYER_BASE_RADIUS);
            g_DirtParticles.push_back(particle);
        }
    }
    else
        g_DirtEmitAccumulator = 0.0f;

    for (size_t i = 0; i < g_DirtParticles.size(); )
    {
        DirtParticle& particle = g_DirtParticles[i];
        particle.age += delta_t;
        if (particle.age >= particle.lifetime)
        {
            // Remoção em O(1): a última partícula ocupa o lugar desta.
            particle = g_DirtParticles.back();
            g_DirtParticles.pop_back();
            continue;
        }

        particle.position += particle.velocity * delta_t;
        particle.velocity.y -= DIRT_GRAVITY * delta_t;

        float ground = TerrainHeight(particle.position.x, particle.position.z);
        if (fabsf(particle.position.z) <= TerrainHalfWidth() && particle.position.y < ground)
        {
            particle.position.y = ground;
            particle.velocity   = glm::vec4(0.0f);
        }
        ++i;
    }
}

// Levanta terra ao pousar (chamada por UpdatePlayerInAir()): uma rajada de
// partículas em volta do ponto de contato, espalhadas em todas as direções
// horizontais, como um anel de poeira. A quantidade e a força crescem com a
// velocidade de impacto (a componente da velocidade contra o terreno, que o
// pouso absorve): um pouso suave numa descida levanta pouca terra, uma queda
// de frente para uma subida levanta muita.
void EmitLandingDust(float contact_x, float contact_z, float impact_speed)
{
    int count = LANDING_DUST_BASE + (int)(LANDING_DUST_PER_IMPACT * impact_speed);
    count = std::min(count, LANDING_DUST_MAX);
    float strength = std::min(1.0f, 0.3f + impact_speed / 20.0f); // 0.3 a 1: força do espalhamento

    float dir_x =  cosf(g_PlayerHeading);
    float dir_z = -sinf(g_PlayerHeading);

    for (int i = 0; i < count && (int)g_DirtParticles.size() < DIRT_MAX_PARTICLES; ++i)
    {
        float angle = 2.0f * 3.141592f * ParticleRandom();
        float out_x = cosf(angle), out_z = sinf(angle);
        float spread = g_PlayerRadius * 0.6f * ParticleRandom();
        float x = contact_x + out_x * spread;
        float z = contact_z + out_z * spread;

        DirtParticle particle;
        particle.position = glm::vec4(x, TerrainHeight(x, z) + 0.05f, z, 1.0f);

        float horizontal_speed = strength * (2.0f + 3.0f * ParticleRandom());
        float up_speed         = strength * (2.5f + 3.5f * ParticleRandom());
        particle.velocity = glm::vec4(out_x * horizontal_speed, up_speed, out_z * horizontal_speed, 0.0f);
        // Como no dash, a terra herda parte do movimento do jogador
        particle.velocity += glm::vec4(dir_x, 0.0f, dir_z, 0.0f) * (0.3f * g_PlayerSpeed);

        particle.age      = 0.0f;
        particle.lifetime = DIRT_MIN_LIFETIME + (DIRT_MAX_LIFETIME - DIRT_MIN_LIFETIME) * ParticleRandom();
        particle.size     = (0.045f + 0.035f * ParticleRandom()) * (g_PlayerRadius / PLAYER_BASE_RADIUS);
        g_DirtParticles.push_back(particle);
    }
}

// Desenha as partículas de terra como billboards (veja DrawSleepingZs(),
// que usa a mesma construção da matriz de modelagem a partir das linhas da
// matriz view). O tamanho diminui com a idade e, no último terço da vida, a
// partícula fica transparente aos poucos. O formato redondo e a cor são
// calculados no Fragment Shader (veja DIRT em "shader_fragment.glsl").
void DrawDirtParticles(glm::mat4 view)
{
    if (g_DirtParticles.empty())
        return;

    glm::vec4 u = glm::vec4(view[0][0], view[1][0], view[2][0], 0.0f);
    glm::vec4 v = glm::vec4(view[0][1], view[1][1], view[2][1], 0.0f);
    glm::vec4 w = glm::vec4(view[0][2], view[1][2], view[2][2], 0.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glUniform1i(g_object_id_uniform, 13); // DIRT em shader_fragment.glsl

    for (const DirtParticle& particle : g_DirtParticles)
    {
        float t = particle.age / particle.lifetime;
        float s = particle.size * (1.0f - 0.5f * t);
        float alpha = 1.0f - SmoothStep(0.65f, 1.0f, t);
        glm::vec4 c = particle.position;

        glm::mat4 model = Matrix(
            u.x*s , w.x*s , -v.x*s , c.x ,
            u.y*s , w.y*s , -v.y*s , c.y ,
            u.z*s , w.z*s , -v.z*s , c.z ,
            0.0f  , 0.0f  , 0.0f   , 1.0f
        );
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1f(g_billboard_alpha_uniform, alpha);

        // Um único tom de marrom (sRGB)
        glUniform3f(g_object_color_uniform, 0.50f, 0.35f, 0.21f);

        DrawVirtualObject("the_plane");
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void DrawSleepingZs(glm::mat4 view, glm::vec4 player_position)
{
    // Linhas da matriz view (glm guarda as matrizes por colunas: view[coluna][linha]).
    glm::vec4 u = glm::vec4(view[0][0], view[1][0], view[2][0], 0.0f);
    glm::vec4 v = glm::vec4(view[0][1], view[1][1], view[2][1], 0.0f);
    glm::vec4 w = glm::vec4(view[0][2], view[1][2], view[2][2], 0.0f);

    // As letras nascem acima do topo do jogador, no eixo y global (e não
    // no "up" do jogador, que pode estar inclinado).
    glm::vec4 head = player_position + glm::vec4(0.0f, g_PlayerRadius + ZZZ_HEAD_OFFSET, 0.0f, 0.0f);

    float elapsed = (float)glfwGetTime() - g_SleepStartTime;

    // Transparência: a cor final é misturada com a que já está no
    // framebuffer, de acordo com o alpha do fragmento. As letras não
    // escrevem no Z-buffer, para que a ordem em que são desenhadas entre si
    // não importe; mas continuam sendo testadas contra ele, então um morro
    // na frente as esconde.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glUniform1i(g_object_id_uniform, ZZZ);

    for (int i = 0; i < ZZZ_COUNT; ++i)
    {
        // Fase da letra i, defasada das outras por 1/ZZZ_COUNT do ciclo.
        float t = fmodf(elapsed / ZZZ_PERIOD + (float)i / ZZZ_COUNT, 1.0f);

        glm::vec4 position = head
                           + glm::vec4(0.0f, 1.0f, 0.0f, 0.0f) * (t * ZZZ_RISE)
                           + u * (ZZZ_SWAY * sinf(t * 2.0f * 3.141592f));
        float s = ZZZ_MIN_SIZE + (ZZZ_MAX_SIZE - ZZZ_MIN_SIZE) * t;
        float alpha = SmoothStep(0.0f, 0.15f, t) * (1.0f - SmoothStep(0.7f, 1.0f, t));

        glm::mat4 model = Matrix(
            u.x*s , w.x*s , -v.x*s , position.x ,
            u.y*s , w.y*s , -v.y*s , position.y ,
            u.z*s , w.z*s , -v.z*s , position.z ,
            0.0f  , 0.0f  , 0.0f   , 1.0f
        );
        glUniformMatrix4fv(g_model_uniform, 1 , GL_FALSE , glm::value_ptr(model));
        glUniform1f(g_billboard_alpha_uniform, alpha);
        DrawVirtualObject("the_plane");
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// Atualiza o ângulo do sol. A cada quadro, o tempo decorrido o empurra para
// oeste (o ângulo cresce) e a distância que o jogador avançou em +x o puxa de
// volta para leste (o ângulo diminui):
//
//     ângulo += SunTimeRate() * delta_t - SUN_ANGLE_PER_UNIT * dx
//
// Os dois efeitos se equilibram quando o jogador avança em +x a
// SunTimeRate() / SUN_ANGLE_PER_UNIT unidades por segundo: 10 no início,
// crescendo com o tempo de partida até no máximo 28. Como conta só
// o deslocamento em x, desviar para os lados (rumo diferente de zero) ou
// subir e cair não ajuda: só avançar em +x (para oeste, perseguindo o sol)
// adia o pôr do sol. O avanço é medido pela posição, e não pela velocidade,
// para que a regra seja exatamente "distância percorrida". Quando o sol se
// põe, o jogo acaba (tela de fim de jogo).
void UpdateSun(float delta_t)
{
    float dx = g_PlayerX - g_SunPreviousPlayerX;
    g_SunPreviousPlayerX = g_PlayerX;
    g_DistanceTraveled  += std::max(0.0f, dx);

    g_SunAngle += SunTimeRate() * delta_t - SUN_ANGLE_PER_UNIT * dx;
    g_SunAngle  = std::max(SUN_MIN_ANGLE, g_SunAngle);

    // O sol se pôs: o jogo acaba. Ele fica parado exatamente no horizonte
    // oeste, e a simulação congela até o jogador pressionar R (veja
    // KeyCallback()).
    if (g_SunAngle >= SUN_SET_ANGLE)
    {
        g_SunAngle = SUN_SET_ANGLE;
        g_GameOver = true;
        g_GameOverMessage = "A noite chegou...";
        g_PlayerSleeping  = true;
        g_SleepStartTime  = (float)glfwGetTime();
    }
}

// Vetor unitário que aponta para o sol, a partir de qualquer ponto da cena (a
// luz do sol é direcional, pois ele está muito longe). No plano XY ele é
// (-cos, sin) do ângulo do sol: o sinal negativo em x faz o sol nascer em -x
// (leste, atrás do jogador) e se pôr em +x (oeste, à frente dele), onde a
// câmera olha. A pequena componente z inclina esse plano. A luz, o sol
// desenhado e as sombras usam todos esta direção.
glm::vec4 SunDirection()
{
    glm::vec4 direction = glm::vec4(-cosf(g_SunAngle), sinf(g_SunAngle), SUN_TILT_Z, 0.0f);
    return direction / norm(direction);
}

// Interpolação linear entre duas cores: a quando t = 0, b quando t = 1.
static glm::vec3 MixColors(glm::vec3 a, glm::vec3 b, float t)
{
    return a + (b - a) * t;
}

// Interpolação suave de Hermite, como a função smoothstep() da GLSL: 0
// abaixo de edge0, 1 acima de edge1 e uma curva suave entre os dois.
static float SmoothStep(float edge0, float edge1, float x)
{
    float t = std::max(0.0f, std::min(1.0f, (x - edge0) / (edge1 - edge0)));
    return t * t * (3.0f - 2.0f * t);
}

// Cores que dependem da altura do sol, h = sin(ângulo): 1 no pico e 0 nos
// horizontes.
//  - sky_srgb: cor do céu, no espaço sRGB (como glClearColor() espera). Azul
//    claro com o sol alto, alaranjado com o sol baixo e, depois do pico,
//    escurecendo à medida que o sol se aproxima do horizonte oeste.
//  - sun_color_linear: cor da luz do sol, no espaço linear (onde o shader
//    calcula a iluminação). Branca com o sol alto e alaranjada com o sol baixo.
//  - light_intensity: intensidade da luz, que diminui perto do horizonte.
void SunColors(glm::vec3* sky_srgb, glm::vec3* sun_color_linear, float* light_intensity)
{
    float h = sinf(g_SunAngle);

    glm::vec3 sky_noon    = glm::vec3(0.90f, 0.90f, 1.00f); // A cor de fundo original
    glm::vec3 sky_horizon = glm::vec3(1.00f, 0.60f, 0.35f);
    glm::vec3 sky_dusk    = glm::vec3(0.12f, 0.10f, 0.22f);

    glm::vec3 sky = MixColors(sky_horizon, sky_noon, SmoothStep(0.0f, 0.6f, h));
    if (g_SunAngle > 3.141592f/2)
        sky = MixColors(sky, sky_dusk, 1.0f - SmoothStep(0.0f, 0.35f, h));
    *sky_srgb = sky;

    glm::vec3 sun_low  = glm::vec3(1.00f, 0.45f, 0.15f);
    glm::vec3 sun_high = glm::vec3(1.00f, 1.00f, 1.00f);
    *sun_color_linear = MixColors(sun_low, sun_high, SmoothStep(0.0f, 0.5f, h));

    *light_intensity = SmoothStep(0.0f, 0.1f, h);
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
    g_PlayerSpeed = std::max(g_PlayerSpeed, g_PlayerMinSpeed);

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
    bool has_momentum = g_PlayerSpeed >= g_PlayerMinSpeed + PLAYER_TAKEOFF_MIN_EXCESS;

    float next_x = g_PlayerX + vh*dir_x*delta_t;
    float next_y = g_PlayerY + vy*delta_t - 0.5f*PlayerAirGravity(diving, vh, vy)*delta_t*delta_t;
    float next_z = g_PlayerZ + vh*dir_z*delta_t;
    float unused_contact_x, unused_contact_z;

    if (has_momentum && PlayerDistanceToTerrain(next_x, next_y, next_z, &unused_contact_x, &unused_contact_z) > g_PlayerRadius)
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

    g_PlayerX = g_PlayerContactX + g_PlayerRadius * (-dhdx/len);
    g_PlayerY = TerrainHeight(g_PlayerContactX, g_PlayerContactZ) + g_PlayerRadius * (1.0f/len);
    g_PlayerZ = g_PlayerContactZ + g_PlayerRadius * (-dhdz/len);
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
    if (vertical > 4.0f * g_PlayerRadius)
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
    g_PlayerVH = std::max(g_PlayerVH, g_PlayerMinSpeed);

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

    // Abaixo das bordas da faixa há paredes de terra (veja "terrain.cpp").
    // O jogador que, caindo ao lado de uma delas, abaixo da borda, se move
    // em direção à faixa bate na parede: ele é empurrado para fora, ficando
    // encostado nela, e continua caindo até o oceano.
    {
        float half_width = TerrainHalfWidth();
        float side = (g_PlayerZ > 0.0f) ? 1.0f : -1.0f;
        float edge_height = TerrainHeight(g_PlayerX, side * half_width);
        bool  beside_wall = fabsf(g_PlayerZ) > half_width - g_PlayerRadius
                         && fabsf(g_PlayerZ) < half_width + g_PlayerRadius
                         && g_PlayerY < edge_height;
        bool  moving_inward = dir_z * side < 0.0f;
        if (beside_wall && moving_inward)
            g_PlayerZ = side * (half_width + g_PlayerRadius);
    }

    // O centro da esfera está abaixo da superfície do terreno?
    bool below_surface = g_PlayerY < TerrainHeight(g_PlayerX, g_PlayerZ);

    // Fora da faixa não existe terreno: o jogador que caiu pela borda
    // continua caindo, mesmo que já esteja abaixo do nível do terreno ao
    // lado (e, portanto, perto dele).
    if (below_surface && fabsf(g_PlayerZ) > TerrainHalfWidth() - g_PlayerRadius)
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
        if (PlayerDistanceToTerrain(g_PlayerX, g_PlayerY, g_PlayerZ, &contact_x, &contact_z) > g_PlayerRadius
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

    // Velocidade de impacto: componente da velocidade contra o terreno,
    // -v·n, com n = (-dh/dx, 1, -dh/dz) normalizado. É ela que levanta terra.
    float gx, gz;
    TerrainGradient(contact_x, contact_z, &gx, &gz);
    float v_dot_normal = (-g_PlayerVH*dir_x*gx + g_PlayerVY - g_PlayerVH*dir_z*gz) / sqrtf(gx*gx + 1.0f + gz*gz);
    EmitLandingDust(contact_x, contact_z, std::max(0.0f, -v_dot_normal));

    g_PlayerSpeed    = std::max(v_along, g_PlayerMinSpeed);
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
    g_light_direction_uniform = glGetUniformLocation(g_GpuProgramID, "light_direction"); // Variáveis do sol em shader_fragment.glsl
    g_sun_color_uniform       = glGetUniformLocation(g_GpuProgramID, "sun_color");
    g_light_intensity_uniform = glGetUniformLocation(g_GpuProgramID, "light_intensity");
    g_sky_color_uniform       = glGetUniformLocation(g_GpuProgramID, "sky_color_srgb");
    g_billboard_alpha_uniform = glGetUniformLocation(g_GpuProgramID, "billboard_alpha"); // Opacidade das letras Z

    // Variáveis em "shader_fragment.glsl" para acesso das imagens de textura
    glUseProgram(g_GpuProgramID);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage0"), 0);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage1"), 1);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage2"), 2);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage3"), 3);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage4"), 4);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage5"), 5);
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "TextureImage6"), 6);
    g_object_color_uniform = glGetUniformLocation(g_GpuProgramID, "object_color_srgb");
    g_time_uniform         = glGetUniformLocation(g_GpuProgramID, "time");
    g_hud_sun_angle_uniform = glGetUniformLocation(g_GpuProgramID, "hud_sun_angle");
    glUniform1i(glGetUniformLocation(g_GpuProgramID, "ShadowMap"), SHADOW_TEXTURE_UNIT);
    glUseProgram(0);
    g_light_space_uniform = glGetUniformLocation(g_GpuProgramID, "light_space_matrix");

    // Programa de GPU da passada de sombras, que só calcula profundidades.
    GLuint shadow_vertex_shader_id   = LoadShader_Vertex("../../src/shader_shadow_vertex.glsl");
    GLuint shadow_fragment_shader_id = LoadShader_Fragment("../../src/shader_shadow_fragment.glsl");

    if ( g_ShadowGpuProgramID != 0 )
        glDeleteProgram(g_ShadowGpuProgramID);

    g_ShadowGpuProgramID = CreateGpuProgram(shadow_vertex_shader_id, shadow_fragment_shader_id);
    g_shadow_model_uniform       = glGetUniformLocation(g_ShadowGpuProgramID, "model");
    g_shadow_light_space_uniform = glGetUniformLocation(g_ShadowGpuProgramID, "light_space_matrix");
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

    if (g_Paused)
    {
        // Jogo pausado: o mouse gira a câmera livre. Mover o mouse para a
        // direita vira a câmera para a direita (yaw diminui), e para cima a
        // inclina para cima (pitch aumenta; em coordenadas de tela, y cresce
        // para baixo). O rumo do jogador não muda.
        g_FreeCameraYaw   -= FREE_CAMERA_SENSITIVITY * dx;
        g_FreeCameraPitch -= FREE_CAMERA_SENSITIVITY * dy;
        g_FreeCameraPitch  = std::max(-FREE_CAMERA_MAX_PITCH, std::min(FREE_CAMERA_MAX_PITCH, g_FreeCameraPitch));
    }
    else if (!g_RightMouseButtonPressed)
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
        // Deixamos uma folga de ~8.6 graus: com phi = pi/2 a câmera fica
        // exatamente em cima do jogador, e longe da origem (x grande) o
        // pequeno deslocamento horizontal dela some no arredondamento do
        // float. O vetor "view" fica paralelo ao "up", o produto vetorial
        // em Matrix_Camera_View() dá zero, a normalização gera NaN e
        // dotproduct() encerra o programa.
        float phimax = 3.141592f/2 - 0.15f;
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
    // Usamos um mínimo bem maior que o epsilon do float: longe da origem,
    // um deslocamento minúsculo da câmera some no arredondamento, e ela
    // ficaria exatamente sobre o jogador (vetor "view" nulo).
    const float min_camera_distance = 0.5f;
    if (g_CameraDistance < min_camera_distance)
        g_CameraDistance = min_camera_distance;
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

    // A tecla ESC pausa e continua o jogo (veja EnterPause()). Não é
    // possível pausar na tela de fim de jogo.
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        if (g_Paused)
            LeavePause();
        else if (!g_GameOver)
            EnterPause();
    }

    // Com o jogo pausado, a tecla Q fecha a janela, encerrando o jogo.
    if (key == GLFW_KEY_Q && action == GLFW_PRESS && g_Paused)
        glfwSetWindowShouldClose(window, GL_TRUE);

    // Se o usuário pressionar a tecla F, alternamos entre tela cheia e janela.
    if (key == GLFW_KEY_F && action == GLFW_PRESS)
        ToggleFullscreen(window);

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

    // O texto informativo é mostrado enquanto a tecla TAB estiver pressionada.
    if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
        g_ShowInfoText = true;
    if (key == GLFW_KEY_TAB && action == GLFW_RELEASE)
        g_ShowInfoText = false;

    // Se o usuário apertar a tecla R na tela de fim de jogo, reiniciamos o
    // jogo. Durante o jogo, recarregamos os shaders dos arquivos
    // "shader_fragment.glsl" e "shader_vertex.glsl".
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        if (g_GameOver)
        {
            ResetGame();
        }
        else
        {
            LoadShadersFromFiles();
            fprintf(stdout,"Shaders recarregados!\n");
            fflush(stdout);
        }
    }
}

// Alterna a janela entre tela cheia e modo janela.
//
// Em tela cheia, a janela é associada ao monitor principal, com a resolução
// atual dele. Antes disso, guardamos a posição e o tamanho da janela, para
// restaurá-los ao voltar ao modo janela (monitor NULL). Nos dois casos, o
// tamanho do framebuffer muda, e a GLFW chama FramebufferSizeCallback(), que
// atualiza o viewport e a razão de aspecto usada na matriz de projeção.
void ToggleFullscreen(GLFWwindow* window)
{
    if (glfwGetWindowMonitor(window) == NULL)
    {
        glfwGetWindowPos(window, &g_WindowedX, &g_WindowedY);
        glfwGetWindowSize(window, &g_WindowedWidth, &g_WindowedHeight);

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    }
    else
    {
        glfwSetWindowMonitor(window, NULL, g_WindowedX, g_WindowedY,
                             g_WindowedWidth, g_WindowedHeight, GLFW_DONT_CARE);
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
        : PlayerDistanceToTerrain(g_PlayerX, g_PlayerY, g_PlayerZ, &unused_contact_x, &unused_contact_z) - g_PlayerRadius;

    snprintf(buffer, 80, "Y = %.2f  Height = %.2f", g_PlayerY, std::max(height_above_ground, 0.0f));
    TextRendering_PrintString(window, buffer, -1.0f, 1.0f-2*lineheight, 1.0f);

    // Dados do sol, para auxiliar nos testes: a velocidade de equilíbrio
    // (velocidade em +x que mantém o sol parado, veja UpdateSun()), a
    // velocidade atual do jogador em +x, para comparar com ela, e o tempo
    // de partida, que controla a dificuldade.
    float equilibrium_speed = SunTimeRate() / SUN_ANGLE_PER_UNIT;
    float speed_x = horizontal_speed * cosf(g_PlayerHeading);

    snprintf(buffer, 80, "Sun equilibrium = %.2f  Vx = %.2f  Time = %.1f",
             equilibrium_speed, speed_x, g_ElapsedTime);
    TextRendering_PrintString(window, buffer, -1.0f, 1.0f-3*lineheight, 1.0f);
}

// Escrevemos no centro inferior da tela a posição do sol, como uma barra que
// vai do horizonte leste (esquerda) ao horizonte oeste (direita), com o sol
// (*) na posição proporcional ao seu ângulo e o pico (+) no meio. Acima da
// barra, a fração do dia que ainda resta antes do pôr do sol. Faz parte do
// texto informativo, mostrado só enquanto a tecla TAB estiver pressionada.
void TextRendering_ShowSunPosition(GLFWwindow* window)
{
    if ( !g_ShowInfoText )
        return;

    const int bar_length = 31; // Ímpar, para que o pico fique exatamente no meio

    char bar[bar_length + 1];
    for (int i = 0; i < bar_length; ++i)
        bar[i] = '-';
    bar[bar_length / 2] = '+';

    float fraction = std::max(0.0f, std::min(1.0f, g_SunAngle / SUN_SET_ANGLE)); // 0 no leste, 1 no oeste
    bar[(int)roundf(fraction * (bar_length - 1))] = '*';
    bar[bar_length] = '\0';

    char line_bar[64];
    int  bar_chars = snprintf(line_bar, 64, "LESTE |%s| OESTE", bar);

    char line_day[64];
    int  day_chars = snprintf(line_day, 64, "Dia restante: %3.0f%%", 100.0f * (1.0f - fraction));

    float lineheight = TextRendering_LineHeight(window);
    float charwidth  = TextRendering_CharWidth(window);

    // Para centralizar um texto de n caracteres, ele começa em x = -n*largura/2.
    // A barra fica duas linhas acima do rodapé, para não se sobrepor ao
    // texto informativo da última linha (veja TextRendering_ShowEulerAngles()).
    float y_bar = -1.0f + 2*lineheight/10 + 2*lineheight;
    TextRendering_PrintStringWithShadow(window, line_bar, -bar_chars*charwidth/2, y_bar, 1.0f);
    TextRendering_PrintStringWithShadow(window, line_day, -day_chars*charwidth/2, y_bar + lineheight, 1.0f);
}

// Escrevemos no centro superior da tela a distância percorrida em +x, a
// pontuação do jogo, com a fonte de destaque (Feast of Flesh BB, veja
// TextRendering_LoadDisplayFont() em "textrendering.cpp"), em amarelo-
// alaranjado e com uma sombra preta deslocada, para ser legível sobre o céu
// claro ou escuro. Ela é sempre mostrada. Enquanto o texto informativo
// (tecla TAB) estiver na tela, a distância desce algumas linhas, para não
// ficar sobre ele.
void TextRendering_ShowDistance(GLFWwindow* window)
{
    const float pixel_height = 64.0f; // Altura dos caracteres, em pixels

    char buffer[64];
    snprintf(buffer, 64, "Distancia: %.0f", g_DistanceTraveled);

    int width, height;
    glfwGetWindowSize(window, &width, &height);

    float lineheight = TextRendering_LineHeight(window);
    float text_width = TextRendering_DisplayStringWidth(window, buffer, pixel_height);

    // y é a linha de base do texto: uma altura de caractere abaixo do topo,
    // mais uma folga, ou abaixo das linhas do texto informativo.
    float top_margin = g_ShowInfoText ? 6.0f * lineheight : 0.03f;
    float x = -text_width / 2;
    float y = 1.0f - top_margin - pixel_height * 2.0f / height;

    float shadow = 3.0f; // Deslocamento da sombra, em pixels
    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
    TextRendering_PrintDisplayString(window, buffer, x + shadow * 2.0f / width, y - shadow * 2.0f / height, pixel_height);
    TextRendering_SetColor(1.0f, 0.65f, 0.1f); // Amarelo-alaranjado
    TextRendering_PrintDisplayString(window, buffer, x, y, pixel_height);

    // Voltamos para a cor padrão, preto, usada pelo resto do texto da tela.
    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
}

// Escrevemos no canto superior direito da tela o tempo de partida, no
// formato minutos:segundos, com o mesmo estilo e altura da distância (veja
// TextRendering_ShowDistance()). O texto é alinhado pela direita, com uma
// pequena margem até a borda da tela.
void TextRendering_ShowClock(GLFWwindow* window)
{
    const float pixel_height = 64.0f;

    int total_seconds = (int)g_ElapsedTime;
    char buffer[32];
    snprintf(buffer, 32, "%d:%02d", total_seconds / 60, total_seconds % 60);

    int width, height;
    glfwGetWindowSize(window, &width, &height);

    float lineheight = TextRendering_LineHeight(window);
    float text_width = TextRendering_DisplayStringWidth(window, buffer, pixel_height);

    float top_margin = g_ShowInfoText ? 6.0f * lineheight : 0.03f;
    float x = 1.0f - text_width - 24.0f * 2.0f / width; // 24 pixels da borda direita
    float y = 1.0f - top_margin - pixel_height * 2.0f / height;

    float shadow = 3.0f;
    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
    TextRendering_PrintDisplayString(window, buffer, x + shadow * 2.0f / width, y - shadow * 2.0f / height, pixel_height);
    TextRendering_SetColor(1.0f, 0.65f, 0.1f);
    TextRendering_PrintDisplayString(window, buffer, x, y, pixel_height);

    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
}

// Escrevemos no centro da tela a mensagem de fim de jogo, em letras grandes,
// e logo abaixo, em letras menores, a instrução para reiniciar. O parâmetro
// scale de TextRendering_PrintString() multiplica o tamanho das letras, então
// a largura de um texto de n caracteres é n * largura_do_caractere * scale.
// Para centralizá-lo, ele começa em x = -largura/2.
// Escrevemos no centro da tela a tela de pause: o título "PAUSADO", com a
// fonte de destaque e o mesmo estilo da distância e do relógio
// (amarelo-alaranjado com sombra preta, veja TextRendering_ShowDistance()),
// e abaixo dele os controles da câmera livre, em branco com sombra.
void TextRendering_ShowPause(GLFWwindow* window)
{
    const float title_height = 96.0f; // Altura dos caracteres do título, em pixels
    const char* title = "PAUSADO";

    int width, height;
    glfwGetWindowSize(window, &width, &height);

    float title_width = TextRendering_DisplayStringWidth(window, title, title_height);
    float x = -title_width / 2;
    float y = 0.1f;

    float shadow = 4.0f; // Deslocamento da sombra, em pixels
    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
    TextRendering_PrintDisplayString(window, title, x + shadow * 2.0f / width, y - shadow * 2.0f / height, title_height);
    TextRendering_SetColor(1.0f, 0.65f, 0.1f);
    TextRendering_PrintDisplayString(window, title, x, y, title_height);
    TextRendering_SetColor(0.0f, 0.0f, 0.0f);

    // Linhas de controles, centralizadas (veja TextRendering_ShowGameOver()).
    const char* lines[] = {
        "Mouse: olhar   WASD: mover   Espaco/Shift: subir/descer",
        "ESC: continuar   Q: sair do jogo",
    };
    const float scale = 1.1f;
    float lineheight = TextRendering_LineHeight(window);
    float charwidth  = TextRendering_CharWidth(window);

    float line_y = y - 2.0f * lineheight;
    for (const char* line : lines)
    {
        float line_width = strlen(line) * charwidth * scale;
        TextRendering_PrintStringWithShadow(window, line, -line_width / 2, line_y, scale);
        line_y -= 1.5f * lineheight * scale;
    }
}

void TextRendering_ShowGameOver(GLFWwindow* window)
{
    const char* title    = g_GameOverMessage; // "A noite chegou..." ou "Tomou banho"
    const char* subtitle = "pressione R para reiniciar";
    const float title_scale    = 3.0f;
    const float subtitle_scale = 1.2f;

    float lineheight = TextRendering_LineHeight(window);
    float charwidth  = TextRendering_CharWidth(window);

    float title_width    = strlen(title)    * charwidth * title_scale;
    float subtitle_width = strlen(subtitle) * charwidth * subtitle_scale;

    // O título fica na altura do centro da tela, e o subtítulo logo abaixo dele.
    float title_y    = 0.0f;
    float subtitle_y = title_y - subtitle_scale * lineheight * 1.5f;

    // Em branco, para ser legível no céu escuro, e com sombra de contorno,
    // para continuar legível sobre o terreno claro.
    TextRendering_PrintStringWithShadow(window, title,    -title_width/2,    title_y,    title_scale);
    TextRendering_PrintStringWithShadow(window, subtitle, -subtitle_width/2, subtitle_y, subtitle_scale);
}

// Escreve um texto em branco com uma "sombra" preta: o mesmo texto é
// desenhado primeiro em preto, deslocado alguns pixels para a direita e para
// baixo, e depois em branco por cima, na posição pedida. O contraste entre as
// duas cores deixa o texto legível tanto sobre fundos claros quanto escuros.
// O deslocamento cresce com o tamanho do texto. As coordenadas da tela vão
// de -1 a 1, então um pixel mede 2/largura (ou 2/altura) da janela.
void TextRendering_PrintStringWithShadow(GLFWwindow* window, const std::string &str, float x, float y, float scale)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);

    float shadow_pixels = std::max(1.0f, roundf(scale));
    float dx =  shadow_pixels * 2.0f / width;
    float dy = -shadow_pixels * 2.0f / height;

    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
    TextRendering_PrintString(window, str, x + dx, y + dy, scale);

    TextRendering_SetColor(1.0f, 1.0f, 1.0f);
    TextRendering_PrintString(window, str, x, y, scale);

    // Voltamos para a cor padrão, preto, usada pelo resto do texto da tela.
    TextRendering_SetColor(0.0f, 0.0f, 0.0f);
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

