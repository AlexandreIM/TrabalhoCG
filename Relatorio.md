# Aplicação Desenvolvida

A aplicação desenvolvida é um jogo de computador inspirado nos jogos Tiny Wings e Haste. Esses jogos usam um terreno irregular para que o personagem acelere nas descidas do terreno para saltar longas distâncias com as subidas. Nosso jogo usa essa mesma ideia, assim como o objetivo em Tiny Wings de "fugir" do anoitecer, mas em 3D, como Haste. Os personagens e objetos são modelos 3D públicos da franquia Angry Birds, para seguir a ideia de Tiny Wings, cujo personagem também é um pássaro.

<<<<<<< HEAD
### Geração de terreno: 
Nosso terreno é gerado com superfícies de bézier bicúbicas. 
Em vez de 4 pontos de controles, temos 16, dos quais 4 são nós.
Os pontos cobrem um quadrado no chao, gerando um retalho.
Um retalho está para uma superfície assim como um segmento está para uma curva.

![alt text](image-1.png)

Visto de cima, o chão fica dividido num tabuleiro de pathces.
Cada nó recebe uma altura aleatória dentro do faixa possível e acontece gera a altura dos pontos de controle mais próximos somando sua inclinação/3 (pois é cúbica).


Contudo, surge o problema de quinas ENTRE diferentes retalhoes.
Solucao:  
    O código do cálculo de altura gera o terreno ponto a ponto, lendo os pontos correspondentes ao retalho do ponto escolhido junto dos nodos em volta desse retalho.

![alt text](image-2.png)
    
    Ex: Para suavizar a emenda quentre os patches os quais N12 pertence:

    1:  Calculamos a inclinação do nó N12 Dx(N12), que divide os dois retalhoes, usando a altura dos Nos adjecentes horizontalmentes N02 e N22.
    2: Somamos ou subtraímos Dx(N12)/3 aos pontos de controle adjecentes horizontalmente à N12.
    
    A mesma fórmula se aplica aos pontos de controle verticalmente adjecentes e diagonais aos nodos, que dependem de ambas derivadas em relação a X e Z.
    Dessa forma, a altura dos pontos de controle entre retalhoes ficam alinhadas, tornando as emendas suaves. 


### Gravidade e movimento:

O jogador tem dois estados: Com dive ou sem dive.
Dar dive aumenta o multiplicador gravitacional, enquanto não ter dive diminui.

Calculamos a inclinação do terreno pra onde o jogador aponta, com a fórmula -gravity * slope / sin(slope), o que gera ganho na descida e perda na subida. Como a inclinação é relativa a onde estamos apontando, andar de lado em uma ladeira pode ser plano.
Quando o jogador dá o dive, os efeitos de subida e descida ficam mais intensos devido ao multiplicador gravitacional.

Existe um piso de velocidade para garantir que o jogador nunca fique parado.

Voo: velocidade é decomposta em velocidade horizontal, que é constante, e velocidade vertical, que decai pela gravidade.

Para dar a impressão de voo, existe a variável lift (planagem do pássaro), que reduz a força gravitacional conforme a velocidade de voo. Dar dive no ar anula a sustentação e aplica o multiplicador gravitacional.

Decolagem: No chão, a cada frame, o código testa: "se o pássaro estivesse solto, sujeito só à gravidade, ele ainda estaria tocando no terreno?" Se não, o pássaro entra em estado de voo. 

Aterrizagem: A velocidade é dividida entre a parte paralela à inclinação do terreno, que é mantida, e a parte perpendicular a ele, que é descartada. Isso resulta em uma redução de velocidade proporcional à inclinação do terreno em que o pássaro aterrizou.


# Funcionalidade Extra


=======
# Funcionalidade Extra



>>>>>>> 0161382b55f62c0ac179f78b9c18d72ca3ba9717
# Contribuições de cada membro

### Alexandre
- Sombras "Toon Shading" (Lambert quantizado)
- Sol dinâmico (Fonte de Luz)
- Condição de Vitória/Derrota (Anoitecer)
- Fim de Jogo (Tela "Game Over")

<<<<<<< HEAD
# Uso de IA

### Claude
ClaudeCode foi utilizado para escrita e modificação do código da implementação do trabalho. Muito útil para a implementação, escreve código rapidamente e raramente erra, mas precisa de instruções claras e objetivas para conseguir o resultado que se espera.

# Imagens da Aplicação


# Manual


# Compilação e Execução


# Arquivos Extras/Externos
=======

### Rafael 
- Geração do terreno procedural
- Mecânicas de movimento do player
- Movimentação em Curvas de Bézier dos coletáveis 
- Extras: Mar, textura no terreno, efeitos sonoros, efeito dos coletáveis, importação de modelos 3d e fontes 

# Uso de IA
### Claude
ClaudeCode foi utilizado para escrita e modificação do código da implementação do trabalho. Muito útil para a implementação, escreve código rapidamente e raramente erra, mas precisa de instruções claras e objetivas para conseguir o resultado que se espera.

Também usamos o Claude pra melhor entender conceitos e explicar partes complexas do código. 

# Imagens da Aplicação
![alt text](images/spec/relatorio/Screenshot from 2026-12-07 09-57-57.png)

![alt text](images/spec/relatorio/Screenshot from 2026-12-07 09-58-18.png)

![alt text](images/spec/relatorio/Screenshot from 2026-12-07 09-58-36.png)


# Manual
Botão esquerdo: Comando de dive
Botao direito: Segurar ele permite girar a câmera
F: Alterna entre tela cheia
Esc: Fechar o jogo

# Compilação e Execução
make 
make run 

# Arquivos Extras/Externos

sudo apt-get install build-essential cmake libx11-dev libxrandr-dev \
     libxinerama-dev libxcursor-dev libxcb1-dev libxext-dev \
     libxrender-dev libxfixes-dev libxau-dev libxdmcp-dev

     
>>>>>>> 0161382b55f62c0ac179f78b9c18d72ca3ba9717
