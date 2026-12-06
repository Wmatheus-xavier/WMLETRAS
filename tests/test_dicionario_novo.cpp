#include "dicionario.hpp"
#include "dict.h"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using namespace wmletras;

static void testar_carregamento_real(const DicionarioPTBR &dict) {
    assert(dict.carregado_do_banco() == true);
    assert(dict.total_palavras() > 2000000);
    assert(dict.total_palavras_comuns() > 100000);
    assert(!dict.palavras_comuns().empty());
    std::cout << "[OK] Carregamento real: " << dict.total_palavras()
              << " palavras (Camada 1), " << dict.total_palavras_comuns()
              << " comuns (Camada 2)\n";
}

static void testar_normalizacao_e_acentos(const DicionarioPTBR &dict) {
    assert(DicionarioPTBR::normalizar_ptbr("  coração  ") == "CORACAO");
    assert(DicionarioPTBR::normalizar_ptbr("ÁGUA") == "AGUA");
    assert(DicionarioPTBR::normalizar_ptbr("Ñandú") == "NANDU");

    const char *palavras_validas[] = {
        "coração", "ÁGUA", "saúde", "fácil", "pássaro",
        "você", "ação", "caçamba", "têm", "pôr",
        "cantávamos", "fizeram", "estudaríamos", "gatos", "felizes"
    };
    for (const char *p : palavras_validas) {
        assert(dict.existe(p) && "Palavra valida deveria existir no dicionario");
    }

    assert(DicionarioPTBR::normalizar_ptbr(dict.forma_exibicao("AGUA")) == "AGUA");
    assert(dict.forma_exibicao("FACIL") == "FÁCIL");
    assert(dict.forma_exibicao("SAUDE") == "SAÚDE");
    assert(dict.forma_exibicao("VOCE") == "VOCÊ");
    assert(dict.forma_exibicao("CORACAO") == "CORAÇÃO");
    assert(dict.forma_exibicao("coração") == "CORAÇÃO");
    std::cout << "[OK] Acentos UTF-8, conjugacoes e forma_exibicao\n";
}

static void testar_prefixos_e_rejeicoes(const DicionarioPTBR &dict) {
    assert(dict.existe_prefixo("CORAC") == true);
    assert(dict.existe_prefixo("coraç") == true);
    assert(dict.existe_prefixo("XQZW") == false);
    assert(dict.existe_prefixo("") == false);

    const char *lixo[] = {
        "", "   ", "a", "123", "casa1", "casa!", "olá mundo",
        "água?", "palavra-composta", "abc_def", "@@@", "\xFF\xFE"
    };
    for (const char *s : lixo) {
        assert(dict.existe(s) == false);
    }
    assert(DicionarioPTBR::normalizar_ptbr("casa 1") == "");
    assert(DicionarioPTBR::normalizar_ptbr("123") == "");
    assert(DicionarioPTBR::normalizar_ptbr("ola!") == "");
    assert(DicionarioPTBR::normalizar_ptbr("   ") == "");
    std::cout << "[OK] Prefixos e rejeicao de lixo/numeros/pontuacao\n";
}

static void testar_validar_tentativa_fase(const DicionarioPTBR &dict) {
    const std::string letras = "ACORACAO"; // A:2, C:2, O:2, R:1, A:1 -> A:2, C:2, O:2, R:1
    const std::vector<std::string> alvos = {"CORACAO", "CARO", "ARCO"};
    std::vector<bool> acertados = {false, true, false};
    const std::vector<std::string> bonus = {"ROCA"};

    // 1. ErroFormato
    auto r1 = dict.validar_tentativa_fase("123!", letras, alvos, acertados, bonus);
    assert(r1.status == StatusValidacao::ErroFormato);

    // 2. ValidaAlvo
    auto r2 = dict.validar_tentativa_fase("coração", letras, alvos, acertados, bonus);
    assert(r2.status == StatusValidacao::ValidaAlvo);
    assert(r2.indice_alvo == 0);
    assert(r2.palavra_normalizada == "CORACAO");
    assert(r2.forma_exibicao == "CORAÇÃO");

    // 3. JaEncontrada (alvo ja acertado)
    auto r3 = dict.validar_tentativa_fase("caro", letras, alvos, acertados, bonus);
    assert(r3.status == StatusValidacao::JaEncontrada);
    assert(r3.indice_alvo == 1);

    // 4. JaEncontrada (bonus ja encontrado)
    auto r4 = dict.validar_tentativa_fase("roca", letras, alvos, acertados, bonus);
    assert(r4.status == StatusValidacao::JaEncontrada);

    // 5. LetrasInvalidas
    auto r5 = dict.validar_tentativa_fase("casa", letras, alvos, acertados, bonus);
    assert(r5.status == StatusValidacao::LetrasInvalidas);

    // 6. MuitoCurta
    auto r6 = dict.validar_tentativa_fase("ar", letras, alvos, acertados, bonus, true, 3);
    assert(r6.status == StatusValidacao::MuitoCurta);

    // 7. ValidaBonus
    auto r7 = dict.validar_tentativa_fase("cara", letras, alvos, acertados, bonus, true, 3);
    assert(r7.status == StatusValidacao::ValidaBonus);
    assert(r7.palavra_normalizada == "CARA");

    // 8. NaoExisteNoDicionario (com usar_dicionario = true)
    auto r8 = dict.validar_tentativa_fase("ocaa", letras, alvos, acertados, bonus, true, 3);
    assert(r8.status == StatusValidacao::NaoExisteNoDicionario);

    // 9. NaoExisteNoDicionario (com usar_dicionario = false)
    auto r9 = dict.validar_tentativa_fase("cara", letras, alvos, acertados, bonus, false, 3);
    assert(r9.status == StatusValidacao::NaoExisteNoDicionario);

    std::cout << "[OK] Todas as categorias de validar_tentativa_fase\n";
}

static void testar_ponte_c_e_fallback() {
    assert(dict_carregado_do_banco() == 1);
    assert(dict_total_palavras() > 2000000);
    assert(dict_existe("coração") == 1);
    assert(dict_existe("xqzwww") == 0);
    assert(dict_existe_prefixo("corac") == 1);
    assert(dict_existe_prefixo("xqzw") == 0);

    char buf[32];
    dict_normalizar("  Pássaro  ", buf, sizeof(buf));
    assert(std::strcmp(buf, "PASSARO") == 0);

    // Carregamento de arquivo inexistente nao deve corromper a instancia valida
    assert(DicionarioPTBR::instancia().carregar("nao_existe_123.wmdb") == false);
    assert(DicionarioPTBR::instancia().carregado_do_banco() == true);

    std::cout << "[OK] Ponte extern \"C\" e protecao contra arquivo invalido\n";
}

static void executar_benchmark(const DicionarioPTBR &dict) {
    const std::vector<std::string> consultas = {
        "coração", "ÁGUA", "saúde", "fácil", "pássaro",
        "você", "ação", "caçamba", "cantávamos", "estudaríamos",
        "gatos", "felizes", "fizeram", "inexistentezzz", "casa",
        "tempo", "computador", "biblioteca", "horizonte", "xqzwk"
    };

    const int total_buscas = 5000;
    size_t encontradas = 0;

    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < total_buscas; ++i) {
        const std::string &q = consultas[static_cast<size_t>(i) % consultas.size()];
        if (dict.existe(q)) {
            ++encontradas;
        }
    }
    auto t1 = std::chrono::steady_clock::now();

    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "[BENCHMARK] " << total_buscas << " buscas em " << ms
              << " ms (encontradas=" << encontradas << ")\n";
    assert(ms < 50.0);
}

int main() {
    DicionarioPTBR &dict = DicionarioPTBR::instancia();

    testar_carregamento_real(dict);
    testar_normalizacao_e_acentos(dict);
    testar_prefixos_e_rejeicoes(dict);
    testar_validar_tentativa_fase(dict);
    testar_ponte_c_e_fallback();
    executar_benchmark(dict);

    std::cout << "Todos os testes do novo dicionario passaram!\n";
    return 0;
}
