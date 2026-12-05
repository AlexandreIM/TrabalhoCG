#version 330 core

// Atributos de fragmentos recebidos como entrada ("in") pelo Fragment Shader.
// Neste exemplo, este atributo foi gerado pelo rasterizador como a
// interpolação da posição global e a normal de cada vértice, definidas em
// "shader_vertex.glsl" e "main.cpp".
in vec4 position_world;
in vec4 normal;

// Posição do vértice atual no sistema de coordenadas local do modelo.
in vec4 position_model;

// Coordenadas de textura obtidas do arquivo OBJ (se existirem!)
in vec2 texcoords;

// Matrizes computadas no código C++ e enviadas para a GPU
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// Identificador que define qual objeto está sendo desenhado no momento
#define RED     0
#define BUNNY   1
#define PLANE   2
#define TERRAIN 3
#define SUN     4
#define ZZZ     5
uniform int object_id;

// Opacidade de uma letra Z do jogador dormindo (veja DrawSleepingZs() em "main.cpp")
uniform float billboard_alpha;

// Parâmetros do sol, computados em "main.cpp" a partir do seu ângulo (veja
// SunDirection() e SunColors()).
uniform vec4  light_direction; // Vetor que aponta para o sol (luz direcional)
uniform vec3  sun_color;       // Cor da luz do sol, no espaço linear
uniform float light_intensity; // Intensidade da luz do sol: diminui perto do horizonte
uniform vec3  sky_color_srgb;  // Cor do céu, no espaço sRGB (a mesma de glClearColor())

// Parâmetros da axis-aligned bounding box (AABB) do modelo
uniform vec4 bbox_min;
uniform vec4 bbox_max;

// Variáveis para acesso das imagens de textura
uniform sampler2D TextureImage0;
uniform sampler2D TextureImage1;
uniform sampler2D TextureImage2;

// O valor de saída ("out") de um Fragment Shader é a cor final do fragmento.
out vec4 color;

// Constantes
#define M_PI   3.14159265358979323846
#define M_PI_2 1.57079632679489661923

// Distância do ponto p ao segmento de reta de a até b: projetamos p na reta,
// limitamos a projeção ao segmento e medimos a distância até esse ponto.
float DistanceToSegment(vec2 p, vec2 a, vec2 b)
{
    vec2 ab = b - a;
    float t = clamp(dot(p - a, ab) / dot(ab, ab), 0.0, 1.0);
    return length(p - (a + t * ab));
}

void main()
{
    // Obtemos a posição da câmera utilizando a inversa da matriz que define o
    // sistema de coordenadas da câmera.
    vec4 origin = vec4(0.0, 0.0, 0.0, 1.0);
    vec4 camera_position = inverse(view) * origin;

    // O fragmento atual é coberto por um ponto que percente à superfície de um
    // dos objetos virtuais da cena. Este ponto, p, possui uma posição no
    // sistema de coordenadas global (World coordinates). Esta posição é obtida
    // através da interpolação, feita pelo rasterizador, da posição de cada
    // vértice.
    vec4 p = position_world;

    // Normal do fragmento atual, interpolada pelo rasterizador a partir das
    // normais de cada vértice.
    vec4 n = normalize(normal);

    // Vetor que define o sentido da fonte de luz em relação ao ponto atual.
    // A luz é a do sol, que, por estar muito longe, tem a mesma direção em
    // todos os pontos.
    vec4 l = normalize(light_direction);

    // Vetor que define o sentido da câmera em relação ao ponto atual.
    vec4 v = normalize(camera_position - p);

    // Coordenadas de textura U e V
    float U = 0.0;
    float V = 0.0;

	// Coeficiente de refletância difusa
	vec3 Kd0;

    if ( object_id == RED )
    {
        // Coordenadas de textura do modelo do jogador, obtidas do arquivo OBJ.
        U = texcoords.x;
        V = texcoords.y;

        // Obtemos a refletância difusa a partir da leitura da imagem TextureImage2
        Kd0 = texture(TextureImage2, vec2(U,V)).rgb;
    }
    else if ( object_id == BUNNY )
    {
        // PREENCHA AQUI as coordenadas de textura do coelho, computadas com
        // projeção planar XY em COORDENADAS DO MODELO. Utilize como referência
        // o slides 99-104 do documento Aula_20_Mapeamento_de_Texturas.pdf,
        // e também use as variáveis min*/max* definidas abaixo para normalizar
        // as coordenadas de textura U e V dentro do intervalo [0,1]. Para
        // tanto, veja por exemplo o mapeamento da variável 'p_v' utilizando
        // 'h' no slides 158-160 do documento Aula_20_Mapeamento_de_Texturas.pdf.
        // Veja também a Questão 4 do Questionário 4 no Moodle.

        float minx = bbox_min.x;
        float maxx = bbox_max.x;

        float miny = bbox_min.y;
        float maxy = bbox_max.y;

        float minz = bbox_min.z;
        float maxz = bbox_max.z;

        U = (position_model.x - minx) / (maxx - minx);
        V = (position_model.y - miny) / (maxy - miny);

		// Obtemos a refletância difusa a partir da leitura da imagem TextureImage0
		Kd0 = texture(TextureImage0, vec2(U,V)).rgb;
    }
    else if ( object_id == PLANE )
    {
        // Coordenadas de textura do plano, obtidas do arquivo OBJ.
        U = texcoords.x;
        V = texcoords.y;

		// Obtemos a refletância difusa a partir da leitura da imagem TextureImage1
		Kd0 = texture(TextureImage1, vec2(U,V)).rgb;
    }
    else if ( object_id == TERRAIN )
    {
        // Coordenadas de textura do terreno, computadas em "terrain.cpp" a
        // partir da posição no mundo. Como crescem indefinidamente, a
        // imagem se repete (GL_REPEAT).
        U = texcoords.x;
        V = texcoords.y;

		Kd0 = texture(TextureImage1, vec2(U,V)).rgb;
    }

    // Opacidade do fragmento. Veja o comentário sobre transparência abaixo.
    float alpha = 1.0;

    if ( object_id == SUN )
    {
        // O sol emite luz em vez de refleti-la, então não usa a equação de
        // iluminação nem a neblina (ele está "além" dela). Sua cor é uma
        // textura procedural: quase branca no centro do disco, onde a
        // normal aponta para a câmera (n·v = 1), e na cor da luz do sol nas
        // bordas (n·v = 0), imitando o escurecimento de borda de uma estrela.
        // Assim, perto do horizonte, o disco inteiro fica alaranjado.
        vec3 sun_center = vec3(1.0, 0.97, 0.85);
        vec3 sun_border = mix(sun_color, sun_center, 0.3);
        color.rgb = mix(sun_border, sun_center, pow(max(0.0, dot(n, v)), 0.6));
    }
    else if ( object_id == ZZZ )
    {
        // Letra Z do jogador dormindo, desenhada em um billboard por uma
        // textura procedural. Nas coordenadas de textura (U,V) do quadrado,
        // de 0 a 1, a letra é formada por três traços: o de cima, o de baixo
        // e a diagonal que liga o canto superior direito ao inferior
        // esquerdo. Um ponto pertence à letra se estiver a menos de
        // "half_thickness" de algum dos traços.
        vec2 uv = texcoords;
        float margin = 0.2;
        float half_thickness = 0.08;
        vec2 top_left     = vec2(margin,       1.0 - margin);
        vec2 top_right    = vec2(1.0 - margin, 1.0 - margin);
        vec2 bottom_left  = vec2(margin,       margin);
        vec2 bottom_right = vec2(1.0 - margin, margin);

        float d = min(DistanceToSegment(uv, top_left,    top_right),
                  min(DistanceToSegment(uv, top_right,   bottom_left),
                      DistanceToSegment(uv, bottom_left, bottom_right)));

        // Borda suavizada (antialiasing): a cobertura vai de 1 a 0 em uma
        // faixa da largura de um pixel em torno da borda do traço. fwidth()
        // dá quanto a distância varia de um pixel para o vizinho.
        float edge = fwidth(d);
        float coverage = 1.0 - smoothstep(half_thickness - edge, half_thickness + edge, d);

        // A letra emite a própria cor (não usa a equação de iluminação),
        // para continuar visível à noite. Fora da letra o fragmento é
        // descartado.
        color.rgb = vec3(0.85, 0.9, 1.0);
        alpha = coverage * billboard_alpha;
        if (alpha < 0.01)
            discard;
    }
    else
    {
        // Equação de Iluminação: difusa (Lambert), com a cor e a intensidade
        // da luz do sol, mais um pequeno termo ambiente.
        float lambert = max(0,dot(n,l));

        color.rgb = Kd0 * (sun_color * light_intensity * lambert + 0.01);

        // Neblina: misturamos a cor do fragmento com a cor do céu conforme a
        // distância até a câmera. Isso esconde o fim do terreno, já que apenas
        // alguns chunks existem ao mesmo tempo (veja "terrain.cpp").
        // A distância é medida apenas no plano horizontal (XZ), ignorando a
        // altura: o fim do terreno está longe na horizontal, e continua
        // escondido, mas o chão abaixo do jogador fica visível mesmo quando
        // ele está muito alto. Com a distância 3D, a altura da câmera por si
        // só colocava todo o terreno dentro da neblina.
        // A cor do céu é a mesma de glClearColor() em "main.cpp", convertida para
        // o espaço linear, pois a correção gamma abaixo será aplicada a ela.
        vec3 sky_color = pow(sky_color_srgb, vec3(2.2));
        float fog = smoothstep(35.0, 80.0, length(camera_position.xz - p.xz));
        color.rgb = mix(color.rgb, sky_color, fog);
    }

    // NOTE: Se você quiser fazer o rendering de objetos transparentes, é
    // necessário:
    // 1) Habilitar a operação de "blending" de OpenGL logo antes de realizar o
    //    desenho dos objetos transparentes, com os comandos abaixo no código C++:
    //      glEnable(GL_BLEND);
    //      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // 2) Realizar o desenho de todos objetos transparentes *após* ter desenhado
    //    todos os objetos opacos; e
    // 3) Realizar o desenho de objetos transparentes ordenados de acordo com
    //    suas distâncias para a câmera (desenhando primeiro objetos
    //    transparentes que estão mais longe da câmera).
    // Alpha default = 1 = 100% opaco = 0% transparente. Só as letras Z do
    // jogador dormindo são transparentes (veja acima e DrawSleepingZs() em
    // "main.cpp", onde o blending é habilitado).
    color.a = alpha;

    // Cor final com correção gamma, considerando monitor sRGB.
    // Veja https://en.wikipedia.org/w/index.php?title=Gamma_correction&oldid=751281772#Windows.2C_Mac.2C_sRGB_and_TV.2Fvideo_standard_gammas
    color.rgb = pow(color.rgb, vec3(1.0,1.0,1.0)/2.2);
} 

