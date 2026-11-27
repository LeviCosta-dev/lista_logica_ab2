#include "logica.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

static void analisar(const std::vector<Formula>& premissas, const Formula& conclusao, bool simetrico)
{
    std::vector<std::string> linhas;

    std::cout << "=== (ii) Dedução natural (MP, MT, SH, SD, &I, &E) ===\n";

    if (provar(premissas, conclusao, simetrico, linhas))
    {
        for (size_t i = 0; i < linhas.size(); i++)
        {
            std::cout << linhas[i] << "\n";
        }

        std::cout << "\n=> Conclusão " << paraString(conclusao) << " derivada: argumento VÁLIDO por dedução natural.\n";
    }
    else
    {
        std::cout << "Não foi possível derivar a conclusão com as 6 regras (isso não prova invalidade; veja a consequência lógica abaixo).\n";
    }

    bool valido = false;

    std::cout << "\n=== (iii) Consequência lógica ===\n";
    std::cout << verificarConsequencia(premissas, conclusao, valido);
}

static void uso()
{
    std::cerr << "Uso:\n"
              << "  questao2 --arquivo exemplos/argumento1.txt\n"
              << "  questao2 --texto \"Se chove, então a rua molha. Chove. Logo, a rua molha.\"\n"
              << "  questao2 --premissas \"P -> Q\" \"P\" --conclusao \"Q\"\n"
              << "  opção: --sd-simetrico (permite SD na forma  P v Q, ~Q  produz  P)\n";
}

int main(int argc, char* argv[])
{
    std::string arquivo;
    std::string texto;
    std::string conclusaoTxt;
    std::vector<std::string> premissasTxt;
    bool simetrico = false;

    for (int i = 1; i < argc; i++)
    {
        std::string a = argv[i];

        if (a == "--arquivo" && i + 1 < argc)
        {
            arquivo = argv[++i];
        }
        else if (a == "--texto" && i + 1 < argc)
        {
            texto = argv[++i];
        }
        else if (a == "--conclusao" && i + 1 < argc)
        {
            conclusaoTxt = argv[++i];
        }
        else if (a == "--sd-simetrico")
        {
            simetrico = true;
        }
        else if (a == "--premissas")
        {
            while (i + 1 < argc && std::string(argv[i + 1]).compare(0, 2, "--") != 0)
            {
                premissasTxt.push_back(argv[++i]);
            }
        }
        else
        {
            uso();

            return 1;
        }
    }

    try
    {
        std::vector<Formula> premissas;
        Formula conclusao;

        if (!premissasTxt.empty() && !conclusaoTxt.empty())
        {
            for (size_t i = 0; i < premissasTxt.size(); i++)
            {
                premissas.push_back(parse(premissasTxt[i]));
            }

            conclusao = parse(conclusaoTxt);
        }
        else if (!arquivo.empty() || !texto.empty())
        {
            if (!arquivo.empty())
            {
                std::ifstream in(arquivo.c_str());

                if (!in)
                {
                    throw std::runtime_error("Não foi possível abrir " + arquivo);
                }

                std::stringstream buffer;

                buffer << in.rdbuf();
                texto = buffer.str();
            }

            Legenda legenda;

            traduzirArgumento(texto, premissas, conclusao, legenda);

            std::cout << "=== (i) Tradução para lógica proposicional ===\n";

            for (size_t i = 0; i < legenda.size(); i++)
            {
                std::cout << "  " << legenda[i].first << ": " << legenda[i].second << "\n";
            }

            for (size_t i = 0; i < premissas.size(); i++)
            {
                std::cout << "  Premissa " << i + 1 << ": " << paraString(premissas[i]) << "\n";
            }

            std::cout << "  Conclusão: " << paraString(conclusao) << "\n\n";
        }
        else
        {
            uso();

            return 1;
        }

        analisar(premissas, conclusao, simetrico);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Erro: " << e.what() << "\n";

        return 1;
    }

    return 0;
}
