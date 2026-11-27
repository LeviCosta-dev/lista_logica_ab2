#include "logica.hpp"

#include <cctype>
#include <cstring>
#include <stdexcept>

Formula criarVar(const std::string& nome)
{
    Formula f = std::make_shared<No>();

    f->tipo = T_VAR;
    f->nome = nome;
    f->valor = false;

    return f;
}

Formula criarConst(bool valor)
{
    Formula f = std::make_shared<No>();

    f->tipo = T_CONST;
    f->valor = valor;

    return f;
}

Formula criarNao(const Formula& a)
{
    Formula f = std::make_shared<No>();

    f->tipo = T_NAO;
    f->valor = false;
    f->esq = a;

    return f;
}

Formula criarBin(Tipo tipo, const Formula& a, const Formula& b)
{
    Formula f = std::make_shared<No>();

    f->tipo = tipo;
    f->valor = false;
    f->esq = a;
    f->dir = b;

    return f;
}

/* ------------------------------------------------------ impressao */
static int precedencia(const Formula& f)
{
    if (f->tipo == T_IFF)
    {
        return 1;
    }

    if (f->tipo == T_IMP)
    {
        return 2;
    }

    if (f->tipo == T_OU)
    {
        return 3;
    }

    if (f->tipo == T_E)
    {
        return 4;
    }

    if (f->tipo == T_NAO)
    {
        return 5;
    }

    return 6;
}

static std::string simbolo(Tipo t)
{
    if (t == T_E)
    {
        return " & ";
    }

    if (t == T_OU)
    {
        return " | ";
    }

    if (t == T_IMP)
    {
        return " -> ";
    }

    return " <-> ";
}

std::string paraString(const Formula& f)
{
    if (f->tipo == T_VAR)
    {
        return f->nome;
    }

    if (f->tipo == T_CONST)
    {
        return f->valor ? "⊤" : "⊥";
    }

    if (f->tipo == T_NAO)
    {
        std::string s = paraString(f->esq);

        if (precedencia(f->esq) >= 5)
        {
            return "~" + s;
        }

        return "~(" + s + ")";
    }

    int p = precedencia(f);
    bool naoAssociativo = (f->tipo == T_IMP || f->tipo == T_IFF);

    auto lado = [&](const Formula& x) -> std::string
    {
        std::string s = paraString(x);
        int px = precedencia(x);

        if (px < p || (px == p && naoAssociativo))
        {
            return "(" + s + ")";
        }

        return s;
    };

    return lado(f->esq) + simbolo(f->tipo) + lado(f->dir);
}

std::string chave(const Formula& f)
{
    if (f->tipo == T_VAR)
    {
        return f->nome;
    }

    if (f->tipo == T_CONST)
    {
        return f->valor ? "T" : "F";
    }

    if (f->tipo == T_NAO)
    {
        return "~" + chave(f->esq);
    }

    return "(" + chave(f->esq) + simbolo(f->tipo) + chave(f->dir) + ")";
}

/* ---------------------------------------------------------- parser */
static std::string substituirTudo(std::string s, const std::string& de, const std::string& para)
{
    size_t pos = 0;

    while ((pos = s.find(de, pos)) != std::string::npos)
    {
        s.replace(pos, de.size(), para);
        pos += para.size();
    }

    return s;
}

static bool ehIdentInicio(char c)
{
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

static std::vector<std::string> tokenizar(std::string texto)
{
    texto = substituirTudo(texto, "¬", "~");
    texto = substituirTudo(texto, "∧", "&");
    texto = substituirTudo(texto, "∨", "|");
    texto = substituirTudo(texto, "↔", "<->");
    texto = substituirTudo(texto, "⇔", "<->");
    texto = substituirTudo(texto, "→", "->");
    texto = substituirTudo(texto, "⇒", "->");

    std::vector<std::string> tokens;
    size_t i = 0;

    while (i < texto.size())
    {
        char c = texto[i];

        if (std::isspace(static_cast<unsigned char>(c)))
        {
            i++;
        }
        else if (texto.compare(i, 3, "<->") == 0)
        {
            tokens.push_back("<->");
            i += 3;
        }
        else if (texto.compare(i, 2, "->") == 0)
        {
            tokens.push_back("->");
            i += 2;
        }
        else if (std::strchr("~&|()", c) != NULL)
        {
            tokens.push_back(std::string(1, c));
            i++;
        }
        else if (ehIdentInicio(c))
        {
            size_t j = i;

            while (j < texto.size() && (std::isalnum(static_cast<unsigned char>(texto[j])) || texto[j] == '_'))
            {
                j++;
            }

            tokens.push_back(texto.substr(i, j - i));
            i = j;
        }
        else
        {
            throw std::runtime_error("Simbolo invalido em '" + texto + "' (posicao " + std::to_string(i) + ")");
        }
    }

    return tokens;
}

class Parser
{
public:
    explicit Parser(const std::vector<std::string>& t) : tokens(t), i(0)
    {
    }

    std::string atual() const
    {
        if (i < tokens.size())
        {
            return tokens[i];
        }

        return "";
    }

    void consumir(const std::string& esperado)
    {
        std::string tok = atual();

        if (tok.empty() || (!esperado.empty() && tok != esperado))
        {
            throw std::runtime_error("Esperado '" + esperado + "' mas encontrado '" + tok + "'");
        }

        i++;
    }

    Formula iff()
    {
        Formula e = imp();

        while (atual() == "<->")
        {
            consumir("");
            e = criarBin(T_IFF, e, imp());
        }

        return e;
    }

    Formula imp()
    {
        Formula e = ou();

        if (atual() == "->")
        {
            consumir("");

            return criarBin(T_IMP, e, imp());
        }

        return e;
    }

    Formula ou()
    {
        Formula e = e_();

        while (atual() == "|")
        {
            consumir("");
            e = criarBin(T_OU, e, e_());
        }

        return e;
    }

    Formula e_()
    {
        Formula e = nao();

        while (atual() == "&")
        {
            consumir("");
            e = criarBin(T_E, e, nao());
        }

        return e;
    }

    Formula nao()
    {
        std::string tok = atual();

        if (tok == "~")
        {
            consumir("");

            return criarNao(nao());
        }

        if (tok == "(")
        {
            consumir("");
            Formula e = iff();
            consumir(")");

            return e;
        }

        if (!tok.empty() && ehIdentInicio(tok[0]))
        {
            consumir("");

            return criarVar(tok);
        }

        throw std::runtime_error("Token inesperado: '" + tok + "'");
    }

private:
    std::vector<std::string> tokens;
    size_t i;
};

Formula parse(const std::string& texto)
{
    Parser p(tokenizar(texto));
    Formula f = p.iff();

    if (!p.atual().empty())
    {
        throw std::runtime_error("Token inesperado '" + p.atual() + "' (use '|' para 'ou', '&' para 'e')");
    }

    return f;
}

/* ---------------------------------------------------- tabela-verdade */
void variaveis(const Formula& f, std::set<std::string>& saida)
{
    if (f->tipo == T_VAR)
    {
        saida.insert(f->nome);
    }
    else if (f->tipo == T_NAO)
    {
        variaveis(f->esq, saida);
    }
    else if (f->tipo >= T_E)
    {
        variaveis(f->esq, saida);
        variaveis(f->dir, saida);
    }
}

std::vector<std::string> variaveisDe(const std::vector<Formula>& fs)
{
    std::set<std::string> s;

    for (size_t i = 0; i < fs.size(); i++)
    {
        variaveis(fs[i], s);
    }

    return std::vector<std::string>(s.begin(), s.end());
}

bool avaliar(const Formula& f, const Valoracao& v)
{
    if (f->tipo == T_VAR)
    {
        return v.at(f->nome);
    }

    if (f->tipo == T_CONST)
    {
        return f->valor;
    }

    if (f->tipo == T_NAO)
    {
        return !avaliar(f->esq, v);
    }

    bool a = avaliar(f->esq, v);
    bool b = avaliar(f->dir, v);

    if (f->tipo == T_E)
    {
        return a && b;
    }

    if (f->tipo == T_OU)
    {
        return a || b;
    }

    if (f->tipo == T_IMP)
    {
        return !a || b;
    }

    return a == b;
}

std::vector<Valoracao> atribuicoes(const std::vector<std::string>& vs)
{
    std::vector<Valoracao> saida;
    size_t n = vs.size();
    size_t total = static_cast<size_t>(1) << n;

    for (size_t mascara = 0; mascara < total; mascara++)
    {
        Valoracao v;

        for (size_t k = 0; k < n; k++)
        {
            v[vs[k]] = !((mascara >> (n - 1 - k)) & 1);
        }

        saida.push_back(v);
    }

    return saida;
}

void subformulas(const Formula& f, std::vector<Formula>& saida)
{
    if (f->tipo == T_NAO)
    {
        subformulas(f->esq, saida);
    }
    else if (f->tipo >= T_E)
    {
        subformulas(f->esq, saida);
        subformulas(f->dir, saida);
    }

    for (size_t i = 0; i < saida.size(); i++)
    {
        if (chave(saida[i]) == chave(f))
        {
            return;
        }
    }

    saida.push_back(f);
}

static std::string centro(const std::string& s, size_t largura)
{
    size_t esp = largura > s.size() ? largura - s.size() : 0;
    size_t esquerda = esp / 2;

    return std::string(esquerda, ' ') + s + std::string(esp - esquerda, ' ');
}

std::string tabelaVerdade(const std::vector<Formula>& colunas)
{
    std::vector<std::string> vs = variaveisDe(colunas);
    std::vector<std::string> cab = vs;

    for (size_t i = 0; i < colunas.size(); i++)
    {
        cab.push_back(paraString(colunas[i]));
    }

    std::vector<size_t> larg;

    for (size_t i = 0; i < cab.size(); i++)
    {
        larg.push_back(cab[i].size());
    }

    auto linha = [&](const std::vector<std::string>& cels) -> std::string
    {
        std::string s;

        for (size_t i = 0; i < cels.size(); i++)
        {
            if (i > 0)
            {
                s += " | ";
            }

            s += centro(cels[i], larg[i]);
        }

        return s;
    };

    std::string sep;

    for (size_t i = 0; i < larg.size(); i++)
    {
        if (i > 0)
        {
            sep += "-+-";
        }

        sep += std::string(larg[i], '-');
    }

    std::string saida = linha(cab) + "\n" + sep + "\n";
    std::vector<Valoracao> linhas = atribuicoes(vs);

    for (size_t k = 0; k < linhas.size(); k++)
    {
        std::vector<std::string> cels;

        for (size_t i = 0; i < vs.size(); i++)
        {
            cels.push_back(linhas[k][vs[i]] ? "V" : "F");
        }

        for (size_t i = 0; i < colunas.size(); i++)
        {
            cels.push_back(avaliar(colunas[i], linhas[k]) ? "V" : "F");
        }

        saida += linha(cels) + "\n";
    }

    return saida;
}

bool ehTautologia(const Formula& f)
{
    std::vector<Formula> fs(1, f);
    std::vector<Valoracao> todas = atribuicoes(variaveisDe(fs));

    for (size_t i = 0; i < todas.size(); i++)
    {
        if (!avaliar(f, todas[i]))
        {
            return false;
        }
    }

    return true;
}

bool ehContradicao(const Formula& f)
{
    std::vector<Formula> fs(1, f);
    std::vector<Valoracao> todas = atribuicoes(variaveisDe(fs));

    for (size_t i = 0; i < todas.size(); i++)
    {
        if (avaliar(f, todas[i]))
        {
            return false;
        }
    }

    return true;
}

bool equivalentesPorTabela(const Formula& f, const Formula& g)
{
    std::vector<Formula> fs;

    fs.push_back(f);
    fs.push_back(g);

    std::vector<Valoracao> todas = atribuicoes(variaveisDe(fs));

    for (size_t i = 0; i < todas.size(); i++)
    {
        if (avaliar(f, todas[i]) != avaliar(g, todas[i]))
        {
            return false;
        }
    }

    return true;
}
