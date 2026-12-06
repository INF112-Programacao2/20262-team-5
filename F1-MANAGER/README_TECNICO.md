# Documentação técnica

**Mercedes-AMG F1 Manager**

**INF112 — Programação II | Universidade Federal de Viçosa**

[Voltar à apresentação principal](../README.md)

---

## 1. Visão geral da arquitetura

O Mercedes-AMG F1 Manager utiliza uma arquitetura modular, organizada a partir dos conceitos de programação orientada a objetos.

A interface gráfica e o modo headless são separados dos componentes responsáveis pelas regras de gerenciamento e simulação.

Essa organização possibilita a utilização do núcleo do sistema por diferentes formas de execução.

```mermaid
flowchart TD
    A[Interface grafica]
    B[Modo headless]

    A --> C[Nucleo do sistema]
    B --> C

    C --> D[Gerenciamento esportivo]
    C --> E[Gerenciamento administrativo]
    C --> F[Gerenciamento financeiro]
    C --> G[Simulador]
    C --> H[Inteligencia estrategica]

    D --> I[Dados do sistema]
    E --> I
    F --> I
    G --> I
    H --> I
```

O diagrama acima representa uma visão conceitual da arquitetura.

---

## 2. Organização do repositório

```text
20262-team-5/
├── .gitignore
├── README.md
└── F1-MANAGER/
    ├── assets/
    ├── data/
    ├── docs/
    │   ├── images/
    │   ├── Diagrama_De_Classes-F1.svg
    │   └── SISTEMA_DE_GERENCIAMENTO_DE FORMULA_1.pdf
    ├── include/
    ├── src/
    ├── tests/
    ├── tools/
    ├── in-out/
    │   ├── input/
    │   └── output/
    ├── Makefile
    ├── README_INSTALACAO.md
    └── README_TECNICO.md
```

### Responsabilidades dos diretórios

| Diretório | Responsabilidade |
|---|---|
| assets/ | Recursos gráficos e audiovisuais. |
| data/ | Dados utilizados pelo sistema. |
| docs/ | Documentação, diagramas e imagens. |
| include/ | Declarações de classes e interfaces. |
| src/ | Implementação dos componentes. |
| tests/ | Testes automatizados. |
| tools/ | Ferramentas auxiliares. |
| in-out/ | Entradas e saídas do modo headless. |
| build/ | Arquivos intermediários de compilação. |
| bin/ | Executáveis gerados. |

As pastas `build/` e `bin/` são geradas durante a compilação e não precisam ser versionadas.

---

## 3. Diagrama de classes

A modelagem das classes representa os componentes do sistema, suas responsabilidades e seus relacionamentos.

![Diagrama de classes](./docs/Diagrama_De_Classes-F1.svg)

[Visualizar diagrama de classes completo](./docs/Diagrama_De_Classes-F1.svg)

O documento complementar do projeto também está disponível:

[Documento de gerenciamento de Fórmula 1](./docs/SISTEMA_DE_GERENCIAMENTO_DE%20FORMULA_1.pdf)

---

## 4. Módulos do sistema

### 4.1 Gerenciamento esportivo

Responsável pelos elementos associados ao campeonato e ao desempenho esportivo.

Principais responsabilidades:

- Gerenciamento de pilotos.
- Organização das equipes.
- Controle do calendário.
- Registro de resultados.
- Atualização das classificações.
- Progressão das etapas.

### 4.2 Gerenciamento administrativo

Responsável pela estrutura interna da equipe Mercedes.

O gerenciamento de funcionários permite administrar os profissionais envolvidos nas operações da equipe, considerando seus cargos, responsabilidades e informações contratuais.

Esse módulo também se relaciona com as operações financeiras e com a administração da equipe.

### 4.3 Gerenciamento financeiro

Responsável pelo controle dos recursos disponíveis.

Principais responsabilidades:

- Controle do orçamento.
- Registro de receitas.
- Registro de despesas.
- Consulta de movimentações.
- Acompanhamento dos recursos financeiros.

### 4.4 Engenharia e desenvolvimento

Responsável pelo gerenciamento dos veículos e das condições competitivas da Mercedes.

As operações relacionadas aos carros permitem acompanhar o desenvolvimento, a manutenção e o desempenho dos componentes.

### 4.5 Simulador

Responsável pela execução das etapas do campeonato e pela produção dos resultados esportivos.

O simulador considera os atributos dos competidores e os fatores associados às condições das corridas.

### 4.6 Inteligência estratégica

Responsável pelo processamento de informações de desempenho e pela produção de análises que auxiliam as decisões administrativas e esportivas.

Entre os componentes relacionados encontram-se:

- InteligenciaEstrategica.
- EvolucaoMercedes.
- RelatorioGerencial.

---

## 5. Conceitos de programação orientada a objetos

### Encapsulamento

A organização em classes permite proteger os atributos internos dos objetos e controlar seu acesso por meio de operações específicas.

Dessa forma, as alterações nos estados dos objetos podem respeitar as regras estabelecidas pelo sistema.

### Abstração

Os elementos do ambiente da Fórmula 1 são representados por objetos que concentram os dados e comportamentos relevantes ao gerenciamento.

Pilotos, funcionários, equipes, veículos, circuitos e corridas são exemplos de entidades modeladas.

### Herança

A herança permite representar especializações de entidades que compartilham características e comportamentos.

Esse conceito é especialmente relevante na representação da estrutura de funcionários.

### Polimorfismo

O polimorfismo permite trabalhar com comportamentos especializados por meio de interfaces comuns, reduzindo a necessidade de duplicação de operações.

### Composição e associação

Os componentes do sistema estabelecem relacionamentos entre si.

Uma equipe se relaciona com seus pilotos, funcionários e veículos, enquanto o campeonato organiza suas etapas e resultados.

### Modularização

A divisão entre declarações, implementações, testes e interfaces facilita a manutenção e a identificação das responsabilidades de cada componente.

### Tratamento de exceções

O tratamento de exceções possibilita lidar com situações inválidas durante o processamento do sistema, evitando que determinadas falhas sejam ignoradas.

### Gerenciamento de memória

A organização dos objetos e seus ciclos de vida constitui uma preocupação relevante durante o desenvolvimento em C++.

Ferramentas como o Valgrind podem auxiliar na identificação de problemas relacionados à memória.

---

## 6. Funcionamento do simulador

O fluxo geral de simulação de uma etapa pode ser representado da seguinte forma:

```mermaid
flowchart TD
    A[Selecionar etapa] --> B[Preparar equipe]
    B --> C[Consultar condicoes da corrida]
    C --> D[Definir estrategias]
    D --> E[Executar simulacao]
    E --> F[Produzir resultados]
    F --> G[Atualizar classificacao]
    G --> H[Registrar informacoes]
    H --> I{Temporada concluida?}
    I -->|Nao| A
    I -->|Sim| J[Resultados finais]
```

Esse fluxo representa conceitualmente a progressão do campeonato.

### Fatores considerados

| Fator | Influência |
|---|---|
| Atributos dos pilotos | Desempenho individual. |
| Condições dos carros | Capacidade competitiva. |
| Clima | Variação das condições da etapa. |
| Pneus | Estratégia e desgaste. |
| Moral | Condições internas da equipe. |
| Aleatoriedade | Variabilidade da simulação. |

O desempenho esportivo não depende exclusivamente de um único atributo.

As condições dos competidores e as decisões realizadas durante o gerenciamento influenciam os resultados produzidos.

---

## 7. Interface gráfica

A interface gráfica utiliza SFML 3.

A biblioteca é responsável pelos recursos de apresentação visual, gerenciamento da janela, eventos e reprodução de áudio.

O código de entrada da interface gráfica encontra-se em:

```text
src/main_gui.cpp
```

Os recursos utilizados pela interface são organizados na pasta `assets/`.

A apresentação gráfica não substitui o núcleo de gerenciamento e simulação.

O vídeo utilizado durante a apresentação de uma corrida possui finalidade ilustrativa.

---

## 8. Modo headless

O ponto de entrada do modo headless encontra-se em:

```text
src/main_headless.cpp
```

A configuração da execução utiliza argumentos de linha de comando por meio de:

```cpp
int main(int argc, char* argv[])
```

O processamento dos argumentos é realizado com auxílio de `ConfiguracaoHeadless`.

O modo headless permite realizar operações automatizadas sem depender da interface gráfica.

### Fluxo de processamento

```mermaid
flowchart TD
    A[Argumentos do terminal] --> B[Configuracao Headless]
    B --> C[Entrada gerada ou personalizada]
    C --> D[Processamento das operacoes]
    D --> E[Nucleo do sistema]
    E --> F[Arquivos de saida]
    F --> G[Finalizacao]
```

### Configuração da execução

O modo headless permite informar uma seed por meio dos argumentos do programa.

Exemplo:

```bash
make run-headless SEED=42
```

A utilização de uma seed possibilita controlar a inicialização da geração pseudoaleatória e realizar verificações de reprodutibilidade.

### Validação de execução não interativa

```bash
make run-headless < /dev/null
```

A execução padrão de temporada completa foi concluída utilizando esse comando, sem necessidade de interação pelo teclado.

---

## 9. Manipulação de arquivos

O modo headless utiliza a estrutura:

```text
in-out/input/
in-out/output/
```

Os arquivos de entrada representam as operações a serem processadas.

Os arquivos de saída registram informações esportivas, administrativas, financeiras e estratégicas produzidas durante a execução.

A centralização dessas informações facilita a inspeção dos resultados e a realização de testes automatizados.

---

## 10. Recursos audiovisuais

A interface gráfica utiliza recursos organizados por finalidade dentro da pasta `assets/`.

Entre os recursos disponíveis estão:

- Fotografias dos pilotos.
- Emblemas das equipes.
- Bandeiras.
- Fotografias e traçados dos circuitos.
- Ícones de navegação.
- Fontes.
- Áudios.
- Vídeos.

Os vídeos de introdução e corrida encontram-se, respectivamente, em:

```text
assets/videos/intro/intro.mp4
assets/videos/race/race.mp4
```

A utilização desses recursos busca complementar a apresentação das funcionalidades do sistema.

---

## 11. Compilação

O processo de compilação é automatizado pelo GNU Make.

O Makefile utiliza C++17 e mantém as dependências gráficas separadas da compilação padrão.

### Opções do compilador

```text
-std=c++17
-O2
-Wall
-Wextra
-Wpedantic
```

A opção `STRICT=1` acrescenta `-Werror`.

### Executáveis principais

```text
bin/f1_manager
bin/f1_manager_gui
```

O primeiro corresponde ao modo headless, enquanto o segundo corresponde à interface gráfica.

A biblioteca SFML 3 é necessária somente para a compilação e execução da GUI.

---

## 12. Testes automatizados

Os testes são organizados no diretório `tests/`.

O Makefile identifica os arquivos que seguem o padrão:

```text
teste_*.cpp
```

Cada teste é compilado em um executável separado e vinculado aos componentes do núcleo do sistema.

Entre os testes desenvolvidos estão:

```text
tests/teste_inteligencia_estrategica.cpp
tests/teste_evolucao_mercedes.cpp
tests/teste_relatorio_gerencial.cpp
```

Para executar a suíte de testes:

```bash
make test
```

Os testes contribuem para a verificação das funcionalidades e para a identificação de regressões durante o desenvolvimento.

---

## 13. Controle de versões

O desenvolvimento utiliza Git e GitHub para organização e integração das contribuições dos integrantes do grupo.

O arquivo `.gitignore` é utilizado para evitar o versionamento de arquivos temporários, executáveis, dependências locais e resultados gerados automaticamente.

A documentação e os códigos-fonte permanecem versionados no repositório.

---

## 14. Considerações finais

O Mercedes-AMG F1 Manager reúne diferentes conceitos apresentados durante a disciplina INF112, aplicando-os ao desenvolvimento de um sistema de gerenciamento esportivo.

A separação entre interface gráfica, processamento automatizado e regras de negócio permite explorar diferentes formas de interação com o sistema.

O projeto também integra conhecimentos de manipulação de arquivos, testes, compilação automatizada, versionamento e modelagem orientada a objetos.

---

[Voltar à apresentação principal](../README.md) | [Manual de instalação](README_INSTALACAO.md)