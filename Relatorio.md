# Aplicação Desenvolvida

A aplicação desenvolvida é um jogo de computador inspirado nos jogos Tiny Wings e Haste. Esses jogos usam um terreno irregular para que o personagem acelere nas descidas do terreno para saltar longas distâncias com as subidas. Nosso jogo usa essa mesma ideia, assim como o objetivo em Tiny Wings de "fugir" do anoitecer, mas em 3D, como Haste. Os personagens e objetos são modelos 3D públicos da franquia Angry Birds, para seguir a ideia de Tiny Wings, cujo personagem também é um pássaro.

# Funcionalidade Extra

A funcionalidade extra é as sombras dos objetos influenciadas pela posição dinâmica do Sol. As sombras são geradas por Lambert quantizado com três faixas para simular toon shading, com um shadow map calculado a partir da perspectiva do Sol para obter a direção correta da sombra. O Sol se move ao oeste (frente do personagem) com o tempo e volta ao leste (atrás do personagem) com distância percorrida, e as sombras se movem de acordo com essa movimentação.

# Contribuições de cada membro

### Alexandre
- Sombras "Toon Shading" (Lambert quantizado)
- Sol dinâmico (Fonte de Luz)
- Condição de Vitória/Derrota (Anoitecer)
- Fim de Jogo (Tela "Game Over")
- Tela de Pause e Câmera Livre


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
![alt text](images/spec/relatorio/print1.png)

![alt text](images/spec/relatorio/print2.png)

![alt text](images/spec/relatorio/print3.png)


# Manual
- Botão esquerdo: Comando de dive
- Botao direito: Segurar ele permite girar a câmera
- F: Alterna entre tela cheia
- Esc: Pausar o jogo
- WASD: Move câmera (em pause)
- Q: Fechar o jogo (em pause)

# Compilação e Execução
make 
make run 

# Arquivos Extras/Externos

sudo apt-get install build-essential cmake libx11-dev libxrandr-dev \
     libxinerama-dev libxcursor-dev libxcb1-dev libxext-dev \
     libxrender-dev libxfixes-dev libxau-dev libxdmcp-dev

     
