/*
   Sistema de Gerenciamento de Biblioteca
   Trabalho de Programacao em Linguagem C

   Compilar: gcc biblioteca.c -o biblioteca
   Bibliotecas usadas: stdio.h, stdlib.h, string.h, time.h
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* limites dos vetores e prazo de devolucao */
#define MAX_LIVROS       500
#define MAX_USUARIOS     500
#define MAX_EMPRESTIMOS  1000
#define DIAS_EMPRESTIMO  7

/* tamanho das strings (sempre +1 para o caractere nulo) */
#define TAM_TITULO   101
#define TAM_AUTOR     81
#define TAM_EDITORA   61
#define TAM_NOME     101
#define TAM_CURSO     51
#define TAM_TELEFONE  16

/* nomes dos arquivos de dados */
#define ARQ_LIVROS       "livros.txt"
#define ARQ_USUARIOS     "usuarios.txt"
#define ARQ_EMPRESTIMOS  "emprestimos.txt"


/* data no formato dia, mes e ano */
typedef struct {
    int dia;
    int mes;
    int ano;
} Data;

/* dados de um livro do acervo */
typedef struct {
    int  codigo;
    char titulo[TAM_TITULO];
    char autor[TAM_AUTOR];
    char editora[TAM_EDITORA];
    int  anoPublicacao;
    int  exemplaresDisponiveis;
    int  exemplaresTotal;
} Livro;

/* dados de um usuario */
typedef struct {
    int  matricula;
    char nome[TAM_NOME];
    char curso[TAM_CURSO];
    char telefone[TAM_TELEFONE];
    Data dataCadastro;
} Usuario;

/* dados de um emprestimo */
typedef struct {
    int  codigo;
    int  matriculaUsuario;
    int  codigoLivro;
    Data dataEmprestimo;
    Data dataPrevista;
    int  status;        /* 0 ativo, 1 devolvido */
    int  renovacoes;
} Emprestimo;


/* vetores que guardam os registros e quantos existem em cada um */
Livro       livros[MAX_LIVROS];
Usuario     usuarios[MAX_USUARIOS];
Emprestimo  emprestimos[MAX_EMPRESTIMOS];

int totalLivros      = 0;
int totalUsuarios    = 0;
int totalEmprestimos = 0;

/* proximos codigos gerados automaticamente */
int proxCodigoLivro      = 1;
int proxCodigoEmprestimo = 1;

/* fica 1 se algum dado precisou ser lido do backup */
int avisoBackup = 0;


/* prototipos das funcoes */
void inicializarSistema(void);
void limparTela(void);
void pausar(void);
void limparBuffer(void);
int  lerInteiro(const char *mensagem);
void lerTexto(const char *mensagem, char *destino, int tamanho);

Data dataAtual(void);
Data somarDias(Data d, int dias);
int  dataMaior(Data a, Data b);
void imprimirData(Data d);
const char *statusLivro(Livro l);

int  buscarIndiceLivro(Livro v[], int n, int codigo);
int  buscarIndiceUsuario(Usuario v[], int n, int matricula);

void cadastrarLivro(Livro v[], int *n);
void cadastrarUsuario(Usuario v[], int *n);
void realizarEmprestimo(Emprestimo e[], int *ne, Livro lv[], int nl,
                        Usuario us[], int nu);
void realizarDevolucao(Emprestimo e[], int ne, Livro lv[], int nl);
void renovarEmprestimo(Emprestimo e[], int ne);

void listarLivros(Livro v[], int n);
void listarUsuarios(Usuario v[], int n);
void pesquisarLivros(Livro v[], int n);
void pesquisarUsuarios(Usuario v[], int n);
void listarEmprestimosAtivos(Emprestimo e[], int ne, Livro lv[], int nl,
                             Usuario us[], int nu);
void buscaAvancada(Livro v[], int n);

void relatorioLivrosMaisEmprestados(Livro lv[], int nl, Emprestimo e[], int ne);
void relatorioUsuariosEmAtraso(Emprestimo e[], int ne, Usuario us[], int nu,
                               Livro lv[], int nl);

void salvarLivros(Livro v[], int n);
void salvarUsuarios(Usuario v[], int n);
void salvarEmprestimos(Emprestimo e[], int n);
void salvarTudo(void);
void carregarLivros(Livro v[], int *n);
void carregarUsuarios(Usuario v[], int *n);
void carregarEmprestimos(Emprestimo e[], int *n);
void backupDados(void);

void menuLivros(void);
void menuUsuarios(void);
void menuEmprestimos(void);
void menuRelatorios(void);
void menuPrincipal(void);


int main(void) {
    inicializarSistema();
    menuPrincipal();
    return 0;
}


/* prepara os vetores e traz de volta o que ja estava salvo */
void inicializarSistema(void) {
    int i;

    for (i = 0; i < MAX_LIVROS; i++) {
        livros[i].codigo = 0;
        livros[i].titulo[0] = '\0';
    }
    for (i = 0; i < MAX_USUARIOS; i++) {
        usuarios[i].matricula = 0;
        usuarios[i].nome[0] = '\0';
    }
    for (i = 0; i < MAX_EMPRESTIMOS; i++) {
        emprestimos[i].codigo = 0;
        emprestimos[i].status = 1;
    }

    totalLivros = totalUsuarios = totalEmprestimos = 0;

    carregarLivros(livros, &totalLivros);
    carregarUsuarios(usuarios, &totalUsuarios);
    carregarEmprestimos(emprestimos, &totalEmprestimos);

    /* se algum arquivo principal faltou, avisa que veio do backup */
    if (avisoBackup) {
        printf("\nAlgum arquivo .txt nao foi encontrado e os dados foram\n");
        printf("recuperados a partir do backup (.bak).\n");
        pausar();
    }

    /* continua a contagem de codigos de onde parou */
    for (i = 0; i < totalLivros; i++)
        if (livros[i].codigo >= proxCodigoLivro)
            proxCodigoLivro = livros[i].codigo + 1;

    for (i = 0; i < totalEmprestimos; i++)
        if (emprestimos[i].codigo >= proxCodigoEmprestimo)
            proxCodigoEmprestimo = emprestimos[i].codigo + 1;
}


/* limpa a tela tanto no Windows quanto no Linux */
void limparTela(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* espera o usuario apertar ENTER */
void pausar(void) {
    printf("\nPressione ENTER para continuar...");
    getchar();
}

/* joga fora o que sobrou na linha digitada */
void limparBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/* le um numero inteiro e insiste enquanto a digitacao nao for valida */
int lerInteiro(const char *mensagem) {
    int valor;
    int ok;
    char linha[64];

    do {
        printf("%s", mensagem);
        if (fgets(linha, sizeof(linha), stdin) == NULL)
            return 0;
        ok = sscanf(linha, "%d", &valor);
        if (ok != 1)
            printf("  Digite um numero inteiro valido.\n");
    } while (ok != 1);

    return valor;
}

/* le um texto que pode ter espacos e tira o ENTER do final */
void lerTexto(const char *mensagem, char *destino, int tamanho) {
    size_t len;
    printf("%s", mensagem);
    if (fgets(destino, tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
    len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n')
        destino[len - 1] = '\0';
    else
        limparBuffer();
}


/* pega a data de hoje do relogio do computador */
Data dataAtual(void) {
    Data d;
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    d.dia = lt->tm_mday;
    d.mes = lt->tm_mon + 1;
    d.ano = lt->tm_year + 1900;
    return d;
}

/* soma uma quantidade de dias a uma data, virando mes e ano quando precisa */
Data somarDias(Data d, int dias) {
    struct tm t;
    time_t base;
    Data r;

    memset(&t, 0, sizeof(t));
    t.tm_mday = d.dia;
    t.tm_mon  = d.mes - 1;
    t.tm_year = d.ano - 1900;
    t.tm_hour = 12;

    base = mktime(&t);
    base += (time_t)dias * 24 * 60 * 60;
    t = *localtime(&base);

    r.dia = t.tm_mday;
    r.mes = t.tm_mon + 1;
    r.ano = t.tm_year + 1900;
    return r;
}

/* devolve 1 quando a data a vem depois da data b */
int dataMaior(Data a, Data b) {
    if (a.ano != b.ano) return a.ano > b.ano;
    if (a.mes != b.mes) return a.mes > b.mes;
    return a.dia > b.dia;
}

/* mostra a data como dd/mm/aaaa */
void imprimirData(Data d) {
    printf("%02d/%02d/%04d", d.dia, d.mes, d.ano);
}

/* diz se o livro esta disponivel ou emprestado conforme os exemplares */
const char *statusLivro(Livro l) {
    if (l.exemplaresDisponiveis > 0)
        return "Disponivel";
    return "Emprestado";
}


/* procura um livro pelo codigo e devolve a posicao no vetor (ou -1) */
int buscarIndiceLivro(Livro v[], int n, int codigo) {
    int i;
    for (i = 0; i < n; i++)
        if (v[i].codigo == codigo)
            return i;
    return -1;
}

/* procura um usuario pela matricula e devolve a posicao no vetor (ou -1) */
int buscarIndiceUsuario(Usuario v[], int n, int matricula) {
    int i;
    for (i = 0; i < n; i++)
        if (v[i].matricula == matricula)
            return i;
    return -1;
}


/* cadastra um livro novo */
void cadastrarLivro(Livro v[], int *n) {
    Livro novo;

    limparTela();
    printf("====== CADASTRO DE LIVRO ======\n\n");

    if (*n >= MAX_LIVROS) {
        printf("Limite de livros atingido (%d).\n", MAX_LIVROS);
        pausar();
        return;
    }

    novo.codigo = proxCodigoLivro;
    printf("Codigo gerado automaticamente: %d\n\n", novo.codigo);

    lerTexto("Titulo........: ", novo.titulo,  TAM_TITULO);
    lerTexto("Autor.........: ", novo.autor,   TAM_AUTOR);
    lerTexto("Editora.......: ", novo.editora, TAM_EDITORA);
    novo.anoPublicacao   = lerInteiro("Ano de publicacao: ");
    novo.exemplaresTotal = lerInteiro("Numero de exemplares: ");
    if (novo.exemplaresTotal < 0) novo.exemplaresTotal = 0;
    novo.exemplaresDisponiveis = novo.exemplaresTotal;

    v[*n] = novo;
    (*n)++;
    proxCodigoLivro++;

    salvarLivros(v, *n);
    backupDados();

    printf("\nLivro cadastrado com sucesso!\n");
    pausar();
}

/* cadastra um usuario novo, sem deixar repetir matricula */
void cadastrarUsuario(Usuario v[], int *n) {
    Usuario novo;
    int existente;

    limparTela();
    printf("====== CADASTRO DE USUARIO ======\n\n");

    if (*n >= MAX_USUARIOS) {
        printf("Limite de usuarios atingido (%d).\n", MAX_USUARIOS);
        pausar();
        return;
    }

    novo.matricula = lerInteiro("Matricula: ");
    existente = buscarIndiceUsuario(v, *n, novo.matricula);
    if (existente != -1) {
        printf("\nJa existe um usuario com essa matricula (%s).\n",
               v[existente].nome);
        pausar();
        return;
    }

    lerTexto("Nome completo: ", novo.nome,     TAM_NOME);
    lerTexto("Curso........: ", novo.curso,    TAM_CURSO);
    lerTexto("Telefone.....: ", novo.telefone, TAM_TELEFONE);

    novo.dataCadastro = dataAtual();

    v[*n] = novo;
    (*n)++;

    salvarUsuarios(v, *n);
    backupDados();

    printf("\nUsuario cadastrado com sucesso! Data de cadastro: ");
    imprimirData(novo.dataCadastro);
    printf("\n");
    pausar();
}


/* faz o emprestimo depois de conferir usuario, livro e disponibilidade */
void realizarEmprestimo(Emprestimo e[], int *ne, Livro lv[], int nl,
                        Usuario us[], int nu) {
    Emprestimo novo;
    int matricula, codigoLivro, iu, il;

    limparTela();
    printf("====== REALIZAR EMPRESTIMO ======\n\n");

    if (*ne >= MAX_EMPRESTIMOS) {
        printf("Limite de emprestimos atingido (%d).\n", MAX_EMPRESTIMOS);
        pausar();
        return;
    }

    matricula = lerInteiro("Matricula do usuario: ");
    iu = buscarIndiceUsuario(us, nu, matricula);
    if (iu == -1) {
        printf("\nUsuario nao encontrado.\n");
        pausar();
        return;
    }

    codigoLivro = lerInteiro("Codigo do livro: ");
    il = buscarIndiceLivro(lv, nl, codigoLivro);
    if (il == -1) {
        printf("\nLivro nao encontrado.\n");
        pausar();
        return;
    }

    if (lv[il].exemplaresDisponiveis <= 0) {
        printf("\nNao ha exemplares disponiveis de \"%s\".\n", lv[il].titulo);
        pausar();
        return;
    }

    novo.codigo           = proxCodigoEmprestimo;
    novo.matriculaUsuario = matricula;
    novo.codigoLivro      = codigoLivro;
    novo.dataEmprestimo   = dataAtual();
    novo.dataPrevista     = somarDias(novo.dataEmprestimo, DIAS_EMPRESTIMO);
    novo.status           = 0;
    novo.renovacoes       = 0;

    e[*ne] = novo;
    (*ne)++;
    proxCodigoEmprestimo++;

    /* um exemplar sai do acervo */
    lv[il].exemplaresDisponiveis = lv[il].exemplaresDisponiveis - 1;

    salvarEmprestimos(e, *ne);
    salvarLivros(lv, nl);
    backupDados();

    printf("\nEmprestimo registrado! Codigo: %d\n", novo.codigo);
    printf("Usuario: %s\nLivro..: %s\n", us[iu].nome, lv[il].titulo);
    printf("Devolver ate: ");
    imprimirData(novo.dataPrevista);
    printf("\n");
    pausar();
}

/* registra a devolucao e devolve o exemplar para o acervo */
void realizarDevolucao(Emprestimo e[], int ne, Livro lv[], int nl) {
    int codigo, i, il, encontrado = 0;

    limparTela();
    printf("====== REALIZAR DEVOLUCAO ======\n\n");

    codigo = lerInteiro("Codigo do emprestimo: ");

    for (i = 0; i < ne; i++) {
        if (e[i].codigo == codigo && e[i].status == 0) {
            e[i].status = 1;
            il = buscarIndiceLivro(lv, nl, e[i].codigoLivro);
            if (il != -1)
                lv[il].exemplaresDisponiveis = lv[il].exemplaresDisponiveis + 1;
            encontrado = 1;

            printf("\nDevolucao registrada com sucesso.\n");
            if (il != -1)
                printf("Livro \"%s\" novamente disponivel.\n", lv[il].titulo);
            break;
        }
    }

    if (!encontrado)
        printf("\nEmprestimo ativo com esse codigo nao foi encontrado.\n");
    else {
        salvarEmprestimos(e, ne);
        salvarLivros(lv, nl);
        backupDados();
    }

    pausar();
}

/* renova um emprestimo ativo somando mais 7 dias, no maximo 3 vezes */
void renovarEmprestimo(Emprestimo e[], int ne) {
    int codigo, i, encontrado = 0;

    limparTela();
    printf("====== RENOVAR EMPRESTIMO ======\n\n");

    codigo = lerInteiro("Codigo do emprestimo: ");

    for (i = 0; i < ne; i++) {
        if (e[i].codigo == codigo && e[i].status == 0) {
            if (e[i].renovacoes >= 3) {
                printf("\nLimite de 3 renovacoes atingido para este emprestimo.\n");
                pausar();
                return;
            }
            e[i].dataPrevista = somarDias(e[i].dataPrevista, DIAS_EMPRESTIMO);
            e[i].renovacoes++;
            encontrado = 1;

            printf("\nEmprestimo renovado (%d/3). Novo prazo: ",
                   e[i].renovacoes);
            imprimirData(e[i].dataPrevista);
            printf("\n");
            break;
        }
    }

    if (!encontrado)
        printf("\nEmprestimo ativo com esse codigo nao foi encontrado.\n");
    else {
        salvarEmprestimos(e, ne);
        backupDados();
    }

    pausar();
}


/* mostra todos os livros cadastrados */
void listarLivros(Livro v[], int n) {
    int i;

    limparTela();
    printf("====== LIVROS CADASTRADOS ======\n\n");

    if (n == 0) {
        printf("Nenhum livro cadastrado.\n");
        pausar();
        return;
    }

    for (i = 0; i < n; i++)
        printf("[%d] %s | Autor: %s | Editora: %s | Ano: %d | Status: %s | Disp.: %d/%d\n",
               v[i].codigo, v[i].titulo, v[i].autor, v[i].editora,
               v[i].anoPublicacao, statusLivro(v[i]),
               v[i].exemplaresDisponiveis, v[i].exemplaresTotal);

    printf("\nTotal: %d livro(s) cadastrado(s).\n", n);
    pausar();
}

/* mostra todos os usuarios cadastrados */
void listarUsuarios(Usuario v[], int n) {
    int i;

    limparTela();
    printf("====== USUARIOS CADASTRADOS ======\n\n");

    if (n == 0) {
        printf("Nenhum usuario cadastrado.\n");
        pausar();
        return;
    }

    for (i = 0; i < n; i++) {
        printf("Matricula: %d | Nome: %s | Curso: %s | Tel: %s | Cadastro: ",
               v[i].matricula, v[i].nome, v[i].curso, v[i].telefone);
        imprimirData(v[i].dataCadastro);
        printf("\n");
    }

    printf("\nTotal: %d usuario(s) cadastrado(s).\n", n);
    pausar();
}

/* pesquisa de livros por codigo, titulo ou autor */
void pesquisarLivros(Livro v[], int n) {
    int opcao, i, achou = 0;
    int codigo;
    char termo[TAM_TITULO];

    limparTela();
    printf("====== PESQUISAR LIVROS ======\n\n");
    printf("1 - Por codigo\n");
    printf("2 - Por titulo\n");
    printf("3 - Por autor\n");
    opcao = lerInteiro("\nOpcao: ");

    printf("\n");
    switch (opcao) {
        case 1:
            codigo = lerInteiro("Codigo: ");
            for (i = 0; i < n; i++)
                if (v[i].codigo == codigo) {
                    printf("\n[%d] %s | Autor: %s | Status: %s | Disp.: %d/%d\n",
                           v[i].codigo, v[i].titulo, v[i].autor, statusLivro(v[i]),
                           v[i].exemplaresDisponiveis, v[i].exemplaresTotal);
                    achou = 1;
                }
            break;
        case 2:
            lerTexto("Titulo (ou parte): ", termo, TAM_TITULO);
            for (i = 0; i < n; i++)
                if (strstr(v[i].titulo, termo) != NULL) {
                    printf("[%d] %s | Autor: %s | Status: %s | Disp.: %d/%d\n",
                           v[i].codigo, v[i].titulo, v[i].autor, statusLivro(v[i]),
                           v[i].exemplaresDisponiveis, v[i].exemplaresTotal);
                    achou = 1;
                }
            break;
        case 3:
            lerTexto("Autor (ou parte): ", termo, TAM_AUTOR);
            for (i = 0; i < n; i++)
                if (strstr(v[i].autor, termo) != NULL) {
                    printf("[%d] %s | Autor: %s | Status: %s | Disp.: %d/%d\n",
                           v[i].codigo, v[i].titulo, v[i].autor, statusLivro(v[i]),
                           v[i].exemplaresDisponiveis, v[i].exemplaresTotal);
                    achou = 1;
                }
            break;
        default:
            printf("Opcao invalida.\n");
            pausar();
            return;
    }

    if (!achou)
        printf("\nNenhum livro encontrado.\n");
    pausar();
}

/* pesquisa de usuarios por matricula ou nome */
void pesquisarUsuarios(Usuario v[], int n) {
    int opcao, i, achou = 0;
    int matricula;
    char termo[TAM_NOME];

    limparTela();
    printf("====== PESQUISAR USUARIOS ======\n\n");
    printf("1 - Por matricula\n");
    printf("2 - Por nome\n");
    opcao = lerInteiro("\nOpcao: ");

    printf("\n");
    switch (opcao) {
        case 1:
            matricula = lerInteiro("Matricula: ");
            for (i = 0; i < n; i++)
                if (v[i].matricula == matricula) {
                    printf("Matricula: %d | Nome: %s | Curso: %s | Tel: %s\n",
                           v[i].matricula, v[i].nome, v[i].curso, v[i].telefone);
                    achou = 1;
                }
            break;
        case 2:
            lerTexto("Nome (ou parte): ", termo, TAM_NOME);
            for (i = 0; i < n; i++)
                if (strstr(v[i].nome, termo) != NULL) {
                    printf("Matricula: %d | Nome: %s | Curso: %s | Tel: %s\n",
                           v[i].matricula, v[i].nome, v[i].curso, v[i].telefone);
                    achou = 1;
                }
            break;
        default:
            printf("Opcao invalida.\n");
            pausar();
            return;
    }

    if (!achou)
        printf("\nNenhum usuario encontrado.\n");
    pausar();
}

/* mostra todos os emprestimos que ainda estao em aberto */
void listarEmprestimosAtivos(Emprestimo e[], int ne, Livro lv[], int nl,
                             Usuario us[], int nu) {
    int i, iu, il, qtd = 0;
    Data hoje = dataAtual();

    limparTela();
    printf("====== EMPRESTIMOS ATIVOS ======\n\n");

    for (i = 0; i < ne; i++) {
        if (e[i].status == 0) {
            iu = buscarIndiceUsuario(us, nu, e[i].matriculaUsuario);
            il = buscarIndiceLivro(lv, nl, e[i].codigoLivro);

            printf("Emprestimo %d\n", e[i].codigo);
            printf("  Usuario: %s\n",
                   (iu != -1) ? us[iu].nome : "(desconhecido)");
            printf("  Livro..: %s\n",
                   (il != -1) ? lv[il].titulo : "(desconhecido)");
            printf("  Emprestado em: ");  imprimirData(e[i].dataEmprestimo);
            printf("  |  Devolver ate: "); imprimirData(e[i].dataPrevista);
            if (dataMaior(hoje, e[i].dataPrevista))
                printf("  [EM ATRASO]");
            printf("\n\n");
            qtd++;
        }
    }

    if (qtd == 0)
        printf("Nao ha emprestimos ativos.\n");
    else
        printf("Total de emprestimos ativos: %d\n", qtd);

    pausar();
}

/* busca que junta varios filtros ao mesmo tempo */
void buscaAvancada(Livro v[], int n) {
    char autor[TAM_AUTOR];
    int anoMin, anoMax, soDisponiveis, i, achou = 0;

    limparTela();
    printf("====== BUSCA AVANCADA DE LIVROS ======\n");
    printf("(deixe o autor em branco para ignorar esse criterio)\n\n");

    lerTexto("Autor contem.......: ", autor, TAM_AUTOR);
    anoMin        = lerInteiro("Ano minimo.........: ");
    anoMax        = lerInteiro("Ano maximo.........: ");
    soDisponiveis = lerInteiro("Somente disponiveis? (1=sim 0=nao): ");

    printf("\nResultados:\n");
    for (i = 0; i < n; i++) {
        if (autor[0] != '\0' && strstr(v[i].autor, autor) == NULL) continue;
        if (anoMin > 0 && v[i].anoPublicacao < anoMin)            continue;
        if (anoMax > 0 && v[i].anoPublicacao > anoMax)            continue;
        if (soDisponiveis == 1 && v[i].exemplaresDisponiveis <= 0) continue;

        printf("[%d] %s | %s | %d | Status: %s | Disp.: %d/%d\n",
               v[i].codigo, v[i].titulo, v[i].autor, v[i].anoPublicacao,
               statusLivro(v[i]), v[i].exemplaresDisponiveis, v[i].exemplaresTotal);
        achou = 1;
    }

    if (!achou)
        printf("Nenhum livro atende aos criterios informados.\n");
    pausar();
}


/* relatorio dos livros que foram emprestados mais vezes */
void relatorioLivrosMaisEmprestados(Livro lv[], int nl, Emprestimo e[], int ne) {
    int contagem[MAX_LIVROS];
    int i, j, maxIdx;
    int impressos = 0;

    limparTela();
    printf("====== LIVROS MAIS EMPRESTADOS ======\n\n");

    for (i = 0; i < nl; i++) contagem[i] = 0;
    for (j = 0; j < ne; j++) {
        int idx = buscarIndiceLivro(lv, nl, e[j].codigoLivro);
        if (idx != -1) contagem[idx]++;
    }

    /* imprime do mais emprestado para o menos emprestado */
    for (i = 0; i < nl; i++) {
        maxIdx = -1;
        for (j = 0; j < nl; j++)
            if (contagem[j] >= 0 &&
               (maxIdx == -1 || contagem[j] > contagem[maxIdx]))
                maxIdx = j;

        if (maxIdx == -1 || contagem[maxIdx] <= 0) break;

        printf("%2dx  [%d] %s\n", contagem[maxIdx],
               lv[maxIdx].codigo, lv[maxIdx].titulo);
        contagem[maxIdx] = -1;
        impressos++;
    }

    if (impressos == 0)
        printf("Ainda nao ha emprestimos registrados.\n");
    pausar();
}

/* relatorio dos emprestimos que passaram do prazo */
void relatorioUsuariosEmAtraso(Emprestimo e[], int ne, Usuario us[], int nu,
                               Livro lv[], int nl) {
    int i, iu, il, qtd = 0;
    Data hoje = dataAtual();

    limparTela();
    printf("====== USUARIOS COM EMPRESTIMOS EM ATRASO ======\n\n");

    for (i = 0; i < ne; i++) {
        if (e[i].status == 0 && dataMaior(hoje, e[i].dataPrevista)) {
            iu = buscarIndiceUsuario(us, nu, e[i].matriculaUsuario);
            il = buscarIndiceLivro(lv, nl, e[i].codigoLivro);

            printf("Usuario: %s (matricula %d)\n",
                   (iu != -1) ? us[iu].nome : "(desconhecido)",
                   e[i].matriculaUsuario);
            printf("  Livro: %s\n",
                   (il != -1) ? lv[il].titulo : "(desconhecido)");
            printf("  Venceu em: ");  imprimirData(e[i].dataPrevista);
            printf("  |  Telefone: %s\n\n",
                   (iu != -1) ? us[iu].telefone : "-");
            qtd++;
        }
    }

    if (qtd == 0)
        printf("Nenhum usuario com emprestimos em atraso.\n");
    else
        printf("Total de emprestimos em atraso: %d\n", qtd);

    pausar();
}


/* le uma linha do arquivo e tira o ENTER do final */
static void lerLinhaArquivo(FILE *f, char *destino, int tamanho) {
    size_t len;
    if (fgets(destino, tamanho, f) == NULL) {
        destino[0] = '\0';
        return;
    }
    len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n')
        destino[len - 1] = '\0';
}

/* grava os livros em livros.txt */
void salvarLivros(Livro v[], int n) {
    FILE *f = fopen(ARQ_LIVROS, "w");
    int i;
    if (f == NULL) {
        printf("Erro ao abrir %s para gravacao.\n", ARQ_LIVROS);
        return;
    }
    fprintf(f, "%d\n", n);
    for (i = 0; i < n; i++) {
        fprintf(f, "%d\n", v[i].codigo);
        fprintf(f, "%s\n", v[i].titulo);
        fprintf(f, "%s\n", v[i].autor);
        fprintf(f, "%s\n", v[i].editora);
        fprintf(f, "%d\n", v[i].anoPublicacao);
        fprintf(f, "%d\n", v[i].exemplaresDisponiveis);
        fprintf(f, "%d\n", v[i].exemplaresTotal);
    }
    fclose(f);
}

/* le os livros de volta de livros.txt */
void carregarLivros(Livro v[], int *n) {
    FILE *f = fopen(ARQ_LIVROS, "r");
    char linha[128];
    int i, qtd;
    if (f == NULL) {
        f = fopen("livros.bak", "r");   /* tenta o backup */
        if (f == NULL) return;          /* nem txt nem bak: comeca vazio, sem aviso */
        printf("AVISO: %s nao encontrado. Lendo do backup livros.bak.\n", ARQ_LIVROS);
        avisoBackup = 1;
    }

    lerLinhaArquivo(f, linha, sizeof(linha));
    qtd = atoi(linha);
    if (qtd > MAX_LIVROS) qtd = MAX_LIVROS;

    for (i = 0; i < qtd; i++) {
        lerLinhaArquivo(f, linha, sizeof(linha)); v[i].codigo = atoi(linha);
        lerLinhaArquivo(f, v[i].titulo,  TAM_TITULO);
        lerLinhaArquivo(f, v[i].autor,   TAM_AUTOR);
        lerLinhaArquivo(f, v[i].editora, TAM_EDITORA);
        lerLinhaArquivo(f, linha, sizeof(linha)); v[i].anoPublicacao = atoi(linha);
        lerLinhaArquivo(f, linha, sizeof(linha)); v[i].exemplaresDisponiveis = atoi(linha);
        lerLinhaArquivo(f, linha, sizeof(linha)); v[i].exemplaresTotal = atoi(linha);
    }
    *n = qtd;
    fclose(f);
}

/* grava os usuarios em usuarios.txt */
void salvarUsuarios(Usuario v[], int n) {
    FILE *f = fopen(ARQ_USUARIOS, "w");
    int i;
    if (f == NULL) {
        printf("Erro ao abrir %s para gravacao.\n", ARQ_USUARIOS);
        return;
    }
    fprintf(f, "%d\n", n);
    for (i = 0; i < n; i++) {
        fprintf(f, "%d\n", v[i].matricula);
        fprintf(f, "%s\n", v[i].nome);
        fprintf(f, "%s\n", v[i].curso);
        fprintf(f, "%s\n", v[i].telefone);
        fprintf(f, "%d %d %d\n", v[i].dataCadastro.dia,
                v[i].dataCadastro.mes, v[i].dataCadastro.ano);
    }
    fclose(f);
}

/* le os usuarios de volta de usuarios.txt */
void carregarUsuarios(Usuario v[], int *n) {
    FILE *f = fopen(ARQ_USUARIOS, "r");
    char linha[128];
    int i, qtd;
    if (f == NULL) {
        f = fopen("usuarios.bak", "r");
        if (f == NULL) return;
        printf("AVISO: %s nao encontrado. Lendo do backup usuarios.bak.\n", ARQ_USUARIOS);
        avisoBackup = 1;
    }

    lerLinhaArquivo(f, linha, sizeof(linha));
    qtd = atoi(linha);
    if (qtd > MAX_USUARIOS) qtd = MAX_USUARIOS;

    for (i = 0; i < qtd; i++) {
        lerLinhaArquivo(f, linha, sizeof(linha)); v[i].matricula = atoi(linha);
        lerLinhaArquivo(f, v[i].nome,     TAM_NOME);
        lerLinhaArquivo(f, v[i].curso,    TAM_CURSO);
        lerLinhaArquivo(f, v[i].telefone, TAM_TELEFONE);
        lerLinhaArquivo(f, linha, sizeof(linha));
        sscanf(linha, "%d %d %d", &v[i].dataCadastro.dia,
               &v[i].dataCadastro.mes, &v[i].dataCadastro.ano);
    }
    *n = qtd;
    fclose(f);
}

/* grava os emprestimos em emprestimos.txt */
void salvarEmprestimos(Emprestimo e[], int n) {
    FILE *f = fopen(ARQ_EMPRESTIMOS, "w");
    int i;
    if (f == NULL) {
        printf("Erro ao abrir %s para gravacao.\n", ARQ_EMPRESTIMOS);
        return;
    }
    fprintf(f, "%d\n", n);
    for (i = 0; i < n; i++) {
        fprintf(f, "%d\n", e[i].codigo);
        fprintf(f, "%d\n", e[i].matriculaUsuario);
        fprintf(f, "%d\n", e[i].codigoLivro);
        fprintf(f, "%d %d %d\n", e[i].dataEmprestimo.dia,
                e[i].dataEmprestimo.mes, e[i].dataEmprestimo.ano);
        fprintf(f, "%d %d %d\n", e[i].dataPrevista.dia,
                e[i].dataPrevista.mes, e[i].dataPrevista.ano);
        fprintf(f, "%d\n", e[i].status);
        fprintf(f, "%d\n", e[i].renovacoes);
    }
    fclose(f);
}

/* le os emprestimos de volta de emprestimos.txt */
void carregarEmprestimos(Emprestimo e[], int *n) {
    FILE *f = fopen(ARQ_EMPRESTIMOS, "r");
    char linha[128];
    int i, qtd;
    if (f == NULL) {
        f = fopen("emprestimos.bak", "r");
        if (f == NULL) return;
        printf("AVISO: %s nao encontrado. Lendo do backup emprestimos.bak.\n", ARQ_EMPRESTIMOS);
        avisoBackup = 1;
    }

    lerLinhaArquivo(f, linha, sizeof(linha));
    qtd = atoi(linha);
    if (qtd > MAX_EMPRESTIMOS) qtd = MAX_EMPRESTIMOS;

    for (i = 0; i < qtd; i++) {
        lerLinhaArquivo(f, linha, sizeof(linha)); e[i].codigo = atoi(linha);
        lerLinhaArquivo(f, linha, sizeof(linha)); e[i].matriculaUsuario = atoi(linha);
        lerLinhaArquivo(f, linha, sizeof(linha)); e[i].codigoLivro = atoi(linha);
        lerLinhaArquivo(f, linha, sizeof(linha));
        sscanf(linha, "%d %d %d", &e[i].dataEmprestimo.dia,
               &e[i].dataEmprestimo.mes, &e[i].dataEmprestimo.ano);
        lerLinhaArquivo(f, linha, sizeof(linha));
        sscanf(linha, "%d %d %d", &e[i].dataPrevista.dia,
               &e[i].dataPrevista.mes, &e[i].dataPrevista.ano);
        lerLinhaArquivo(f, linha, sizeof(linha)); e[i].status = atoi(linha);
        lerLinhaArquivo(f, linha, sizeof(linha)); e[i].renovacoes = atoi(linha);
    }
    *n = qtd;
    fclose(f);
}

/* grava as tres tabelas de uma vez */
void salvarTudo(void) {
    salvarLivros(livros, totalLivros);
    salvarUsuarios(usuarios, totalUsuarios);
    salvarEmprestimos(emprestimos, totalEmprestimos);
}

/* copia cada arquivo de dados para um .bak de seguranca */
void backupDados(void) {
    const char *origem[3]  = { ARQ_LIVROS, ARQ_USUARIOS, ARQ_EMPRESTIMOS };
    const char *destino[3] = { "livros.bak", "usuarios.bak", "emprestimos.bak" };
    int k;
    char ch;

    for (k = 0; k < 3; k++) {
        FILE *in  = fopen(origem[k], "r");
        FILE *out;
        if (in == NULL) continue;
        out = fopen(destino[k], "w");
        if (out == NULL) { fclose(in); continue; }
        while ((ch = fgetc(in)) != EOF)
            fputc(ch, out);
        fclose(in);
        fclose(out);
    }
}


/* submenu de livros */
void menuLivros(void) {
    int opcao;
    do {
        limparTela();
        printf("========== LIVROS ==========\n\n");
        printf("1 - Cadastrar livro\n");
        printf("2 - Listar todos os livros\n");
        printf("3 - Pesquisar livros\n");
        printf("4 - Busca avancada\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("\nOpcao: ");

        switch (opcao) {
            case 1: cadastrarLivro(livros, &totalLivros);      break;
            case 2: listarLivros(livros, totalLivros);         break;
            case 3: pesquisarLivros(livros, totalLivros);      break;
            case 4: buscaAvancada(livros, totalLivros);        break;
            case 0: break;
            default:
                printf("\nOpcao invalida.\n");
                pausar();
        }
    } while (opcao != 0);
}

/* submenu de usuarios */
void menuUsuarios(void) {
    int opcao;
    do {
        limparTela();
        printf("========== USUARIOS ==========\n\n");
        printf("1 - Cadastrar usuario\n");
        printf("2 - Listar todos os usuarios\n");
        printf("3 - Pesquisar usuarios\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("\nOpcao: ");

        switch (opcao) {
            case 1: cadastrarUsuario(usuarios, &totalUsuarios); break;
            case 2: listarUsuarios(usuarios, totalUsuarios);    break;
            case 3: pesquisarUsuarios(usuarios, totalUsuarios); break;
            case 0: break;
            default:
                printf("\nOpcao invalida.\n");
                pausar();
        }
    } while (opcao != 0);
}

/* submenu de emprestimos */
void menuEmprestimos(void) {
    int opcao;
    do {
        limparTela();
        printf("========== EMPRESTIMOS ==========\n\n");
        printf("1 - Realizar emprestimo\n");
        printf("2 - Realizar devolucao\n");
        printf("3 - Renovar emprestimo\n");
        printf("4 - Listar emprestimos ativos\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("\nOpcao: ");

        switch (opcao) {
            case 1:
                realizarEmprestimo(emprestimos, &totalEmprestimos,
                                   livros, totalLivros,
                                   usuarios, totalUsuarios);
                break;
            case 2:
                realizarDevolucao(emprestimos, totalEmprestimos,
                                  livros, totalLivros);
                break;
            case 3:
                renovarEmprestimo(emprestimos, totalEmprestimos);
                break;
            case 4:
                listarEmprestimosAtivos(emprestimos, totalEmprestimos,
                                        livros, totalLivros,
                                        usuarios, totalUsuarios);
                break;
            case 0: break;
            default:
                printf("\nOpcao invalida.\n");
                pausar();
        }
    } while (opcao != 0);
}

/* submenu de relatorios */
void menuRelatorios(void) {
    int opcao;
    do {
        limparTela();
        printf("========== RELATORIOS ==========\n\n");
        printf("1 - Livros mais emprestados\n");
        printf("2 - Usuarios com emprestimos em atraso\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("\nOpcao: ");

        switch (opcao) {
            case 1:
                relatorioLivrosMaisEmprestados(livros, totalLivros,
                                               emprestimos, totalEmprestimos);
                break;
            case 2:
                relatorioUsuariosEmAtraso(emprestimos, totalEmprestimos,
                                          usuarios, totalUsuarios,
                                          livros, totalLivros);
                break;
            case 0: break;
            default:
                printf("\nOpcao invalida.\n");
                pausar();
        }
    } while (opcao != 0);
}

/* menu principal do sistema */
void menuPrincipal(void) {
    int opcao;
    do {
        limparTela();
        printf("====================================\n");
        printf("   SISTEMA DE BIBLIOTECA - MENU\n");
        printf("====================================\n\n");
        printf("1 - Livros\n");
        printf("2 - Usuarios\n");
        printf("3 - Emprestimos\n");
        printf("4 - Relatorios\n");
        printf("5 - Salvar e fazer backup agora\n");
        printf("0 - Sair\n");
        opcao = lerInteiro("\nOpcao: ");

        switch (opcao) {
            case 1: menuLivros();      break;
            case 2: menuUsuarios();    break;
            case 3: menuEmprestimos(); break;
            case 4: menuRelatorios();  break;
            case 5:
                salvarTudo();
                backupDados();
                printf("\nDados salvos e backup gerado.\n");
                pausar();
                break;
            case 0:
                salvarTudo();
                backupDados();
                printf("\nDados salvos. Encerrando o sistema. Ate logo!\n");
                break;
            default:
                printf("\nOpcao invalida.\n");
                pausar();
        }
    } while (opcao != 0);
}
