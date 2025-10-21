
#include <stdio.h>     
#include <stdlib.h>     
#include <string.h>     
#include <unistd.h>     
#include <sys/socket.h> 
#include <netinet/in.h> 
#include <time.h>       

#define PORTA 5000      
#define TAMANHO_BUFFER 1024 

// uma funcao nossa para lidar com erros 
// se algo critico der errado, a gente chama ela
void trataErro(const char *mensagem) {
    perror(mensagem); // perror imprime nossa msg e o erro do sistema
    exit(EXIT_FAILURE); // fecha o programa e avisa que deu ruim
}

// essa e a funcao que tem toda a logica do servidor
void processaComando(char *comando, char *resposta) {
    
    // compara o comando recebido com "TIME"
    if (strcmp(comando, "TIME") == 0) {
        // se for TIME, pega a hora do pc
        time_t agora = time(NULL);
        struct tm *tempoInfo = localtime(&agora);
        // formata a hora bonitinho na string de resposta
        strftime(resposta, TAMANHO_BUFFER - 1, "Hora atual: %H:%M:%S", tempoInfo);

    // se nao for TIME, testa se e "STATUS"
    } else if (strcmp(comando, "STATUS") == 0) {
        // se for, so copia a string de status pra resposta
        strcpy(resposta, "Servidor ativo e aguardando conexões");

    // se nao for STATUS, testa se comeca com ECHO  
    } else if (strncmp(comando, "ECHO ", 5) == 0) {
        // se for, copia pra resposta so o que vem depois do ECHO 
        // (comando + 5 pula os 5 primeiros caracteres)
        strcpy(resposta, comando + 5);

    // se nao for ECHO, testa se e "EXIT"
    } else if (strcmp(comando, "EXIT") == 0) {
        // avisa que vai encerrar
        strcpy(resposta, "Conexão encerrada");

    // se nao for nenhum dessess
    } else {
        // avisa que o comando ta errado
        strcpy(resposta, "Comando desconhecido.");
    }
}

// aqui comeca o programa principal
int main() {
    // variaveis para guardar os "telefones" (sockets)
    // um pro servidor (geral) e um pro cliente (especifico)
    int socketServidor, socketCliente; 
    
    // structs para guardar as infos de endereco (ip e porta)
    struct sockaddr_in enderecoServidor, enderecoCliente;
    
    // variavel pra guardar o tamanho da struct do cliente
    socklen_t tamanhoCliente = sizeof(enderecoCliente);
    
    // espacos na memoria (buffers) pra guardar o que a gente recebe e envia
    char dadosRecebidos[TAMANHO_BUFFER];
    char resposta[TAMANHO_BUFFER];

    // criar o socket (o "telefone" principal do servidor)
    // AF_INET = familia de protocolos (internet, ip)
    // SOCK_STREAM = tipo do socket (tcp, confiavel)
    socketServidor = socket(AF_INET, SOCK_STREAM, 0);
    if (socketServidor < 0) {
        trataErro("Erro ao criar o socket");
    }

    // antes de usar a struct de endereco, e bom limpar ela
    memset(&enderecoServidor, 0, sizeof(enderecoServidor));
    // configura o endereco do servidor
    enderecoServidor.sin_family = AF_INET; // familia internet (ip)
    enderecoServidor.sin_addr.s_addr = INADDR_ANY; // aceita conexao de qualquer ip da maquina
    enderecoServidor.sin_port = htons(PORTA); // define a porta 

    // fazer o "bind" (vincular o socket a porta)
    if (bind(socketServidor, (struct sockaddr *)&enderecoServidor, sizeof(enderecoServidor)) < 0) {
        trataErro("Erro ao fazer o bind");
    }

    // colocar o socket em modo "listen" (escuta)
    if (listen(socketServidor, 5) < 0) {
        trataErro("Erro ao escutar");
    }
    printf("Servidor iniciado na porta %d\n", PORTA); // avisa que o servidor ta no ar

    // loop infinito 
    while (1) {
        // aceitar uma conexao
        // a funcao 'accept' bloqueia o programa e fica esperando alguem conectar
        // quando alguem conecta, ela devolve um novo socket so pra esse cliente
        socketCliente = accept(socketServidor, (struct sockaddr *)&enderecoCliente, &tamanhoCliente);
        if (socketCliente < 0) {
            // se der ruim ao aceitar, so avisa e volta pro inicio do loop
            perror("Erro ao aceitar conexão");
            continue; // pula pro proximo loop
        }
        printf("Cliente conectado\n"); // avisa que alguem conectou

        // loop de comunicacao 
        while (1) {
            // limpa o buffer de dados recebidos antes de usar
            memset(dadosRecebidos, 0, TAMANHO_BUFFER);

            // ler os dados do cliente
            // a funcao 'read' tambem bloqueia e fica esperando o cliente mandar algo
            int bytesLidos = read(socketCliente, dadosRecebidos, TAMANHO_BUFFER - 1);
            
            // se o cliente desconectou (bytesLidos <= 0), a gente sai desse loop
            if (bytesLidos <= 0) {
                break; // sai do loop de comunicacao
            }

            // o cliente geralmente manda um enter no final, vamos tirar
            dadosRecebidos[strcspn(dadosRecebidos, "\r\n")] = 0;
            printf("Comando recebido: %s\n", dadosRecebidos); 
            
            // limpa o buffer de resposta
            memset(resposta, 0, TAMANHO_BUFFER);
            // chama nossa funcao pra processar o comando
            processaComando(dadosRecebidos, resposta);
            
            // enviar a resposta de volta pro cliente
            write(socketCliente, resposta, strlen(resposta));

            // se o comando foi EXIT, a gente tem que fechar a conexao
            if (strcmp(dadosRecebidos, "EXIT") == 0) {
                break; 
            }
        }

        // fechar a conexao com esse cliente especifico
        close(socketCliente);
        printf("Conexão encerrada.\n"); // avisa que o cliente foi embora
        // agora o loop 'while (1)' principal volta pro 'accept' e espera um novo cliente
    }

    // esse codigo aqui embaixo nunca vai ser executado, mas e boa pratica
    close(socketServidor);
    return 0;
}