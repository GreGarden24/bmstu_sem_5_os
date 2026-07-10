#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>

int main(void) {
    int x, y;
    printf("%d Введите координаты вектора из первой четверти:\n", getpid());
    if (scanf("%d", &x) != 1 || x < 0) {
        printf("%d Ошибка: были введены некорректные координаты\n", getpid());
        return 1;
    }
    if (scanf("%d", &y) != 1 || y < 0) {
        printf("%d Ошибка: были введены некорректные координаты\n", getpid());
        return 1;
    }

    printf("%d Длина вектора: %lf\n", getpid(), sqrt(x * x + y * y));
}
