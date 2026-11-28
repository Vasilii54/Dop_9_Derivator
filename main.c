#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdint.h>
#include <assert.h>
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
void free_tree(struct tree_node_t* node);

ssize_t get_file_size(const char *path);

struct tree_node_t* init_node(struct tree_node_t* parent, const char* data, uint8_t side); // side записаны в enum

void write_tree_into_file(const char* path, struct tree_node_t* parent, int mode);

void write_tree_in_file     (struct tree_node_t* parent, FILE* output);
void write_tree_in_file_pre (struct tree_node_t* parent, FILE* output);
void write_tree_in_file_post(struct tree_node_t* parent, FILE* output);

int get_num_of_nodes(char* buffer, ssize_t size);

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
void game(struct tree_node_t* data);
void play(struct tree_node_t* root);
char get_answer();
int get_num(int floor, int ceil);
void readline(char* dst, size_t dst_size);
void do_language();
int yes_or_no();

void gamemode_two(struct tree_node_t* data);
void gamemode_three(struct tree_node_t* data);
void fill_names(struct tree_node_t* data, char names[NUM_OF_NODES][LEN_DATA], int* pos);

void find_node(struct tree_node_t *data, const char name[], char (*list)[LEN_DATA], int mode);
void print_path(struct tree_node_t *node, int *idx, char (*list)[LEN_DATA], int mode); // от mode зависит нужна ли печать пути во время исполнения

int my_strlen(char str[LEN_DATA]);

// функции для дифференцирования
void derivate(struct tree_node_t* data);
struct tree_node_t* cpy_node(struct tree_node_t* parent, struct tree_node_t* src, int side);

// TODO: чтение в инфиксной форме, переделать графический Дамп, дифференцирование

int main() {
    do_language();

    derivate_on_tree("data.txt");

    return 0;
}

void derivate_on_tree(const char* path) {
    char* ts = get_time();
    FILE* Dump_file = get_dump_file(ts);

    struct tree_node_t* data = get_tree_from_file(path, INFIX_NOTATION);

    add_picture(ts, data, Dump_file, "Дифференциатор: считанные данные в удобном виде", QUICK_VIEW);

    add_picture(ts, data, Dump_file, "Дифференциатор: считанные данные в расширенном виде", FULL_VIEW); 

    derivate(data);

    add_picture(ts, data, Dump_file, "Данные дифференциатора после процесса", QUICK_VIEW); 

    add_picture(ts, data, Dump_file, "Данные дифференциатора в развёрнутом виде", FULL_VIEW); 

    write_tree_into_file("derivated.txt", data, INFIX_NOTATION);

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

void game(struct tree_node_t* data) {
    // приветственные слова
    do {
        printf("Здравствуйте, я Акинатор!\nДавайте поиграем. У меня есть три режима:\n"
            "1. Отгадать вашего персонажа\n"
            "2. Дать определение персонажа\n"
            "3. Описать разницу и сходство между персонажами\n"
            "Выберите режим и введите цифру от одного до трёх:\n");
        
        int mode = get_num(1, 3);
        

        switch(mode) {
            case 1:
                printf("Загадайте реального или вымышленного персонажа, а я попробую отгадать его.\n");
                
                play(data);

                break;
            case 2:
                // функция вывода всех определений, затем считывание ввода пользователя, потом вывод пути, то есть определения
                gamemode_two(data);

                break;
            case 3:
                // здесь пользователь выбирает два определения и должен увидеть их общий путь и вопрос, на котором пути разошлись.
                gamemode_three(data);
                break;
        }

        printf("Спасибо за игру! Вы хотели бы сыграть ещё? [да/нет]\n");
    } while(yes_or_no());
}

void gamemode_three(struct tree_node_t* data) {
    printf("Ниже представлен занумерованный список определений, выберите два из них и введите выбранные номера в отдельных строчках.\n");
    char names[NUM_OF_NODES][LEN_DATA] = {};
    int pos = 0;
    fill_names(data, names, &pos);
    int i = 0;

    printf("\n-------------------------\n");
    while(names[i][0] != '\0' && i < NUM_OF_NODES) {
        printf("%3d. %s\n", i, names[i++]);
    }
    printf("\n-------------------------\n\n");

    int a = get_num(1, i + 1);
    int b = get_num(1, i + 1);

    printf("Вы выбрали объекты %s и %s. Разница между ними в том, что ", names[a - 1], names[b - 1]);

    // printf("a = %d, b = %d\nList1:\n", a, b);

    char list1[DEPTH_OF_TREE][LEN_DATA] = {};
    find_node(data, names[a - 1], list1, 0); // ноль тк не нужно выводить путь

    char list2[DEPTH_OF_TREE][LEN_DATA] = {};
    find_node(data, names[b - 1], list2, 0);
    
    // printf("List1:\n");
    // for (int i = 0; i < DEPTH_OF_TREE && list1[i][0]; i++)
    //     printf("  [%d] %s\n", i, list1[i]);

    // printf("List2:\n");
    // for (int i = 0; i < DEPTH_OF_TREE && list2[i][0]; i++)
    //     printf("  [%d] %s\n", i, list2[i]);

    for(int j = 0; j < i; ++j) {
        if(strcmp(list1[j] + 3, list2[j] + 3) != 0) { // сравниваем без "не"
            // printf("%s\n", list1[j - 1]);
            if(strncmp(list1[j], "не ", 3) == 0) {
                printf("%s, в отличие от %s, является%s.\n", names[b - 1], names[a - 1], list2[j]);
            } else if(strncmp(list2[j], "не ", 3) == 0) {
                printf("%s, в отличие от %s, является%s.\n", names[a - 1], names[b - 1], list1[j]);
            } else {
                printf("Something wrong in third gamemode.\n");
            }
            if(j > 0) {
                printf("При этом сходство между ними в том, что каждый из них %s", list1[0]);
                for(int k = 1; k < j; ++k) {
                    printf(", %s", list1[k]);
                } putchar('\n');

            } 
            else printf("Сходство между ними отсутствует.\n");
            break;
        }
    }
}

int my_strlen(char str[LEN_DATA]) {
    for(int i = 0; i < LEN_DATA; ++i) {
        if(str[i] == '\0') {
            return i;
        }
    }
    printf("Cant find zero termination\n");
    return -1;
}

// функция вывода всех определений, затем считывание ввода пользователя, потом вывод пути, то есть определения
void gamemode_two(struct tree_node_t* data) {
    printf("Ниже представлен занумерованный список определений, выберите одно из них.\n");
    char names[NUM_OF_NODES][LEN_DATA] = {};
    int pos = 0;
    fill_names(data, names, &pos);
    int i = 0;

    printf("\n-------------------------\n");
    while(names[i][0] != '\0' && i < NUM_OF_NODES) {
        printf("%3d. %s\n", i, names[i++]);
    }
    printf("\n-------------------------\n\n");

    int num = get_num(1, i + 1);
    
    char path[DEPTH_OF_TREE][LEN_DATA] = {};
    // int pos2 = 0;
    // print_path_to_node(data, path, names[num - 1], pos2);
    printf("Вы выбрали объект %s. Его определение таково:\n", names[num - 1]);
    char list[DEPTH_OF_TREE][LEN_DATA] = {};
    find_node(data, names[num - 1], list, 1);

    // после вызова: list[0..k-1] — путь от корня к цели

    for (int i = 0; i < DEPTH_OF_TREE && list[i][0]; i++)
        printf("  [%d] %s\n", i, list[i]);

}

void fill_names(struct tree_node_t* data, char names[NUM_OF_NODES][LEN_DATA], int* pos) {
    return;
//     if(BOTH_KIDS(data)) {
//         fill_names(data -> left,  names, pos);
//         fill_names(data -> right, names, pos);
//     } else if(NO_KIDS(data)) {
//         // printf("Now if function fill_names. Current name is <%s>\n", data -> data);
//         strcpy(names[(*pos)++], data -> data);
//         return;
//     } else {
//         printf("Error: node have only one kid\n");
//         return;
//     }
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

void find_node(struct tree_node_t *data, const char name[], char (*list)[LEN_DATA], int mode) {
    return;
    //     if (strcmp(data->data, name) == 0) {
//         if(mode) printf("%s это ", name);
//         int idx = 0;
//         print_path(data, &idx, list, mode);
//         if(mode) printf("\n");
//         return;
//     }
//     if (data->left)  find_node(data->left,  name, list, mode);
//     if (data->right) find_node(data->right, name, list, mode);
}

int get_num(int floor, int ceil) {
    for(;;) {
        char answer[10] = {};
        readline(answer, 9);
        int mode = atoi(answer);
        if(mode < floor || mode > ceil) {
            printf("Пожалуйста, повторите ваш выбор режима, используя числа от %d до %d\n", floor, ceil);
        } else {
            return mode;
        }
    }
}

void play(struct tree_node_t* root) {
    // обработка дерева с одним сыном
    if((root -> left && !(root -> right)) || (root -> right && !(root -> left))) { printf("Неверный случай! Дерево с одним поддеревом\n"); return; }

    if(root -> left && root -> right) {
        printf("Это %s? [да/нет]\n", root -> data);

        int answer = yes_or_no();

        if     (answer == 1) play(root -> left);
        else if(answer == 0) play(root -> right);
        else printf("smth strange\n");
    }
    else if(!root -> left && !root -> right) {
        printf("Это %s!\nЯ прав? [да/нет]\n", root -> data);

        int answer = yes_or_no();

        if(answer == 1) { 
            printf("А как же! :) Я всегда даю правильный ответ.\n"); 
            return; 
        }
        else if(answer == 0) {
            printf("О нет! Я проиграл! Как жаль...\nПожалуйста, введите имя персонажа, которого вы загадали:\n");
            char character[LEN_DATA] = {};
            int r = 0;

            readline(character, LEN_DATA - 1);

            printf("Пожалуйста, дополните предложение: разница между %s и %s в том, что %s...\n", root->data, character, character);
            char difference[LEN_DATA] = {};
            
            readline(difference, LEN_DATA - 1);

            MY_TYPE tmp[LEN_DATA] = {};
            // закомментил ниже тк не работает с новым типом вершины

            // strcpy(tmp, root -> data);

            // strcpy(root -> data, difference);

            // init_node(root, character, LEFT_NODE);
            // init_node(root, tmp, RIGHT_NODE);
            
            return;
        }
        else { printf("в эту ветку невозможно попасть\n"); return; }
    }
    else {
        printf("Ошибка в программе, попали в непонятно какой узел\n");
        return;
    }
}

int yes_or_no() {
    char answer[10] = {};
    for(;;) {
        readline(answer, 9);

        if(!strcmp(answer, "да") || 
        !strcmp(answer, "д") || 
        !strcmp(answer, "yes") || 
        !strcmp(answer, "y") || 
        !strcmp(answer, "Да") || 
        !strcmp(answer, "Д") || 
        !strcmp(answer, "Yes") || 
        !strcmp(answer, "Y")) 
                return 1;
        else if(!strcmp(answer, "нет") || 
        !strcmp(answer, "н") || 
        !strcmp(answer, "no") || 
        !strcmp(answer, "n") || 
        !strcmp(answer, "Нет") || 
        !strcmp(answer, "Н") || 
        !strcmp(answer, "No") || 
        !strcmp(answer, "N"))
                return 0;
        else 
                printf("Пожалуйста, повторите ввод, используя одно из слов:\n"
                    "да, д, yes, y, Да, Д, Yes, Y, нет, н, no, n, Нет, Н, No, N\n");
    }
}

// Читает одну непустую строку, обрезает пробелы по краям,
// кладёт в dst (не длиннее dst_size - 1 символов).
void readline(char* dst, size_t dst_size) {
    for (;;) {
        char buf[256];
        if (!fgets(buf, sizeof buf, stdin)) {
            return; // EOF / ошибка
        }

        // если строка не влезла — дочитываем остаток, чтобы не мусорить в буфере
        if (!strchr(buf, '\n')) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            printf("Слишком длинный ввод, попробуйте ещё раз.\n");
            continue;
        }

        // обрезаем пробелы с обоих концов
        char *s = buf;
        while (isspace((unsigned char)*s)) s++;
        char *e = s + strlen(s);
        while (e > s && isspace((unsigned char)e[-1])) e--;
        *e = '\0';

        if (*s == '\0') {
            printf("Пустой ввод, попробуйте ещё раз.\n");
            continue;
        }

        if ((size_t)(e - s) >= dst_size) {
            printf("Слишком длинно (максимум %zu символов), попробуйте ещё раз.\n",
                   dst_size - 1);
            continue;
        }

        memcpy(dst, s, (size_t)(e - s));
        dst[e - s] = '\0';
        return;
    }
}

char get_answer() {
    char answer = '\0';
    for (;;) {
        int r = scanf(" %c", &answer);
        if (r == EOF) { printf("\nget EOF, work is ower\n"); return '\0'; }
        // убираем остаток строки
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}

        if (answer == 'y' || answer == 'n') return answer;
        printf("Wrong input! Make it again, please.\n");
    }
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

    // printf("Buffer is: <%s>\n", buffer);

    // int num_of_nodes = get_num_of_nodes(buffer, size);

    // struct tree_node_t** tree = (struct tree_node_t**)calloc(num_of_nodes, sizeof(struct tree_node_t*));
    // assert(tree);

    int pos = 0;
    int flag = 0;

    // printf("In reading function buffer is: <%s>\n\n", buffer);

    struct tree_node_t* root = NULL;

    switch(mode) {
        case PREFIX_NOTATION:  flag = read_tree_pre(buffer, &pos, &root, NULL, ROOT_NODE); break;

        case INFIX_NOTATION:   flag = read_tree    (buffer, &pos, &root, NULL, ROOT_NODE); break;
        
        // ниже возможность читать дерево в постфиксной и инфиксной нотациях, но ещё не сделал функции для этого
        // case POSTFIX_NOTATION: flag = read_tree_post(buffer, &pos, tree, &idx, NULL, ROOT_NODE); break;

        default: printf("strange mode of notation: %d in reading tree from file, function get_tree_from_file, path is %s\n", mode, path); break;
    }

    if(flag < 0) printf("some error in reading\n");
    
    free(buffer);
    return root;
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
    ON_DBG(printf("after cycle %c\n", buffer[*pos]);)

    // if(pos_left) (*pos)++; // теперь указывает на первый символ данных
    
    ON_DBG(printf("after bias %c\n", buffer[*pos]);)
    
    char data[LEN_DATA] = {};
    size_t i = 0;
    while (buffer[*pos] != ')' && buffer[*pos] != '(' && buffer[*pos] != '\0') { //  считывание строк
        data[i++] = buffer[(*pos)++];
    }
    data[i] = '\0';

    if(i == 0) { printf("Empty string in reading function!"); return -1; }
    
    // if (neg) data = -data;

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

    // правый потомок, если он есть
    // if (pos_left) {
    //     if (read_tree_pre(buffer, pos, &((*node) -> right), *node, RIGHT_NODE) < 0)
    //         return -1;
    // }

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

    if(i == 0) { printf("Empty string in reading function!"); return -1; }
    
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

        default: printf("strange mode of notation: %d in function write_tree_to_file, path is %s\n", mode, path); break;
    }

    fclose(to_write_in);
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

void free_tree(struct tree_node_t* node) {
    if(!node) return;

    if(node -> left  != NULL) free_tree(node ->  left);
    if(node -> right != NULL) free_tree(node -> right);

    node = {}; // зануление всех полей
    free(node);

    return;
}

void print_node(struct tree_node_t* node) {
    printf("Node: self %p, parent %p, data %d, left %p, right %p\n\n", node, node -> parent, node -> data, node -> left, node -> right);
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