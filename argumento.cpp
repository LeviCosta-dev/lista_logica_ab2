#include "logica.hpp"

#include <cctype>
#include <cstring>
#include <functional>
#include <regex>
#include <stdexcept>

/* =========================================================== traducao */
static const char* LETRAS = "PQRSTUVWXYZABCDEFGHIJKLMNO";

static std::string normalizar(const std::string& entrada)
{
    const std::string cortar = ".!?;, \t\r\n";
    size_t ini = entrada.find_first_not_of(cortar);

    if (ini == std::string::npos)
    {
        return "";
    }

    size_t fim = entrada.find_last_not_of(cortar);
    std::string s;
    bool espaco = false;

    for (size_t i = ini; i <= fim; i++)
    {
        unsigned char c = static_cast<unsigned char>(entrada[i]);

        if (std::isspace(c))
        {
            espaco = true;

            continue;
        }

        if (espaco)
        {
            s += ' ';
            espaco = false;
        }

        s += static_cast<char>(c < 128 ? std::tolower(c) : c);
    }

    return s;
}

class Registro
{
public:
    Formula var(const std::string& entrada)
    {
        std::string frase = normalizar(entrada);

        if (mapa.count(frase) == 0)
        {
            size_t i = mapa.size();
            std::string nome = i < std::strlen(LETRAS) ? std::string(1, LETRAS[i]) : "X" + std::to_string(i);

            mapa[frase] = nome;
            legenda.push_back(std::make_pair(nome, frase));
        }

        return criarVar(mapa[frase]);
    }

    Legenda legenda;

private:
    std::map<std::string, std::string> mapa;
};

static bool comecaCom(const std::string& s, const std::string& prefixo)
{
    return s.compare(0, prefixo.size(), prefixo) == 0;
}

static std::vector<std::string> dividir(const std::string& s, const std::regex& sep)
{
    return std::vector<std::string>(std::sregex_token_iterator(s.begin(), s.end(), sep, -1), std::sregex_token_iterator());
}

static Formula traduzir(const std::string& entrada, Registro& reg)
{
    static const std::regex seEntao("^se (.+?),? então,? (.+)$");
    static const std::regex seVirgula("^(?:se|quando) (.+?), (.+)$");
    static const std::regex somenteSe("^(.+?),? (?:somente se|apenas se|só se) (.+)$");
    static const std::regex bSeA("^(.+), se (.+)$");
    static const std::regex sepOu(",?\\s+ou\\s+");
    static const std::regex sepE(",?\\s+(?:e|mas)\\s+");

    std::string s = normalizar(entrada);
    const char* seps[] = {" se e somente se ", " se e só se ", " sse "};

    for (int i = 0; i < 3; i++)
    {
        size_t pos = s.find(seps[i]);

        if (pos != std::string::npos)
        {
            Formula esq = traduzir(s.substr(0, pos), reg);
            Formula dir = traduzir(s.substr(pos + std::strlen(seps[i])), reg);

            return criarBin(T_IFF, esq, dir);
        }
    }

    std::smatch m;

    if (std::regex_match(s, m, seEntao) || std::regex_match(s, m, seVirgula) || std::regex_match(s, m, somenteSe))
    {
        std::string antecedente = m[1];
        std::string consequente = m[2];
        Formula esq = traduzir(antecedente, reg);
        Formula dir = traduzir(consequente, reg);

        return criarBin(T_IMP, esq, dir);
    }

    if (std::regex_match(s, m, bSeA))
    {
        std::string consequente = m[1];
        std::string antecedente = m[2];
        Formula esq = traduzir(antecedente, reg);
        Formula dir = traduzir(consequente, reg);

        return criarBin(T_IMP, esq, dir);
    }

    const char* negacoes[] = {"não é verdade que ", "não é o caso que ", "é falso que ", "não é verdade "};

    for (int i = 0; i < 4; i++)
    {
        if (comecaCom(s, negacoes[i]))
        {
            return criarNao(traduzir(s.substr(std::strlen(negacoes[i])), reg));
        }
    }

    std::string semOu = comecaCom(s, "ou ") ? s.substr(3) : s;
    std::vector<std::string> partes = dividir(semOu, sepOu);

    if (partes.size() > 1)
    {
        Formula total = traduzir(partes[0], reg);

        for (size_t i = 1; i < partes.size(); i++)
        {
            total = criarBin(T_OU, total, traduzir(partes[i], reg));
        }

        return total;
    }

    partes = dividir(s, sepE);

    if (partes.size() > 1)
    {
        Formula total = traduzir(partes[0], reg);

        for (size_t i = 1; i < partes.size(); i++)
        {
            total = criarBin(T_E, total, traduzir(partes[i], reg));
        }

        return total;
    }

    if (comecaCom(s, "não "))
    {
        return criarNao(reg.var(s.substr(std::strlen("não "))));
    }

    return reg.var(s);
}

static void separarSentencas(const std::string& texto, std::vector<std::string>& saida)
{
    std::string atual;

    auto guardar = [&]()
    {
        std::string n = normalizar(atual);

        if (!n.empty())
        {
            saida.push_back(n);
        }

        atual.clear();
    };

    for (size_t i = 0; i < texto.size(); i++)
    {
        char c = texto[i];

        if (c == '\n')
        {
            guardar();

            continue;
        }

        atual += c;

        if ((c == '.' || c == ';' || c == '!' || c == '?') && (i + 1 == texto.size() || std::isspace(static_cast<unsigned char>(texto[i + 1]))))
        {
            guardar();
        }
    }

    guardar();
}

void traduzirArgumento(const std::string& texto, std::vector<Formula>& premissas, Formula& conclusao, Legenda& legenda)
{
    static const std::regex cabecalho("^(?:premissas?|argumento)\\s*\\d*\\s*:\\s*");
    static const std::regex marcador("^(?:logo|portanto|assim|consequentemente|por conseguinte|conclusão|conclusao)(?:[,:]\\s*|\\s+|$)");

    Registro reg;
    std::vector<std::string> brutas;
    std::vector<std::string> ss;

    separarSentencas(texto, brutas);

    for (size_t i = 0; i < brutas.size(); i++)
    {
        std::string s = std::regex_replace(brutas[i], cabecalho, "");

        if (!s.empty())
        {
            ss.push_back(s);
        }
    }

    if (ss.empty())
    {
        throw std::runtime_error("Argumento vazio");
    }

    size_t idxConc = ss.size() - 1;
    std::string concTxt;
    std::set<size_t> marcadores;

    for (size_t i = 0; i < ss.size(); i++)
    {
        std::smatch m;

        if (std::regex_search(ss[i], m, marcador))
        {
            marcadores.insert(i);

            if (concTxt.empty())
            {
                std::string resto = ss[i].substr(m.length());

                if (!resto.empty())
                {
                    idxConc = i;
                    concTxt = resto;
                }
                else if (i + 1 < ss.size())
                {
                    idxConc = i + 1;
                    concTxt = ss[i + 1];
                }
            }
        }
    }

    if (concTxt.empty())
    {
        concTxt = ss[idxConc];
    }

    premissas.clear();

    for (size_t i = 0; i < ss.size(); i++)
    {
        if (i != idxConc && marcadores.count(i) == 0)
        {
            premissas.push_back(traduzir(ss[i], reg));
        }
    }

    conclusao = traduzir(concTxt, reg);
    legenda = reg.legenda;
}

/* ====================================================== deducao natural */
struct Justificativa
{
    std::string regra;
    std::vector<size_t> fontes;
};

bool provar(const std::vector<Formula>& premissas, const Formula& conclusao, bool simetrico, std::vector<std::string>& linhas)
{
    std::set<std::string> relevantes;
    std::vector<Formula> subs;

    for (size_t i = 0; i < premissas.size(); i++)
    {
        subformulas(premissas[i], subs);
    }

    subformulas(conclusao, subs);

    for (size_t i = 0; i < subs.size(); i++)
    {
        relevantes.insert(chave(subs[i]));
    }

    std::vector<Formula> fatos;
    std::vector<Justificativa> just;
    std::map<std::string, size_t> idx;

    auto adicionar = [&](const Formula& f, const std::string& regra, const std::vector<size_t>& fontes) -> bool
    {
        std::string k = chave(f);

        if (idx.count(k) > 0)
        {
            return false;
        }

        Justificativa j;

        j.regra = regra;
        j.fontes = fontes;
        idx[k] = fatos.size();
        fatos.push_back(f);
        just.push_back(j);

        return true;
    };

    auto achar = [&](const Formula& f) -> long
    {
        std::map<std::string, size_t>::const_iterator it = idx.find(chave(f));

        if (it == idx.end())
        {
            return -1;
        }

        return static_cast<long>(it->second);
    };

    for (size_t i = 0; i < premissas.size(); i++)
    {
        adicionar(premissas[i], "Premissa", std::vector<size_t>());
    }

    std::string chaveConc = chave(conclusao);

    while (idx.count(chaveConc) == 0)
    {
        bool novo = false;
        size_t n = fatos.size();

        for (size_t i = 0; i < n; i++)
        {
            Formula f = fatos[i];

            if (f->tipo == T_E)
            {
                novo |= adicionar(f->esq, "&E", std::vector<size_t>(1, i));
                novo |= adicionar(f->dir, "&E", std::vector<size_t>(1, i));
            }

            if (f->tipo == T_IMP)
            {
                long j = achar(f->esq);

                if (j >= 0)
                {
                    std::vector<size_t> fs;

                    fs.push_back(i);
                    fs.push_back(static_cast<size_t>(j));
                    novo |= adicionar(f->dir, "MP", fs);
                }

                j = achar(criarNao(f->dir));

                if (j >= 0)
                {
                    std::vector<size_t> fs;

                    fs.push_back(i);
                    fs.push_back(static_cast<size_t>(j));
                    novo |= adicionar(criarNao(f->esq), "MT", fs);
                }

                for (size_t k = 0; k < n; k++)
                {
                    if (fatos[k]->tipo == T_IMP && chave(fatos[k]->esq) == chave(f->dir))
                    {
                        std::vector<size_t> fs;

                        fs.push_back(i);
                        fs.push_back(k);
                        novo |= adicionar(criarBin(T_IMP, f->esq, fatos[k]->dir), "SH", fs);
                    }
                }
            }

            if (f->tipo == T_OU)
            {
                long j = achar(criarNao(f->esq));

                if (j >= 0)
                {
                    std::vector<size_t> fs;

                    fs.push_back(i);
                    fs.push_back(static_cast<size_t>(j));
                    novo |= adicionar(f->dir, "SD", fs);
                }

                j = simetrico ? achar(criarNao(f->dir)) : -1;

                if (j >= 0)
                {
                    std::vector<size_t> fs;

                    fs.push_back(i);
                    fs.push_back(static_cast<size_t>(j));
                    novo |= adicionar(f->esq, "SD", fs);
                }
            }
        }

        for (size_t a = 0; a < n; a++)
        {
            for (size_t b = 0; b < n; b++)
            {
                Formula c = criarBin(T_E, fatos[a], fatos[b]);

                if (relevantes.count(chave(c)) > 0)
                {
                    std::vector<size_t> fs;

                    fs.push_back(a);
                    fs.push_back(b);
                    novo |= adicionar(c, "&I", fs);
                }
            }
        }

        if (!novo)
        {
            return false;
        }
    }

    std::vector<size_t> usados;
    std::vector<bool> vistos(fatos.size(), false);

    std::function<void(size_t)> visita = [&](size_t i)
    {
        if (vistos[i])
        {
            return;
        }

        vistos[i] = true;

        for (size_t k = 0; k < just[i].fontes.size(); k++)
        {
            visita(just[i].fontes[k]);
        }

        usados.push_back(i);
    };

    visita(idx[chaveConc]);

    std::map<size_t, size_t> numero;

    linhas.clear();

    for (size_t i = 0; i < premissas.size(); i++)
    {
        size_t p = idx[chave(premissas[i])];

        if (numero.count(p) == 0)
        {
            size_t proximo = numero.size() + 1;

            numero[p] = proximo;
            linhas.push_back(std::to_string(numero[p]) + ". " + paraString(fatos[p]) + "    Premissa");
        }
    }

    for (size_t u = 0; u < usados.size(); u++)
    {
        size_t i = usados[u];

        if (numero.count(i) > 0)
        {
            continue;
        }

        size_t proximo = numero.size() + 1;

        numero[i] = proximo;

        std::string refs;

        for (size_t k = 0; k < just[i].fontes.size(); k++)
        {
            refs += (k > 0 ? "," : "") + std::to_string(numero[just[i].fontes[k]]);
        }

        linhas.push_back(std::to_string(numero[i]) + ". " + paraString(fatos[i]) + "    " + just[i].regra + " " + refs);
    }

    return true;
}

/* ================================================ consequencia logica */
std::string verificarConsequencia(const std::vector<Formula>& premissas, const Formula& conclusao, bool& valido)
{
    if (premissas.empty())
    {
        throw std::runtime_error("É preciso ao menos uma premissa");
    }

    Formula conj = premissas[0];

    for (size_t i = 1; i < premissas.size(); i++)
    {
        conj = criarBin(T_E, conj, premissas[i]);
    }

    Formula cond = criarBin(T_IMP, conj, conclusao);
    Formula refutacao = criarBin(T_E, conj, criarNao(conclusao));
    bool ok1 = ehTautologia(cond);
    bool ok2 = ehContradicao(refutacao);

    if (ok1 != ok2)
    {
        throw std::logic_error("os dois teoremas discordam (bug)");
    }

    std::vector<Formula> col1 = premissas;
    std::vector<Formula> col2 = premissas;

    col1.push_back(conclusao);
    col1.push_back(cond);
    col2.push_back(criarNao(conclusao));
    col2.push_back(refutacao);

    std::string s;

    s += "Teorema 1: o argumento é válido sse (P1 & ... & Pn) -> C é tautologia\n";
    s += "  Fórmula: " + paraString(cond) + "\n" + tabelaVerdade(col1);
    s += std::string("  => ") + (ok1 ? "tautologia: argumento VÁLIDO" : "NÃO é tautologia: argumento INVÁLIDO") + "\n\n";
    s += "Teorema 2: o argumento é válido sse P1 & ... & Pn & ~C é contradição\n";
    s += "  Fórmula: " + paraString(refutacao) + "\n" + tabelaVerdade(col2);
    s += std::string("  => ") + (ok2 ? "contradição: argumento VÁLIDO" : "NÃO é contradição: argumento INVÁLIDO") + "\n";

    valido = ok1;

    return s;
}
