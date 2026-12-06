# Manual de instalação e utilização

**Mercedes-AMG F1 Manager — INF112**

[Voltar à apresentação principal](../README.md)

---

## 1. Requisitos

O sistema foi desenvolvido utilizando C++17 e GNU Make.

O ambiente recomendado para execução é Linux ou Windows utilizando WSL com Ubuntu.

### Dependências obrigatórias

| Dependência | Finalidade |
|---|---|
| G++ | Compilação do código C++17. |
| GNU Make | Automatização da compilação. |
| Git | Obtenção do repositório. |
| pkg-config | Localização das bibliotecas gráficas. |
| SFML 3 | Execução da interface gráfica. |

A SFML é necessária somente para o modo gráfico.

### Ferramentas opcionais

- Valgrind: análise de memória.
- FFmpeg: preparação de recursos audiovisuais.

---

## 2. Preparação do ambiente

Em distribuições baseadas no Ubuntu, execute:

```bash
sudo apt update
sudo apt install build-essential git pkg-config
```

Para instalar as ferramentas opcionais:

```bash
sudo apt install valgrind ffmpeg
```

### Instalação da SFML

A interface gráfica utiliza a versão 3 da SFML.

A instalação deve seguir as instruções disponíveis na documentação oficial da biblioteca, de acordo com o sistema operacional utilizado:

https://www.sfml-dev.org/

A versão 2 da SFML não é compatível com a implementação gráfica atual.

Para conferir a versão instalada:

```bash
pkg-config --modversion sfml-graphics
```

Os seguintes módulos devem estar disponíveis:

```text
sfml-graphics
sfml-window
sfml-system
sfml-audio
```

O próprio Makefile disponibiliza um comando para verificar essas dependências:

```bash
make deps-gui
```

Não é necessário instalar Dear ImGui ou ImGui-SFML.

---

## 3. Obtenção do projeto

Clone o repositório:

```bash
git clone https://github.com/INF112-Programacao2/20262-team-5.git
```

Acesse o diretório principal do sistema:

```bash
cd 20262-team-5/F1-MANAGER
```

Todos os comandos apresentados nas próximas seções devem ser executados nesse diretório.

---

## 4. Compilação

### Compilação padrão

```bash
make
```

Esse comando compila o executável do modo headless:

```text
bin/f1_manager
```

### Compilação paralela

Para utilizar múltiplos processos de compilação:

```bash
make -j4
```

### Compilação com verificação rigorosa

```bash
make clean
make STRICT=1
```

A opção STRICT habilita a utilização de `-Werror`, fazendo com que avisos do compilador sejam tratados como erros.

---

## 5. Interface gráfica

### Compilar

```bash
make gui
```

### Executar

```bash
make run-gui
```

Também é possível executar diretamente:

```bash
./bin/f1_manager_gui
```

A interface gráfica permite navegar pelos departamentos do sistema e utilizar suas funcionalidades de gerenciamento.

### Principais departamentos

| Departamento | Finalidade |
|---|---|
| Dashboard | Visão geral da equipe. |
| Calendar | Consulta ao calendário da temporada. |
| Race Control | Gerenciamento e simulação de corridas. |
| Drivers | Administração dos pilotos. |
| Staff | Administração dos funcionários. |
| Finance | Gerenciamento financeiro. |

Os recursos gráficos e audiovisuais são carregados a partir da pasta `assets/`.

Por esse motivo, recomenda-se executar o programa a partir do diretório `F1-MANAGER`.

---

## 6. Modo headless

O modo headless permite executar o sistema sem interface gráfica e sem interação manual durante o processamento.

Esse modo é adequado para testes automatizados, processamento de entradas e simulações reproduzíveis mediante controle da seed.

### Compilar

```bash
make headless
```

### Executar

```bash
make run-headless
```

A configuração padrão utiliza o modo de temporada completa e a seed 42.

### Definir uma seed

```bash
make run-headless SEED=123
```

Também é possível utilizar o executável diretamente:

```bash
./bin/f1_manager --mode season --seed 123
```

### Utilizar um arquivo de entrada

O Makefile permite indicar um arquivo personalizado:

```bash
make run-headless INPUT=in-out/input/meu_input.txt SEED=42
```

O arquivo informado deve existir e respeitar o formato de entrada esperado pelo sistema.

### Verificar a ausência de interação manual

```bash
make run-headless < /dev/null
```

Essa execução desabilita a entrada padrão do terminal, permitindo verificar se o programa consegue concluir a simulação sem solicitar informações ao usuário.

Uma execução bem-sucedida apresenta mensagens semelhantes a:

```text
===== MERCEDES F1 MANAGER | HEADLESS =====
Modo: Temporada completa
[OK] Temporada concluida
Seed: 42
[OK] Arquivos de saida gravados
Saida: in-out/output/
Consulte feedback.txt para detalhes das operacoes.
EXECUCAO CONCLUIDA.
```

---

## 7. Arquivos de entrada e saída

Os arquivos utilizados pelo modo headless são centralizados na pasta `in-out/`.

```text
in-out/
├── input/
│   └── gerado.txt
└── output/
    ├── descricaoInput.txt
    ├── feedback.txt
    ├── calendario.txt
    ├── resultado.txt
    ├── classificacao.txt
    ├── carros.txt
    ├── funcionarios.txt
    ├── financeiro.txt
    ├── historico.txt
    ├── inteligencia.txt
    └── relatorio.txt
```

O arquivo `gerado.txt` corresponde à entrada gerada pelo sistema quando aplicável.

### Arquivos de saída

| Arquivo | Finalidade |
|---|---|
| descricaoInput.txt | Descrição das operações de entrada. |
| feedback.txt | Registro das operações executadas. |
| calendario.txt | Informações sobre o calendário. |
| resultado.txt | Resultados esportivos. |
| classificacao.txt | Classificação do campeonato. |
| carros.txt | Informações relacionadas aos veículos. |
| funcionarios.txt | Informações administrativas dos funcionários. |
| financeiro.txt | Informações financeiras. |
| historico.txt | Informações históricas. |
| inteligencia.txt | Informações estratégicas. |
| relatorio.txt | Relatórios gerenciais. |

Para consultar os arquivos gerados:

```bash
ls -lah in-out/output/
```

Por exemplo:

```bash
cat in-out/output/feedback.txt
```

A quantidade de informações registrada em cada arquivo depende das operações realizadas durante a execução.

Arquivos de saída podem ser recriados em execuções posteriores. Preserve separadamente aqueles que deseja manter.

---

## 8. Testes automatizados

Para compilar e executar os testes:

```bash
make test
```

Os testes são localizados na pasta:

```text
tests/
```

Os executáveis dos testes são gerados na pasta `bin/`.

---

## 9. Ferramentas auxiliares

O sistema disponibiliza ferramentas para manipulação dos dados históricos.

### Compilar ferramentas

```bash
make tools
```

### Importar histórico

```bash
make importar-historico
```

### Auditar histórico

```bash
make auditar-historico
```

---

## 10. Análise de memória

O Valgrind pode ser utilizado para investigar problemas de gerenciamento de memória.

Após compilar o modo headless:

```bash
make
```

Execute:

```bash
valgrind --leak-check=full \
         --show-leak-kinds=all \
         ./bin/f1_manager --mode season --seed 42
```

A análise deve considerar as informações apresentadas pelo Valgrind ao término da execução.

---

## 11. Comandos disponíveis

| Comando | Finalidade |
|---|---|
| make | Compilar o headless. |
| make run | Executar o headless. |
| make headless | Compilar o headless. |
| make run-headless | Executar o headless. |
| make cli | Compilar o executável de terminal. |
| make run-cli | Executar o mesmo modo headless. |
| make gui | Compilar a interface gráfica. |
| make run-gui | Executar a interface gráfica. |
| make deps-gui | Verificar dependências da SFML. |
| make test | Executar testes automatizados. |
| make tools | Compilar ferramentas auxiliares. |
| make importar-historico | Importar dados históricos. |
| make auditar-historico | Auditar dados históricos. |
| make clean | Limpar arquivos de compilação. |
| make help | Exibir os comandos disponíveis. |

---

## 12. Solução de problemas

### SFML não encontrada

Confira a instalação:

```bash
pkg-config --modversion sfml-graphics
make deps-gui
```

### Erros após alterações no código

Realize uma compilação limpa:

```bash
make clean
make -j4
```

Para a interface gráfica:

```bash
make clean
make gui
```

### Imagens ou recursos audiovisuais não carregados

Verifique se a pasta `assets/` está presente e se o programa foi executado a partir do diretório `F1-MANAGER`.

### Ambiente Windows

Para maior compatibilidade com os comandos do Makefile, recomenda-se utilizar WSL com Ubuntu.

---

## 13. Limpeza

Para remover os arquivos gerados durante a compilação:

```bash
make clean
```

O comando não remove os códigos-fonte nem os recursos gráficos do projeto.

---

[Voltar à apresentação principal](../README.md) | [Documentação técnica](README_TECNICO.md)