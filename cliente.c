#include <stdio.h>      
#include <stdlib.h>    
#include <string.h>     
#include <unistd.h>    
#include <sys/socket.h> 
#include <netinet/in.h> 
#include <arpa/inet.h> 

#define PORTA 5000              
#define TAMANHO_BUFFER 1024    
#define IP_SERVIDOR "127.0.0.1" 

// funcao pra lidar com erros 
void trataErro(const char *mensagem) {
    perror(mensagem); // imprime a nossa mensagem e o erro do sistema
    exit(EXIT_FAILURE); // fecha o programa avisando que deu ruim
}

// aqui comeca o programa do cliente
int main() {
    int socketCliente; // variavel para guardar nosso "telefone" 
    struct sockaddr_in enderecoServidor; // struct pra guardar o endereco do servidor
    char bufferEnvio[TAMANHO_BUFFER];    // espaco na memoria pra guardar o que vamos enviar
    char bufferResposta[TAMANHO_BUFFER]; // espaco pra guardar o que o servidor responder

    // criar o socket do cliente 
    socketCliente = socket(AF_INET, SOCK_STREAM, 0);
    if (socketCliente < 0) {
        trataErro("Erro ao criar o socket");
    }

    // prepara o "endereco" do servidor pra gente poder se conectar
    memset(&enderecoServidor, 0, sizeof(enderecoServidor)); // primeiro, limpa a struct
    enderecoServidor.sin_family = AF_INET; // familia de protocolo (internet, ip)
    enderecoServidor.sin_port = htons(PORTA); // a porta do servidor (htons converte pra rede)
    
    // converte o ip "127.0.0.1" para um formato que a rede entende
    if (inet_pton(AF_INET, IP_SERVIDOR, &enderecoServidor.sin_addr) <= 0) {
        trataErro("Endereço IP inválido");
    }

    // conectar ao servidor
    // aqui a gente realmente "liga" pro servidor
    // se o servidor nao estiver rodando, vai dar erro aqui
    if (connect(socketCliente, (struct sockaddr *)&enderecoServidor, sizeof(enderecoServidor)) < 0) {
        trataErro("Erro ao conectar");
    }
    printf("Conectando ao servidor...\n"); 

    // loop pra ficar enviando comandos
    while (1) {
        printf("Digite um comando: "); // pede pro usuario digitar algo
        
        // le o que o usuario digitou 
        if (fgets(bufferEnvio, TAMANHO_BUFFER, stdin) == NULL) {
            break; 
        }

        bufferEnvio[strcspn(bufferEnvio, "\r\n")] = 0;
        
        // enviar o comando para o servidor
        // 'write' manda os dados pelo "fio do telefone"
        write(socketCliente, bufferEnvio, strlen(bufferEnvio));

        // esperar e mostrar a resposta do servidor
        memset(bufferResposta, 0, TAMANHO_BUFFER); 
        
        // 'read' fica esperando o servidor mandar alguma coisa de volta
        int bytesLidos = read(socketCliente, bufferResposta, TAMANHO_BUFFER - 1);
        
        // se o servidor desconectar, o read retorna 0 ou -1
        if (bytesLidos <= 0) {
            printf("Servidor desconectou.\n");
            break; 
        }

        // imprime a resposta que recebemos
        printf("Resposta do servidor: %s\n", bufferResposta);

        // se a resposta do servidor for de encerramento, a gente para tambem
        if (strcmp(bufferResposta, "Conexão encerrada") == 0) {
            break; 
        }
    }

    // desliga a chamada
    close(socketCliente);
    return 0; 
}