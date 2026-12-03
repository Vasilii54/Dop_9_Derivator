#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdint.h>
#include <assert.h>
#include <stdarg.h>
#include <math.h>
#include <ctype.h>
#include <stdarg.h>

#include <windows.h>
#include <locale.h>

typedef double MY_TYPE;

enum some_constants {
    LEFT_NODE, // положения вершины относительно её родителя
    RIGHT_NODE,
    ROOT_NODE,
    PREFIX_NOTATION, // типы нотаций для записи и чтения деревьев
    POSTFIX_NOTATION,
    INFIX_NOTATION,
    INTO_LATEX,
    FULL_VIEW, // режимы отображения в графическом Дампе
    QUICK_VIEW,
    NUM, // типы данных в вершине
    OP,
    VAR
};

#ifdef DEBUG_MODE
#define ON_DBG(...) __VA_ARGS__
#else
#define ON_DBG(...)
#endif

// если что-то идёт не так, можно увеличить эти константы
#define LEN_DATA 100
#define MX_READ 5000
#define NUM_OF_NODES 200
#define DEPTH_OF_TREE 30

#define BOTH_KIDS(x) ((x->left) && (x->right))
#define NO_KIDS(x) (!(x->left) && !(x->right))

#define ANCHOR printf("This is line %d\n", __LINE__);

#define IS_INT(x) (((x - '0') > 0) && ((x - '0') <= 9)) // возвращает 1 для чисел [1, 9], т.е. без нуля

#define IS_ONE(x) (((x) -> type == NUM) && ((x) -> data == 1))
#define IS_ZERO(x) (((x) -> type == NUM) && ((x) -> data == 0))

#define IS_NUM(x) ((x) -> type == NUM)

struct tree_node_t {
    struct tree_node_t* self;
    struct tree_node_t* parent;
    
    int type;
    MY_TYPE data;

    struct tree_node_t* left;
    struct tree_node_t* right;
};

#include "graphical_dump.c"

void end(char* ts, FILE* Dump_file, ...);
void print_node(struct tree_node_t* node);
int free_tree(struct tree_node_t* node);

ssize_t get_file_size(const char *path);

struct tree_node_t* init_node(struct tree_node_t* parent, const char* data, uint8_t side); // side записаны в enum

void write_tree_into_file(const char* path, struct tree_node_t* parent, int mode);

void write_tree_in_file     (struct tree_node_t* parent, FILE* output);
void write_tree_in_file_pre (struct tree_node_t* parent, FILE* output);
void write_tree_in_file_post(struct tree_node_t* parent, FILE* output);

void write_tree_in_file_tex(struct tree_node_t* parent, FILE* output);

int get_num_of_nodes(char* buffer, ssize_t size);

void cpy_without_whitespaces(char* clear_buff, char* buffer);

struct tree_node_t* get_tree_from_file(const char* path, int mode); // ЧИТАЛКА
// непосредственные читалки из разных нотаций
int read_tree_pre(const char* buffer, int* pos,
                  struct tree_node_t** node,
                  struct tree_node_t* parent, int side);
int read_tree    (const char* buffer, int* pos,
                  struct tree_node_t** node,
                  struct tree_node_t* parent, int side);

// Функции для игры в акинатора
void derivate_on_tree(const char* path);
void do_language();

void print_path(struct tree_node_t *node, int *idx, char (*list)[LEN_DATA], int mode); // от mode зависит нужна ли печать пути во время исполнения

int my_strlen(char str[LEN_DATA]);

// функции для дифференцирования
void derivate(struct tree_node_t* data);
struct tree_node_t* cpy_node(struct tree_node_t* parent, struct tree_node_t* src, int side);
void simplify(struct tree_node_t* data);
void GLUE(struct tree_node_t* parent, struct tree_node_t* curr, struct tree_node_t* kid);
int calculate(struct tree_node_t* data); // функция для подсчёта констант
void calculate_tree(struct tree_node_t* data, int n, ...); // вычисление дерева
void make_calculations_on_tree(struct tree_node_t* data); // рекурсивные вызовы calculate
void substitution(struct tree_node_t* data, MY_TYPE x, char name); // подстановка

// Функциии для вычисления по Тейлору
double Taylor(const char* path, MY_TYPE x, MY_TYPE x0, int accuracy);
unsigned long long factorial(int n);
void write_taylor_coefs(const char* path, double* k, int accuracy, MY_TYPE x0);

// DONE: чтение в инфиксной форме, переделать графический Дамп, дифференцирование
// DONE: упрощение выражения: подсчёт констант, умножение на 0, 1, деление на 1.
// DONE: надо упрощать дерево до тех пор, пока оно не станет равным предыдущему шагу
// DONE: другие переменные (y, z и тд), производная от которых по x равна нулю, а также их подстановка через аргумент va_args в функции calculate_tree
// DONE: GLUE работает и с корнем

// TODO: формула Тейлора
// TODO: считывание выражения не только в полной скобочной записи, возможность пробелов в файле, запись результата с пробелами, запись результата в LaTex

// в тейлоре нужны коэффициенты, Latex
int main() {
    do_language();

    derivate_on_tree("./examples/data.txt");

    MY_TYPE x0 = 1; MY_TYPE x = 1.0001; int accuracy = 10;

    double result = Taylor("./examples/data.txt", x, x0, accuracy);

    ON_DBG(("Результат разложения функции по формуле Тейлора при x = %f, стремящемся к %f с точностью до o(x^%d) равен %f\n", x, x0, accuracy, result);)

    return 0;
}

double Taylor(const char* path, MY_TYPE x, MY_TYPE x0, int accuracy) {
    char* ts = get_time();
    FILE* Dump_file = get_dump_file(ts);
    
    double result = 0;

    struct tree_node_t* data = get_tree_from_file(path, INFIX_NOTATION);
    add_picture(ts, data, Dump_file, "Прочитал в функции Тейлора", QUICK_VIEW);

    struct tree_node_t* cpy = cpy_node(NULL, data, ROOT_NODE);
    
    calculate_tree(cpy, 1, x, 'x');

    add_picture(ts, cpy, Dump_file, "Вычислил f(0)", QUICK_VIEW);

    result += cpy -> data;
    free(cpy);

    double k[accuracy] = {};
    k[0] = result;
    // printf("Koэффициент при x^0 равен %f\n", result);

    for(int i = 1; i < accuracy; ++i) {
        struct tree_node_t* cpy = cpy_node(NULL, data, ROOT_NODE);
        for(int j = 0; j < i; ++j) {
            derivate(cpy);
            simplify(cpy);
        }
        calculate_tree(cpy, 1, x0, 'x');
        double delta = (cpy -> data) * pow(x - x0, i) / factorial(i);
        // printf("Koэффициент при x^%d равен %f\n", i, (cpy -> data) / factorial(i));
        k[i] = (cpy -> data) / factorial(i);
        ON_DBG(printf("i = %d, изменение результата = %f\n", i, delta);)
        result += delta;
        free(cpy);
    }
    
    // вывод коэффициентов многочлена функции

    write_taylor_coefs("./results/taylor.tex", k, accuracy, x0);

    end(ts, Dump_file, data);
    return result;
}

void write_taylor_coefs(const char* path, double* k, int accuracy, MY_TYPE x0) {
    FILE* taylor_file = fopen(path, "w");
    assert(taylor_file);

    // начало в tex файле
    fprintf(taylor_file,
            "\\documentclass[12pt,letterpaper]{article}\n"
            "\\usepackage[utf8]{inputenc}\n"
            "\\usepackage{amsmath}\n"
            "\\begin{document}\n"
            "\\begin{equation}\n"
            "\\begin{split}\n");


    fprintf(taylor_file, "f(x) = %.3f", k[0]);
    
    int precision = 3;
    
    for(int i = 1; i < accuracy; ++i) {
        double rounded = round(k[i] * pow(10, precision)) / pow(10, precision); // округление до 3 знаков
        if(rounded != 0) {
            if(k[i] > 0) fprintf(taylor_file, " + %.3fx^{%d}", k[i], i);
            else         fprintf(taylor_file, " - %.3fx^{%d}", abs(k[i]), i);
        }
    } fprintf(taylor_file, "\\\\x \\longrightarrow %.2f\n", x0);

    // завершение в tex файле
    fprintf(taylor_file,
            "\\end{split}\n"
            "\\end{equation}\n"
            "\\end{document}\n");

    fclose(taylor_file);
}

unsigned long long factorial(int n) {
    if (n <= 1) {
        return 1;
    }

    return n * factorial(n - 1);
}

void derivate_on_tree(const char* path) {
    char* ts = get_time();
    FILE* Dump_file = get_dump_file(ts);

    struct tree_node_t* data = get_tree_from_file(path, INFIX_NOTATION);

    add_picture(ts, data, Dump_file, "Дифференциатор: считанные данные в удобном виде", QUICK_VIEW);
    add_picture(ts, data, Dump_file, "Дифференциатор: считанные данные в расширенном виде", FULL_VIEW); 

    derivate(data); // дифференцирование

    add_picture(ts, data, Dump_file, "Данные дифференциатора после процесса", QUICK_VIEW); 
    add_picture(ts, data, Dump_file, "Данные дифференциатора после процесса", FULL_VIEW); 

    simplify(data); // упрощение. Позднее вызов функции можно делать сразу в дифференцировании, причём несколько раз до полного упрощения.

    add_picture(ts, data, Dump_file, "После упрощения", QUICK_VIEW);
    add_picture(ts, data, Dump_file, "После упрощения", FULL_VIEW);

    write_tree_into_file("./results/derivated.txt", data, INFIX_NOTATION);
    write_tree_into_file("./results/derivated.tex", data, INTO_LATEX);

    MY_TYPE x = 1;
    MY_TYPE y = 2;
    calculate_tree(data, 2, x, 'x', y, 'y');

    add_picture(ts, data, Dump_file, "После подстановки x = 1, y = 2", QUICK_VIEW);

    ON_DBG(("Результат дифференцирования функции в точке (%.2f; %.2f) равен %.3f\n", x, y, data -> data);)

    end(ts, Dump_file, data);
    return;
}

void derivate(struct tree_node_t* data) {
    struct tree_node_t* left = data -> left;
    struct tree_node_t* right = data -> right;

    switch(data -> type) {
        case NUM:
            data -> data = 0;
            break;
        case VAR:
            if((char)(data -> data) == 'x' || (char)(data -> data) == 'X') {
                data -> data = 1;
            } else {
                data -> data = 0;
            }
            data -> type = NUM;
            break;
        case OP:
            switch((int)(data -> data)) { // приведение к типу int т.к. все double были обработаны выше
                case '+':
                    derivate(data -> left);
                    derivate(data -> right);
                    break;
                case '-':
                    derivate(data -> left);
                    derivate(data -> right);
                    break;
                case '*':
                    data -> data = '+';

                    init_node(data, "*", LEFT_NODE);
                    init_node(data, "*", RIGHT_NODE);

                    left -> parent = data -> left;
                    right -> parent = data -> left;

                    data -> left -> left = left;
                    data -> left -> right = right;

                    cpy_node(data -> right, left, LEFT_NODE);
                    cpy_node(data -> right, right, RIGHT_NODE);

                    derivate(data -> left -> left); 
                    derivate(data -> right -> right);

                    break;
                case '/':
                    // a/b = ((a)b - (b)a) / b^2
                    init_node(data, "-", LEFT_NODE);
                    init_node(data, "^", RIGHT_NODE);

                    data -> left -> left = init_node(data -> left, "*", LEFT_NODE);
                    data -> left -> right = init_node(data -> left, "*", RIGHT_NODE);

                    cpy_node(data -> left -> left, left, LEFT_NODE);
                    cpy_node(data -> left -> left, right, RIGHT_NODE);

                    cpy_node(data -> left -> right, left, LEFT_NODE);
                    cpy_node(data -> left -> right, right, RIGHT_NODE);

                    derivate(data -> left -> left -> left);
                    derivate(data -> left -> right -> right);

                    // -----

                    cpy_node(data -> right, right, LEFT_NODE);
                    init_node(data -> right, "2", RIGHT_NODE);

                    free(left);
                    free(right);
                    break;
                case '^': // слева - степень, справа - показатель
                    // a^b = b*a^(b-1)
                    data -> data = '*';
                    
                    init_node(data, "*", LEFT_NODE);
                    cpy_node(data -> left, right, RIGHT_NODE);

                    init_node(data -> left, "^", LEFT_NODE);
                    cpy_node(data -> left -> left, left, LEFT_NODE);
                    init_node(data -> left -> left, "-", RIGHT_NODE);

                    cpy_node(data -> left -> left -> right, right, LEFT_NODE);
                    init_node(data -> left -> left -> right, "1", RIGHT_NODE);

                    cpy_node(data, left, RIGHT_NODE);
                    derivate(data -> right);

                    free(left);
                    free(right);
                    break;
            }
            
            break;
        default:
            printf("strange type in derivation");
    }
}

void simplify(struct tree_node_t* data) {
    // 1. умножение на 0, 1, деление на 1.
    // 2. подсчёт констант
    if(data -> left) simplify(data -> left); // рекурсивно спускаемся
    if(data -> right) simplify(data -> right);
    
    if(data -> type == OP && !calculate(data)) {
        switch((int)(data -> data)) {
        case '+':
            if(IS_ZERO(data -> left)) {
                free_tree(data -> left);
                GLUE(data -> parent, data, data -> right);
            } else if(IS_ZERO(data -> right)) {
                free_tree(data -> right);
                GLUE(data -> parent, data, data -> left);
            }
            break;
        case '-':
            if(IS_ZERO(data -> right)) {
                GLUE(data -> parent, data, data -> left);
                free(data -> right);
            }
            break;
        case '*':
            if(IS_ONE(data -> left)) {
                GLUE(data -> parent, data, data -> right);
                free(data  -> left);
            } else if(IS_ONE(data -> right)) {
                GLUE(data -> parent, data, data -> left);
                free(data -> right);
            } else if(IS_ZERO(data -> left) || IS_ZERO(data -> right)) {
                data -> type = NUM;
                data -> data = 0;

                free_tree(data -> left);
                free_tree(data -> right);

                data -> left = NULL;
                data -> right = NULL;
            }
            break;
        case '/': // делить на один - то же, что и умножать на один
            if(IS_ONE(data -> right)) {
                free(data -> right);
                GLUE(data -> parent, data, data -> left);
            }
            break;
        case '^':
            // пропуск
            break;
        default:
            printf("Strange type of operation in simplifying\n");
            break;
        }
    }
    return;
}

int calculate(struct tree_node_t* data) {
    if(data -> type == OP && IS_NUM(data -> left) && IS_NUM(data -> right)) {
        data -> type = NUM;
        MY_TYPE res = 0;
        switch ((char)(data -> data)) {
            case '+':
                res = data -> left -> data + data -> right -> data;
                break;
            case '-':
                res = data -> left -> data - data -> right -> data;
                break;
            case '*':
                res = data -> left -> data * data -> right -> data;
                break;
            case '/':
                if((data -> right -> type == NUM) && (data -> right -> data == 0)) { printf("Zero division. Returned 0.\n"); return 0;}
                res = data -> left -> data / data -> right -> data;
                break;
            case '^':
                res = pow(data -> left -> data, data -> right -> data);
                break;
            default:
                printf("strange operation in calculation\n");
                break;
        }
        data -> data = res;

        free(data -> left);
        free(data -> right);

        data -> left = NULL;
        data -> right = NULL;

        return 1;
    }
    return 0;
}

void GLUE(struct tree_node_t* parent, struct tree_node_t* curr, struct tree_node_t* kid) {
    if(!(curr -> parent)) { // попали к ребёнку корня дерева
        // printf("GLUE on root. Deal with it. ");

        // скопируем данные из kid в data. установим data вместо kid, тогда не потеряем указатель на data, с которым работаем во всей остальной программе.
        curr -> type = kid -> type; // скопировали данные
        curr -> data = kid -> data;

        curr -> left = kid -> left; // поменяли детей
        curr -> right = kid -> right;

        kid -> left -> parent = curr -> self; // установили родительство
        kid -> right -> parent = curr -> self;

        free(kid); // удалили ненужного ребёнка
        return;
    }

    if(curr -> self == parent -> left) {
        parent -> left = kid -> self;
    } else if(curr -> self == parent -> right) {
        parent -> right = kid -> self;
    } else {
        printf("It is not parent and kid\n");
    }
    kid -> parent = parent -> self;
    free(curr);
}

// MY_TYPE x, char name
void calculate_tree(struct tree_node_t* data, int num, ...) { // вычислить значение дерева, подставив переменные TODO: добавить возможность подставлять не только x, но и другие переменные через va_args
    va_list args;
    va_start(args, num);

    MY_TYPE curr = 0;
    char name = '\0';
    for(int i = 0; i < num * 2; ++i) { // * 2 т.к. для каждой переменной два параметра - значение и имя
        if(i % 2 == 0) {
            curr = va_arg(args, MY_TYPE);
        } else {
            name = (char)va_arg(args, int);
            substitution(data, curr, name); // TODO: подделать подстановку
        }
    }

    // substitution(data, x, name); // функция подстановки
    make_calculations_on_tree(data); // вызов calculate рекурсивно
}

void make_calculations_on_tree(struct tree_node_t* data) { // рекурсивный вызов функции вычисления узла
    if(data -> left)  make_calculations_on_tree(data -> left);
    if(data -> right) make_calculations_on_tree(data -> right);
    calculate(data);
}

void substitution(struct tree_node_t* data, MY_TYPE x, char name) { // подстановка
    if(data -> left)  substitution(data -> left, x, name);
    if(data -> right) substitution(data -> right, x, name);

    if(data -> type == VAR && data -> data == name) { // добавить условие - проверку буквы переменной (это x или y) для подстановки других констант
        data -> type = NUM;
        data -> data = x;
    }
}

struct tree_node_t* cpy_node(struct tree_node_t* parent, struct tree_node_t* src, int side) {
    char data[LEN_DATA] = {};
    if(src -> type == NUM) {
        snprintf(data, LEN_DATA, "%f", src -> data);
    } else {
        data[0] = ((char)(src -> data));
    }

    struct tree_node_t* new_node = init_node(parent, data, side);
    if(src -> left) cpy_node(new_node, src -> left, LEFT_NODE);
    if(src -> right) cpy_node(new_node, src -> right, RIGHT_NODE);
    return new_node;
}

void print_path(struct tree_node_t *node, int *idx, char (*list)[LEN_DATA], int mode) {
    if (!node->parent)
        return;

    print_path(node->parent, idx, list, mode); // уходим в корень

    int is_left = ((node->parent)->left == node);

    
    if(mode) printf("%s%s%s", *idx ? ", " : "", is_left ? "" : "не ", (node->parent)->data);

    // запись в массив list[*idx]
    snprintf(list[*idx], LEN_DATA, "%s%s", is_left ? "   " : "не ", (node->parent)->data);
    // snprintf(list[*idx], LEN_DATA, "%s", (node->parent)->data); // запись без "не"

    (*idx)++;
}

struct tree_node_t* get_tree_from_file(const char* path, int mode) {
    FILE* input_pre = fopen(path, "r");

    ssize_t size = get_file_size(path);

    // printf("Size is: %d\n", size);

    char* buffer = (char*)calloc(size + 1, sizeof(char));
    assert(buffer);
    fread(buffer, 1, size, input_pre);
    buffer[size] = '\0';
    fclose(input_pre);

    char* clear_buff = (char*)calloc(size + 1, sizeof(char));
    assert(clear_buff);
    cpy_without_whitespaces(clear_buff, buffer);

    ON_DBG(
        printf("      Buffer is: <%s>\n", buffer);
        printf("clear Buffer is: <%s>\n", clear_buff);
    )

    // int num_of_nodes = get_num_of_nodes(buffer, size);

    // struct tree_node_t** tree = (struct tree_node_t**)calloc(num_of_nodes, sizeof(struct tree_node_t*));
    // assert(tree);

    int pos = 0;
    int flag = 0;

    // printf("In reading function buffer is: <%s>\n\n", buffer);

    struct tree_node_t* root = NULL;

    switch(mode) {
        case PREFIX_NOTATION:  flag = read_tree_pre(clear_buff, &pos, &root, NULL, ROOT_NODE); break;

        case INFIX_NOTATION:   flag = read_tree    (clear_buff, &pos, &root, NULL, ROOT_NODE); break;
        
        // ниже возможность читать дерево в постфиксной и инфиксной нотациях, но ещё не сделал функции для этого
        // case POSTFIX_NOTATION: flag = read_tree_post(buffer, &pos, tree, &idx, NULL, ROOT_NODE); break;

        default: printf("strange mode of notation: %d in reading tree from file, function get_tree_from_file, path is %s\n", mode, path); break;
    }

    if(flag < 0) printf("some error in reading\n");
    
    free(buffer);
    free(clear_buff);
    return root;
}

void cpy_without_whitespaces(char* clear_buff, char* buffer) { // функция для копирования без пробелов
    size_t i = 0;
    size_t j = 0;

    assert(clear_buff); assert(buffer);

    while(buffer[i] != '\0') {
        if(buffer[i] != ' ' && buffer[i] != '\n' && buffer[i] != '\t') clear_buff[j++] = buffer[i];
        i++;
    }
    if(i == 0) printf("wft\n");
    clear_buff[i] = '\0';
}

int read_tree(const char* buffer, int* pos,
                  struct tree_node_t** node,
                  struct tree_node_t* parent, int side) {
    assert(buffer);

    if (buffer[*pos] != '(') {
        printf("In function read_tree_pre in line %d pos = %d, buffer[*pos] == %c, but not '(' char\n", __LINE__, *pos, buffer[*pos]);           
        return -1;   // ожидаем '('
    }
    (*pos)++;                             // пропускаем '('

    // printf("Buffer in reading func is: <%s>, pos = %d\n", buffer, *pos);
    
    int pos_left = 0;
    if(buffer[*pos] == '(') { // есть левая позиция
        pos_left = *pos;
        // цикл ниже обрабатывает пропуск левого поддерева
        int depth = 0;
        do {
            if (buffer[*pos] == '(') {
                depth++;
            } else if (buffer[*pos] == ')') {
                depth--;
            } else if (buffer[*pos] == '\0') {
                printf("Unmatched '(' while skipping left subtree\n");
                return -1;
            }
            (*pos)++;
        } while (depth > 0);

    }
    char data[LEN_DATA] = {};
    size_t i = 0;
    while (buffer[*pos] != ')' && buffer[*pos] != '(' && buffer[*pos] != '\0') { //  считывание строк
        data[i++] = buffer[(*pos)++]; 
    }
    data[i] = '\0';

    if(i == 0) { printf("Empty string in reading function! 1\n"); return -1; }

    // создаём узел и кладём в массив
    *node = init_node(parent, data, side); // переделал инициализацию
    ON_DBG(ANCHOR)

    if (!node) { printf("Error of node initialisation\n"); return -1; }
    
    // левый потомок, если он есть

    if (pos_left) {
        if (read_tree(buffer, &pos_left, &((*node) -> left), *node, LEFT_NODE) < 0)
            return -1;

        // дерево бинарное, поэтому если есть левый потомок, то есть и правый
        if (read_tree(buffer, pos, &((*node) -> right), *node, RIGHT_NODE) < 0) {
            printf("Error in reading right son of node\n");
            return -1;
        }
    }

    // закрывающая скобка
    if (buffer[*pos] != ')') {
        printf("Error - function is ower not on ')' char\n"
               "buffer is: %s\n"
               "buffer[*pos] = <%c>, data = %d, node = %p, parent = %p, side = %d, pos = %d\n",
                buffer, buffer[*pos],  data,  (*node) -> self, parent -> self, side, *pos); 
        return -1;
    }
    
    (*pos)++;
    return 0;
}

int read_tree_pre(const char* buffer, int* pos,
                  struct tree_node_t** node,
                  struct tree_node_t* parent, int side) {

    if (buffer[*pos] != '(') {
        printf("In function read_tree_pre in line %d pos = %d, buffer[*pos] == %c, but not '(' char\n", __LINE__, *pos, buffer[*pos]);           
        return -1;   // ожидаем '('
    }
    (*pos)++;                             // пропускаем '('

    // printf("Buffer in reading func is: <%s>, pos = %d\n", buffer, *pos);

    char data[LEN_DATA] = {};
    size_t i = 0;
    while (buffer[*pos] != ')' && buffer[*pos] != '(' && buffer[*pos] != '\0') { //  TODO: считывание строк
        data[i++] = buffer[(*pos)++];
    }
    data[i] = '\0';

    if(i == 0) { printf("Empty string in reading function! 2"); return -1; }
    
    // if (neg) data = -data;

    /* --- создаём узел и кладём в массив --- */
    *node = init_node(parent, data, side);

    if (!node) { printf("Error of node initialisation\n"); return -1; }
    
    // arr[(*idx)++] = node; // рудимент

    // левый потомок, если он есть
    if (buffer[*pos] == '(') {
        if (read_tree_pre(buffer, pos, &((*node) -> left), *node, LEFT_NODE) < 0)
            return -1;
    }

    // правый потомок, если он есть
    if (buffer[*pos] == '(') {
        if (read_tree_pre(buffer, pos, &((*node) -> right), *node, RIGHT_NODE) < 0)
            return -1;
    }

    // закрывающая скобка
    if (buffer[*pos] != ')') {
        printf("Error - function is ower not on ')' char\n"
               "buffer is: %s\n"
               "buffer[*pos] = <%c>, data = %d, node = %p, parent = %p, side = %d, pos = %d\n",
                buffer, buffer[*pos],  data,  (*node) -> self, parent -> self, side, *pos); 
        return -1;
    }
    
    (*pos)++;
    return 0;
}

int get_num_of_nodes(char* buffer, ssize_t size) {
    int cnt = 0;
    for(int i = 0; i < size+1; ++i) {
        if(buffer[i] == ')') cnt++;
    }
    return cnt;
}

// функции для записи дерева в файл разными нотациями

void write_tree_into_file(const char* path, struct tree_node_t* parent, int mode) {
    FILE* to_write_in = fopen(path, "w");

    switch(mode) {
        case PREFIX_NOTATION:  write_tree_in_file_pre (parent, to_write_in); break;
        case POSTFIX_NOTATION: write_tree_in_file_post(parent, to_write_in); break;
        case INFIX_NOTATION:   write_tree_in_file     (parent, to_write_in); break;

        case INTO_LATEX:
            fprintf(to_write_in,
            "\\documentclass[12pt,letterpaper]{article}\n"
            "\\usepackage[utf8]{inputenc}\n"
            "\\usepackage{amsmath}\n"
            "\\begin{document}\n"
            "\\begin{equation}\n");
            write_tree_in_file_tex(parent, to_write_in);
            fprintf(to_write_in,
            "\\end{equation}\n"
            "\\end{document}\n");
            break;
        default: printf("strange mode of notation: %d in function write_tree_to_file, path is %s\n", mode, path); break;
    }

    fclose(to_write_in);
}

void write_tree_in_file_tex(struct tree_node_t* parent, FILE* output) { // DOO LATER
    if(parent -> type == OP) {
        switch((char)(parent -> data)) {
            case '+':
                fprintf(output, "(");
                write_tree_in_file_tex(parent ->  left, output);
                fprintf(output, "+");
                write_tree_in_file_tex(parent -> right, output);
                fprintf(output, ")");
                break;
            case '-':
                fprintf(output, "(");
                write_tree_in_file_tex(parent ->  left, output);
                fprintf(output, "-");
                write_tree_in_file_tex(parent -> right, output);
                fprintf(output, ")");
                break;
            case '*':
                fprintf(output, "(");
                write_tree_in_file_tex(parent ->  left, output);
                write_tree_in_file_tex(parent -> right, output);
                fprintf(output, ")");
                break;
            case '/':
                fprintf(output, "\\frac{");
                write_tree_in_file_tex(parent ->  left, output);
                fprintf(output, "}{");
                write_tree_in_file_tex(parent -> right, output);
                fprintf(output, "}");
                break;
            case '^':
                write_tree_in_file_tex(parent ->  left, output);
                fprintf(output, "^{");
                write_tree_in_file_tex(parent -> right, output);
                fprintf(output, "}");
                break;
            default:
                printf("Strange op in tex writing\n");
                break;
        }
    } else if(parent -> type == VAR) {
        fprintf(output, "%c", (char)(parent -> data));
    } else if(parent -> type == NUM) {
        MY_TYPE num = parent -> data;
        if(num - (int)num == 0) fprintf(output, "%d", (int)num);
        else                    fprintf(output, "%.2f",    num);
    } else {
        printf("Strange type of node in tex writer\n");
    }
    
    return;
}

void write_tree_in_file(struct tree_node_t* parent, FILE* output) {
    fprintf(output, "(");
    if(parent ->  left) write_tree_in_file(parent ->  left, output);

    if(parent -> type == NUM) fprintf(output, "%.3f", parent -> data);
    else fprintf(output, "%c", (int)(parent -> data));

    if(parent -> right) write_tree_in_file(parent -> right, output);
    fprintf(output, ")");
    return;
}

void write_tree_in_file_pre(struct tree_node_t* parent, FILE* output) {
    if(parent -> type == NUM) fprintf(output, "%.3f", parent -> data);
    else fprintf(output, "%c", (int)(parent -> data));
    
    if(parent ->  left) write_tree_in_file_pre(parent ->  left, output);
    if(parent -> right) write_tree_in_file_pre(parent -> right, output);
    fprintf(output, ")");
    return;
}

void write_tree_in_file_post(struct tree_node_t* parent, FILE* output) {
    fprintf(output, "(");
    if(parent ->  left) write_tree_in_file_post(parent ->  left, output);
    if(parent -> right) write_tree_in_file_post(parent -> right, output);

    if(parent -> type == NUM) fprintf(output, "%.3f", parent -> data);
    else fprintf(output, "%c", (int)(parent -> data));

    return;
}

// функции для работы с деревом

struct tree_node_t* init_node(struct tree_node_t* parent, const char* data, uint8_t side) {
    struct tree_node_t* node = (struct tree_node_t*)calloc(1, sizeof(struct tree_node_t));
    assert(node);

    node -> parent = parent;

    // strcpy(node -> data, data);
    // Обработка данных вершины
    if(IS_INT(*data)) { // 
        MY_TYPE num = atof(data);

        node -> type = NUM;
        node -> data = num;
    } else {
        node -> type = OP;
        switch((int)(*data)) { // здесь привожу к типу int, т.к. все значения double были обработаны выше
            case '+':
                node -> data = '+'; break;
            case '-':
                node -> data = '-'; break;
            case '*':
                node -> data = '*'; break;
            case '/':
                node -> data = '/'; break;
            case '^':
                node -> data = '^'; break;
            default: // если это переменная
                node -> type = VAR;
                node -> data = *data;
                break;
        }
    }

    node -> self = node;

    if(side == 0)      parent -> left  = node;
    else if(side == 1) parent -> right = node;
    else if(side != 2) { // обработка некорректного значения side 
        printf("Your side is not correct! 2 is root, 0 is left and 1 is right"
               "but you gave init_node funcion side: %d. Node %p  with data %s and parent %p has been deleted, function returned NULL\n",
                                                   side,    node,         data,        parent);
        free(node);
        return NULL;
    } 
    return node;
}

void end(char* ts, FILE* Dump_file, ...) {
    free(ts);
    fclose(Dump_file);

    va_list parents;
    va_start(parents, Dump_file);

    struct tree_node_t* parent = NULL;
    do {
        va_arg(parents, struct tree_node_t*);
        free_tree(parent);
    } while(parent != NULL);

    va_end(parents);
    return;
}

int free_tree(struct tree_node_t* node) {
    if(!node) {
        // printf("nullptr is free_tree func\n");
        // return -1;
        return 0; // NULL это не ошибка!
    } 

    if(node -> left  != NULL) free_tree(node ->  left);
    if(node -> right != NULL) free_tree(node -> right);

    node -> left = NULL;
    node -> right = NULL;
    // node = {}; // зануление всех полей
    free(node);

    return 0;
}

void print_node(struct tree_node_t* node) {
    printf("Node: self %p, parent %p, data %d || %c, type %d,  left %p, right %p\n\n", node, node -> parent, node -> data, node -> data, node -> type, node -> left, node -> right);
    return;
}

ssize_t get_file_size(const char *path) {
    struct stat st;
    if(stat(path, &st) == -1) { // возвращает -1 если файл не найден
        printf("file by path: %s didnt found\n", path);
        perror("stat"); // выводит сообщение
        return -1;
    }

    return (ssize_t)st.st_size; // приведение типа тк по умолчанию тип off_t
}

void do_language() { // вызывает функции для вывода в консоль на русском языке
    setlocale(LC_ALL, "ru_RU.UTF-8"); 
    // Принудительно переключаем кодовую страницу консоли на UTF-8
    SetConsoleOutputCP(CP_UTF8); // для вывода
    SetConsoleCP(CP_UTF8);       // для ввода
}