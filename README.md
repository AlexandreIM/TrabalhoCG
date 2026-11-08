# Computação Gráfica e Visualização I (INF01047) - INF/UFRGS

Este repositório contém o código base para o trabalho final. O enunciado completo do trabalho final está no Moodle:

https://moodle.ufrgs.br/mod/assign/view.php?id=6302370


### Compilação e execução

**Linux**

Instale as dependências (Ubuntu):

```bash
sudo apt-get install build-essential make cmake libx11-dev libxrandr-dev \
                     libxinerama-dev libxcursor-dev libxcb1-dev libxext-dev \
                     libxrender-dev libxfixes-dev libxau-dev libxdmcp-dev
```

Na raiz do projeto, compile e execute com:

```bash
make        # compila; gera bin/Linux/main
make run    # compila, se necessário, e executa
```

Ou, de forma equivalente, com o CMake:

```bash
cmake --workflow --preset configure-build-run
```

O programa deve ser executado a partir de `bin/Linux`, pois carrega modelos, texturas e shaders por caminhos relativos. Os comandos acima já fazem isso.

**Windows**

Com VSCode, GCC (MinGW) e CMake instalados, abra a pasta do projeto, instale as extensões `ms-vscode.cpptools` e `ms-vscode.cmake-tools` e clique em "Play" na barra inferior. O caminho do projeto não pode conter espaços.

Instruções detalhadas: [COMPILACAO.md](COMPILACAO.md).