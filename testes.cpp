#include "logica.hpp"

#include <iostream>

static int falhas = 0;
static int total = 0;

static void verificar(bool condicao, const std::string& nome)
{
    total++;

    if (!condicao)
    {
        falhas++;
        std::cout << "FALHOU: " << nome << "\n";
    }
}

static std::vector<Formula> lista(const char* a, const char* b = NULL, const char* c = NULL)
{
    std::vector<Formula> v;

    v.push_back(parse(a));

    if (b != NULL)
    {
        v.push_back(parse(b));
    }

    if (c != NULL)
    {
        v.push_back(parse(c));
    }

    return v;
}

static std::string normal(const char* s, bool fnc)
{
    Passos p;

    return paraString(formaNormal(parse(s), fnc, p));
}

static bool prova(const std::vector<Formula>& ps, const char* conclusao, std::vector<std::string>* saida = NULL)
{
    std::vector<std::string> linhas;
    bool ok = provar(ps, parse(conclusao), false, linhas);

    if (saida != NULL)
    {
        *saida = linhas;
    }

    return ok;
}

static bool valido(const std::vector<Formula>& ps, const char* conclusao)
{
    bool v = false;

    verificarConsequencia(ps, parse(conclusao), v);

    return v;
}

int main()
{
    verificar(paraString(parse("A | B & C -> D")) == "A | B & C -> D", "precedencia");
    verificar(paraString(parse("~(A & B)")) == "~(A & B)", "negacao composta");
    verificar(paraString(parse("A → ¬B")) == "A -> ~B", "unicode");

    bool lancou = false;

    try
    {
        parse("A v B");
    }
    catch (const std::exception&)
    {
        lancou = true;
    }

    verificar(lancou, "A v B deve falhar");

    const char* casos[][2] = {{"P -> Q", "~Q -> ~P"}, {"P -> Q", "Q -> P"}, {"~(A & B)", "~A | ~B"}, {"A <-> B", "(A -> B) & (B -> A)"}, {"A | (A & B)", "A"}};
    bool esperado[] = {true, false, true, true, true};

    for (int i = 0; i < 5; i++)
    {
        Formula f = parse(casos[i][0]);
        Formula g = parse(casos[i][1]);
        std::string rel;
        int alg = verificarAlgebricamente(f, g, rel);

        verificar(equivalentesPorTabela(f, g) == esperado[i], std::string("tabela ") + casos[i][0]);
        verificar(alg == 0 || esperado[i], std::string("algebrico nao pode provar falso ") + casos[i][0]);
        verificar(!esperado[i] || alg == 1, std::string("algebrico deve provar ") + casos[i][0]);
    }

    verificar(normal("(A & B) | C", true) == "(A | C) & (B | C)", "FNC 1");
    verificar(normal("(A | B) & C", false) == "A & C | B & C", "FND 1");

    const char* formas[] = {"(A & B) | C", "A <-> B", "~(A -> B) | (C & ~A)", "(A | B) & (C | D)"};

    for (int i = 0; i < 4; i++)
    {
        Formula f = parse(formas[i]);
        Passos p;

        verificar(equivalentesPorTabela(f, formaNormal(f, true, p)), std::string("FNC equivalente ") + formas[i]);
        verificar(equivalentesPorTabela(f, formaNormal(f, false, p)), std::string("FND equivalente ") + formas[i]);
    }

    Valoracao modelo;
    std::string fnc;
    std::vector<std::string> passos;

    verificar(!satisfativel(parse("(A | B) & ~A & ~B"), modelo, fnc, passos), "SAT insatisfativel");
    verificar(satisfativel(parse("(A -> B) & (B -> C) & A"), modelo, fnc, passos) && modelo["A"] && modelo["B"] && modelo["C"], "SAT modelo");
    verificar(satisfativel(parse("A | ~A"), modelo, fnc, passos), "SAT tautologia");
    verificar(!satisfativel(parse("A & ~A"), modelo, fnc, passos), "SAT contradicao");

    const char* sats[] = {"(A | B) & (~A | C) & (~B | ~C)", "(A <-> B) & (B <-> ~A)", "(A -> B) & (B -> C) & (C -> ~A) & A"};

    for (int i = 0; i < 3; i++)
    {
        Formula f = parse(sats[i]);
        std::vector<Formula> fs(1, f);
        std::vector<Valoracao> todas = atribuicoes(variaveisDe(fs));
        bool bruto = false;

        for (size_t k = 0; k < todas.size(); k++)
        {
            bruto = bruto || avaliar(f, todas[k]);
        }

        verificar(satisfativel(f, modelo, fnc, passos) == bruto, std::string("SAT vs forca bruta ") + sats[i]);
    }

    std::vector<std::string> linhas;

    verificar(prova(lista("P -> Q", "P"), "Q"), "MP");
    verificar(prova(lista("P -> Q", "Q -> R"), "P -> R", &linhas) && linhas.back().find("SH") != std::string::npos, "SH");
    verificar(prova(lista("P -> Q", "~Q"), "~P"), "MT");
    verificar(prova(lista("P | Q", "~P"), "Q"), "SD");
    verificar(prova(lista("P & Q"), "Q & P"), "&E e &I");
    verificar(!prova(lista("P -> Q", "Q"), "P"), "falacia nao prova");

    verificar(valido(lista("P -> Q", "P"), "Q"), "consequencia valida");
    verificar(!valido(lista("P -> Q", "Q"), "P"), "consequencia invalida");

    std::vector<Formula> ps;
    Formula c;
    Legenda leg;

    traduzirArgumento("Se chove, então a rua molha.\nChove.\nLogo, a rua molha.", ps, c, leg);
    verificar(ps.size() == 2 && paraString(ps[0]) == "P -> Q" && paraString(ps[1]) == "P" && paraString(c) == "Q", "traducao 1");
    verificar(leg.size() == 2 && leg[0].second == "chove" && leg[1].second == "a rua molha", "legenda");

    traduzirArgumento("Se estudo, então passo. Se passo, então fico feliz. Estudo e durmo cedo. Portanto, fico feliz.", ps, c, leg);
    verificar(ps.size() == 3 && paraString(ps[2]) == "P & S" && paraString(c) == "R", "traducao 2");

    traduzirArgumento("Ou chove ou neva. Não chove. Logo, neva.", ps, c, leg);
    verificar(ps.size() == 2 && paraString(ps[0]) == "P | Q" && paraString(ps[1]) == "~P" && paraString(c) == "Q", "traducao 3");

    traduzirArgumento("A sse B. A. Logo, B.", ps, c, leg);
    verificar(paraString(ps[0]) == "P <-> Q", "traducao bicondicional");

    std::cout << (total - falhas) << "/" << total << " testes passaram\n";

    return falhas == 0 ? 0 : 1;
}
