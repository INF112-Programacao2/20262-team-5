# Mercedes-AMG F1 Manager

<div align="center">

### GERENCIE. DESENVOLVA. COMPITA.

![C++](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-3-8CC445?style=for-the-badge&logo=sfml&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![Git](https://img.shields.io/badge/Git-F05032?style=for-the-badge&logo=git&logoColor=white)
![Build](https://img.shields.io/badge/Build-Makefile-00B5A4?style=for-the-badge)

**Universidade Federal de Viçosa — INF112 — Programação II**

**Grupo 5 | 2026/2**

[Apresentação](#apresentação) • [Interface](#interface-gráfica) • [Funcionalidades](#funcionalidades) • [Execução](#instalação-e-execução) • [Documentação](#documentação)

</div>

---

## Sobre o projeto

O **Mercedes-AMG F1 Manager** é um sistema de gerenciamento e simulação de Fórmula 1 desenvolvido em C++ para a disciplina INF112 — Programação II, da Universidade Federal de Viçosa.

O usuário assume o comando da Mercedes-AMG PETRONAS Formula One Team, sendo responsável pelas decisões esportivas, administrativas, financeiras e estratégicas da equipe durante uma temporada.

As demais equipes participam como adversárias controladas pelo simulador.

O projeto combina programação orientada a objetos, gerenciamento de recursos, simulação probabilística e uma interface gráfica inspirada em jogos de gerenciamento esportivo.

---

## Apresentação

Confira a introdução audiovisual desenvolvida para o sistema.

[▶ Assistir ao vídeo de introdução](./F1-MANAGER/assets/videos/intro/intro.mp4)

---

## Interface gráfica

A interface gráfica foi desenvolvida utilizando SFML 3, com identidade visual inspirada na Mercedes-AMG PETRONAS, utilizando elementos gráficos, animações, fotografias e recursos audiovisuais.

### 01 — Dashboard

Centro de comando da equipe, reunindo informações financeiras, esportivas e administrativas, além dos próximos eventos da temporada.

![Dashboard](./F1-MANAGER/docs/images/dashboard.png)

### 02 — Race Calendar

Calendário de competições com informações sobre os Grandes Prêmios e circuitos da temporada.

![Race Calendar](./F1-MANAGER/docs/images/calendar.png)

### 03 — Race Control

Central de gerenciamento das corridas, permitindo acompanhar as etapas, definir estratégias e consultar os resultados do simulador.

A apresentação audiovisual complementa a experiência de simulação.

![Race Control](./F1-MANAGER/docs/images/race.png)

### 04 — Driver Management

Departamento responsável pelo gerenciamento dos pilotos, acompanhamento de atributos, desempenho e contratos.

![Driver Management](./F1-MANAGER/docs/images/drivers.png)

### 05 — Staff Management

Departamento responsável pelo gerenciamento dos funcionários, seus cargos, salários e responsabilidades dentro da equipe.

![Staff Management](./F1-MANAGER/docs/images/staff.png)

### 06 — Financial Center

Centro financeiro responsável pelo acompanhamento do orçamento, receitas, despesas e movimentações financeiras da Mercedes.

![Financial Center](./F1-MANAGER/docs/images/finance.png)

---

## Funcionalidades

### Gerenciamento esportivo

- Administração da equipe Mercedes.
- Gerenciamento de pilotos.
- Gerenciamento de contratos.
- Consulta das equipes adversárias.
- Classificação de pilotos e construtores.
- Calendário de Grandes Prêmios.
- Histórico de resultados.
- Progressão da temporada.

### Engenharia e desenvolvimento

- Desenvolvimento dos carros.
- Manutenção dos componentes.
- Acompanhamento do desempenho.
- Gerenciamento do desgaste.
- Planejamento de estratégias de pneus.
- Estratégias de corrida.

### Gerenciamento administrativo

- Cadastro e gerenciamento de funcionários.
- Controle de cargos e responsabilidades.
- Controle de salários.
- Gerenciamento da moral da equipe.
- Administração do orçamento.
- Registro de receitas e despesas.

### Inteligência estratégica

- Análise de desempenho.
- Recomendações estratégicas.
- Acompanhamento da evolução da equipe.
- Relatórios gerenciais.
- Estatísticas individuais e coletivas.
- Consulta de informações históricas.

### Simulação de corridas

O simulador considera diferentes fatores que influenciam o desempenho dos competidores.

| Fator | Descrição |
|---|---|
| Pilotos | Atributos e desempenho individual. |
| Carros | Capacidade competitiva e condições dos componentes. |
| Clima | Influência das condições ambientais. |
| Pneus | Estratégias e desgaste. |
| Moral | Influência do ambiente interno da equipe. |
| Aleatoriedade | Variabilidade dos resultados esportivos. |

Os resultados são produzidos pelo núcleo de simulação. Os recursos audiovisuais possuem finalidade ilustrativa.

---

## Modos de execução

O sistema disponibiliza dois modos principais de execução.

| Modo | Descrição |
|---|---|
| GUI | Interface gráfica interativa desenvolvida utilizando SFML 3. |
| Headless | Execução automatizada pelo terminal, com processamento de arquivos e argumentos de linha de comando. |

O modo headless não necessita da interface gráfica nem de interação manual durante a execução.

```mermaid
flowchart TD
    A[Mercedes F1 Manager]

    A --> B[GUI - SFML 3]
    A --> C[Headless - Terminal]

    B --> D[Nucleo do sistema]
    C --> D

    D --> E[Gerenciamento]
    D --> F[Simulacao]
    D --> G[Financeiro]
    D --> H[Relatorios]
    D --> I[Dados e persistencia]
```

---

## Tecnologias utilizadas

| Tecnologia | Finalidade |
|---|---|
| C++17 | Desenvolvimento das funcionalidades e regras de negócio. |
| SFML 3 | Interface gráfica e recursos audiovisuais. |
| GNU Make | Automatização da compilação. |
| Git | Controle de versões. |
| GitHub | Desenvolvimento colaborativo. |
| FFmpeg | Preparação de recursos audiovisuais. |
| UML | Modelagem da arquitetura orientada a objetos. |
| Valgrind | Ferramenta de análise de memória. |

---

## Instalação e execução

Clone o repositório:

```bash
git clone https://github.com/INF112-Programacao2/20262-team-5.git
cd 20262-team-5/F1-MANAGER
```

### Modo headless

```bash
make
make run-headless
```

### Interface gráfica

```bash
make gui
make run-gui
```

### Testes automatizados

```bash
make test
```

### Comandos disponíveis

```bash
make help
```

Para informações sobre dependências e configuração do ambiente, consulte o [Manual de instalação](./F1-MANAGER/README_INSTALACAO.md).

---

## Documentação

| Documento | Descrição |
|---|---|
| [Manual de instalação](./F1-MANAGER/README_INSTALACAO.md) | Dependências, compilação e execução. |
| [Documentação técnica](./F1-MANAGER/README_TECNICO.md) | Arquitetura, conceitos de POO e implementação. |
| [Diagrama de classes](./F1-MANAGER/docs/Diagrama_De_Classes-F1.svg) | Modelagem UML do sistema. |
| [Documento do projeto](./F1-MANAGER/docs/SISTEMA_DE_GERENCIAMENTO_DE%20FORMULA_1.pdf) | Documentação complementar do sistema. |

---

## Contexto acadêmico

| Informação | Descrição |
|---|---|
| Instituição | Universidade Federal de Viçosa |
| Disciplina | INF112 — Programação II |
| Período | 2026/2 |
| Grupo | 5 |
| Projeto | Mercedes-AMG F1 Manager |
| Linguagem | C++17 |

---

## Créditos e direitos autorais

Este projeto foi desenvolvido exclusivamente para fins acadêmicos e educacionais.

As marcas, logotipos, fotografias e demais recursos relacionados à Fórmula 1 pertencem aos seus respectivos titulares.

O projeto não possui associação, patrocínio ou vínculo oficial com a Fórmula 1, a FIA ou a Mercedes-AMG PETRONAS Formula One Team.

---

<div align="center">

### MERCEDES COMMAND CENTER

**Engineering performance. Managing excellence.**

Universidade Federal de Viçosa — 2026

</div>