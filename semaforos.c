#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <math.h>

int *buffer;
int N, M, T;
int in = 0, out = 0;
int produced = 0, consumed = 0;
int *primosPorThread;

sem_t empty, full, mutex;

int ehPrimo(long long int n) {
    if (n <= 1) return 0;
    if (n == 2) return 1;
    if (n % 2 == 0) return 0;
    for (int i = 3; i <= sqrt(n); i += 2)
        if (n % i == 0) return 0;
    return 1;
}

void* produtor(void* arg) {
    while (produced < N) {
        // Espera espaço no buffer
        sem_wait(&empty);
        sem_wait(&mutex);

        int count = 0;
        while (count < M && produced < N) {
            buffer[in] = produced + 1;
            in = (in + 1) % M;
            produced++;
            count++;
        }

        sem_post(&mutex);

        // Libera um "full" para cada item produzido
        for (int i = 0; i < count; i++)
            sem_post(&full);
    }

    sem_wait(&mutex);
    sem_post(&mutex);

    // Libera consumidoras que possam estar bloqueadas
    for (int i = 0; i < T; i++)
        sem_post(&full);

    pthread_exit(NULL);
}

void* consumidor(void* arg) {
    int id = *((int*)arg);
    int countPrimos = 0;

    while (1) {
        sem_wait(&full);
        sem_wait(&mutex);

        // Verifica se há algo a consumir
        if (consumed >= N) {
            sem_post(&mutex);
            break;
        }

        int valor = buffer[out];
        out = (out + 1) % M;
        consumed++;

        // Se o buffer esvaziou, libera o produtor
        if ((produced - consumed) == 0)
            sem_post(&empty);

        sem_post(&mutex);

        if (ehPrimo(valor))
            countPrimos++;
    }

    primosPorThread[id] = countPrimos;
    pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <N> <M> <T>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    N = atoi(argv[1]);
    M = atoi(argv[2]);
    T = atoi(argv[3]);

    if (N <= 0 || M <= 0 || T <= 0 || M > N) {
        fprintf(stderr, "Erro: certifique-se de que N, M e T sejam positivos e M <= N.\n");
        exit(EXIT_FAILURE);
    }

    buffer = malloc(M * sizeof(int));
    primosPorThread = calloc(T, sizeof(int));

    sem_init(&empty, 0, 1);
    sem_init(&full, 0, 0);
    sem_init(&mutex, 0, 1);

    pthread_t prod, cons[T];
    int ids[T];

    pthread_create(&prod, NULL, produtor, NULL);
    for (int i = 0; i < T; i++) {
        ids[i] = i;
        pthread_create(&cons[i], NULL, consumidor, &ids[i]);
    }

    pthread_join(prod, NULL);
    for (int i = 0; i < T; i++)
        pthread_join(cons[i], NULL);

    int total = 0, vencedor = 0;
    for (int i = 0; i < T; i++) {
        total += primosPorThread[i];
        //printf("Thread %d contou %d primos. \n", i, primosPorThread[i]);
        if (primosPorThread[i] > primosPorThread[vencedor])
            vencedor = i;
    }
    //printf("\n");

    printf("N=%d, M=%d, T=%d | ", N, M, T);

    printf("Total de primos: %d; ", total);
    printf("Vencedor: Thread %d com %d primos\n",
           vencedor, primosPorThread[vencedor]);

    free(buffer);
    free(primosPorThread);
    sem_destroy(&empty);
    sem_destroy(&full);
    sem_destroy(&mutex);

    return 0;
}
