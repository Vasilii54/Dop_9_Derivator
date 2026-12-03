#include "./code/header.h"

#include "./code/tree.c"
#include "./code/derivation.c"
#include "./code/taylor.c"
/*
    DONE: чтение в инфиксной форме, переделать графический Дамп, дифференцирование
    DONE: упрощение выражения: подсчёт констант, умножение на 0, 1, деление на 1.
    DONE: надо упрощать дерево до тех пор, пока оно не станет равным предыдущему шагу
    DONE: другие переменные (y, z и тд), производная от которых по x равна нулю, а также их подстановка через аргумент va_args в функции calculate_tree
    DONE: GLUE работает и с корнем
    DONE: формула Тейлора
    DONE: считывание выражения не только в полной скобочной записи, возможность пробелов в файле, запись результата с пробелами, запись результата в LaTex

    TODO: в language превратить my_t в tree_node_t и пусть строится не выражение, а дерево. Переделай дифференциатор и чтение.
    TODO: sin, cos и т.д.
*/

int main() {
    do_language();

    derivate_on_tree("./examples/data.txt");

    MY_TYPE x0 = 1; MY_TYPE x = 1.0001; int accuracy = 10;

    double result = Taylor("./examples/data.txt", x, x0, accuracy);

    ON_DBG(("Результат разложения функции по формуле Тейлора при x = %f, стремящемся к %f с точностью до o(x^%d) равен %f\n", x, x0, accuracy, result);)

    return 0;
}