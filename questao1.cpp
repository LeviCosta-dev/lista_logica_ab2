#include "logica.hpp"

#include <iostream>
#include <stdexcept>

static void cmdEquivalencia(const std::string& a, const std::string& b)
{
    Formula f = parse(a);
    Formula g = parse(b);
    std::string relatorio;
    std::vector<Formula> colunas;

    colunas.push_back(f);
    colunas.push_back(g);

    std::cout << "=== (i) Verificação algébrica (tabela de equivalências) ===\n";

    int alg = verificarAlgebricamente(f, g, relatorio);

    std::cout << relatorio;
    std::cout << "\n=== (i) Tabela-verdade ===\n";
    std::cout << tabelaVerdade(colunas);

    bool tab = equivalentesPorTabela(f, g);

    std::cout << "\nConclusão pela tabela-verdade: " << (tab ? "EQUIVALENTES" : "NÃO equivalentes") << "\n";

    if (alg == 1 && !tab)
    {
        throw std::logic_error("algébrico e tabela discordam (bug)");
    }
}

static void cmdForma(const std::string& a, bool fnc)
{
    Formula f = parse(a);
    Passos passos;
    Formula resultado = formaNormal(f, fnc, passos);
    std::string nome = fnc ? "FNC" : "FND";

    std::cout << "=== " << nome << " de: " << paraString(f) << " ===\n";
    std::cout << formatarPassos(f, passos);
    std::cout << "\n" << nome << ": " << paraString(resultado) << "\n";
}

static void cmdSat(const std::string& a)
{
    Formula f = parse(a);
    Valoracao modelo;
    std::string fnc;
    std::vector<std::string> passos;
    bool ok = satisfativel(f, modelo, fnc, passos);

    std::cout << "Sentença: " << paraString(f) << "\n";
    std::cout << "FNC (item ii): " << fnc << "\n\nDPLL:\n";

    if (passos.empty())
    {
        std::cout << "  (nenhum passo necessário)\n";
    }

    for (size_t i = 0; i < passos.size(); i++)
    {
        std::cout << passos[i] << "\n";
    }

    if (!ok)
    {
        std::cout << "\n=> INSATISFATÍVEL\n";

        return;
    }

    std::cout << "\n=> SATISFATÍVEL. Modelo: ";

    for (Valoracao::const_iterator it = modelo.begin(); it != modelo.end(); ++it)
    {
        std::cout << (it != modelo.begin() ? ", " : "") << it->first << "=" << (it->second ? "V" : "F");
    }

    std::cout << "\n";
}

static std::string ler(const std::string& pergunta)
{
    std::string linha;

    std::cout << pergunta;
    std::getline(std::cin, linha);

    return linha;
}

static void menu()
{
    while (std::cin)
    {
        std::string op = ler("\n1) Equivalência  2) FNC  3) FND  4) SAT  0) Sair\n> ");

        try
        {
            if (op == "1")
            {
                std::string a = ler("Sentença 1: ");
                std::string b = ler("Sentença 2: ");

                cmdEquivalencia(a, b);
            }
            else if (op == "2")
            {
                cmdForma(ler("Sentença: "), true);
            }
            else if (op == "3")
            {
                cmdForma(ler("Sentença: "), false);
            }
            else if (op == "4")
            {
                cmdSat(ler("Sentença: "));
            }
            else if (op == "0")
            {
                return;
            }
        }
        catch (const std::runtime_error& e)
        {
            std::cout << "Erro: " << e.what() << "\n";
        }
    }
}

int main(int argc, char* argv[])
{
    try
    {
        std::string cmd = argc > 1 ? argv[1] : "";

        if (cmd == "equivalencia" && argc == 4)
        {
            cmdEquivalencia(argv[2], argv[3]);
        }
        else if ((cmd == "fnc" || cmd == "fnd") && argc == 3)
        {
            cmdForma(argv[2], cmd == "fnc");
        }
        else if (cmd == "sat" && argc == 3)
        {
            cmdSat(argv[2]);
        }
        else if (argc == 1)
        {
            menu();
        }
        else
        {
            std::cerr << "Uso: questao1 equivalencia \"A\" \"B\" | fnc \"A\" | fnd \"A\" | sat \"A\"\n";

            return 1;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Erro: " << e.what() << "\n";

        return 1;
    }

    return 0;
}
