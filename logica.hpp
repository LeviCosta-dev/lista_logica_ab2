#ifndef LOGICA_HPP
#define LOGICA_HPP

#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

enum Tipo
{
    T_VAR,
    T_CONST,
    T_NAO,
    T_E,
    T_OU,
    T_IMP,
    T_IFF
};

struct No;

typedef std::shared_ptr<No> Formula;

struct No
{
    Tipo tipo;
    std::string nome;
    bool valor;
    Formula esq;
    Formula dir;
};

typedef std::map<std::string, bool> Valoracao;
typedef std::pair<std::string, bool> Literal;
typedef std::set<Literal> Clausula;
typedef std::vector<Clausula> Clausulas;
typedef std::vector<std::pair<std::string, Formula> > Passos;
typedef std::vector<std::pair<std::string, std::string> > Legenda;

/* ---------- formula.cpp: nucleo, parser e tabela-verdade ---------- */
Formula criarVar(const std::string& nome);
Formula criarConst(bool valor);
Formula criarNao(const Formula& a);
Formula criarBin(Tipo tipo, const Formula& a, const Formula& b);

std::string paraString(const Formula& f);
std::string chave(const Formula& f);
Formula parse(const std::string& texto);

void variaveis(const Formula& f, std::set<std::string>& saida);
std::vector<std::string> variaveisDe(const std::vector<Formula>& fs);
bool avaliar(const Formula& f, const Valoracao& v);
std::vector<Valoracao> atribuicoes(const std::vector<std::string>& vs);
void subformulas(const Formula& f, std::vector<Formula>& saida);

std::string tabelaVerdade(const std::vector<Formula>& colunas);
bool ehTautologia(const Formula& f);
bool ehContradicao(const Formula& f);
bool equivalentesPorTabela(const Formula& f, const Formula& g);

/* ---------- normais.cpp: Questao 1 ---------- */
Formula formaNormal(const Formula& f, bool fnc, Passos& passos);
std::string formatarPassos(const Formula& f, const Passos& passos);
Clausulas clausulasFNC(const Formula& f);
Formula construir(const Clausulas& cs, bool fnc);
int verificarAlgebricamente(const Formula& f, const Formula& g, std::string& relatorio);
bool satisfativel(const Formula& f, Valoracao& modelo, std::string& fnc, std::vector<std::string>& passos);

/* ---------- argumento.cpp: Questao 2 ---------- */
void traduzirArgumento(const std::string& texto, std::vector<Formula>& premissas, Formula& conclusao, Legenda& legenda);
bool provar(const std::vector<Formula>& premissas, const Formula& conclusao, bool simetrico, std::vector<std::string>& linhas);
std::string verificarConsequencia(const std::vector<Formula>& premissas, const Formula& conclusao, bool& valido);

#endif
