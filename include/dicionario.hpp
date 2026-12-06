#ifndef DICIONARIO_HPP
#define DICIONARIO_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace wmletras {

struct EntradaComum {
    std::string norm;
    std::string exibicao;
    uint8_t tier = 0;
    uint32_t mascara_letras = 0;
};

enum class StatusValidacao {
    ValidaAlvo,
    ValidaBonus,
    JaEncontrada,
    LetrasInvalidas,
    MuitoCurta,
    NaoExisteNoDicionario,
    ErroFormato
};

struct ResultadoValidacaoPalavra {
    StatusValidacao status = StatusValidacao::ErroFormato;
    std::string palavra_normalizada;
    std::string forma_exibicao;
    int indice_alvo = -1;
};

struct BlocoIndice {
    uint32_t offset = 0;
    uint16_t count = 0;
};

class DicionarioPTBR {
public:
    static DicionarioPTBR &instancia();

    bool carregar(const std::string &caminho_wmdb);
    void carregar_fallback_minimo();

    static std::string normalizar_ptbr(const std::string &entrada);

    bool existe(const std::string &palavra) const;
    bool existe_prefixo(const std::string &prefixo) const;
    std::string forma_exibicao(const std::string &palavra) const;

    ResultadoValidacaoPalavra validar_tentativa_fase(
        const std::string &tentativa,
        const std::string &letras_fase,
        const std::vector<std::string> &alvos,
        const std::vector<bool> &alvos_acertados,
        const std::vector<std::string> &bonus_encontrados,
        bool usar_dicionario = true,
        int tam_minimo = 3) const;

    size_t total_palavras() const;
    size_t total_palavras_comuns() const;
    bool carregado_do_banco() const;
    const std::vector<EntradaComum> &palavras_comuns() const;

private:
    DicionarioPTBR() = default;

    std::vector<uint8_t> camada1_raw_;
    std::vector<BlocoIndice> blocos_;
    std::vector<EntradaComum> comuns_;
    size_t total_palavras_ = 0;
    bool carregado_do_banco_ = false;

    int comparar_primeira_palavra_bloco(size_t idx_bloco, const std::string &alvo) const;
};

} // namespace wmletras

#endif /* DICIONARIO_HPP */
