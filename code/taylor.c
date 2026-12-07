double Taylor(const char* path, MY_TYPE x, MY_TYPE x0, int accuracy) {
    assert(path);

    ON_DBG(char* ts = get_time();
    FILE* Dump_file = get_dump_file(ts);
    assert(Dump_file);)

    double result = 0;

    struct tree_node_t* data = get_tree_from_file(path, FREE_NOTATION);
    assert(data);

    ON_DBG(add_picture(ts, data, Dump_file, "Прочитал в функции Тейлора", QUICK_VIEW);)

    struct tree_node_t* cpy = cpy_node(NULL, data, ROOT_NODE);
    assert(cpy);

    calculate_tree(cpy, 1, x0, 'x');

    ON_DBG(add_picture(ts, cpy, Dump_file, "Вычислил f(0)", QUICK_VIEW);)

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
    
    ON_DBG(("Результат разложения функции по формуле Тейлора при x = %f, стремящемся к %f с точностью до o(x^%d) равен %f\n", x, x0, accuracy, result);)

    #ifdef DEBUG_MODE
        end(ts, Dump_file, data);
    #else
        free_tree(data);
    #endif

    return result;
}

void write_taylor_coefs(const char* path, double* k, int accuracy, MY_TYPE x0) {
    assert(path);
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
            if(k[i] > 0) fprintf(taylor_file, " + %.3f(x - %.2f)^{%d}", k[i], x0, i);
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
    if(n < 0) {printf("negative in factorial\n"); return -1; }
    if (n <= 1) {
        return 1;
    }

    return n * factorial(n - 1);
}
