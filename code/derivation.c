
void derivate_on_tree(const char* path) {
    assert(path);

    ON_DBG(char* ts = get_time();
    FILE* Dump_file = get_dump_file(ts);)

    struct tree_node_t* data = get_tree_from_file(path, FREE_NOTATION);

    ON_DBG(add_picture(ts, data, Dump_file, "Дифференциатор: считанные данные в удобном виде", QUICK_VIEW);
           add_picture(ts, data, Dump_file, "Дифференциатор: считанные данные в расширенном виде", FULL_VIEW);)

    derivate(data); // дифференцирование

    ON_DBG(add_picture(ts, data, Dump_file, "Данные дифференциатора после процесса", QUICK_VIEW); 
           add_picture(ts, data, Dump_file, "Данные дифференциатора после процесса", FULL_VIEW);)

    simplify(data); // упрощение. Позднее вызов функции можно делать сразу в дифференцировании, причём несколько раз до полного упрощения.

    ON_DBG(add_picture(ts, data, Dump_file, "После упрощения", QUICK_VIEW);
           add_picture(ts, data, Dump_file, "После упрощения", FULL_VIEW);)

    write_tree_into_file("./results/derivated.txt", data, INFIX_NOTATION);
    write_tree_into_file("./results/derivated.tex", data, INTO_LATEX);

    MY_TYPE x = 1;
    MY_TYPE y = 2;
    calculate_tree(data, 2, x, 'x', y, 'y');

    ON_DBG(add_picture(ts, data, Dump_file, "После подстановки x = 1, y = 2", QUICK_VIEW);)

    ON_DBG(("Результат дифференцирования функции в точке (%.2f; %.2f) равен %.3f\n", x, y, data -> data);)

    #ifdef DEBUG_MODE
        end(ts, Dump_file, data);
    #else
        free_tree(data);
    #endif

    return;
}

void derivate(struct tree_node_t* data) {
    assert(data);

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
    assert(data);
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
    assert(data);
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
    assert(curr);
    assert(kid);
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
    assert(data);
    assert(num);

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
    assert(data);
    if(data -> left)  make_calculations_on_tree(data -> left);
    if(data -> right) make_calculations_on_tree(data -> right);
    calculate(data);
}

void substitution(struct tree_node_t* data, MY_TYPE x, char name) { // подстановка
    assert(data);
    assert(name);
    if(data -> left)  substitution(data -> left, x, name);
    if(data -> right) substitution(data -> right, x, name);

    if(data -> type == VAR && data -> data == name) { // добавить условие - проверку буквы переменной (это x или y) для подстановки других констант
        data -> type = NUM;
        data -> data = x;
    }
}

struct tree_node_t* cpy_node(struct tree_node_t* parent, struct tree_node_t* src, int side) {
    assert(src);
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

