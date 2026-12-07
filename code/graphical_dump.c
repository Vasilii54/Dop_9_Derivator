#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>

// функции для записи дерева в файл
void write_tree(FILE* list, struct tree_node_t* data,         int mode);
void write_node(FILE* list, struct tree_node_t* data,         int mode);
void write_sons(FILE* list, struct tree_node_t* data,         int mode);
void write_node_first(FILE* list, struct tree_node_t* data,   int mode);
void print_node_in_file(FILE* list, struct tree_node_t* data, int mode);

// функции для обработки полученного list.dot файла
// char* ts = start_gpaphic_dumping()

char* get_time();
void make_folder(char* ts);
FILE* get_dump_file(char* ts);
FILE* create_dump_file(char* ts);
void add_picture(char* ts, struct tree_node_t* data, FILE* Dump_file, const char* head, int mode);

#define HEADER_FONT_SIZE 70
#define TITLE_FONT_SIZE 35

// #define NUM 8

// TODO!!!!!!!!
// пройти по графу с помощью BFS и расположить вершины на соответсвующих им уровнях
// для BFS НУЖНЫ ОЧЕРЕДИ ИЗ ПРЕДЫДУЩЕЙ ТАСКИ

// Инструкция: для неудаления list.dot после завершения программы используйте g++ main.c с флагом -D GET_DOT_FILE

static int counter = 0; 
// переменная объявлена как static глобальная чтобы иметь возможность сбрасывать её 
// значение в get_time, потому что есть возможность вызывать графический дамп с новой папкой несколько раз за 
// время выполнения программы.

void add_picture(char* ts, struct tree_node_t* data, FILE* Dump_file, const char* head, int mode) { 
    assert(ts);
    assert(data);
    assert(Dump_file);
    assert(head);
    // главная функция для записи текущего вида графа в html файл

    // static int counter = 0; // переменная объявлена выше
    counter++;

    char name[] = "list.dot";
    FILE* list = fopen(name, "w");

    write_node_first(list, data, mode); // открываем файл и записываем первую вершину.

    write_tree(list, data -> left, mode); // пишем в файл левое и правое поддеревья
    write_tree(list, data -> right, mode); 

    fprintf(list, "}\n"); // завершение файла с описанием дерева, закрытие файла.
    fclose(list);

    char* buff = (char*)calloc(300, 1);
    // выполнение команды
    #ifndef GET_DOT_FILE
        sprintf(buff, "dot -Tpng %s -o output_%d.png && move ./output_%d.png ./Dumps/Dump_%s/output_%d.png >nul && del %s", 
                                name,     counter,                    counter,           ts,        counter,        name); 
    // вариант ниже не удаляет list.dot, нужен для отладки
    #else
        sprintf(buff, "dot -Tpng %s -o output_%d.png && move ./output_%d.png ./Dumps/Dump_%s/output_%d.png >nul", 
                                name,     counter,                    counter,           ts,        counter); 
    #endif

    // printf("<%s>\n", buff);
    system(buff);
    fprintf(Dump_file, "<p style=\"font-size: %dpx;\">%s</p>", TITLE_FONT_SIZE, head);
    fprintf(Dump_file, "<img src = \"output_%d.png\">\n\n<hr>\n\n", counter);
    return;
}

void write_tree(FILE* list, struct tree_node_t* root, int mode) { // рекурсивная функция для записи дерева в файл
    assert(list);
    // рекурсивные вызовы
    if(root) {
        write_node(list, root, mode);
        if(root -> left)  write_tree(list, root -> left, mode);
        if(root -> right) write_tree(list, root -> right, mode);
    }
    return;
}

void write_node_first(FILE* list, struct tree_node_t* data, int mode) { // начальная функция для записи корня и параметров графа
    assert(list);
    assert(data);
    fprintf(list, "// Auto generated code\ndigraph G{\n" // запись параметров графа в файл
    // "size=\"6.7,15\";\n"                              // позволяет задать ширину картинке. Может быть полезно для печати, но урезает качество
    "rankdir=TB;\n"                                      // задаёт ориенацию графа сверху вних, LR - слева направо
    "node[color=\"red\",fontsize=18];\n"                 // задаёт вид вершин по умолчанию, будет работать если вершина проскочит все if
    "edge[color=\"darkgreen\",fontcolor=\"#19b10b\",fontsize=24];\n\n"); // задаёт вид рёбер по умолчанию, если ребро проскочит все if
    
    print_node_in_file(list, data, mode);

    write_node(list, data, mode);
}

void write_node(FILE* list, struct tree_node_t* data, int mode) { // запись связей между вершинами
    assert(list);
    assert(data);
    write_sons(list, data, mode);
    // смотри функцию write_list в папке со списком для референсов. TODO: уровни дерева, и проч. и проч.
    switch(mode) {
        case FULL_VIEW:
            if(data -> parent) fprintf(list, "node_%x:<parent> -> node_%x[color=\"#da19c1\", style=\"dashed\", arrowhead=\"vee\"];\n", data -> self, data -> parent -> self); // data -> self
            if(data -> left)   fprintf(list, "node_%x:<left> -> node_%x[color=\"#e8930b\",style=\"bold\",arrowhead=\"vee\"];\n",   data -> self, data -> left -> self);
            if(data -> right)  fprintf(list, "node_%x:<right> -> node_%x[color=\"#07e7e7\",style=\"bold\",arrowhead=\"vee\"];\n",  data -> self, data -> right -> self);
            break;
        case QUICK_VIEW:
            if(data -> left)   fprintf(list, "node_%x -> node_%x[label=\"\",color=\"#e8930b\",style=\"bold\",arrowhead=\"vee\"];\n",   data -> self, data -> left -> self);
            if(data -> right)  fprintf(list, "node_%x -> node_%x[label=\"\",color=\"#07e7e7\",style=\"bold\",arrowhead=\"vee\"];\n",  data -> self, data -> right -> self);
            break;
    }
    return;
}

void write_sons(FILE* list, struct tree_node_t* data, int mode) { // запись вершин - сыновей
    assert(data);
    if(data -> left) print_node_in_file(list, data ->left, mode);
    if(data -> right) print_node_in_file(list, data -> right, mode);
}

void print_node_in_file(FILE* list, struct tree_node_t* data, int mode) { // непосредственная запись вершины в файл
    // fillcolor = \"#71c76989\", style = \"filled\", 
    assert(list);
    assert(data);
    switch(mode) {
        case FULL_VIEW:
            if((data -> type) != NUM) {
                if     (!data -> parent) fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent 0  | <self> self %x | {<type> %d | <data> %c} | {<left> left %x  | <right> right %x}}\"];\n", data -> self, "#e71cd3", data -> self, data -> type, (int)(data -> data), data -> left, data -> right);
                else if(!data -> left && 
                        !data -> right)  fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %c} | {<left> left 0  | <right> right 0}}\"];\n", data -> self, "#4bea12", data -> parent, data -> self, data -> type, (int)(data -> data));
                else if( data -> left && 
                        data -> right)   fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %c} | {<left> left %x  | <right> right %x}}\"];\n", data -> self, "#f9ed06", data -> parent, data -> self, data -> type, (int)(data -> data), data -> left, data -> right);
                else if(!data -> left)   fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %c} | {<left> left 0  | <right> right %x}}\"];\n", data -> self, "#f60a0a", data -> parent, data -> self, data -> type, (int)(data -> data), data -> right);
                else if(!data -> right)  fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %c} | {<left> left %x | <right> right 0}}\"];\n", data -> self, "#f10f0f", data -> parent, data -> self, data -> type, (int)(data -> data), data -> left);
                
                else                     fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %c} | {<left> left %x | <right> right %x}}\"];\n", data -> self, "#001aff", data -> parent, data -> self, data -> type, (int)(data -> data), data -> left, data -> right);
            } else {
                    if (!data -> parent) fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent 0  | <self> self %x | {<type> %d | <data> %.2f} | {<left> left %x | <right> right %x}}\"];\n", data -> self, "#e71cd3", data -> self, data -> type, data -> data, data -> left, data -> right);
                else if(!data -> left && 
                        !data -> right)  fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %.2f} | {<left> left 0  | <right> right 0}}\"];\n", data -> self, "#4bea12", data -> parent, data -> self, data -> type, data -> data);
                else if( data -> left && 
                        data -> right)   fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %.2f} | {<left> left %x | <right> right %x}}\"];\n", data -> self, "#f9ed06", data -> parent, data -> self, data -> type, data -> data, data -> left, data -> right);
                else if(!data -> left)   fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %.2f} | {<left> left 0  | <right> right %x}}\"];\n", data -> self, "#f1160f", data -> parent, data -> self, data -> type, data -> data, data -> right);
                else if(!data -> right)  fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %.2f} | {<left> left %x | <right> right 0}}\"];\n", data -> self, "#f1350f", data -> parent, data -> self, data -> type, data -> data, data -> left);
                else                     fprintf(list, "node_%x [shape=Mrecord, color=\"%s\", label=\"{<parent> parent %x | <self> self %x | {<type> %d | <data> %.2f} | {<left> left %x | <right> right %x}}\"];\n", data -> self, "#001aff", data -> parent, data -> self, data -> type, data -> data, data -> left, data -> right);
            }
            break;
        case QUICK_VIEW:
            if((data -> type) == OP) {
                if     (!data -> parent) fprintf(list, "node_%x [shape=invhouse, color=\"%s\", label=\"%c\"];\n", data -> self, "#e71cd3",(int)(data -> data)); 
                else if(!data -> left && // листок, или висячая вершина
                        !data -> right)  fprintf(list, "node_%x [shape=doubleoctagon, color=\"%s\", label=\"%c\"];\n", data -> self, "#12ca1e", (int)(data -> data));
                else if( data -> left &&  // узел с вопросом
                        data -> right)  fprintf(list, "node_%x [shape=egg, color=\"%s\", label=\"%c\"];\n", data -> self, "#f1e315", (int)(data -> data));
                else                     fprintf(list, "node_%x [shape=box3d, color=\"%s\", label=\"%c\"];\n", data -> self, "#12bf29", (int)(data -> data));
            } else if((data -> type) == VAR) {
                if     (!data -> parent) fprintf(list, "node_%x [shape=invhouse, color=\"%s\", label=\"%c\"];\n", data -> self, "#e71cd3",(int)(data -> data)); 
                else if(!data -> left && // листок, или висячая вершина
                        !data -> right)  fprintf(list, "node_%x [shape=septagon, color=\"%s\", label=\"%c\"];\n", data -> self, "#12ca1e", (int)(data -> data));
                else if( data -> left &&  // узел с вопросом
                        data -> right)  fprintf(list, "node_%x [shape=doubleoctagon, color=\"%s\", label=\"%c\"];\n", data -> self, "#f1e315", (int)(data -> data));
                else                     fprintf(list, "node_%x [shape=box3d, color=\"%s\", label=\"%c\"];\n", data -> self, "#12bf29", (int)(data -> data));
            } else if((data -> type) == NUM) {
                if     (!data -> parent) fprintf(list, "node_%x [shape=invhouse, color=\"%s\", label=\"%.2f\"];\n", data -> self, "#e71cd3",data -> data);
                else if(!data -> left && // листок, или висячая вершина
                        !data -> right)  fprintf(list, "node_%x [shape=ellipse, color=\"%s\", label=\"%.2f\"];\n", data -> self, "#12ca1e", data -> data);
                else if( data -> left &&  // узел с вопросом
                        data -> right)  fprintf(list, "node_%x [shape=doubleoctagon, color=\"%s\", label=\"%.2f\"];\n", data -> self, "#f1e315", data -> data);
                else                     fprintf(list, "node_%x [shape=box3d, color=\"%s\", label=\"%.2f\"];\n", data -> self, "#12bf29", data -> data);
            }
            break;
        default:
            printf("strange mode of view: %d in print_node_in_file function\n", mode); 
            break;
    }
    
    return;
}

// НИЖЕ - ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ДЛЯ СОЗДАНИЯ ФАЙЛА ПО ПРАВИЛЬНОМУ ПУТИ, ЗАВИСЯЩЕМУ ОТ ВРЕМЕНИ
FILE* get_dump_file(char* ts) {
    assert(ts);
    make_folder(ts);
    return create_dump_file(ts);
}

char* get_time() {
    counter = 0;

    time_t t = time(NULL);
    struct tm *tm = localtime(&t);

    assert(t);
    assert(tm);

    char* ts = (char*)calloc(64, 1);
    assert(ts);
    strftime(ts, 64, "%Y-%m-%d_%H-%M-%S", tm);
    return ts;
}

void make_folder(char* ts) {
    assert(ts);
    char* first_buff = (char*)calloc(150, 1);
    assert(first_buff);
    sprintf(first_buff, "mkdir \"C:/Users/erm-v/Documents/Programming_meow"
        "/First_semester/DOPY_DEDA/Dop_9_Derivator/Dumps/Dump_%s\"", ts);
    system(first_buff);
    free(first_buff);
}

FILE* create_dump_file(char* ts) {
    assert(ts);
    char* relative_path = (char*)calloc(150, 1);
    assert(relative_path);
    sprintf(relative_path, "./Dumps/Dump_%s/Dump_%s.html", ts, ts);
    FILE* Dump_file = fopen(relative_path, "w");
    assert(Dump_file);
    // fprintf(Dump_file, "<pre>\nГРАФИЧЕСКИЙ ДАМП ДВУСВЯЗНОГО СПИСКА\n");
    fprintf(Dump_file, "<pre>\n<p style=\"font-size: %dpx;\">ГРАФИЧЕСКИЙ ДАМП ДИФФЕРЕНЦИАТОРА</p>\n", HEADER_FONT_SIZE);

    free(relative_path);
    return Dump_file;
}

