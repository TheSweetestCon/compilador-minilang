# Configurando C no VS Code (Windows)

Guia passo a passo para compilar e executar o **Compilador MiniLang** (e qualquer
projeto em C) no VS Code, no Windows.

A ideia geral: instalar o compilador GCC + `make` através do **MSYS2**, instalar
o VS Code com a extensão de C/C++, e configurar o terminal integrado para usar o
bash do MSYS2 (assim os comandos `make` e `./compilador` funcionam exatamente
como nos exemplos deste projeto).

---

## Passo 1 — Instalar o compilador GCC e o Make (via MSYS2)

1. Acesse **https://www.msys2.org/** e baixe o instalador (`msys2-x86_64-...exe`).
2. Execute o instalador e siga o assistente, mantendo o caminho padrão
   `C:\msys64`.
3. Ao final, uma janela de terminal MSYS2 abrirá automaticamente. Nela, rode:

   ```bash
   pacman -Syu
   ```

4. Se o terminal pedir para fechar (para atualizar o núcleo), feche-o, abra
   **"MSYS2 MSYS"** novamente pelo menu Iniciar e rode `pacman -Syu` de novo
   até não haver mais atualizações.

5. Instale o compilador GCC, o `make` e o `gdb` (depurador):

   ```bash
   pacman -S mingw-w64-x86_64-gcc make mingw-w64-x86_64-gdb
   ```

   Confirme com `Y`/Enter quando solicitado.

---

## Passo 2 — Adicionar o compilador ao PATH do Windows

1. No menu Iniciar, pesquise por **"Variáveis de ambiente"** e abra
   **"Editar as variáveis de ambiente do sistema"**.
2. Clique em **"Variáveis de Ambiente..."**.
3. Em **"Variáveis do usuário"**, selecione a variável **Path** e clique em
   **Editar**.
4. Clique em **Novo** e adicione, em duas entradas separadas:

   ```
   C:\msys64\mingw64\bin
   C:\msys64\usr\bin
   ```

5. Clique em OK em todas as janelas.

---

## Passo 3 — Testar o compilador

Abra um **novo** Prompt de Comando ou PowerShell (precisa ser uma janela nova,
para carregar o PATH atualizado) e rode:

```bash
gcc --version
make --version
gdb --version
```

Se os três comandos mostrarem uma versão (sem erro de "comando não
encontrado"), está tudo certo.

---

## Passo 4 — Instalar o VS Code

1. Baixe em **https://code.visualstudio.com/** e instale com as opções padrão
   (recomendado marcar a opção *"Adicionar ao PATH"* durante a instalação).

---

## Passo 5 — Instalar a extensão C/C++

1. Abra o VS Code.
2. Vá em **Extensões** (`Ctrl+Shift+X`).
3. Pesquise por **"C/C++"** (publicada pela *Microsoft*, id `ms-vscode.cpptools`).
4. Clique em **Instalar**.

---

## Passo 6 — Abrir o projeto

1. **Arquivo → Abrir Pasta...**
2. Selecione a pasta `compilador` (a que contém `src/`, `exemplos/` e o
   `Makefile`).

---

## Passo 7 — Configurar o terminal integrado para usar o bash do MSYS2

Isso garante que `make`, `./compilador` e os caminhos com `/` funcionem
exatamente como nos testes deste projeto.

1. Pressione `Ctrl+Shift+P` e digite **"Preferences: Open User Settings (JSON)"**.
2. Adicione (ou mescle) o seguinte bloco no arquivo `settings.json`:

   ```json
   {
     "terminal.integrated.profiles.windows": {
       "MSYS2": {
         "path": "C:\\msys64\\usr\\bin\\bash.exe",
         "args": ["--login", "-i"],
         "env": {
           "MSYSTEM": "MINGW64",
           "CHERE_INVOKING": "1"
         }
       }
     },
     "terminal.integrated.defaultProfile.windows": "MSYS2"
   }
   ```

3. Abra um novo terminal no VS Code (`` Ctrl+` ``). Ele deve abrir como um
   `bash` (prompt parecido com `usuario@PC MINGW64 ~/compilador`).

---

## Passo 8 — Compilar e executar

No terminal integrado (bash), dentro da pasta do projeto:

```bash
make
echo "5" | ./compilador exemplos/fatorial.ml
cat Fatorial.java
```

Para o modo debug (imprime tokens, pilha semântica e tabela de símbolos):

```bash
make debug
./compilador exemplos/fatorial.ml
```

Para limpar os binários e arquivos `.java` gerados:

```bash
make clean
```

> **Observação:** no Windows, o GCC gera `compilador.exe`. O `make clean`
> remove `compilador` (sem extensão), então o `.exe` pode sobrar na pasta.
> Não é um problema — apenas rode `make` de novo para sobrescrevê-lo, ou
> exclua o `.exe` manualmente se quiser.

---

## Passo 9 (opcional) — Compilar com `Ctrl+Shift+B`

Crie o arquivo `.vscode/tasks.json` na raiz do projeto:

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "make",
      "type": "shell",
      "command": "make",
      "group": {
        "kind": "build",
        "isDefault": true
      },
      "problemMatcher": ["$gcc"]
    },
    {
      "label": "make clean",
      "type": "shell",
      "command": "make clean"
    },
    {
      "label": "make debug",
      "type": "shell",
      "command": "make debug"
    }
  ]
}
```

Agora, `Ctrl+Shift+B` compila o projeto e mostra erros/avisos do GCC
diretamente na aba **Problems** do VS Code (com links para a linha exata).

---

## Passo 10 (opcional) — Depurar com breakpoints (`F5`)

1. Garanta que o `gdb` foi instalado (Passo 1).
2. Crie o arquivo `.vscode/launch.json`:

   ```json
   {
     "version": "0.2.0",
     "configurations": [
       {
         "name": "Depurar Compilador",
         "type": "cppdbg",
         "request": "launch",
         "program": "${workspaceFolder}/compilador.exe",
         "args": ["exemplos/fatorial.ml"],
         "stopAtEntry": false,
         "cwd": "${workspaceFolder}",
         "environment": [],
         "externalConsole": false,
         "MIMode": "gdb",
         "miDebuggerPath": "C:\\msys64\\mingw64\\bin\\gdb.exe",
         "preLaunchTask": "make debug"
       }
     ]
   }
   ```

3. Coloque um *breakpoint* clicando à esquerda do número da linha (por
   exemplo, em `lexico.c`, na função `proximoToken`).
4. Pressione `F5`. A execução vai parar no breakpoint, e você pode inspecionar
   variáveis (`c->tokenAtual`, `c->pilhaSem`, etc.) no painel **Variables**.

---

## Problemas comuns

| Problema | Causa provável | Solução |
|---|---|---|
| `'gcc' não é reconhecido como um comando` | PATH não atualizado | Abra um **novo** terminal/janela do VS Code após o Passo 2 |
| `make: *** No rule to make target` | Terminal não está na pasta do projeto | `cd` até a pasta que contém o `Makefile` |
| Caracteres acentuados aparecem como `Ã©`, `Ã£` etc. | Codificação do terminal | No bash do MSYS2 isso normalmente não ocorre; se usar PowerShell, rode `chcp 65001` antes |
| `./compilador: Permission denied` | Raro no MSYS2, mas pode ocorrer | Rode `chmod +x compilador.exe` |
| Erros de cor `\033[1;31m` aparecem como texto bruto | Terminal sem suporte ANSI | Use o terminal MSYS2 (bash) configurado no Passo 7, ou o terminal padrão do Windows 11 |

---

## Resumo rápido (depois de configurado)

```bash
make            # compila tudo
make debug      # compila com prints extras (tokens, pilha, tabela)
make clean      # remove binário e .java gerados
./compilador exemplos/fatorial.ml   # roda o compilador num arquivo .ml
```
