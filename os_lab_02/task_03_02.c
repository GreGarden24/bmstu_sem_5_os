#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>

int main(void) {
    double x;
	double eps;
	double a;
	double s = 0.0;
	int i = 1;

	printf("%d Введите аргумент функции в интервале от -1 до 1:\n", getpid());
	if (scanf("%lf", &x) != 1 || fabs(x) > 1.0) {
		printf("%d Ошибка: аргумент должен принадлежать интервалу от -1 до 1.\n", getpid());
		return EXIT_FAILURE;
	}
	printf("%d Введите точность в интервале от 0 до 1:\n", getpid());
	if (scanf("%lf", &eps) != 1 || eps <= 0.0 || eps > 1.0) {
		printf("%d Ошибка: точность должна быть больше 0 и меньше 1\n", getpid());
		return EXIT_FAILURE;
	}
	a = x;
	s += a;

	while (fabs(a) >= eps)
	{
		a *= (-i * x * x) / (i + 2);
		s += a;
		i += 2;
	}
	printf("%d Ответ: %.6lf\n", getpid(), s);

    return 0;
}