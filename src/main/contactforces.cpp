// findContactForces (main/quaternionToMatrix), on its own.
#include "body.h"

// The forces that keep `n` touching points from going into each other: `acc` is how fast each would come apart without them, `a` (n by n) how a force at
// one point works on the others, `f` gets the forces. At most 16 points. One point after the other is taken in, its force raised until it stands still
// (Baraff's way).
void findContactForces(int n, float *acc, float *a, float *f)
{
    int held[16];
    float *row[16];
    float b[16];
    float m[16][16];
    float df[16];
    float da[16];
    int i, j, k;
    for (i = 0; i < n; i++) {
        f[i] = 0.0f;
        held[i] = 0;
        row[i] = a + i * n;
    }
    for (int d = 0; d < n; d++) {
        if (acc[d] > 0.0f)
            continue;
        int next;
        do {
            // what the forces of the points that are held must do when that of point d grows by one
            int c = 0;
            for (i = 0; i < d; i++) {
                if (held[i])
                    b[c++] = -row[d][i];
            }
            int r = 0;
            for (i = 0; i < d; i++) {
                if (held[i]) {
                    int s = 0;
                    for (j = 0; j < d; j++) {
                        if (held[j])
                            m[r][s++] = row[i][j];
                    }
                    r++;
                }
            }
            // the matrix and b were printed here: retail still counts through both (0x0015B880 to 0x0015B8E4), with nothing in the loops
            for (i = 0; i < c; i++) {
                for (j = 0; j < c; j++) {
                }
            }
            for (i = 0; i < c; i++) {
            }
            for (k = 0; k < c; k++) {
                float part = 1.0f / m[k][k];
                for (i = k + 1; i < c; i++) {
                    float times = m[i][k] * part;
                    for (j = k + 1; j < c; j++)
                        m[i][j] -= m[k][j] * times;
                    b[i] -= b[k] * times;
                }
            }
            for (j = c - 1; j >= 0; j--) {
                float x = b[j] / m[j][j];
                b[j] = x;
                for (i = j - 1; j >= 0; j--)
                    b[i] -= m[i][j] * x;
            }
            c = 0;
            for (i = 0; i < d; i++) {
                if (held[i])
                    df[i] = b[c++];
                else
                    df[i] = 0.0f;
            }
            df[d] = 1.0f;
            for (i = 0; i < n; i++) {
                float sum = 0.0f;
                for (k = 0; k <= d; k++)
                    sum += df[k] * row[i][k];
                da[i] = sum;
            }
            // as far as nothing changes
            float step = 1e7f;
            next = -1;
            if (da[d] > 0.0f) {
                next = d;
                step = -acc[d] / da[d];
            }
            for (i = 0; i < d; i++) {
                if (held[i]) {
                    if (f[i] < 0.0f) {
                        float s = -f[i] / df[i];
                        if (s < step) {
                            step = s;
                            next = i;
                        }
                    }
                } else {
                    if (acc[i] < 0.0f) {
                        float s = -acc[i] / da[i];
                        if (s < step) {
                            step = s;
                            next = i;
                        }
                    }
                }
            }
            for (i = 0; i <= d; i++)
                f[i] += step * df[i];
            for (i = 0; i < n; i++)
                acc[i] += step * da[i];
            held[next] = !held[next];
        } while (next != d);
    }
}
