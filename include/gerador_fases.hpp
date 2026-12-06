#ifndef GERADOR_FASES_HPP
#define GERADOR_FASES_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "tipos.h"

namespace wmletras {

class DicionarioPTBR;

enum class Dificuldade {
    Facil   = 0,
    Media   = 1,
    Dificil = 2,
    Desafio = 3
};

struct ConfigGeracao {
    int num_letras_min;
    int num_letras_max;
    int min_palavras_alvo;
    int max_palavras_alvo;
    int tam_min_palavra;
};

struct FaseGerada {
    std::string palavra_semente;
    std::string letras_roda;
    std::vector<std::string> respostas;
    std::vector<std::string> respostas_exibicao;
    int total_bonus_possiveis = 0;
    Dificuldade dificuldade = Dificuldade::Facil;
};

class GeradorFases {
public:
    explicit GeradorFases(const DicionarioPTBR &dict, uint32_t seed = 0);

    static ConfigGeracao config_por_dificuldade(Dificuldade dif);

    bool gerar_fase(Dificuldade dif,
                    FaseGerada &out,
                    const std::vector<std::string> &sementes_usadas = {});

    bool gerar_fase_com_tamanho(int num_letras,
                                FaseGerada &out,
                                const std::vector<std::string> &sementes_usadas = {});

    std::vector<FaseGerada> gerar_campanha(int num_fases = 15);

    static void converter_para_fase_c(const FaseGerada &src, Fase *dst);

private:
    const DicionarioPTBR &dict_;
    uint32_t seed_inicial_;
    std::vector<std::vector<size_t>> indices_sementes_por_tam_;
    uint64_t rng_state_;

    uint32_t proximo_rand();
    bool gerar_com_config(const ConfigGeracao &cfg,
                          Dificuldade dif,
                          FaseGerada &out,
                          const std::vector<std::string> &sementes_usadas);
};

} // namespace wmletras

#endif
