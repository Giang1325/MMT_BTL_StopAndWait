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

typedef struct {
    long   n_sent_ok;
    long   n_retrans;
    long   n_rx_new;
    long   n_rx_dup;
    long   n_drop_full;
    double t_busy;
    double t_end;
} SimResult;

SimResult simulate(double p, long n_packets)
{
    SimResult r = {0};
    Queue qu;
    queue_init(&qu);
    double t = 0.0;
    double next_arrival = exp_interval(LAMBDA_PER_MS);
    double t_arr;
    int tx_seq = 0;
    int rx_expected = 0;
    while (r.n_sent_ok < n_packets) {
        while (next_arrival <= t) {
            if (!queue_push(&qu, next_arrival)) {
                r.n_drop_full++;
            }
            next_arrival += exp_interval(LAMBDA_PER_MS);
        }
        if (qu.count == 0) {
            t = next_arrival;
            continue;
        }
        queue_pop(&qu, &t_arr);
        int got_ack = 0;
        while (!got_ack) {
            if (!is_lost(p)) {
                if (tx_seq == rx_expected) {
                    r.n_rx_new++;
                    rx_expected = 1 - rx_expected;
                } else {
                    r.n_rx_dup++;
                }
                if (!is_lost(p)) {
                    got_ack = 1;
                }
            }
            if (got_ack) {
                t += T_CYCLE_MS;
                r.t_busy += T_CYCLE_MS;
            } else {
                t += TIMEOUT_MS;
                r.t_busy += TIMEOUT_MS;
                r.n_retrans++;
            }
        }
        r.n_sent_ok++;
        tx_seq = 1 - tx_seq;
    }
    r.t_end = t;
    return r;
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

    const double p_list[] = {0.0, 1e-4, 1e-3, 5e-3, 1e-2, 5e-2, 1e-1, 2e-1};
    const int n_p = (int)(sizeof(p_list) / sizeof(p_list[0]));
    const long N_PACKETS = 100000;

    printf("T_f = %.2f ms, T_a = %.2f ms, T = %.2f ms, timeout = %.1f ms, N = %ld goi\n\n", T_F_MS, T_A_MS, T_CYCLE_MS, TIMEOUT_MS, N_PACKETS);
    printf("    p    | Truyen lai TB (MP / LT) |   U (MP / LT)   | Overhead MP\n");
    printf("---------+-------------------------+-----------------+------------\n");

    FILE *f = fopen("results/ket_qua.csv", "w");
    if (f == NULL) {
        printf("Khong mo duoc results/ket_qua.csv\n");
        return 1;
    }
    fprintf(f, "p,U_mo_phong,U_ly_thuyet\n");

    for (int i = 0; i < n_p; i++) {
        double p = p_list[i];
        SimResult r = simulate(p, N_PACKETS);

        double retrans_sim = (double)r.n_retrans / r.n_sent_ok;
        double U_sim = r.n_sent_ok * T_F_MS / r.t_busy;

        printf(" %7.0e |    %7.4f / %7.4f    | %6.2f / %6.2f%% |  %6.2f %%\n", p, retrans_sim, theory_retrans(p), U_sim * 100.0, theory_U(p) * 100.0, (1.0 - U_sim) * 100.0);
        printf("         | RX nhan moi = %ld, trung = %ld, bo do day = %ld\n", r.n_rx_new, r.n_rx_dup, r.n_drop_full);
        fprintf(f, "%g,%.4f,%.4f\n", p, U_sim * 100.0, theory_U(p) * 100.0);
    }
    fclose(f); 

    fflush(stdout);
    if (system("python plot.py") != 0) {
        printf("Chua ve duoc do thi (kiem tra Python va matplotlib)\n");
    }
    return 0;
}
