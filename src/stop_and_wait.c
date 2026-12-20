#include <stdio.h>

#define R_BPS 1000000.0
#define DATA_BYTES 1000.0
#define ACK_BYTES 40.0
#define TAU_MS 1.0
#define TIMEOUT_MS 12.0

#define T_F_MS  (DATA_BYTES * 8.0 / R_BPS * 1000.0)
#define T_A_MS  (ACK_BYTES  * 8.0 / R_BPS * 1000.0)

#define T_CYCLE_MS  (T_F_MS + TAU_MS + T_A_MS + TAU_MS)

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
    const double p_list[] = {0.0, 1e-3, 1e-2};
    const int n_p = (int)(sizeof(p_list) / sizeof(p_list[0]));

    printf("T_f = %.2f ms, T_a = %.2f ms, T = %.2f ms, timeout = %.1f ms\n\n",
           T_F_MS, T_A_MS, T_CYCLE_MS, TIMEOUT_MS);

    printf("    p    | Truyen lai TB | U ly thuyet | Overhead\n");
    printf("---------+---------------+-------------+---------\n");
    for (int i = 0; i < n_p; i++) {
        double p = p_list[i];
        double U = theory_U(p);
        printf(" %7.0e |    %8.4f   |   %6.2f %%  | %6.2f %%\n",
               p, theory_retrans(p), U * 100.0, (1.0 - U) * 100.0);
    }
    return 0;
}
