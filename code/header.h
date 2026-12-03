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
    FREE_NOTATION, // типы нотаций для записи и чтения деревьев
    PREFIX_NOTATION, 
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

// функции, созданные при работе над алгоритмом рекурсивного спуска
struct tree_node_t* read_with_descent(char* str);

struct tree_node_t* GetG(const char *s, size_t *p);
struct tree_node_t* GetE(const char *s, size_t *p);
struct tree_node_t* GetT(const char *s, size_t *p);
struct tree_node_t* GetK(const char *s, size_t *p);
struct tree_node_t* GetP(const char *s, size_t *p);
struct tree_node_t *GetV(const char *s, size_t *p);
struct tree_node_t* GetN(const char *s, size_t *p);

void syntax_error(const char *s, size_t *p);
void Dump(const char *s, size_t *p);

void WIRE(struct tree_node_t* kid, struct tree_node_t* parent, int mode);
// ------------------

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

// Обёрточные функции для дифференцирования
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