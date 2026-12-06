#include <fstream>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include "Gerador.hpp"

int Gerador::gerarNumero(int min, int max) {
    // rand % max gera um numero de 0 a max-1
    // rand % rand() % (max - min + 1) + min gera um numero de min a max
    return rand() % (max - min + 1) + min;
}

std::string Gerador::gerarNome(){
    int n = rand() % 15;
    switch(n){
        case 0: return "Leonardo";
        case 1: return "Augusto";
        case 2: return "Fabiano";
        case 3: return "Eduardo";
        case 4: return "Maria";
        case 5: return "Frederico";
        case 6: return "Pedro";
        case 7: return "Catarina";
        case 8: return "Carlos";
        case 9: return "Luciano";
        case 10: return "Davi";
        case 11: return "Julia";
        case 12: return "Camila";
        case 13: return "Henrique";
        case 14: return "Rogerio";
        default: break;
    }
    return "error";
}

std::string Gerador::gerarEspecialidade(){
    int n = rand() % 7;
    switch(n){
        case 0: return "Tecnologia";
        case 1: return "Metalurgia";
        case 2: return "Aerodinamica";
        case 3: return "Borracharia";
        case 4: return "Atrito";
        case 5: return "Eficiencia";
        case 6: return "Velocidade";
        default: break;
    }
    return "error";
}

void Gerador::registrarFuncionario(std::ofstream& input, std::ofstream& descricaoInput, int cargo){
    std::string nome = gerarNome();
    std::string especialidade;
    int n;

    input << nome << std::endl;
    descricaoInput << "Nome escolhido: " << nome << std::endl;
    n = gerarNumero(18, 100);
    input << n << std::endl;
    descricaoInput << "Idade escolhida: " << n << std::endl;
    n = gerarNumero(1000, 1000000);
    input << n << std::endl;
    descricaoInput << "Salario Escolhido: " << n << std::endl;

    switch(cargo){
        case 1:
            especialidade = gerarEspecialidade();
            input << especialidade << std::endl;
            descricaoInput << "Especialidade escolhida: " << especialidade << std::endl;
        return;
        case 2:
            n = gerarNumero(0, 100);
            input << n << std::endl;
            descricaoInput << "Habilidade escolhida: " << n << std::endl;
        return;
        case 3:
            n = gerarNumero(0, 50);
            input << n << std::endl;
            descricaoInput << "Experiencia escolhida: " << n << std::endl;
        return;
        case 4:
            n = gerarNumero(0, 50);
            input << n << std::endl;
            descricaoInput << "Experiencia escolhida: " << n << std::endl;
        return; 
    }
}

void Gerador::gerarSequencia(std::ofstream& input, std::ofstream& descricaoInput){
    int n;
    int n1;
    int rodada = 0;
    int enumeracao = 1;
    bool voltar = false;

    //CONTRATACAO DE 4 FUNCIONARIOS ANTES DE SIMULAR
    while(rodada < 26){

        if(rodada==0){
            for(int i=0; i<4; i++){
                input << 3 << std::endl;
                descricaoInput << enumeracao << ". ";
                descricaoInput << "Abrir PILOTOS, FUNCIONARIOS E MORAL\n";
                input << 1 << std::endl;
                descricaoInput << "Contratar funcionario selecionado\n";
                n = gerarNumero(1, 4);
                input << n << std::endl;
                registrarFuncionario(input, descricaoInput, n);
                input << 0 << std::endl;
                descricaoInput << "Voltar" << std::endl;
                enumeracao++;
            }
        }

        //ABERTURA DO CALENDARIO ANTES DE SIMULAR - E NA RODADA 12
        if(rodada==0 || rodada==12){
            input << 1 << std::endl << 1 << std::endl;
            descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nExibir Calendario completo" << std::endl;
            enumeracao++;
        }

        //PAGAMENTO DA FOLHA SALARIAL, CONSULTA DA MORAL, REUNIAO DE MORAL, MANUTENCAO E EXIBIR CARROS EM 8 16
        if(rodada==8 || rodada==16){
            input << 3 << std::endl << 3 << std::endl;
            descricaoInput << enumeracao << ". Abrir PILOTOS, FUNCIONARIOS E MORAL\nPagar funcionarios e salarios" << std::endl;
            enumeracao++;

            input << 3 << std::endl << 4 << std::endl;
            descricaoInput << enumeracao << ". Abrir PILOTOS, FUNCIONARIOS E MORAL\nConsultar moral da equipe" << std::endl;
            enumeracao++;
            
            input << 3 << std::endl << 5 << std::endl;
            descricaoInput << enumeracao << ". Abrir PILOTOS, FUNCIONARIOS E MORAL\nRealizar Reuniao de Motivacao" << std::endl;
            enumeracao++;

            input << 2 << std::endl << 3 << std::endl;
            descricaoInput << enumeracao << ". Abrir GARAGEM E DESENVOLVIMENTO\nRealizar manutencao" << std::endl;
            enumeracao++;
            n = gerarNumero(1, 2);//selecao de pilotos
            input << n << std::endl;
            if(n==1){
                descricaoInput << "George Russel selecionado\n";
            }else if(n==2){
                descricaoInput << "Kimi Antonelli selecionado\n";
            }
            while(!voltar){
                n = gerarNumero(1, 3);
                input << n << std::endl;
                switch(n){
                    case 1:
                        descricaoInput << "Revisao leve selecionado\n";
                    break;
                    case 2:
                        descricaoInput << "Revisao media selecionado\n";
                    break;
                    case 3:
                        descricaoInput << "Revisao total selecionada\n";
                    break;
                    default:
                        std::cerr << "Algo deu errado na selecao de manutencao" << std::endl;
                }
                voltar = true;
            }
            voltar = false;
        }

        //MUDAR A ESTRATEGIA, MELHORAR O CARRO E MOSTRAR AS CLASSIFICACOES NAS 12;
        if(rodada==12){
            input << 5 << std::endl << 1 << std::endl;
            descricaoInput << enumeracao << ". Abrir ESTRATEGIA E SIMULACAO\nPlanejar pneus e pit stop" << std::endl;
            enumeracao++;
            n = gerarNumero(1, 2);
            input << n << std::endl;
            if(n==1){
                descricaoInput << "George Russell escolhido" << std::endl;
            }else{
                descricaoInput << "Kimi Antonelli escolhido" << std::endl;
            }
            n1 = gerarNumero(1, 3);
            input << n1 << std::endl;
            descricaoInput << "Pneu 1 escolhido: " << n1 << std::endl;
            n = gerarNumero(1, 3);
            while(n == n1){ //variavel auxiliar usada para que os 2 pneus sejam diferentes
                n = gerarNumero(1, 3);
            }
            input << n << std::endl;
            descricaoInput << "Pneu 2 escolhido: " << n << std::endl;
            n = gerarNumero(1, 19);
            input << n << std::endl;
            descricaoInput << "Volta escolhida: " << n << std::endl;
            n=1;

            input << 2 << std::endl << 2 << std::endl;
            descricaoInput << enumeracao << ". Abrir GARAGEM E DESENVOLVIMENTO\nMelhorar componentes" << std::endl;
            enumeracao++;
            n = gerarNumero(1, 2);//selecao de pilotos
            input << n << std::endl;
            if(n==1){
                descricaoInput << "George Russel selecionado\n";
            }else if(n==2){
                descricaoInput << "Kimi Antonelli selecionado\n";
            }else{ 
                std::cerr << "Algo deu errado na selecao de pilotos" << std::endl;
                return;
            }
            while(!voltar){
                n = gerarNumero(1, 4);//selecao de pecas
                input << n << std::endl;
                switch(n){
                    case 1:
                        descricaoInput << "Motor selecionado\n";
                    break;
                    case 2:
                        descricaoInput << "Freio selecionado\n";
                    break;
                    case 3:
                        descricaoInput << "Suspensao selecionada\n";
                    break;
                    case 4:
                        descricaoInput << "Chassi selecionado\n";
                    break;
                    default:
                        std::cerr << "Algo deu errado na selecao de partes" << std::endl;
                }
                //modo de sair da repeticao - sera feito da mesma forma em estruturas similares
                n = 0;
                input << 0 << std::endl;
                descricaoInput << "Voltar" << std::endl;
                voltar = true;
            }
            voltar = false;

            input << 1 << std::endl << 5 << std::endl;
            descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nEbibir Classificacao de Pilotos" << std::endl;
            enumeracao++;

            input << 1 << std::endl << 6 << std::endl;
            descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nExibir Classificacao de Construtores" << std::endl;
            enumeracao++;
        }

        if(rodada==24){
            input << 1 << std::endl << 5 << std::endl;
            descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nEbibir Classificacao de Pilotos" << std::endl;
            enumeracao++;

            input << 1 << std::endl << 6 << std::endl;
            descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nExibir Classificacao de Construtores" << std::endl;
            enumeracao++;

            input << 0 << std::endl;
            descricaoInput << enumeracao << ". Fechar o programa" << std::endl;
            return;
        }

        //SIMULAR ETAPA E PASSAR PARA A PROXIMA
        input << 1 << std::endl << 2 << std::endl;
        descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nSimular GP atual" << std::endl;
        enumeracao++;

        input << 1 << std::endl << 3 << std::endl;
        descricaoInput << enumeracao << ". Abrir CAMPEONATO E CALENDARIO\nAvancar para a proxima etapa" << std::endl;
        enumeracao++;
        rodada++;
    }
}

void Gerador::gerarSequenciaAleatoria(std::ofstream& input, std::ofstream& descricaoInput){
    int enumeracao = 1; //variavel que conta as acoes feitas
    bool voltar = false; //variavel auxiliar para algumas tarefas que envolvem repeticao
    std::string especialidade; //variavel auxiliar para adicionar alguns funcionarios
    int n1; //varial auxiliar para gerar 2 numeros diferentes

    bool gpPendente = true;
    while(enumeracao <= 20){ //O programa ira rodar aleatoriamente 20x - como nao ha nenhum padra, levaria muito tempo ate chegar ao fim do campeonato
        int n = gerarNumero(1, 6);
        input << n << std::endl;
        descricaoInput << enumeracao << ". "; //Apenas uma contagem das acoes feitas para facilitar os testes
        enumeracao++;
        switch(n){
            // na maior parte dos casos o 0 sera omitido - o computador nao ira se arrepender de tomar uma acao
            case 1:
                descricaoInput << "Abrir CAMPEONATO E CALENDARIO\n";
                n = gerarNumero(1, 6);
                if (n == 3 && gpPendente) n = 2;
                if (n == 2 && !gpPendente) n = 3;
                if (n == 2) gpPendente = false;
                else if (n == 3) gpPendente = true;
                input << n << std::endl;
                switch(n){
                    case 0:
                        descricaoInput << "Voltar\n";
                    break;
                    case 1:
                        descricaoInput << "Exibir Calendario completo\n";
                    break;
                    case 2:
                        descricaoInput << "Simular GP atual\n";
                    break;
                    case 3:
                        descricaoInput << "Avancar para a proxima etapa\n";
                    break;
                    case 4:
                        descricaoInput << "Exibir Resultado do ultimo GP\n";
                    break;
                    case 5:
                        descricaoInput << "Ebibir Classificacao de Pilotos\n";
                    break;
                    case 6:
                        descricaoInput << "Exibir Classificacao de Construtores\n";
                    break;
                    default:   
                        std::cerr << "Algo deu errado no gerador de opcao para CALENDARIO E CAMPEONATO" << std::endl;
                        return;
                }
                n=1;
            break;
            case 2:
                descricaoInput << "Abrir GARAGEM E DESENVOLVIMENTO\n";
                n = gerarNumero(1, 4);
                input << n << std::endl;
                switch(n){
                    case 0:
                        descricaoInput << "Voltar\n";
                    break; 
                    case 1:
                        descricaoInput << "Consultar carros da Mercedes\n";
                    break;
                    case 2:
                        descricaoInput << "Melhorar componentes \n";
                        n = gerarNumero(1, 2);//selecao de pilotos
                        input << n << std::endl;
                        if(n==1){
                            descricaoInput << "George Russel selecionado\n";
                        }else if(n==2){
                            descricaoInput << "Kimi Antonelli selecionado\n";
                        }else{ 
                            std::cerr << "Algo deu errado na selecao de pilotos" << std::endl;
                            return;
                        }
                        while(!voltar){
                            n = gerarNumero(1, 4);//selecao de pecas
                            input << n << std::endl;
                            switch(n){
                                case 1:
                                    descricaoInput << "Motor selecionado\n";
                                break;
                                case 2:
                                    descricaoInput << "Freio selecionado\n";
                                break;
                                case 3:
                                    descricaoInput << "Suspensao selecionada\n";
                                break;
                                case 4:
                                    descricaoInput << "Chassi selecionado\n";
                                break;
                                default:
                                    std::cerr << "Algo deu errado na selecao de partes" << std::endl;
                            }
                            //modo de sair da repeticao - sera feito da mesma forma em estruturas similares
                            n = 0;
                            input << 0 << std::endl;
                            descricaoInput << "Voltar" << std::endl;
                            voltar = true;
                        }
                        voltar = false;
                        n=2;
                    break;
                    case 3:
                        descricaoInput << "Realizar manutencao" << std::endl;
                        while(!voltar){
                            n = gerarNumero(1, 2);//selecao de pilotos
                            input << n << std::endl;
                            if(n==1){
                                descricaoInput << "George Russel selecionado\n";
                            }else if(n==2){
                                descricaoInput << "Kimi Antonelli selecionado\n";
                            }
                            n = gerarNumero(1, 3);
                            input << n << std::endl;
                            switch(n){
                                case 1:
                                    descricaoInput << "Revisao leve selecionado\n";
                                break;
                                case 2:
                                    descricaoInput << "Revisao media selecionado\n";
                                break;
                                case 3:
                                    descricaoInput << "Revisao total selecionada\n";
                                break;
                                default:
                                    std::cerr << "Algo deu errado na selecao de manutencao" << std::endl;
                            }
                            voltar = true;
                        }
                        voltar = false;
                        n=2;
                    break;
                    case 4:
                        descricaoInput << "Consultar evolucao dos carros selecionada\n";
                    break;
                    default:
                        std::cerr << "Algo deu errado no gerador de opcao para GARAGEM E DESENVOLVIMENTO" << std::endl;
                        return;
                }
                n=2;
            break;
            case 3:
                descricaoInput << "Abrir PILOTOS, FUNCIONARIOS E MORAL\n";
                n = gerarNumero(1, 5);
                input << n << std::endl;
                switch(n){
                    case 0:
                        descricaoInput << "Voltar\n";
                    break;
                    case 1:
                        descricaoInput << "Contratar funcionario selecionado\n";
                        n = gerarNumero(1, 4);
                        while(!voltar){
                            input << n << std::endl;
                            switch(n){
                                case 0:
                                    descricaoInput << "Voltar\n";
                                    voltar = true;
                                break;
                                //por ser uma implementacao mais robusta e repetitiva, o registro dos funcionarios foi feito separadamente
                                case 1:
                                    descricaoInput << "Engenheiro selecionado\n";
                                    registrarFuncionario(input, descricaoInput, 1);
                                break;
                                case 2:
                                    descricaoInput << "Mecanico selecionado\n";
                                    registrarFuncionario(input, descricaoInput, 2);
                                break;
                                case 3:
                                    descricaoInput << "Estrategista selecionado\n";
                                    registrarFuncionario(input, descricaoInput, 3);
                                break;
                                case 4:
                                    descricaoInput << "Chefe da equipe selecionado\n";
                                    registrarFuncionario(input, descricaoInput, 4);
                                break;
                            }
                            n = 0;
                        }
                        voltar = false;
                        n = 1;
                    break;
                    case 2:
                        descricaoInput << "Consultar funcionarios e salarios" << std::endl;
                    break;
                    case 3:
                        descricaoInput << "Pagar funcionarios e salarios" << std::endl;
                    break;
                    case 4:
                        descricaoInput << "Consultar moral da equipe" << std::endl;
                    break;
                    case 5:
                        descricaoInput << "Realizar Reuniao de Motivacao" << std::endl;
                    break;
                    default:
                        std::cerr << "Algo deu errado no gerador de PILOTOS, FUNCIONARIOS E MORAL" << std::endl;
                    break;
                }
            break;
            case 4: // como financeiro so tem 1 opcao, a solucao eh mais direta
                descricaoInput << "Abrir FINANCEIRO E ORCAMENTO" << std::endl;
                input << 1 << std::endl;
                descricaoInput << "Consultar financeiro e transacoes" << std::endl;
            break;
            case 5:
                descricaoInput << "Abrir ESTRATEGIA E SIMULACAO" << std::endl;
                n = gpPendente ? gerarNumero(1, 2) : 2;
                input << n << std::endl;
                switch(n){
                    case 0:
                        descricaoInput << "Voltar" << std::endl;
                    break;
                    case 1:
                        descricaoInput << "Planejar pneus e pit stop" << std::endl;
                        n = gerarNumero(1, 2);
                        input << n << std::endl;
                        if(n==1){
                            descricaoInput << "George Russell escolhido" << std::endl;
                        }else{
                            descricaoInput << "Kimi Antonelli escolhido" << std::endl;
                        }
                        n1 = gerarNumero(1, 3);
                        input << n1 << std::endl;
                        descricaoInput << "Pneu 1 escolhido: " << n1 << std::endl;
                        n = gerarNumero(1, 3);
                        while(n == n1){ //variavel auxiliar usada para que os 2 pneus sejam diferentes
                            n = gerarNumero(1, 3);
                        }
                        input << n << std::endl;
                        descricaoInput << "Pneu 2 escolhido: " << n << std::endl;
                        n = gerarNumero(1, 19);
                        input << n << std::endl;
                        descricaoInput << "Volta escolhida: " << n << std::endl;
                        n=1;
                    break;
                    case 2:
                        descricaoInput << "Consultar inteligencia estrategica" << std::endl;
                    break;
                    case 3:
                        descricaoInput << "Aplicar investimento recomendado" << std::endl;
                        n = gerarNumero(1, 8);
                        input << n << std::endl;
                        switch(n){
                            case 0:
                                descricaoInput << "Voltar" << std::endl;
                            break;
                            case 1:
                                descricaoInput << "Kimi Antonelli - freio escolhido" << std::endl;
                            break;
                            case 2:
                                descricaoInput << "George Russell - freio escolhido" << std::endl;
                            break;
                            case 3:
                                descricaoInput << "Kimi Antonelli - motor escolhido" << std::endl;
                            break;
                            case 4: 
                                descricaoInput << "George Russel - motor escolhido" << std::endl;
                            break;
                            case 5:
                                descricaoInput << "George Russel - suspensao escolhido" << std::endl;
                            break;
                            case 6:
                                descricaoInput << "Kimi Antonelli - suspensao escolhido" << std::endl;
                            break;
                            case 7:
                                descricaoInput << "George Russel - chassi escolhido" << std::endl;
                            break;
                            case 8:
                                descricaoInput << "Kimi Antonelli - chassi escolhido" << std::endl;
                            break;
                            default:
                                std::cerr << "Houve algum erro na escolha de opcoes para aplicar investimentno recomendado" << std::endl;
                            break;
                        }
                        n=3;
                    break;
                    default:
                    break;
                }
            break;
            case 6:
                descricaoInput << "Abrir RELATORIOS E ESTATISTICAS" << std::endl;
                n = gerarNumero(1, 5);
                input << n << std::endl;
                switch(n){
                    case 0:
                        descricaoInput << "Voltar" << std::endl;
                    break;
                    case 1:
                        descricaoInput << "Exibir Relatorio gerencial da temporada" << std::endl;
                    break;
                    case 2:
                        descricaoInput << "Exportar relatorio gerencial" << std::endl;
                    break;
                    case 3:
                        descricaoInput << "Exportar evolucao da Mercedes" << std::endl;
                    break;
                    case 4:
                        descricaoInput << "Exportar plano estrategico" << std::endl;
                    break;
                    case 5:
                        descricaoInput << "Consultar historico F1" << std::endl;
                        n = gerarNumero(1, 100);
                        input << n << std::endl;
                        descricaoInput << "ID escolhido: " << n << std::endl;
                    break;
                    default:
                        std::cerr << "Algo deu errado na geracao de opcoes para RELATORIOS E ESTATISTICAS" << std::endl;
                    break;
                }
                n=6;
            break;
            default:
                std::cerr << "Algo deu errado na geracao do arquivo de input" << std::endl;
                return;
        }
        descricaoInput << std::endl;
    }
    input << 0 << std::endl; // quebra de linha para separar cada acao
    descricaoInput << "Fechar o programa" << std::endl;
}