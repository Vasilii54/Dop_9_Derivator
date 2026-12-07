void WIRE(struct tree_node_t* kid, struct tree_node_t* parent, int mode) {
    assert(kid);
    assert(parent);

    kid -> parent = parent;
    switch(mode) {
        case LEFT_NODE:  parent -> left = kid; break;
        case RIGHT_NODE: parent -> right = kid; break;
        default: printf("strande mode in WIRE func\n"); break;
    }
}

void print_path(struct tree_node_t *node, int *idx, char (*list)[LEN_DATA], int mode) {
    if (!node->parent)
        return;
    assert(node);
    assert(list);

    print_path(node->parent, idx, list, mode); // уходим в корень

    int is_left = ((node->parent)->left == node);

    
    if(mode) printf("%s%s%s", *idx ? ", " : "", is_left ? "" : "не ", (node->parent)->data);

    // запись в массив list[*idx]
    snprintf(list[*idx], LEN_DATA, "%s%s", is_left ? "   " : "не ", (node->parent)->data);
    // snprintf(list[*idx], LEN_DATA, "%s", (node->parent)->data); // запись без "не"

    (*idx)++;
}

struct tree_node_t* get_tree_from_file(const char* path, int mode) {
    assert(path);
    FILE* input_pre = fopen(path, "r");
    assert(input_pre);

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

    ON_DBG(printf("In reading function clear buffer is: <%s>, notation is %d\n", clear_buff, mode);)

    struct tree_node_t* root = NULL;

    switch(mode) {
        case FREE_NOTATION:    root = read_with_descent(clear_buff); break;// чтение алгоритмом рекурсивного спуска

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
    assert(clear_buff);
    assert(buffer);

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
    assert(*node);
    assert(parent);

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
    assert(*node);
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
    assert(buffer);
    assert(*node);
    assert(parent);

    if (buffer[*pos] != '(') {
        printf("In function read_tree_pre in line %d pos = %d, buffer[*pos] == %c, but not '(' char\n", __LINE__, *pos, buffer[*pos]);           
        return -1;   // ожидаем '('
    }
    (*pos)++;                             // пропускаем '('

    // printf("Buffer in reading func is: <%s>, pos = %d\n", buffer, *pos);

    char data[LEN_DATA] = {};
    size_t i = 0;
    while (buffer[*pos] != ')' && buffer[*pos] != '(' && buffer[*pos] != '\0') { //  считывание строк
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
    assert(buffer);

    int cnt = 0;
    for(int i = 0; i < size+1; ++i) {
        if(buffer[i] == ')') cnt++;
    }
    return cnt;
}

// функции для записи дерева в файл разными нотациями

void write_tree_into_file(const char* path, struct tree_node_t* parent, int mode) {
    assert(path);
    assert(parent);

    FILE* to_write_in = fopen(path, "w");
    assert(to_write_in);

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

void write_tree_in_file_tex(struct tree_node_t* parent, FILE* output) { 
    assert(parent);
    assert(output);
    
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
    assert(parent);
    assert(output);

    fprintf(output, "(");
    if(parent ->  left) write_tree_in_file(parent ->  left, output);

    if(parent -> type == NUM) fprintf(output, "%.3f", parent -> data);
    else fprintf(output, "%c", (int)(parent -> data));

    if(parent -> right) write_tree_in_file(parent -> right, output);
    fprintf(output, ")");
    return;
}

void write_tree_in_file_pre(struct tree_node_t* parent, FILE* output) {
    assert(parent);
    assert(output);

    if(parent -> type == NUM) fprintf(output, "%.3f", parent -> data);
    else fprintf(output, "%c", (int)(parent -> data));
    
    if(parent ->  left) write_tree_in_file_pre(parent ->  left, output);
    if(parent -> right) write_tree_in_file_pre(parent -> right, output);
    fprintf(output, ")");
    return;
}

void write_tree_in_file_post(struct tree_node_t* parent, FILE* output) {
    assert(parent);
    assert(output);

    fprintf(output, "(");
    if(parent ->  left) write_tree_in_file_post(parent ->  left, output);
    if(parent -> right) write_tree_in_file_post(parent -> right, output);

    if(parent -> type == NUM) fprintf(output, "%.3f", parent -> data);
    else fprintf(output, "%c", (int)(parent -> data));

    return;
}

// функции для работы с деревом

struct tree_node_t* init_node(struct tree_node_t* parent, const char* data, uint8_t side) {
    assert(data);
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

struct tree_node_t* init_node_num(struct tree_node_t* parent, MY_TYPE data, uint8_t side) {
    assert(data);
    struct tree_node_t* node = (struct tree_node_t*)calloc(1, sizeof(struct tree_node_t));
    assert(node);

    node -> parent = parent;

    node -> type = NUM;
    node -> data = data;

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
    assert(ts);
    assert(Dump_file);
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
    assert(node);
    printf("Node: self %p, parent %p, data %d || %c, type %d,  left %p, right %p\n\n", node, node -> parent, node -> data, node -> data, node -> type, node -> left, node -> right);
    return;
}

ssize_t get_file_size(const char *path) {
    assert(path);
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