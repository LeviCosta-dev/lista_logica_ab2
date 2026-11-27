#include "logica.hpp"

#include <algorithm>
#include <stdexcept>

/* ------------------------------------------------------- reescrita */
static bool passoRaiz(const Formula& f, bool fnc, Formula& saida, std::string& lei)
{
    if (f->tipo == T_IFF)
    {
        saida = criarBin(T_E, criarBin(T_IMP, f->esq, f->dir), criarBin(T_IMP, f->dir, f->esq));
        lei = "Eliminação do bicondicional";

        return true;
    }

    if (f->tipo == T_IMP)
    {
        saida = criarBin(T_OU, criarNao(f->esq), f->dir);
        lei = "Eliminação do condicional";

        return true;
    }

    if (f->tipo == T_NAO)
    {
        Formula x = f->esq;

        if (x->tipo == T_NAO)
        {
            saida = x->esq;
            lei = "Dupla negação";

            return true;
        }

        if (x->tipo == T_E)
        {
            saida = criarBin(T_OU, criarNao(x->esq), criarNao(x->dir));
            lei = "De Morgan";

            return true;
        }

        if (x->tipo == T_OU)
        {
            saida = criarBin(T_E, criarNao(x->esq), criarNao(x->dir));
            lei = "De Morgan";

            return true;
        }
    }

    if (fnc && f->tipo == T_OU)
    {
        if (f->dir->tipo == T_E)
        {
            saida = criarBin(T_E, criarBin(T_OU, f->esq, f->dir->esq), criarBin(T_OU, f->esq, f->dir->dir));
            lei = "Distributividade (| sobre &)";

            return true;
        }

        if (f->esq->tipo == T_E)
        {
            saida = criarBin(T_E, criarBin(T_OU, f->esq->esq, f->dir), criarBin(T_OU, f->esq->dir, f->dir));
            lei = "Distributividade (| sobre &)";

            return true;
        }
    }

    if (!fnc && f->tipo == T_E)
    {
        if (f->dir->tipo == T_OU)
        {
            saida = criarBin(T_OU, criarBin(T_E, f->esq, f->dir->esq), criarBin(T_E, f->esq, f->dir->dir));
            lei = "Distributividade (& sobre |)";

            return true;
        }

        if (f->esq->tipo == T_OU)
        {
            saida = criarBin(T_OU, criarBin(T_E, f->esq->esq, f->dir), criarBin(T_E, f->esq->dir, f->dir));
            lei = "Distributividade (& sobre |)";

            return true;
        }
    }

    return false;
}

static bool passo(const Formula& f, bool fnc, Formula& saida, std::string& lei)
{
    if (passoRaiz(f, fnc, saida, lei))
    {
        return true;
    }

    Formula s;

    if (f->tipo == T_NAO)
    {
        if (passo(f->esq, fnc, s, lei))
        {
            saida = criarNao(s);

            return true;
        }

        return false;
    }

    if (f->tipo >= T_E)
    {
        if (passo(f->esq, fnc, s, lei))
        {
            saida = criarBin(f->tipo, s, f->dir);

            return true;
        }

        if (passo(f->dir, fnc, s, lei))
        {
            saida = criarBin(f->tipo, f->esq, s);

            return true;
        }
    }

    return false;
}

static Formula reduzir(const Formula& f, bool fnc, Passos& passos)
{
    Formula atual = f;

    for (int n = 0; n < 2000; n++)
    {
        Formula proxima;
        std::string lei;

        if (!passo(atual, fnc, proxima, lei))
        {
            break;
        }

        atual = proxima;
        passos.push_back(std::make_pair(lei, atual));
    }

    return atual;
}

/* ----------------------------------------- conjuntos de clausulas */
static void achatar(const Formula& f, Tipo tipo, std::vector<Formula>& saida)
{
    if (f->tipo == tipo)
    {
        achatar(f->esq, tipo, saida);
        achatar(f->dir, tipo, saida);
    }
    else
    {
        saida.push_back(f);
    }
}

static Literal paraLiteral(const Formula& f)
{
    if (f->tipo == T_VAR)
    {
        return Literal(f->nome, false);
    }

    if (f->tipo == T_NAO && f->esq->tipo == T_VAR)
    {
        return Literal(f->esq->nome, true);
    }

    throw std::runtime_error("Nao e literal: " + paraString(f));
}

static Clausulas extrair(const Formula& f, bool fnc)
{
    Tipo externo = fnc ? T_E : T_OU;
    Tipo interno = fnc ? T_OU : T_E;
    std::vector<Formula> partes;
    Clausulas cs;

    achatar(f, externo, partes);

    for (size_t i = 0; i < partes.size(); i++)
    {
        std::vector<Formula> lits;
        Clausula c;

        achatar(partes[i], interno, lits);

        for (size_t j = 0; j < lits.size(); j++)
        {
            c.insert(paraLiteral(lits[j]));
        }

        cs.push_back(c);
    }

    return cs;
}

static bool trivial(const Clausula& c)
{
    for (Clausula::const_iterator it = c.begin(); it != c.end(); ++it)
    {
        if (c.count(Literal(it->first, !it->second)) > 0)
        {
            return true;
        }
    }

    return false;
}

static bool subsumida(const Clausula& c, const Clausulas& todas)
{
    for (size_t i = 0; i < todas.size(); i++)
    {
        if (todas[i].size() < c.size() && std::includes(c.begin(), c.end(), todas[i].begin(), todas[i].end()))
        {
            return true;
        }
    }

    return false;
}

/* idempotencia + complemento + absorcao */
static Clausulas simplificar(const Clausulas& cs)
{
    std::set<Clausula> unicas(cs.begin(), cs.end());
    Clausulas naoTriviais;
    Clausulas resultado;

    for (std::set<Clausula>::const_iterator it = unicas.begin(); it != unicas.end(); ++it)
    {
        if (!trivial(*it))
        {
            naoTriviais.push_back(*it);
        }
    }

    for (size_t i = 0; i < naoTriviais.size(); i++)
    {
        if (!subsumida(naoTriviais[i], naoTriviais))
        {
            resultado.push_back(naoTriviais[i]);
        }
    }

    std::sort(resultado.begin(), resultado.end(), [](const Clausula& a, const Clausula& b)
    {
        if (a.size() != b.size())
        {
            return a.size() < b.size();
        }

        return a < b;
    });

    return resultado;
}

Formula construir(const Clausulas& cs, bool fnc)
{
    Tipo externo = fnc ? T_E : T_OU;
    Tipo interno = fnc ? T_OU : T_E;

    if (cs.empty())
    {
        return criarConst(fnc);
    }

    for (size_t i = 0; i < cs.size(); i++)
    {
        if (cs[i].empty())
        {
            return criarConst(!fnc);
        }
    }

    Formula total;

    for (size_t i = 0; i < cs.size(); i++)
    {
        Formula parte;

        for (Clausula::const_iterator it = cs[i].begin(); it != cs[i].end(); ++it)
        {
            Formula lit = criarVar(it->first);

            if (it->second)
            {
                lit = criarNao(lit);
            }

            parte = parte ? criarBin(interno, parte, lit) : lit;
        }

        total = total ? criarBin(externo, total, parte) : parte;
    }

    return total;
}

Formula formaNormal(const Formula& f, bool fnc, Passos& passos)
{
    Formula reduzida = reduzir(f, fnc, passos);
    Formula final = construir(simplificar(extrair(reduzida, fnc)), fnc);

    if (chave(final) != chave(reduzida))
    {
        passos.push_back(std::make_pair(std::string("Simplificação (comutatividade, idempotência, complemento, identidade, absorção)"), final));
    }

    return final;
}

Clausulas clausulasFNC(const Formula& f)
{
    Passos ignorados;
    Formula reduzida = reduzir(f, true, ignorados);

    return simplificar(extrair(reduzida, true));
}

std::string formatarPassos(const Formula& f, const Passos& passos)
{
    std::string s = "  " + paraString(f) + "\n";

    for (size_t i = 0; i < passos.size(); i++)
    {
        s += "  = " + paraString(passos[i].second) + "    [" + passos[i].first + "]\n";
    }

    return s;
}

/* --------------------------------------- verificacao algebrica */
static std::set<Clausula> canonica(const Formula& f)
{
    Clausulas cs = clausulasFNC(f);
    std::set<Literal> unidades;

    for (size_t i = 0; i < cs.size(); i++)
    {
        if (cs[i].size() == 1)
        {
            unidades.insert(*cs[i].begin());
        }
    }

    for (std::set<Literal>::const_iterator it = unidades.begin(); it != unidades.end(); ++it)
    {
        if (unidades.count(Literal(it->first, !it->second)) > 0)
        {
            std::set<Clausula> contradicao;

            contradicao.insert(Clausula());

            return contradicao;
        }
    }

    return std::set<Clausula>(cs.begin(), cs.end());
}

/* retorna 1 se provou a equivalencia, 0 se inconclusivo */
int verificarAlgebricamente(const Formula& f, const Formula& g, std::string& relatorio)
{
    Passos pa;
    Passos pb;
    Formula fa = formaNormal(f, true, pa);
    Formula ga = formaNormal(g, true, pb);

    relatorio = "Sentença 1:\n" + formatarPassos(f, pa) + "\nSentença 2:\n" + formatarPassos(g, pb) + "\n";

    if (canonica(f) == canonica(g))
    {
        relatorio += "As duas chegam à mesma forma normal: " + paraString(fa) + "\n";
        relatorio += "=> EQUIVALENTES (verificação algébrica)\n";

        return 1;
    }

    relatorio += "Formas normais distintas: " + paraString(fa) + "  vs  " + paraString(ga) + "\n";
    relatorio += "=> Inconclusivo pelo método algébrico; confira a tabela-verdade.\n";

    return 0;
}

/* ------------------------------------------------------------ SAT */
static Clausulas atribuir(const Clausulas& cs, const std::string& nome, bool val)
{
    Literal verdadeiro(nome, !val);
    Literal falso(nome, val);
    Clausulas novo;

    for (size_t i = 0; i < cs.size(); i++)
    {
        if (cs[i].count(verdadeiro) > 0)
        {
            continue;
        }

        Clausula c = cs[i];

        c.erase(falso);
        novo.push_back(c);
    }

    return novo;
}

static std::string vf(bool b)
{
    return b ? "V" : "F";
}

static bool dpll(Clausulas cs, Valoracao atrib, Valoracao& saida, std::vector<std::string>& passos, int nivel)
{
    std::string ind(nivel * 2, ' ');

    while (true)
    {
        bool mudou = false;

        for (size_t i = 0; i < cs.size(); i++)
        {
            if (cs[i].empty())
            {
                passos.push_back(ind + "Cláusula vazia: conflito");

                return false;
            }
        }

        for (size_t i = 0; i < cs.size() && !mudou; i++)
        {
            if (cs[i].size() == 1)
            {
                Literal l = *cs[i].begin();

                passos.push_back(ind + "Propagação unitária: " + l.first + " = " + vf(!l.second));
                atrib[l.first] = !l.second;
                cs = atribuir(cs, l.first, !l.second);
                mudou = true;
            }
        }

        if (mudou)
        {
            continue;
        }

        std::set<Literal> lits;

        for (size_t i = 0; i < cs.size(); i++)
        {
            lits.insert(cs[i].begin(), cs[i].end());
        }

        for (std::set<Literal>::const_iterator it = lits.begin(); it != lits.end() && !mudou; ++it)
        {
            if (lits.count(Literal(it->first, !it->second)) == 0)
            {
                passos.push_back(ind + "Literal puro: " + it->first + " = " + vf(!it->second));
                atrib[it->first] = !it->second;
                cs = atribuir(cs, it->first, !it->second);
                mudou = true;
            }
        }

        if (!mudou)
        {
            break;
        }
    }

    if (cs.empty())
    {
        saida = atrib;

        return true;
    }

    std::string nome = cs[0].begin()->first;

    for (size_t i = 0; i < cs.size(); i++)
    {
        if (cs[i].begin()->first < nome)
        {
            nome = cs[i].begin()->first;
        }
    }

    for (int k = 0; k < 2; k++)
    {
        bool val = (k == 0);
        Valoracao nova = atrib;

        nova[nome] = val;
        passos.push_back(ind + "Decisão: " + nome + " = " + vf(val));

        if (dpll(atribuir(cs, nome, val), nova, saida, passos, nivel + 1))
        {
            return true;
        }
    }

    passos.push_back(ind + "Os dois ramos falharam: retrocede");

    return false;
}

bool satisfativel(const Formula& f, Valoracao& modelo, std::string& fnc, std::vector<std::string>& passos)
{
    Clausulas cs = clausulasFNC(f);
    Valoracao parcial;
    std::set<std::string> vs;

    fnc = paraString(construir(cs, true));

    if (!dpll(cs, Valoracao(), parcial, passos, 0))
    {
        return false;
    }

    variaveis(f, vs);
    modelo.clear();

    for (std::set<std::string>::const_iterator it = vs.begin(); it != vs.end(); ++it)
    {
        modelo[*it] = parcial.count(*it) > 0 ? parcial[*it] : true;
    }

    if (!avaliar(f, modelo))
    {
        throw std::logic_error("modelo inconsistente (bug)");
    }

    return true;
}
