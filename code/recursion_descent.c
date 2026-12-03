// 22:44
// 23:02
// написал за 18 минут со скобочками, плюсом и умножить
#include <stdio.h>
#include <assert.h>
#include <math.h>

#ifdef DEBUG_MODE
#define ON_DBG(...) __VA_ARGS__
#else
#define ON_DBG(...)
#endif

// TODO: переменные, присваивание, if

// имеем: +-, */, ^, ()

ON_DBG(char *ts = get_time();
FILE *Dump_file = get_dump_file(ts);)

struct tree_node_t* read_with_descent(const char* path)
{
    char str[] = "10*(4^2)/2";

    size_t p = 0;
    struct tree_node_t *data = GetG(str, &p);

    ON_DBG(add_picture(ts, data, Dump_file, "Финал: дерево, считанное алгоритмом рекурсивного спуска", QUICK_VIEW); 
                   end(ts, Dump_file);)
    
    return data;
}

struct tree_node_t* GetG(const char *s, size_t *p)
{
    struct tree_node_t* val = GetE(s, p);
    if (s[*p] != '\0')
    {
        syntax_error(s, p);
    }

    ON_DBG(printf("In GetG: "); print_node(val); 
    add_picture(ts, val, Dump_file, "В функции GetG", QUICK_VIEW);)

    return val;
}

struct tree_node_t* GetE(const char *s, size_t *p)
{
    struct tree_node_t* curr = GetT(s, p);

    while (s[*p] == '+' || s[*p] == '-') {
        struct tree_node_t* op = init_node(NULL, &s[*p], ROOT_NODE);
        (*p)++;

        WIRE(curr, op, LEFT_NODE);
        WIRE(GetT(s, p), op, RIGHT_NODE);

        curr = op;
    }

    ON_DBG(printf("In GetE: "); print_node(curr);
    add_picture(ts, curr, Dump_file, "В функции GetE", QUICK_VIEW);)


    return curr;
}

struct tree_node_t* GetT(const char *s, size_t *p)
{
    struct tree_node_t* curr = GetK(s, p);

    while (s[*p] == '*' || s[*p] == '/') {
        struct tree_node_t* op = init_node(NULL, &s[*p], ROOT_NODE);
        (*p)++;

        WIRE(curr, op, LEFT_NODE);
        WIRE(GetK(s, p), op, RIGHT_NODE);

        curr = op;
    }

    ON_DBG(printf("In GetT: "); print_node(curr);
    add_picture(ts, curr, Dump_file, "В функции GetT", QUICK_VIEW);)


    return curr;
}

struct tree_node_t* GetK(const char *s, size_t *p)
{ // возведение в степень последовательно, 2^2^3 = 4^3 = 64 != 2^(2^3)
    struct tree_node_t* curr = GetP(s, p);
    while (s[*p] == '^')
    {
        struct tree_node_t* pow = init_node(NULL, &s[*p], ROOT_NODE);
        (*p)++;
        WIRE(curr, pow, LEFT_NODE);
        WIRE(GetP(s, p), pow, RIGHT_NODE);
        
        curr = pow;
    }

    ON_DBG(printf("In GetK: "); print_node(curr);
    add_picture(ts, curr, Dump_file, "В функции GetK", QUICK_VIEW);)


    return curr;
}



struct tree_node_t* GetP(const char *s, size_t *p)
{
    if (s[*p] == '(') {
        (*p)++;
        struct tree_node_t* val = GetE(s, p);
        assert(s[*p] == ')');
        (*p)++;

        ON_DBG(printf("In GetP: "); print_node(val);
        add_picture(ts, val, Dump_file, "В функции GetP", QUICK_VIEW);)

        return val;
    }
    else {   
        ON_DBG(printf("In GetP: returning GetN\n");)
        return GetN(s, p);
    }
}

struct tree_node_t *GetN(const char *s, size_t *p)
{
    MY_TYPE val = 0;
    while ('0' <= s[*p] && s[*p] <= '9')
    {
        val = val * 10 + s[*p] - '0';
        (*p)++;
    }
    
    ON_DBG(printf("In GetN: val = %f, returning node initialisation\n", val);)
    
    return init_node_num(NULL, val, ROOT_NODE);
}

void syntax_error(const char *s, size_t *p)
{
    printf("Syntax error! Calling Dump\n");
    Dump(s, p);
}

void Dump(const char *s, size_t *p)
{
    printf("Dump, p = %d\ns = <%s>\n     ", *p, s); // '\\0'
    for (int i = 0; i < *p; ++i)
        putchar('-');
    putchar('^');
    putchar('\n');
}