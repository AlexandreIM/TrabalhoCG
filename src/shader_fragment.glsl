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
#define PIG     6
#define BALLOON 7
#define BIG_PIG 8
#define OCEAN   9
#define CHUCK   10
#define BOMB    11
#define SPEED_GLOW 12
#define DIRT    13
#define HUD_SUN 14

// Ângulo do sol, para o indicador do HUD (veja DrawSunHUD() em "main.cpp"):
// 0 no horizonte leste, pi/2 no pico e pi no horizonte oeste.
uniform float hud_sun_angle;
uniform int object_id;

// Opacidade de uma letra Z do jogador dormindo (veja DrawSleepingZs() em "main.cpp")
uniform float billboard_alpha;

// Tempo, em segundos, desde o início do programa: anima o pulso do amarelo do Chuck
uniform float time;

// Parâmetros do sol, computados em "main.cpp" a partir do seu ângulo (veja
// SunDirection() e SunColors()).
uniform vec4  light_direction; // Vetor que aponta para o sol (luz direcional)
uniform vec3  sun_color;       // Cor da luz do sol, no espaço linear
uniform float light_intensity; // Intensidade da luz do sol: diminui perto do horizonte
uniform vec3  sky_color_srgb;  // Cor do céu, no espaço sRGB (a mesma de glClearColor())

// Sombras: o shadow map (profundidades da cena vista do sol) e a matriz que
// leva um ponto em coordenadas globais para as coordenadas dele. Veja
// ComputeLightSpaceMatrix() e DrawShadowMap() em "main.cpp".
uniform sampler2D ShadowMap;
uniform mat4      light_space_matrix;

// Parâmetros da axis-aligned bounding box (AABB) do modelo
uniform vec4 bbox_min;
uniform vec4 bbox_max;

// Variáveis para acesso das imagens de textura
uniform sampler2D TextureImage0;
uniform sampler2D TextureImage1;
uniform sampler2D TextureImage2;
uniform sampler2D TextureImage3;
uniform sampler2D TextureImage4;
uniform sampler2D TextureImage5;
uniform sampler2D TextureImage6;

// Cor dos objetos sem textura (como o balão dos porcos), no espaço sRGB
uniform vec3 object_color_srgb;

// O valor de saída ("out") de um Fragment Shader é a cor final do fragmento.
out vec4 color;

// Constantes
#define M_PI   3.14159265358979323846
#define M_PI_2 1.57079632679489661923

// Fração do ponto p (em coordenadas globais) que está na sombra: 0 se
// totalmente iluminado pelo sol, 1 se totalmente na sombra.
//
// O ponto é levado para as coordenadas do shadow map pela mesma matriz usada
// para desenhá-lo (projeção ortográfica, então w = 1 e não é preciso dividir
// por w). As coordenadas NDC, em [-1,1], são convertidas para [0,1]: x e y
// dão a posição na textura e z, a profundidade do ponto vista do sol. Se ela
// for maior que a guardada no shadow map, outro objeto está mais perto do
// sol, encobrindo o ponto.
//
// Percentage-Closer Filtering (PCF): em vez de um único teste, que
// produziria uma borda de sombra serrilhada, com a forma dos pixels do
// shadow map, fazemos o teste para os 5x5 pixels vizinhos e usamos a fração
// dos que deram sombra. Assim a borda da sombra fica suave.
//
// O bias é uma pequena tolerância na comparação, para evitar que a
// superfície faça sombra sobre si mesma ("shadow acne"). Ele é maior quando
// a luz chega inclinada (n·l pequeno), pois aí a profundidade varia mais
// dentro de um mesmo pixel do shadow map.
float ShadowFactor(vec4 p, float n_dot_l)
{
    vec4 q = light_space_matrix * p;
    vec3 c = q.xyz * 0.5 + 0.5;

    // Além do plano far do sol: não há informação, consideramos iluminado.
    if (c.z > 1.0)
        return 0.0;

    float bias = mix(0.0015, 0.0003, clamp(n_dot_l, 0.0, 1.0));

    vec2 texel = 1.0 / vec2(textureSize(ShadowMap, 0));
    float shadow = 0.0;
    for (int i = -2; i <= 2; ++i)
    {
        for (int j = -2; j <= 2; ++j)
        {
            float stored_depth = texture(ShadowMap, c.xy + vec2(i, j) * texel).r;
            shadow += (c.z - bias > stored_depth) ? 1.0 : 0.0;
        }
    }
    shadow /= 25.0;

    // Perto da borda da região coberta pelo shadow map, a sombra some
    // gradualmente, em vez de ser cortada de uma vez.
    vec2 from_center = abs(c.xy - 0.5) * 2.0; // 0 no centro, 1 na borda
    shadow *= 1.0 - smoothstep(0.85, 1.0, max(from_center.x, from_center.y));

    return shadow;
}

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
    else if ( object_id == PIG )
    {
        // Coordenadas de textura do porco, obtidas do arquivo OBJ.
        U = texcoords.x;
        V = texcoords.y;

        Kd0 = texture(TextureImage3, vec2(U,V)).rgb;
    }
    else if ( object_id == BIG_PIG )
    {
        // Coordenadas de textura do porco grande, obtidas do arquivo OBJ
        // (um atlas com as imagens do corpo e dos olhos).
        U = texcoords.x;
        V = texcoords.y;

        Kd0 = texture(TextureImage4, vec2(U,V)).rgb;
    }
    else if ( object_id == CHUCK )
    {
        // Coordenadas de textura do Chuck, obtidas do arquivo OBJ.
        U = texcoords.x;
        V = texcoords.y;

        Kd0 = texture(TextureImage5, vec2(U,V)).rgb;
    }
    else if ( object_id == BOMB )
    {
        // Coordenadas de textura do Bomb, obtidas do arquivo OBJ.
        U = texcoords.x;
        V = texcoords.y;

        Kd0 = texture(TextureImage6, vec2(U,V)).rgb;
    }
    else if ( object_id == BALLOON )
    {
        // Objeto sem textura: a refletância difusa é uma cor única, dada no
        // espaço sRGB e convertida para o espaço linear, pois a correção gamma
        // será aplicada ao final.
        Kd0 = pow(object_color_srgb, vec3(2.2));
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

        // Visual cartoon: em vez da cor da foto, o terreno é pintado com
        // poucas cores chapadas, separadas por fronteiras nítidas, e o
        // relevo fica por conta do toon shading (veja abaixo). A cor depende
        // de três coisas:
        //   1. Manchas de grama: dois tons de verde em manchas grandes, de
        //      vários metros, dadas por uma soma de senoides de (x,z) em
        //      direções diferentes; o sinal da soma escolhe o tom.
        //   2. Inclinação: nas encostas íngremes (normal com y pequeno), a
        //      grama dá lugar à terra.
        //   3. Altura: os picos das montanhas são cobertos de neve. O limite
        //      da neve ondula, para não ser uma linha reta de nível.
        // Cada troca de cor é um degrau (smoothstep) com a largura de cerca
        // de um pixel, dada por fwidth(), para não serrilhar.
        //
        // Da textura da foto só aproveitamos um pouco do brilho, numa
        // escala maior, como uma granulação leve sobre as cores chapadas.
        // Cores no espaço linear (os comentários dão o equivalente em sRGB).
        vec3 grass_light = vec3(0.080, 0.28, 0.026); // sRGB ~ (0.32, 0.56, 0.19)
        vec3 grass_dark  = vec3(0.048, 0.19, 0.017); // sRGB ~ (0.25, 0.47, 0.15)
        vec3 dirt        = vec3(0.36, 0.19, 0.07);  // sRGB ~ (0.63, 0.48, 0.30)
        vec3 snow        = vec3(0.85, 0.89, 0.95);  // sRGB ~ (0.93, 0.95, 0.98)

        // 1. Manchas de grama
        float patches = sin(0.11*p.x + 1.7*sin(0.05*p.z))
                      + sin(0.09*p.z - 0.06*p.x + 2.0)
                      + 0.6*sin(0.23*(p.x + p.z) + 1.3);
        float aa_patch = fwidth(patches);
        vec3 grass = mix(grass_dark, grass_light, smoothstep(-aa_patch, aa_patch, patches));

        // 2. Terra nas encostas íngremes. A normal interpolada do vértice
        //    (sem a perturbação de nenhum efeito) mede a inclinação: y = 1 no
        //    plano, e menor quanto mais íngreme. Cerca de 10% do terreno tem
        //    y < 0.78 (uns 39 graus).
        float steepness = normalize(normal).y;
        float aa_slope = fwidth(steepness);
        vec3 ground = mix(dirt, grass, smoothstep(0.78 - aa_slope, 0.78 + aa_slope, steepness));

        // 3. Neve nos picos: só cerca de 1% do terreno fica acima de 8.5.
        float snow_line = 8.5 + 0.5*sin(0.4*p.x) * sin(0.3*p.z);
        float aa_snow = fwidth(p.y);
        ground = mix(ground, snow, smoothstep(snow_line - aa_snow, snow_line + aa_snow, p.y));

        // 4. Granulação leve: o brilho da foto, numa escala 2.5 vezes maior,
        //    dividido pelo seu brilho médio (~0.072), pesando só 15%.
        float grain = dot(texture(TextureImage1, vec2(U,V) * 0.4).rgb, vec3(0.2126, 0.7152, 0.0722)) / 0.072;
        vec3 cartoon = ground * mix(1.0, clamp(grain, 0.5, 1.6), 0.15);

        // As paredes de terra sob as bordas da faixa (veja "terrain.cpp")
        // são os únicos pontos do terreno com normal horizontal: a
        // superfície y = h(x,z) sempre tem normal com y > 0. Elas não usam
        // a cor da textura da grama, e sim uma textura procedural de terra
        // marrom: camadas horizontais (estratos) de dois tons de marrom,
        // com a fronteira entre elas ondulando ao longo de x. Da textura da
        // grama só aproveitamos o brilho, para dar granulação à terra.
        if (abs(normal.y) < 0.01)
        {
            // Tons de marrom, no espaço linear (sRGB ~ (0.55,0.36,0.20) e (0.42,0.26,0.14))
            vec3 light_brown = vec3(0.26, 0.11, 0.035);
            vec3 dark_brown  = vec3(0.15, 0.06, 0.018);

            float wave   = 0.35 * sin(p.x * 0.45) + 0.2 * sin(p.x * 1.3 + 1.7);
            float strata = 0.5 + 0.5 * sin((p.y + wave) * 2.2);
            vec3 earth = mix(dark_brown, light_brown, smoothstep(0.3, 0.7, strata));

            // Brilho da textura dividido pelo seu brilho médio (~0.072): em
            // torno de 1, variando entre ~0.7 e ~1.6 nos grãos.
            float grain = dot(Kd0, vec3(0.2126, 0.7152, 0.0722)) / 0.072;
            earth *= 0.5 + 0.5 * clamp(grain, 0.4, 1.8);

            // Escurece com a profundidade, perto da água
            float depth = clamp((-2.0 - p.y) / 10.0, 0.0, 1.0);
            Kd0 = earth * mix(1.0, 0.6, depth);
        }
        else
            Kd0 = cartoon;
    }
    else if ( object_id == OCEAN )
    {
        // Oceano: um plano horizontal liso, com cor uniforme. A normal é a
        // do próprio plano, (0,1,0).
        n = vec4(0.0, 1.0, 0.0, 0.0);

        // Azul do mar, no espaço linear
        Kd0 = vec3(0.02, 0.16, 0.38);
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
    else if ( object_id == SPEED_GLOW )
    {
        // Degradê amarelo nos cantos da tela durante o efeito do Chuck (veja
        // DrawSpeedGlow() em "main.cpp"). O quadrado cobre a tela inteira, e
        // a posição no modelo, (x,z) de -1 a 1, diz onde o fragmento está na
        // tela. A distância ao centro da tela, length(x,z), vale 1 no meio
        // das bordas e sqrt(2) ~ 1.41 nos cantos: o amarelo começa um pouco
        // antes do meio das bordas e fica mais forte nos cantos. Uma
        // pulsação leve dá a sensação de energia.
        float glow = smoothstep(0.85, 1.41, length(position_model.xz));
        float pulse = 0.85 + 0.15 * sin(time * 10.0);
        color.rgb = pow(vec3(1.0, 0.85, 0.1), vec3(2.2));
        alpha = glow * pulse * billboard_alpha * 0.85;
    }
    else if ( object_id == HUD_SUN )
    {
        // Indicador da posição do sol no HUD: o "arco do dia", no estilo
        // cartoon (traços grossos com contorno preto). Todo o desenho é uma
        // textura procedural, feita com funções de distância nas coordenadas
        // de textura (U,V) do quadrado, de 0 a 1, com V crescendo para cima.
        //
        // q é a posição do fragmento relativa ao centro do arco, que fica
        // sobre a linha do horizonte (V = 0.3). O arco é um semicírculo de
        // raio R acima do horizonte. O sol fica sobre ele, no ângulo do sol
        // medido a partir do eixo +x: o leste fica à direita (ângulo 0) e o
        // oeste à esquerda (ângulo pi), como na rosa dos ventos.
        vec2 q = texcoords - vec2(0.5, 0.3);

        const float R          = 0.36;  // Raio do arco
        const float ARC_HALF   = 0.03;  // Meia espessura do arco e do horizonte
        const float OUTLINE    = 0.022; // Espessura do contorno preto
        const float SUN_RADIUS = 0.09;  // Raio do sol

        // Perto do pôr do sol (depois de 80% do caminho) o indicador entra
        // em "perigo": o sol pulsa, crescendo e diminuindo com o tempo, e o
        // arco fica vermelho, avisando que a noite está chegando.
        float fraction = clamp(hud_sun_angle / M_PI, 0.0, 1.0);
        float danger   = smoothstep(0.8, 0.9, fraction);
        float sun_r    = SUN_RADIUS * (1.0 + 0.15 * danger * sin(time * 8.0));

        // Distâncias até cada traço do desenho.
        // Arco: acima do horizonte, a distância até o círculo de raio R; abaixo
        // dele, até as pontas do arco (que ficam arredondadas).
        float d_arc = (q.y >= 0.0) ? abs(length(q) - R)
                                   : min(length(q - vec2(R, 0.0)), length(q + vec2(R, 0.0)));
        // Linha do horizonte: um segmento um pouco mais largo que o arco.
        float d_line = DistanceToSegment(q, vec2(-R - 0.08, 0.0), vec2(R + 0.08, 0.0));
        // Sol: distância com sinal até o disco (negativa dentro dele).
        vec2  sun_center = R * vec2(cos(hud_sun_angle), sin(hud_sun_angle));
        float d_sun = length(q - sun_center) - sun_r;

        // Cobertura de um traço (1 dentro, 0 fora), com a borda suavizada em
        // cerca de um pixel por fwidth(), como no toon shading e nos Zs.
        #define COVERAGE(d, half_width) (1.0 - smoothstep((half_width) - fwidth(d), (half_width) + fwidth(d), (d)))

        float arc_fill     = max(COVERAGE(d_arc, ARC_HALF), COVERAGE(d_line, ARC_HALF));
        float arc_outline  = max(COVERAGE(d_arc, ARC_HALF + OUTLINE), COVERAGE(d_line, ARC_HALF + OUTLINE));
        float sun_fill     = COVERAGE(d_sun, 0.0);
        float sun_outline  = COVERAGE(d_sun, OUTLINE);

        // Cores (sRGB). O trecho do arco que o sol já percorreu (do leste até
        // o sol, ângulos menores que o do sol) fica laranja; o que falta
        // percorrer, amarelo claro, avermelhando no perigo. A linha do
        // horizonte fica creme. O sol tem o mesmo amarelo-alaranjado dos
        // textos do HUD.
        float angle = atan(q.y, q.x); // Ângulo do fragmento, de 0 (leste) a pi (oeste) acima do horizonte
        vec3 traveled  = vec3(0.95, 0.45, 0.10);
        vec3 remaining = mix(vec3(1.0, 0.88, 0.45), vec3(0.95, 0.15, 0.10), danger);
        vec3 arc_color = (q.y > 0.0 && angle < hud_sun_angle) ? traveled : remaining;
        if (COVERAGE(d_line, ARC_HALF) > COVERAGE(d_arc, ARC_HALF))
            arc_color = vec3(1.0, 0.95, 0.80);
        vec3 sun_fill_color = vec3(1.0, 0.72, 0.10);

        // Camadas, de baixo para cima: contorno do arco, arco, contorno do
        // sol, sol. Cada camada cobre as de baixo de acordo com sua cobertura.
        vec3  c = vec3(0.0);
        float a = arc_outline;
        c = mix(c, arc_color, arc_fill);
        c = mix(c, vec3(0.0), sun_outline);
        a = max(a, sun_outline);
        c = mix(c, sun_fill_color, sun_fill);

        // As cores foram dadas em sRGB; convertemos para o espaço linear,
        // pois a correção gamma no fim do shader será aplicada a elas.
        color.rgb = pow(c, vec3(2.2));
        alpha = a;
        if (alpha < 0.01)
            discard;
    }
    else if ( object_id == DIRT )
    {
        // Partícula de terra do dash no chão (veja DrawDirtParticles() em
        // "main.cpp"): um billboard com um disco de cor sólida, de raio 0.45
        // nas coordenadas de textura (U,V) do quadrado, com a borda suavizada
        // por fwidth(). A cor é multiplicada pela luz do sol e do céu, de
        // forma simplificada, para escurecer ao entardecer.
        float d = length(texcoords - vec2(0.5));
        float edge = fwidth(d);
        float coverage = 1.0 - smoothstep(0.45 - edge, 0.45 + edge, d);
        vec3 dirt_color = pow(object_color_srgb, vec3(2.2));

        vec3 sky_color = pow(sky_color_srgb, vec3(2.2));
        color.rgb = dirt_color * (sun_color * light_intensity * 0.8 + sky_color * 0.3);
        alpha = coverage * billboard_alpha;
        if (alpha < 0.01)
            discard;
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
        // A cor do céu é a mesma de glClearColor() em "main.cpp", convertida para
        // o espaço linear, pois a correção gamma abaixo será aplicada a ela.
        // Ela é usada como luz ambiente e na neblina, abaixo.
        vec3 sky_color = pow(sky_color_srgb, vec3(2.2));

        // Equação de Iluminação: Lambert quantizado (Toon Shading).
        //
        // Primeiro computamos a luz difusa do sol que chega ao ponto: o
        // termo de Lambert, n·l, multiplicado pela fração do ponto que não
        // está na sombra. A sombra entra antes da quantização, então uma
        // região na sombra cai na mesma faixa escura que as encostas de
        // costas para o sol.
        float lambert = max(0,dot(n,l));
        float shadow  = ShadowFactor(p, dot(n,l));
        float diffuse = lambert * (1.0 - shadow);

        // Quantização em 3 faixas, com limiares escolhidos à mão: em vez de
        // escurecer gradualmente, a superfície tem só 3 tons, como em um
        // desenho. Abaixo de TOON_THRESHOLD_LOW, a faixa escura; entre os
        // dois limiares, a intermediária; acima de TOON_THRESHOLD_HIGH, a
        // clara. Cada faixa tem um brilho fixo (TOON_BAND_*).
        //
        // Um degrau seco serrilharia a fronteira entre as faixas. Por isso a
        // troca de uma faixa para a outra é feita com smoothstep() em uma
        // largura de cerca de um pixel: fwidth(diffuse) dá quanto o valor de
        // diffuse varia de um pixel para o vizinho.
        const float TOON_THRESHOLD_LOW  = 0.2;
        const float TOON_THRESHOLD_HIGH = 0.6;
        const float TOON_BAND_DARK      = 0.25;
        const float TOON_BAND_MID       = 0.55;
        const float TOON_BAND_LIGHT     = 1.0;

        float aa = fwidth(diffuse);
        float band_dark = TOON_BAND_DARK;
        float band_mid  = TOON_BAND_MID;

        // No terreno, as sombras são mais suaves: as faixas escura e
        // intermediária são mais claras (menos contraste com a iluminada) e
        // a passagem entre as faixas é um degradê curto, em vez de um degrau
        // de um pixel. Os objetos mantêm o contraste original.
        if ( object_id == TERRAIN )
        {
            band_dark = 0.42;
            band_mid  = 0.68;
            aa = max(aa, 0.06);
        }

        float to_mid   = smoothstep(TOON_THRESHOLD_LOW  - aa, TOON_THRESHOLD_LOW  + aa, diffuse);
        float to_light = smoothstep(TOON_THRESHOLD_HIGH - aa, TOON_THRESHOLD_HIGH + aa, diffuse);
        float toon = mix(mix(band_dark, band_mid, to_mid), TOON_BAND_LIGHT, to_light);

        // Luz ambiente: a luz do céu, que ilumina todos os pontos, mesmo na
        // sombra. Usamos a própria cor do céu, então as sombras acompanham a
        // hora do dia: azuladas ao meio-dia e arroxeadas ao entardecer.
        vec3 ambient = sky_color * 0.3;

        color.rgb = Kd0 * (sun_color * light_intensity * toon + ambient);

        // O oceano tem também o brilho especular do sol (Blinn-Phong), em
        // duas faixas, como o toon shading: o reflexo do sol aparece como uma
        // mancha branca na água.
        if ( object_id == OCEAN )
        {
            vec4 h = normalize(l + v);
            float specular = pow(max(0.0, dot(n, h)), 300.0) * (1.0 - shadow);
            float aa_s = fwidth(specular);
            float glint = smoothstep(0.5 - aa_s, 0.5 + aa_s, specular);
            color.rgb += sun_color * light_intensity * glint * 0.6;
        }

        // Neblina: misturamos a cor do fragmento com a cor do céu conforme a
        // distância até a câmera. Isso esconde o fim do terreno, já que apenas
        // alguns chunks existem ao mesmo tempo (veja "terrain.cpp").
        // A distância é medida apenas no plano horizontal (XZ), ignorando a
        // altura: o fim do terreno está longe na horizontal, e continua
        // escondido, mas o chão abaixo do jogador fica visível mesmo quando
        // ele está muito alto. Com a distância 3D, a altura da câmera por si
        // só colocava todo o terreno dentro da neblina.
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

