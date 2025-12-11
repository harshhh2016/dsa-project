#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAXN 1000
#define MAXLEN 128
#define LINEBUF 512

// ----------------- Data Structures -----------------

typedef struct AdjNode {
    int v;
    struct AdjNode *next;
} AdjNode;

typedef struct {
    char id[MAXLEN];
    char type[MAXLEN];
    AdjNode *out;
    AdjNode *in;
    int index;
} Node;

typedef struct {
    Node nodes[MAXN];
    int n;
} Graph;

char dep[MAXN][MAXN];
int adjmat[MAXN][MAXN];
double production[MAXN];
int failed[MAXN];
int queue_arr[MAXN * 2];


// ----------------- Utility -----------------

void trim(char *s) {
    int len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = 0;
}

int find_node_index(Graph *G, const char *id) {
    for (int i = 0; i < G->n; ++i) {
        if (strcmp(G->nodes[i].id, id) == 0)
            return i;
    }
    return -1;
}

int add_node(Graph *G, const char *id, const char *type) {
    strncpy(G->nodes[G->n].id, id, MAXLEN - 1);
    G->nodes[G->n].id[MAXLEN - 1] = 0;

    strncpy(G->nodes[G->n].type, type, MAXLEN - 1);
    G->nodes[G->n].type[MAXLEN - 1] = 0;

    G->nodes[G->n].out = NULL;
    G->nodes[G->n].in = NULL;
    G->nodes[G->n].index = G->n;

    return G->n++;
}

void add_edge(Graph *G, int u, int v) {
    AdjNode *an = malloc(sizeof(AdjNode));
    an->v = v;
    an->next = G->nodes[u].out;
    G->nodes[u].out = an;

    AdjNode *in = malloc(sizeof(AdjNode));
    in->v = u;
    in->next = G->nodes[v].in;
    G->nodes[v].in = in;

    adjmat[u][v] = 1;
}


// ----------------- File Loaders -----------------

void load_nodes(Graph *G, const char *fname) {
    FILE *f = fopen(fname, "r");
    if (!f) { perror("nodes.txt"); exit(1); }

    char line[LINEBUF];

    while (fgets(line, LINEBUF, f)) {
        trim(line);
        if (line[0] == 0 || line[0] == '#') continue;

        char id[MAXLEN], type[MAXLEN];
        id[0] = type[0] = 0;

        int count = sscanf(line, "%127s %127s", id, type);

        if (count == 1) strcpy(type, "unknown");
        else if (count != 2) continue;

        if (find_node_index(G, id) == -1)
            add_node(G, id, type);
    }

    fclose(f);
}

void load_edges(Graph *G, const char *fname) {
    FILE *f = fopen(fname, "r");
    if (!f) { perror("edges.txt"); exit(1); }

    char line[LINEBUF];

    while (fgets(line, LINEBUF, f)) {
        trim(line);
        if (line[0] == 0 || line[0] == '#') continue;

        char u[MAXLEN], v[MAXLEN];
        if (sscanf(line, "%127s %127s", u, v) == 2) {
            int ui = find_node_index(G, u);
            int vi = find_node_index(G, v);

            if (ui >= 0 && vi >= 0)
                add_edge(G, ui, vi);
        }
    }

    fclose(f);
}

void load_production(Graph *G, const char *fname) {
    for (int i = 0; i < G->n; i++) production[i] = 0;

    FILE *f = fopen(fname, "r");
    if (!f) { perror("production.csv"); exit(1); }

    char line[LINEBUF];
    fgets(line, LINEBUF, f); // skip header

    char id[MAXLEN];
    double units;

    while (fgets(line, LINEBUF, f)) {
        trim(line);
        if (sscanf(line, "%[^,],%lf", id, &units) == 2) {
            int idx = find_node_index(G, id);
            if (idx >= 0)
                production[idx] = units;
        }
    }

    fclose(f);
}

void load_failed(Graph *G, const char *fname) {
    for (int i = 0; i < G->n; i++)
        failed[i] = 0;

    FILE *f = fopen(fname, "r");
    if (!f) { perror("failed.txt"); exit(1); }

    char id[MAXLEN];
    while (fscanf(f, "%127s", id) == 1) {
        int idx = find_node_index(G, id);
        if (idx >= 0)
            failed[idx] = 1;
    }
    fclose(f);
}


// ----------------- Dependency Classification -----------------

char classify_dep_from_share(double share) {
    int pct = (int)(share * 100 + 0.5);
    if (pct >= 40) return 'S';
    if (pct >= 15) return 'M';
    return 'W';
}

void assign_dynamic_smw(Graph *G) {
    for (int u = 0; u < G->n; u++)
        for (int v = 0; v < G->n; v++)
            dep[u][v] = 0;

    for (int v = 0; v < G->n; v++) {
        double total = 0;

        AdjNode *p = G->nodes[v].in;
        while (p) {
            total += production[p->v];
            p = p->next;
        }

        p = G->nodes[v].in;
        while (p) {
            double share = total > 0 ? production[p->v] / total : 0;
            dep[p->v][v] = classify_dep_from_share(share);
            p = p->next;
        }
    }
}


// ----------------- Scenario Rules -----------------

typedef struct {
    int M_at_least;
    int W_at_least;
    int MW_M;
    int MW_W;
} ScenarioRule;

ScenarioRule get_rule(const char *scenario) {
    if (strcmp(scenario, "Normal") == 0)
        return (ScenarioRule){2, 5, 1, 2};

    if (strcmp(scenario, "Stressed") == 0)
        return (ScenarioRule){1, 3, 1, 1};

    return (ScenarioRule){1, 1, 0, 1}; // Crisis
}


// ----------------- Propagation Engine -----------------

void propagate_failure(Graph *G, const char *scenario) {
    ScenarioRule R = get_rule(scenario);

    int front = 0, rear = 0;

    for (int i = 0; i < G->n; i++)
        if (failed[i])
            queue_arr[rear++] = i;

    while (front < rear) {
        int u = queue_arr[front++];

        AdjNode *e = G->nodes[u].out;

        while (e) {
            int v = e->v;

            if (!failed[v]) {
                int S = 0, M = 0, W = 0;

                AdjNode *p = G->nodes[v].in;
                while (p) {
                    if (failed[p->v]) {
                        char d = dep[p->v][v];
                        if (d == 'S') S++;
                        else if (d == 'M') M++;
                        else W++;
                    }
                    p = p->next;
                }

                int collapse = 0;
                if (S >= 1) collapse = 1;
                else if (M >= R.M_at_least) collapse = 1;
                else if (W >= R.W_at_least) collapse = 1;
                else if (M >= R.MW_M && W >= R.MW_W) collapse = 1;

                if (collapse) {
                    failed[v] = 1;
                    queue_arr[rear++] = v;
                }
            }

            e = e->next;
        }
    }
}


// ----------------- Output -----------------

void print_results(Graph *G) {
    printf("\n--- Dependency Strengths (S/M/W) ---\n");
    for (int u = 0; u < G->n; u++) {
        AdjNode *e = G->nodes[u].out;
        while (e) {
            printf("%s -> %s : %c\n",
                   G->nodes[u].id,
                   G->nodes[e->v].id,
                   dep[u][e->v]);
            e = e->next;
        }
    }

    printf("\n--- Failed Nodes After Cascade ---\n");
    for (int i = 0; i < G->n; i++)
        if (failed[i])
            printf("%s (%s)\n", G->nodes[i].id, G->nodes[i].type);
}


// ----------------- MAIN -----------------

void usage(const char *p) {
    printf("Usage: %s <Scenario> nodes.txt edges.txt production.csv failed.txt\n", p);
}

int main(int argc, char **argv) {
    if (argc != 6) {
        usage(argv[0]);
        return 1;
    }

    const char *scenario = argv[1];

    Graph G;
    G.n = 0;

    load_nodes(&G, argv[2]);
    load_edges(&G, argv[3]);
    load_production(&G, argv[4]);
    load_failed(&G, argv[5]);

    assign_dynamic_smw(&G);
    propagate_failure(&G, scenario);

    print_results(&G);

    return 0;
}
