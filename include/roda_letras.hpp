#ifndef WMLETRAS_RODA_LETRAS_HPP
#define WMLETRAS_RODA_LETRAS_HPP

#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace wmletras {

struct NoLetra {
    char letra = 'A';
    int id = 0;
    float angulo_atual = 0.0f;
    float angulo_alvo = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    bool selecionado = false;
    int ordem_selecao = -1;
};

struct SegmentoCaminho {
    float x1 = 0.0f;
    float y1 = 0.0f;
    float x2 = 0.0f;
    float y2 = 0.0f;
    bool ativo_cursor = false;
};

class RodaLetras {
public:
    static constexpr std::size_t kMaxNos = 12;

    RodaLetras();
    explicit RodaLetras(uint32_t seed);

    void configurar_geometria(float cx, float cy, float raio_roda);
    void definir_letras(const std::string &letras, bool embaralhar_inicial = true);
    void embaralhar();

    void atualizar_animacao(float dt_segundos);
    void finalizar_animacao();

    bool iniciar_arrasto(float px, float py);
    bool atualizar_arrasto(float px, float py);
    std::string finalizar_arrasto();
    bool esta_arrastando() const;

    bool adicionar_letra_teclado(char c);
    bool remover_ultima_letra();
    std::string confirmar_caminho();
    void limpar_caminho();

    std::string palavra_atual() const;
    const std::vector<NoLetra> &nos() const;
    const std::vector<int> &caminho_indices() const;
    std::vector<SegmentoCaminho> segmentos() const;

    int encontrar_no_em(float px, float py, float fator_raio = 1.0f) const;

    float centro_x() const;
    float centro_y() const;
    float raio_roda() const;
    float raio_no() const;
    float cursor_x() const;
    float cursor_y() const;

    std::string letras_atuais() const;

    static bool palavra_formavel(const std::string &letras_roda, const std::string &palavra);

private:
    void recalcular_raio_no();
    void atualizar_posicoes_nos();
    void adicionar_no_ao_caminho(int idx);

    float cx_ = 0.0f;
    float cy_ = 0.0f;
    float raio_roda_ = 120.0f;
    float raio_no_ = 28.0f;

    std::vector<NoLetra> nos_;
    std::vector<int> caminho_;

    bool arrastando_ = false;
    float cursor_x_ = 0.0f;
    float cursor_y_ = 0.0f;

    std::mt19937 rng_;
};

}  // namespace wmletras

#endif  // WMLETRAS_RODA_LETRAS_HPP
