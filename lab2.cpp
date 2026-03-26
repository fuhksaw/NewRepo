#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <locale.h>


//структура рядов
typedef struct {
	float (*next)(float prev, float x, int n);
	float first_term;
	const char* name;
} rows;

//функции перехода к следующему члену:

float sin_next(float prev, float x, int n) {
	return (prev * (-1) * x * x)/(2 * n * (2 * n + 1));
}

float cos_next(float prev, float x, int n) {
	return (prev * (-1) * x * x) / ((2 * n - 1) * (2 * n));
}

float exp_next(float prev, float x, int n) {
	return (prev * x) / n;
}

// ln(x) = 2 * (t + t^3/3 + t^5/5 +...), где t = (x-1)/(x+1)
float ln_next(float prev, float x, int n) {
	float t = (x - 1.0f) / (x + 1.0f);
	return (prev * t * t * (2 * n - 1)) / (2 * n + 1);
}



//прямое суммирование
float sum_direct(rows r, float x, int n) {
	if (n <= 0)
		return 0;

	float term = r.first_term;
	float sum = term;

	for (int i = 1; i < n; i++) {
		term = r.next(term, x, i);
		sum += term;
	}
	return sum;
}



//обратное суммирование
float sum_reverse(rows r, float x, int n) {
	if (n <= 0)
		return 0;

	float* terms = (float*)malloc(sizeof(float) * n);
	
	
	if (terms == NULL) {
		printf("Ошибка выделения памяти\n");
		return 0;
	}

	float term = r.first_term;
	terms[0] = term;

	for (int i = 1; i < n; i++) {
		term = r.next(term, x, i);
		terms[i] = term;
	}

	float sum = 0;
	for (int i = n - 1; i >= 0; i--) {
		sum += terms[i];
	}

	free(terms);
	return sum;
}


//алгоритм Кэхэна
float sum_kahan(rows r, float x, int n) {
	if (n <= 0) return 0;

	float sum = 0.0f;
	float c = 0.0f; 
	float term = r.first_term;

	sum = term;

	for (int i = 1; i < n; i++) {
		term = r.next(term, x, i);
		float y = term - c;
		float t = sum + y;
		c = (t - sum) - y;
		sum = t;
	}
	return sum;
}


//сравнение результатов
void test_f(rows r, float x, float value, int n) {

	float dir = sum_direct(r, x, n);
	float rev = sum_reverse(r, x, n);
	float kah = sum_kahan(r, x, n);

	printf("Функция: %s\n", r.name);
	printf("| МЕТОД        |    РЕЗУЛЬТАТ     |    ПОГРЕШНОСТЬ    |\n");
	printf("---------------------------------------------\n");
	printf("| Прямой:      |   %10.8f    |    %10.8f    |\n", dir, fabs(value - dir));
	printf("| Обратный:    |   %10.8f    |    %10.8f    |\n", rev, fabs(value - rev));
	printf("| Кэхэна:      |   %10.8f    |    %10.8f    |\n", kah, fabs(value - kah));


	float min_error = fabs(value - dir);
	const char* best_method = "прямой";

	if (fabs(value - rev) < min_error) {
		min_error = fabs(value - rev);
		best_method = "обратный";
	}

	if (fabs(value - kah) < min_error) {
		min_error = fabs(value - kah);
		best_method = "Кэхэна";
	}
	printf("Наиболее точный метод: %s, (погрешность = %.10f)\n\n", best_method, min_error);
}


int main() {
	setlocale(LC_ALL, "Rus");

	printf("Сравнение методов суммирования рядов\n\n");

	float x;
	printf("Введите точку x, в которой будет вычисляться значение функции (например, 0,5): \n");
	scanf_s("%f", &x);

	int n;
	printf("Введите кол-во слагаемых n (n>0): \n");
	scanf_s("%d", &n);

	float t = (x - 1.0f) / (x + 1.0f);
	float ln_first = 2.0f * t;

	//инициализация структур
	rows sin_rows = { sin_next, x, "sin(x)" };
	rows cos_rows = { cos_next, 1.0f, "cos(x)" };
	rows exp_rows = { exp_next, 1.0f, "exp(x)" };
	rows ln_rows = { ln_next, ln_first, "ln(x)" };
	
	test_f(sin_rows, x, sinf(x), n);
	test_f(cos_rows, x, cosf(x), n);
	test_f(exp_rows, x, expf(x), n);
	test_f(ln_rows, x, logf(x), n);

	return 0;
}