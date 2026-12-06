#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "banco_formato.h"
#include "dicionario.hpp"
#include "gerador_fases.hpp"

using namespace wmletras;

static bool formavel_pelas_letras(const std::string &palavra, const std::string &letras) {
    std::array<int, 26> freq_l{};
    for (char c : letras) {
        if (c < 'A' || c > 'Z') {
            return false;
        }
        freq_l[static_cast<size_t>(c - 'A')]++;
    }
    std::array<int, 26> freq_p{};
    for (char c : palavra) {
        if (c < 'A' || c > 'Z') {
            return false;
        }
        size_t idx = static_cast<size_t>(c - 'A');
        freq_p[idx]++;
        if (freq_p[idx] > freq_l[idx]) {
            return false;
        }
    }
    return true;
}

static void validar_fase_gerada(const FaseGerada &f,
                                const DicionarioPTBR &dict,
                                const ConfigGeracao &cfg) {
    assert(!f.palavra_semente.empty());
    assert(f.letras_roda.size() == f.palavra_semente.size());
    assert(static_cast<int>(f.letras_roda.size()) >= cfg.num_letras_min);
    assert(static_cast<int>(f.letras_roda.size()) <= cfg.num_letras_max);
    assert(formavel_pelas_letras(f.palavra_semente, f.letras_roda));
    assert(formavel_pelas_letras(f.letras_roda, f.palavra_semente));

    assert(static_cast<int>(f.respostas.size()) >= cfg.min_palavras_alvo);
    assert(static_cast<int>(f.respostas.size()) <= cfg.max_palavras_alvo);
    assert(f.respostas.size() == f.respostas_exibicao.size());
    assert(f.total_bonus_possiveis >= 0);

    bool achou_semente = false;
    std::set<std::string> unicas;
    for (size_t i = 0; i < f.respostas.size(); ++i) {
        const std::string &r = f.respostas[i];
        assert(static_cast<int>(r.size()) >= cfg.tam_min_palavra);
        assert(unicas.insert(r).second);
        assert(formavel_pelas_letras(r, f.letras_roda));
        assert(dict.existe(r));
        assert(!f.respostas_exibicao[i].empty());
        if (r == f.palavra_semente) {
            achou_semente = true;
        }
        if (i > 0) {
            const std::string &prev = f.respostas[i - 1];
            assert(prev.size() < r.size() || (prev.size() == r.size() && prev < r));
        }
    }
    assert(achou_semente);
}

int main() {
    DicionarioPTBR &dict = DicionarioPTBR::instancia();
    bool ok = dict.carregar(WMDB_CAMINHO_PADRAO);
    assert(ok);
    assert(dict.carregado_do_banco());

    GeradorFases gerador(dict, 42u);

    // 1. Testar as 4 dificuldades individualmente
    const Dificuldade difs[] = {
        Dificuldade::Facil,
        Dificuldade::Media,
        Dificuldade::Dificil,
        Dificuldade::Desafio
    };

    for (Dificuldade d : difs) {
        FaseGerada f;
        assert(gerador.gerar_fase(d, f));
        assert(f.dificuldade == d);
        validar_fase_gerada(f, dict, GeradorFases::config_por_dificuldade(d));
        std::cout << "[OK] Dificuldade " << static_cast<int>(d)
                  << ": semente=" << f.palavra_semente
                  << " (" << f.respostas.size() << " alvos, "
                  << f.total_bonus_possiveis << " bonus)\n";
    }

    // 2. Testar gerar_fase_com_tamanho
    for (int tam = 5; tam <= 8; ++tam) {
        FaseGerada f;
        assert(gerador.gerar_fase_com_tamanho(tam, f));
        assert(static_cast<int>(f.letras_roda.size()) == tam);
        assert(static_cast<int>(f.palavra_semente.size()) == tam);
        ConfigGeracao cfg = GeradorFases::config_por_dificuldade(f.dificuldade);
        cfg.num_letras_min = tam;
        cfg.num_letras_max = tam;
        validar_fase_gerada(f, dict, cfg);
    }
    {
        FaseGerada f;
        assert(!gerador.gerar_fase_com_tamanho(4, f));
        assert(!gerador.gerar_fase_com_tamanho(9, f));
    }
    std::cout << "[OK] gerar_fase_com_tamanho (5..8 e limites invalidos)\n";

    // 3. Testar campanha completa de 15 fases
    std::vector<FaseGerada> campanha = gerador.gerar_campanha(15);
    assert(campanha.size() == 15);
    std::set<std::string> sementes_campanha;
    for (size_t i = 0; i < campanha.size(); ++i) {
        const FaseGerada &f = campanha[i];
        assert(sementes_campanha.insert(f.palavra_semente).second);
        validar_fase_gerada(f, dict, GeradorFases::config_por_dificuldade(f.dificuldade));
        if (i > 0) {
            assert(static_cast<int>(campanha[i].dificuldade) >=
                   static_cast<int>(campanha[i - 1].dificuldade));
        }

        Fase fase_c{};
        GeradorFases::converter_para_fase_c(f, &fase_c);
        assert(std::string(fase_c.letras) == f.letras_roda);
        assert(fase_c.total == static_cast<int>(f.respostas.size()));
        for (int j = 0; j < fase_c.total; ++j) {
            assert(std::string(fase_c.respostas[j]) == f.respostas[static_cast<size_t>(j)]);
            assert(fase_c.acertos[j] == 0);
        }
    }
    std::cout << "[OK] Campanha de 15 fases validada (100% unicas, formaveis, no banco PT-BR, converter_para_fase_c OK)\n";
    return 0;
}
