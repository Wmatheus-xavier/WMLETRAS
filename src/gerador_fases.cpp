#include "gerador_fases.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <ctime>
#include <unordered_set>

#include "banco_formato.h"
#include "dicionario.hpp"

namespace wmletras {

namespace {

bool eh_vogal(char c) {
    return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U';
}

bool eh_letra_rara(char c) {
    return c == 'J' || c == 'K' || c == 'Q' || c == 'W' ||
           c == 'X' || c == 'Y' || c == 'Z';
}

bool semente_adequada_para_jogo(const std::string &w) {
    if (w.size() < 5 || w.size() > 8) {
        return false;
    }
    std::array<int, 26> freq{};
    int vogais = 0;
    for (char c : w) {
        if (c < 'A' || c > 'Z') {
            return false;
        }
        int idx = c - 'A';
        freq[static_cast<size_t>(idx)]++;
        if (eh_vogal(c)) {
            vogais++;
        }
        if (eh_letra_rara(c) && freq[static_cast<size_t>(idx)] > 2) {
            return false;
        }
    }
    return vogais >= 2;
}

uint32_t calcular_mascara(const std::string &w, std::array<int, 26> &freq) {
    freq.fill(0);
    uint32_t mask = 0;
    for (char c : w) {
        if (c >= 'A' && c <= 'Z') {
            int idx = c - 'A';
            freq[static_cast<size_t>(idx)]++;
            mask |= (1u << idx);
        }
    }
    return mask;
}

bool palavra_formavel(const std::string &w,
                      uint32_t w_mask,
                      uint32_t seed_mask,
                      const std::array<int, 26> &seed_freq) {
    if ((w_mask & ~seed_mask) != 0u) {
        return false;
    }
    std::array<int, 26> freq{};
    for (char c : w) {
        if (c < 'A' || c > 'Z') {
            return false;
        }
        size_t idx = static_cast<size_t>(c - 'A');
        freq[idx]++;
        if (freq[idx] > seed_freq[idx]) {
            return false;
        }
    }
    return true;
}

void copiar_cstr_seguro(char *dst, size_t cap, const std::string &src) {
    if (cap == 0) {
        return;
    }
    size_t n = std::min(src.size(), cap - 1);
    if (n > 0) {
        std::memcpy(dst, src.data(), n);
    }
    dst[n] = '\0';
}

} // namespace

GeradorFases::GeradorFases(const DicionarioPTBR &dict, uint32_t seed)
    : dict_(dict),
      seed_inicial_(seed),
      indices_sementes_por_tam_(9),
      rng_state_(0) {
    if (seed == 0) {
        rng_state_ = static_cast<uint64_t>(std::time(nullptr)) ^ 0x9E3779B97F4A7C15ULL;
    } else {
        rng_state_ = static_cast<uint64_t>(seed) * 6364136223846793005ULL + 1442695040888963407ULL;
    }

    const auto &comuns = dict_.palavras_comuns();
    for (size_t i = 0; i < comuns.size(); ++i) {
        const EntradaComum &e = comuns[i];
        if (e.tier != WMDB_TIER_NUCLEO) {
            continue;
        }
        if (semente_adequada_para_jogo(e.norm)) {
            indices_sementes_por_tam_[e.norm.size()].push_back(i);
        }
    }
}

uint32_t GeradorFases::proximo_rand() {
    rng_state_ = rng_state_ * 6364136223846793005ULL + 1442695040888963407ULL;
    return static_cast<uint32_t>(rng_state_ >> 32);
}

ConfigGeracao GeradorFases::config_por_dificuldade(Dificuldade dif) {
    switch (dif) {
        case Dificuldade::Facil:
            return {5, 5, 4, 7, 3};
        case Dificuldade::Media:
            return {6, 6, 5, 9, 3};
        case Dificuldade::Dificil:
            return {7, 7, 6, 12, 3};
        case Dificuldade::Desafio:
            return {7, 8, 8, 15, 3};
    }
    return {5, 5, 4, 7, 3};
}

bool GeradorFases::gerar_fase(Dificuldade dif,
                              FaseGerada &out,
                              const std::vector<std::string> &sementes_usadas) {
    return gerar_com_config(config_por_dificuldade(dif), dif, out, sementes_usadas);
}

bool GeradorFases::gerar_fase_com_tamanho(int num_letras,
                                          FaseGerada &out,
                                          const std::vector<std::string> &sementes_usadas) {
    if (num_letras < 5 || num_letras > 8) {
        return false;
    }
    Dificuldade dif = Dificuldade::Facil;
    if (num_letras == 6) {
        dif = Dificuldade::Media;
    } else if (num_letras == 7) {
        dif = Dificuldade::Dificil;
    } else if (num_letras == 8) {
        dif = Dificuldade::Desafio;
    }
    ConfigGeracao cfg = config_por_dificuldade(dif);
    cfg.num_letras_min = num_letras;
    cfg.num_letras_max = num_letras;
    return gerar_com_config(cfg, dif, out, sementes_usadas);
}

bool GeradorFases::gerar_com_config(const ConfigGeracao &cfg,
                                    Dificuldade dif,
                                    FaseGerada &out,
                                    const std::vector<std::string> &sementes_usadas) {
    std::vector<size_t> pool_sementes;
    int len_min = std::max(5, cfg.num_letras_min);
    int len_max = std::min(8, cfg.num_letras_max);
    for (int len = len_min; len <= len_max; ++len) {
        const auto &vec = indices_sementes_por_tam_[static_cast<size_t>(len)];
        pool_sementes.insert(pool_sementes.end(), vec.begin(), vec.end());
    }
    if (pool_sementes.empty()) {
        return false;
    }

    std::unordered_set<std::string> usadas(sementes_usadas.begin(), sementes_usadas.end());
    const auto &comuns = dict_.palavras_comuns();

    constexpr int MAX_TENTATIVAS = 400;
    for (int tentativa = 0; tentativa < MAX_TENTATIVAS; ++tentativa) {
        size_t idx_pool = static_cast<size_t>(proximo_rand()) % pool_sementes.size();
        size_t idx_semente = pool_sementes[idx_pool];
        const EntradaComum &semente = comuns[idx_semente];

        if (usadas.find(semente.norm) != usadas.end()) {
            continue;
        }

        std::array<int, 26> seed_freq{};
        uint32_t seed_mask = calcular_mascara(semente.norm, seed_freq);

        std::vector<const EntradaComum *> tier1_cands;
        std::vector<const EntradaComum *> tier2_cands;
        const EntradaComum *semente_ptr = nullptr;

        for (const EntradaComum &e : comuns) {
            if (e.norm.size() < static_cast<size_t>(cfg.tam_min_palavra) ||
                e.norm.size() > semente.norm.size()) {
                continue;
            }
            if (!palavra_formavel(e.norm, e.mascara_letras, seed_mask, seed_freq)) {
                continue;
            }
            if (e.norm == semente.norm) {
                semente_ptr = &e;
            } else if (e.tier == WMDB_TIER_NUCLEO) {
                tier1_cands.push_back(&e);
            } else {
                tier2_cands.push_back(&e);
            }
        }

        if (semente_ptr == nullptr) {
            continue;
        }

        size_t total_validas = 1 + tier1_cands.size() + tier2_cands.size();
        if (total_validas < static_cast<size_t>(cfg.min_palavras_alvo)) {
            continue;
        }

        // Embaralha candidatos de tier 1 e tier 2 com RNG deterministico
        for (size_t i = tier1_cands.size(); i > 1; --i) {
            size_t j = static_cast<size_t>(proximo_rand()) % i;
            std::swap(tier1_cands[i - 1], tier1_cands[j]);
        }
        for (size_t i = tier2_cands.size(); i > 1; --i) {
            size_t j = static_cast<size_t>(proximo_rand()) % i;
            std::swap(tier2_cands[i - 1], tier2_cands[j]);
        }

        std::vector<const EntradaComum *> selecionadas;
        selecionadas.reserve(static_cast<size_t>(cfg.max_palavras_alvo));
        selecionadas.push_back(semente_ptr);

        size_t limite = static_cast<size_t>(cfg.max_palavras_alvo);
        for (const EntradaComum *e : tier1_cands) {
            if (selecionadas.size() >= limite) {
                break;
            }
            selecionadas.push_back(e);
        }
        for (const EntradaComum *e : tier2_cands) {
            if (selecionadas.size() >= limite) {
                break;
            }
            selecionadas.push_back(e);
        }

        std::sort(selecionadas.begin(), selecionadas.end(),
                  [](const EntradaComum *a, const EntradaComum *b) {
                      if (a->norm.size() != b->norm.size()) {
                          return a->norm.size() < b->norm.size();
                      }
                      return a->norm < b->norm;
                  });

        out.palavra_semente = semente.norm;
        out.letras_roda = semente.norm;
        for (size_t i = out.letras_roda.size(); i > 1; --i) {
            size_t j = static_cast<size_t>(proximo_rand()) % i;
            std::swap(out.letras_roda[i - 1], out.letras_roda[j]);
        }
        if (out.letras_roda == semente.norm && out.letras_roda.size() > 1) {
            for (size_t i = 1; i < out.letras_roda.size(); ++i) {
                if (out.letras_roda[i] != out.letras_roda[0]) {
                    std::swap(out.letras_roda[0], out.letras_roda[i]);
                    break;
                }
            }
        }

        out.respostas.clear();
        out.respostas_exibicao.clear();
        out.respostas.reserve(selecionadas.size());
        out.respostas_exibicao.reserve(selecionadas.size());
        for (const EntradaComum *e : selecionadas) {
            out.respostas.push_back(e->norm);
            out.respostas_exibicao.push_back(e->exibicao.empty() ? e->norm : e->exibicao);
        }

        out.total_bonus_possiveis = static_cast<int>(total_validas - selecionadas.size());
        out.dificuldade = dif;
        return true;
    }

    return false;
}

std::vector<FaseGerada> GeradorFases::gerar_campanha(int num_fases) {
    std::vector<FaseGerada> campanha;
    if (num_fases <= 0) {
        return campanha;
    }
    campanha.reserve(static_cast<size_t>(num_fases));
    std::vector<std::string> sementes_usadas;
    sementes_usadas.reserve(static_cast<size_t>(num_fases));

    for (int i = 0; i < num_fases; ++i) {
        Dificuldade dif = Dificuldade::Facil;
        int pos = (i * 15) / num_fases;
        if (pos < 4) {
            dif = Dificuldade::Facil;
        } else if (pos < 9) {
            dif = Dificuldade::Media;
        } else if (pos < 13) {
            dif = Dificuldade::Dificil;
        } else {
            dif = Dificuldade::Desafio;
        }

        FaseGerada fase;
        if (gerar_fase(dif, fase, sementes_usadas)) {
            sementes_usadas.push_back(fase.palavra_semente);
            campanha.push_back(std::move(fase));
        }
    }
    return campanha;
}

void GeradorFases::converter_para_fase_c(const FaseGerada &src, Fase *dst) {
    if (dst == nullptr) {
        return;
    }
    std::memset(dst, 0, sizeof(*dst));
    copiar_cstr_seguro(dst->letras, MAX_LETRAS, src.letras_roda);

    int total = static_cast<int>(src.respostas.size());
    if (total > MAX_RESPOSTAS) {
        total = MAX_RESPOSTAS;
    }
    dst->total = total;
    for (int i = 0; i < total; ++i) {
        copiar_cstr_seguro(dst->respostas[static_cast<size_t>(i)], MAX_PALAVRA,
                           src.respostas[static_cast<size_t>(i)]);
        dst->acertos[static_cast<size_t>(i)] = 0;
    }
}

} // namespace wmletras
