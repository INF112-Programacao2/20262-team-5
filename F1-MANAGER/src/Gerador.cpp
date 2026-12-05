#include <fstream>
#include <iostream>
#include <cstdlib>
#include "Gerador.hpp"

int Gerador::gerarNumero(int min, int max) {
    srand(time(0));


    // rand % max gera um numero de 0 a max
    // rand % max + min gera um numero de min a max
    return rand() % max + min;
}

void Gerador::gerarSequencia(std::ofstream& input, std::ofstream& descricaoInput){
    int enumeracao = 1;
    bool rodar = true;
    while(rodar){ //editar pra arrumar a conndicao de parada
        int n = gerarNumero(1, 7);
        input << n << std::endl;
        descricaoInput << enumeracao << ". ";
        enumeracao++;
        switch(n){
            case 0:
                rodar = false;
                descricaoInput << "Fechar o programa" << std::endl;
            break;
            case 1:
                descricaoInput << "Abrir CAMPEONATO E CALENDARIO << \n";
                n = gerarNumero(0, 6);
                switch(n){
                    case 0:
                        descricaoInput << "Voltar << \n";
                    break;
                    case 1:
                        descricaoInput << "Exibir Calendario completo << \n";
                    break;
                    case 2:
                        descricaoInput << "Simular GP atual << \n";
                    break;
                    case 3:
                        descricaoInput << "Avancar para a proxima etapa << \n";
                    break;
                    case 4:
                        descricaoInput << "Exibir Resultado do ultimo GP << \n";
                    break;
                    case 5:
                        descricaoInput << "Ebibir Classificacao de Pilotos << \n";
                    break;
                    case 6:
                        descricaoInput << "Exibir Classificacao de Construtores << \n";
                    break;
                    default:   
                        std::cerr << "Algo deu errado no gerador de opcao para CALENDARIO E CAMPEONATO" << std::endl;
                        return;
                }
                n=1;
            break;
            case 2:
            break;
            case 3:
            break;
            case 4:
            break;
            case 5:
            break;
            case 6:
            break;
            case 7:
            break;
            default:
                std::cerr << "Algo deu errado na geracao do arquivo de input" << std::endl;
                return;
        }
    }
}