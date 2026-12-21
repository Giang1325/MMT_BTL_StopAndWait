#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define R_BPS 1000000.0
#define DATA_BYTES 1000.0
#define ACK_BYTES 40.0
#define TAU_MS 1.0
#define TIMEOUT_MS 12.0
#define LAMBDA_PER_MS 0.05
#define QUEUE_SIZE 1000
#define SEED 3375u

#define T_F_MS (DATA_BYTES * 8.0 / R_BPS * 1000.0)
#define T_A_MS (ACK_BYTES  * 8.0 / R_BPS * 1000.0)

#define T_CYCLE_MS (T_F_MS + TAU_MS + T_A_MS + TAU_MS)

double rand_uniform(void)
{
    return (rand() + 1.0) / (RAND_MAX + 2.0);
}

int is_lost(double p)
{
    return rand_uniform() < p;
}

double exp_interval(double lambda)
{
    return -log(rand_uniform()) / lambda;
}

typedef struct {
    double arrival[QUEUE_SIZE];
    int head;
    int tail;
    int count;
} Queue;

void queue_init(Queue *qu)
{
    qu->head  = 0;
    qu->tail  = 0;
    qu->count = 0;
}

int queue_push(Queue *qu, double t_arrival)
{
    if (qu->count == QUEUE_SIZE) {
        return 0;
    }
    qu->arrival[qu->tail] = t_arrival;
    qu->tail = (qu->tail + 1) % QUEUE_SIZE;
    qu->count++;
    return 1;
}

int queue_pop(Queue *qu, double *t_arrival)
{
    if (qu->count == 0) {
        return 0;
    }
    *t_arrival = qu->arrival[qu->head];
    qu->head = (qu->head + 1) % QUEUE_SIZE;
    qu->count--;
    return 1;
}

double theory_retrans(double p)
{
    double q = (1.0 - p) * (1.0 - p);
    return 1.0 / q - 1.0;
}

double theory_U(double p)
{
    double ET = T_CYCLE_MS + theory_retrans(p) * TIMEOUT_MS;
    return T_F_MS / ET;
}

int main(void)
{
    srand(SEED);

    const double p_list[] = {0.0, 1e-3, 1e-2};
    const int n_p = (int)(sizeof(p_list) / sizeof(p_list[0]));

    printf("T_f = %.2f ms, T_a = %.2f ms, T = %.2f ms, timeout = %.1f ms\n\n", T_F_MS, T_A_MS, T_CYCLE_MS, TIMEOUT_MS);
    printf("    p    | Truyen lai TB | U ly thuyet | Overhead\n");
    printf("---------+---------------+-------------+---------\n");
    for (int i = 0; i < n_p; i++) {
        double p = p_list[i];
        double U = theory_U(p);
        printf(" %7.0e |    %8.4f   |   %6.2f %%  | %6.2f %%\n", p, theory_retrans(p), U * 100.0, (1.0 - U) * 100.0);
    }

    printf("\n=== Kiem tra ham ngau nhien va hang doi ===\n");

    long n_lost = 0;
    for (long k = 0; k < 1000000; k++) {
        n_lost += is_lost(0.01);
    }
    printf("Test 1: ti le mat = %.4f %% (ky vong 1 %%)\n", n_lost / 1000000.0 * 100.0);

    double sum_gap = 0.0;
    for (long k = 0; k < 1000000; k++) {
        sum_gap += exp_interval(LAMBDA_PER_MS);
    }
    printf("Test 2: khoang cach TB = %.3f ms (ky vong %.1f ms)\n", sum_gap / 1000000.0, 1.0 / LAMBDA_PER_MS);

    Queue qu;
    double t_out;
    queue_init(&qu);
    queue_push(&qu, 1.5);
    queue_push(&qu, 2.5);
    queue_push(&qu, 3.5);
    printf("Test 3: lay ra theo thu tu:");
    while (queue_pop(&qu, &t_out)) {
        printf(" %.1f", t_out);
    }
    printf("  (ky vong 1.5 2.5 3.5)\n");
    printf("        lay tiep khi rong -> %d (ky vong 0)\n", queue_pop(&qu, &t_out));

    return 0;
}
