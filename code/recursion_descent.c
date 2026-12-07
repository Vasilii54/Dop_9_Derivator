// 22:44
// 23:02
// написал за 18 минут со скобочками, плюсом и умножить

// имеем: +-, */, ^, (), переменные

ON_DBG(char *ts2 = get_time();
FILE *Dump_file2 = get_dump_file(ts2);)

// TODO: считывание строки по path (убирать пробелы и прочее)
// TODO: переменные, присваивание, if

struct tree_node_t* read_with_descent(char* str) {
    assert(str);

    size_t p = 0;
    struct tree_node_t *data = GetG(str, &p);

    ON_DBG(add_picture(ts2, data, Dump_file2, "Финал: дерево, считанное алгоритмом рекурсивного спуска", QUICK_VIEW); 
                   end(ts2, Dump_file2);)
    
    return data;
}

struct tree_node_t* GetG(const char *s, size_t *p)
{
    assert(s);

    struct tree_node_t* val = GetE(s, p);
    if (s[*p] != '\0')
    {
        syntax_error(s, p);
    }

    ON_DBG(printf("In GetG: "); print_node(val); 
    add_picture(ts2, val, Dump_file2, "В функции GetG", QUICK_VIEW);)

    return val;
}

struct tree_node_t* GetE(const char *s, size_t *p)
{
    assert(s);

    struct tree_node_t* curr = GetT(s, p);

    while (s[*p] == '+' || s[*p] == '-') {
        struct tree_node_t* op = init_node(NULL, &s[*p], ROOT_NODE);
        (*p)++;

        WIRE(curr, op, LEFT_NODE);
        WIRE(GetT(s, p), op, RIGHT_NODE);

        curr = op;
    }

    ON_DBG(printf("In GetE: "); print_node(curr);
    add_picture(ts2, curr, Dump_file2, "В функции GetE", QUICK_VIEW);)


    return curr;
}

struct tree_node_t* GetT(const char *s, size_t *p)
{
    assert(s);

    struct tree_node_t* curr = GetK(s, p);

    while (s[*p] == '*' || s[*p] == '/') {
        struct tree_node_t* op = init_node(NULL, &s[*p], ROOT_NODE);
        (*p)++;

        WIRE(curr, op, LEFT_NODE);
        WIRE(GetK(s, p), op, RIGHT_NODE);

        curr = op;
    }

    ON_DBG(printf("In GetT: "); print_node(curr);
    add_picture(ts2, curr, Dump_file2, "В функции GetT", QUICK_VIEW);)


    return curr;
}

struct tree_node_t* GetK(const char *s, size_t *p)
{ // возведение в степень последовательно, 2^2^3 = 4^3 = 64 != 2^(2^3) TODO: изменить это
    assert(s);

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
    add_picture(ts2, curr, Dump_file2, "В функции GetK", QUICK_VIEW);)


    return curr;
}



struct tree_node_t* GetP(const char *s, size_t *p)
{
    assert(s);

    if (s[*p] == '(') {
        (*p)++;
        struct tree_node_t* val = GetE(s, p);
        assert(s[*p] == ')');
        (*p)++;

        ON_DBG(printf("In GetP: "); print_node(val);
        add_picture(ts2, val, Dump_file2, "В функции GetP", QUICK_VIEW);)

        return val;
    } else if (IS_INT(s[*p])) {   
        ON_DBG(printf("In GetP: returning GetN\n");)
        return GetN(s, p);
    } else {
        ON_DBG(printf("In GetP: returning GetV\n");)
        return GetV(s, p);
    }
}

struct tree_node_t *GetV(const char *s, size_t *p)
{
    assert(s);

    ON_DBG(printf("In the GetV function, printing situation:\n"); Dump(s, p);)
    size_t start = *p;
    while (isalpha(s[*p]))
        (*p)++;
    
    size_t len = (*p) - start;
    ON_DBG(printf("len = %d\n", len);)
    char* word = (char*)calloc(len, sizeof(char));
    assert(word);


    memcpy(word, s + start, len);
    word[len] = '\0';
    
    ON_DBG(printf("In GetV: val = %s, returning node initialisation\n", word);)
    
    struct tree_node_t* res = init_node(NULL, word, ROOT_NODE);
    assert(res);

    free(word);
    
    return res;
}

struct tree_node_t *GetN(const char *s, size_t *p)
{
    assert(s);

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
    assert(s);
    
    printf("Syntax error! Calling Dump\n");
    Dump(s, p);
}

void Dump(const char *s, size_t *p)
{
    assert(s);

    printf("Dump, p = %d\ns = <%s>\n     ", *p, s); // '\\0'
    for (int i = 0; i < *p; ++i)
        putchar('-');
    putchar('^');
    putchar('\n');
}