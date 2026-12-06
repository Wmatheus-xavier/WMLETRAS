#include "dicionario.hpp"
#include "banco_formato.h"
#include "dict.h"

#include <zlib.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>

namespace wmletras {

namespace {

uint32_t ler_u32_le(const uint8_t *p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint32_t calcular_mascara(const std::string &norm) {
    uint32_t mask = 0;
    for (unsigned char c : norm) {
        if (c >= 'A' && c <= 'Z') {
            mask |= (1u << (c - 'A'));
        }
    }
    return mask;
}

bool eh_espaco_ascii(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

char decodificar_c3(unsigned char b2) {
    switch (b2) {
        case 0x80: case 0x81: case 0x82: case 0x83: case 0x84:
        case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4:
            return 'A';
        case 0x88: case 0x89: case 0x8A: case 0x8B:
        case 0xA8: case 0xA9: case 0xAA: case 0xAB:
            return 'E';
        case 0x8C: case 0x8D: case 0x8E: case 0x8F:
        case 0xAC: case 0xAD: case 0xAE: case 0xAF:
            return 'I';
        case 0x92: case 0x93: case 0x94: case 0x95: case 0x96:
        case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6:
            return 'O';
        case 0x99: case 0x9A: case 0x9B: case 0x9C:
        case 0xB9: case 0xBA: case 0xBB: case 0xBC:
            return 'U';
        case 0x87: case 0xA7:
            return 'C';
        case 0x91: case 0xB1:
            return 'N';
        default:
            return '\0';
    }
}

bool descomprimir_camada(const std::vector<uint8_t> &comp,
                         uint32_t raw_bytes,
                         uint32_t crc_esperado,
                         std::vector<uint8_t> &out) {
    out.resize(raw_bytes);
    uLongf dest_len = static_cast<uLongf>(raw_bytes);
    int zret = uncompress(out.data(), &dest_len, comp.data(), static_cast<uLong>(comp.size()));
    if (zret != Z_OK || dest_len != static_cast<uLongf>(raw_bytes)) {
        return false;
    }

    uLong crc = crc32(0L, Z_NULL, 0);
    if (!out.empty()) {
        crc = crc32(crc, out.data(), static_cast<uInt>(out.size()));
    }
    return static_cast<uint32_t>(crc & 0xFFFFFFFFu) == crc_esperado;
}

bool contar_letras_fase(const std::string &letras_fase, std::array<int, 26> &freq) {
    freq.fill(0);
    for (size_t i = 0; i < letras_fase.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(letras_fase[i]);
        if (eh_espaco_ascii(c)) {
            continue;
        }
        if (c >= 'A' && c <= 'Z') {
            freq[c - 'A']++;
        } else if (c >= 'a' && c <= 'z') {
            freq[c - 'a']++;
        } else if (c == 0xC3 && i + 1 < letras_fase.size()) {
            char base = decodificar_c3(static_cast<unsigned char>(letras_fase[i + 1]));
            if (base == '\0') {
                return false;
            }
            freq[base - 'A']++;
            ++i;
        } else {
            return false;
        }
    }
    return true;
}

int comparar_bytes(const char *a, size_t len_a, const char *b, size_t len_b) {
    size_t min_len = std::min(len_a, len_b);
    int cmp = std::memcmp(a, b, min_len);
    if (cmp != 0) {
        return cmp;
    }
    if (len_a < len_b) {
        return -1;
    }
    if (len_a > len_b) {
        return 1;
    }
    return 0;
}

} // namespace

DicionarioPTBR &DicionarioPTBR::instancia() {
    static DicionarioPTBR inst;
    static bool inicializado = false;
    if (!inicializado) {
        inicializado = true;
        if (!inst.carregar(WMDB_CAMINHO_PADRAO) &&
            !inst.carregar("../" WMDB_CAMINHO_PADRAO)) {
            inst.carregar_fallback_minimo();
        }
    }
    return inst;
}

bool DicionarioPTBR::carregar(const std::string &caminho_wmdb) {
    std::ifstream ifs(caminho_wmdb, std::ios::binary);
    if (!ifs.is_open()) {
        return false;
    }

    uint8_t buf_hdr[WMDB_HEADER_BYTES];
    if (!ifs.read(reinterpret_cast<char *>(buf_hdr), WMDB_HEADER_BYTES)) {
        return false;
    }

    if (buf_hdr[0] != WMDB_MAGIC_0 || buf_hdr[1] != WMDB_MAGIC_1 ||
        buf_hdr[2] != WMDB_MAGIC_2 || buf_hdr[3] != WMDB_MAGIC_3) {
        return false;
    }

    WmdbHeader hdr{};
    std::memcpy(hdr.magic, buf_hdr, 4);
    hdr.versao = ler_u32_le(buf_hdr + 4);
    hdr.total_palavras_completas = ler_u32_le(buf_hdr + 8);
    hdr.total_blocos = ler_u32_le(buf_hdr + 12);
    hdr.block_size = ler_u32_le(buf_hdr + 16);
    hdr.total_palavras_comuns = ler_u32_le(buf_hdr + 20);
    hdr.camada1_comp_bytes = ler_u32_le(buf_hdr + 24);
    hdr.camada1_raw_bytes = ler_u32_le(buf_hdr + 28);
    hdr.camada2_comp_bytes = ler_u32_le(buf_hdr + 32);
    hdr.camada2_raw_bytes = ler_u32_le(buf_hdr + 36);
    hdr.crc32_camada1 = ler_u32_le(buf_hdr + 40);
    hdr.crc32_camada2 = ler_u32_le(buf_hdr + 44);

    if (hdr.versao != WMDB_VERSAO || hdr.block_size != WMDB_BLOCK_SIZE) {
        return false;
    }

    constexpr uint32_t kMaxPayloadBytes = 256u * 1024u * 1024u;
    if (hdr.camada1_comp_bytes > kMaxPayloadBytes ||
        hdr.camada1_raw_bytes > kMaxPayloadBytes ||
        hdr.camada2_comp_bytes > kMaxPayloadBytes ||
        hdr.camada2_raw_bytes > kMaxPayloadBytes) {
        return false;
    }

    std::vector<uint8_t> comp1(hdr.camada1_comp_bytes);
    if (hdr.camada1_comp_bytes > 0 &&
        !ifs.read(reinterpret_cast<char *>(comp1.data()),
                  static_cast<std::streamsize>(hdr.camada1_comp_bytes))) {
        return false;
    }

    std::vector<uint8_t> comp2(hdr.camada2_comp_bytes);
    if (hdr.camada2_comp_bytes > 0 &&
        !ifs.read(reinterpret_cast<char *>(comp2.data()),
                  static_cast<std::streamsize>(hdr.camada2_comp_bytes))) {
        return false;
    }

    std::vector<uint8_t> raw1;
    if (!descomprimir_camada(comp1, hdr.camada1_raw_bytes, hdr.crc32_camada1, raw1)) {
        return false;
    }

    std::vector<uint8_t> raw2;
    if (!descomprimir_camada(comp2, hdr.camada2_raw_bytes, hdr.crc32_camada2, raw2)) {
        return false;
    }

    std::vector<BlocoIndice> novos_blocos;
    novos_blocos.reserve(hdr.total_blocos);
    size_t pos1 = 0;
    size_t palavras_contadas = 0;

    while (pos1 < raw1.size()) {
        uint32_t block_off = static_cast<uint32_t>(pos1);
        uint16_t count = 0;
        while (pos1 < raw1.size() && count < hdr.block_size) {
            if (pos1 + 2 > raw1.size()) {
                return false;
            }
            uint8_t lcp = raw1[pos1];
            uint8_t suf_len = raw1[pos1 + 1];
            if (count == 0 && lcp != 0) {
                return false;
            }
            if (static_cast<size_t>(lcp) + static_cast<size_t>(suf_len) >= WMDB_MAX_PALAVRA) {
                return false;
            }
            if (pos1 + 2 + suf_len > raw1.size()) {
                return false;
            }
            pos1 += 2 + suf_len;
            ++count;
        }
        novos_blocos.push_back(BlocoIndice{block_off, count});
        palavras_contadas += count;
    }

    if (palavras_contadas != hdr.total_palavras_completas ||
        novos_blocos.size() != hdr.total_blocos) {
        return false;
    }

    std::vector<EntradaComum> novos_comuns;
    novos_comuns.reserve(hdr.total_palavras_comuns);
    size_t pos2 = 0;

    while (pos2 < raw2.size()) {
        if (pos2 + 3 > raw2.size()) {
            return false;
        }
        uint8_t norm_len = raw2[pos2];
        uint8_t disp_len = raw2[pos2 + 1];
        uint8_t tier = raw2[pos2 + 2];
        pos2 += 3;

        if (pos2 + norm_len + disp_len > raw2.size()) {
            return false;
        }

        EntradaComum entry;
        entry.norm.assign(reinterpret_cast<const char *>(&raw2[pos2]), norm_len);
        pos2 += norm_len;

        if (disp_len == 0) {
            entry.exibicao = entry.norm;
        } else {
            entry.exibicao.assign(reinterpret_cast<const char *>(&raw2[pos2]), disp_len);
            pos2 += disp_len;
        }
        entry.tier = tier;
        entry.mascara_letras = calcular_mascara(entry.norm);
        novos_comuns.push_back(std::move(entry));
    }

    if (novos_comuns.size() != hdr.total_palavras_comuns) {
        return false;
    }

    camada1_raw_ = std::move(raw1);
    blocos_ = std::move(novos_blocos);
    comuns_ = std::move(novos_comuns);
    total_palavras_ = hdr.total_palavras_completas;
    carregado_do_banco_ = true;
    return true;
}

void DicionarioPTBR::carregar_fallback_minimo() {
    struct FallbackItem {
        const char *norm;
        const char *exib;
    };

    static const FallbackItem kFallback[] = {
        {"ACAO", "AÇÃO"},
        {"AGUA", "ÁGUA"},
        {"AMOR", "AMOR"},
        {"ARROZ", "ARROZ"},
        {"BOLA", "BOLA"},
        {"CACAMBA", "CAÇAMBA"},
        {"CANTAVAMOS", "CANTÁVAMOS"},
        {"CASA", "CASA"},
        {"CORACAO", "CORAÇÃO"},
        {"ESTUDARIAMOS", "ESTUDARÍAMOS"},
        {"FACIL", "FÁCIL"},
        {"FELIZ", "FELIZ"},
        {"FELIZES", "FELIZES"},
        {"FIZERAM", "FIZERAM"},
        {"FOGO", "FOGO"},
        {"GATO", "GATO"},
        {"GATOS", "GATOS"},
        {"LIVRO", "LIVRO"},
        {"MESA", "MESA"},
        {"NOITE", "NOITE"},
        {"PAO", "PÃO"},
        {"PASSARO", "PÁSSARO"},
        {"PEDRA", "PEDRA"},
        {"POR", "PÔR"},
        {"PORTA", "PORTA"},
        {"SAUDE", "SAÚDE"},
        {"SOL", "SOL"},
        {"TEM", "TÊM"},
        {"TERRA", "TERRA"},
        {"VIDA", "VIDA"},
        {"VOCE", "VOCÊ"}
    };

    camada1_raw_.clear();
    blocos_.clear();
    comuns_.clear();

    const size_t total = sizeof(kFallback) / sizeof(kFallback[0]);
    BlocoIndice bloco{0, static_cast<uint16_t>(total)};
    std::string anterior;

    for (size_t i = 0; i < total; ++i) {
        std::string w = kFallback[i].norm;
        size_t lcp = 0;
        if (i > 0) {
            size_t max_lcp = std::min(anterior.size(), w.size());
            while (lcp < max_lcp && anterior[lcp] == w[lcp]) {
                ++lcp;
            }
        }
        size_t suf_len = w.size() - lcp;
        camada1_raw_.push_back(static_cast<uint8_t>(lcp));
        camada1_raw_.push_back(static_cast<uint8_t>(suf_len));
        camada1_raw_.insert(camada1_raw_.end(), w.begin() + static_cast<std::ptrdiff_t>(lcp), w.end());
        anterior = w;

        EntradaComum ec;
        ec.norm = w;
        ec.exibicao = kFallback[i].exib;
        ec.tier = WMDB_TIER_NUCLEO;
        ec.mascara_letras = calcular_mascara(w);
        comuns_.push_back(std::move(ec));
    }

    blocos_.push_back(bloco);
    total_palavras_ = total;
    carregado_do_banco_ = false;
}

std::string DicionarioPTBR::normalizar_ptbr(const std::string &entrada) {
    size_t ini = 0;
    size_t fim = entrada.size();

    while (ini < fim && eh_espaco_ascii(static_cast<unsigned char>(entrada[ini]))) {
        ++ini;
    }
    while (fim > ini && eh_espaco_ascii(static_cast<unsigned char>(entrada[fim - 1]))) {
        --fim;
    }
    if (ini >= fim) {
        return "";
    }

    std::string saida;
    saida.reserve(fim - ini);

    for (size_t i = ini; i < fim; ++i) {
        unsigned char c = static_cast<unsigned char>(entrada[i]);
        if (c >= 'A' && c <= 'Z') {
            saida.push_back(static_cast<char>(c));
        } else if (c >= 'a' && c <= 'z') {
            saida.push_back(static_cast<char>(c - 'a' + 'A'));
        } else if (c == 0xC3 && i + 1 < fim) {
            char base = decodificar_c3(static_cast<unsigned char>(entrada[i + 1]));
            if (base == '\0') {
                return "";
            }
            saida.push_back(base);
            ++i;
        } else {
            return "";
        }
    }

    return saida;
}

int DicionarioPTBR::comparar_primeira_palavra_bloco(size_t idx_bloco,
                                                   const std::string &alvo) const {
    uint32_t off = blocos_[idx_bloco].offset;
    uint8_t len = camada1_raw_[off + 1];
    const char *primeira = reinterpret_cast<const char *>(&camada1_raw_[off + 2]);
    return comparar_bytes(primeira, len, alvo.data(), alvo.size());
}

bool DicionarioPTBR::existe(const std::string &palavra) const {
    std::string norm = normalizar_ptbr(palavra);
    if (norm.size() < 2 || norm.size() > 24 || blocos_.empty()) {
        return false;
    }

    size_t lo = 0;
    size_t hi = blocos_.size();
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (comparar_primeira_palavra_bloco(mid, norm) <= 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    if (lo == 0) {
        return false;
    }

    const BlocoIndice &bloco = blocos_[lo - 1];
    uint32_t pos = bloco.offset;
    char atual[32] = {0};

    for (uint16_t i = 0; i < bloco.count; ++i) {
        uint8_t lcp = camada1_raw_[pos++];
        uint8_t suf_len = camada1_raw_[pos++];
        std::memcpy(atual + lcp, &camada1_raw_[pos], suf_len);
        pos += suf_len;

        size_t len = static_cast<size_t>(lcp) + static_cast<size_t>(suf_len);
        int cmp = comparar_bytes(atual, len, norm.data(), norm.size());
        if (cmp == 0) {
            return true;
        }
        if (cmp > 0) {
            return false;
        }
    }

    return false;
}

bool DicionarioPTBR::existe_prefixo(const std::string &prefixo) const {
    std::string norm = normalizar_ptbr(prefixo);
    if (norm.empty() || blocos_.empty()) {
        return false;
    }

    size_t lo = 0;
    size_t hi = blocos_.size();
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (comparar_primeira_palavra_bloco(mid, norm) < 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    auto bloco_tem_prefixo = [this, &norm](size_t idx_bloco) -> bool {
        const BlocoIndice &bloco = blocos_[idx_bloco];
        uint32_t pos = bloco.offset;
        char atual[32] = {0};

        for (uint16_t i = 0; i < bloco.count; ++i) {
            uint8_t lcp = camada1_raw_[pos++];
            uint8_t suf_len = camada1_raw_[pos++];
            std::memcpy(atual + lcp, &camada1_raw_[pos], suf_len);
            pos += suf_len;

            size_t len = static_cast<size_t>(lcp) + static_cast<size_t>(suf_len);
            if (len >= norm.size() && std::memcmp(atual, norm.data(), norm.size()) == 0) {
                return true;
            }
            if (comparar_bytes(atual, len, norm.data(), norm.size()) > 0) {
                return false;
            }
        }
        return false;
    };

    if (lo > 0 && bloco_tem_prefixo(lo - 1)) {
        return true;
    }
    if (lo < blocos_.size() && bloco_tem_prefixo(lo)) {
        return true;
    }
    return false;
}

std::string DicionarioPTBR::forma_exibicao(const std::string &palavra) const {
    std::string norm = normalizar_ptbr(palavra);
    if (norm.empty()) {
        return "";
    }

    auto it = std::lower_bound(
        comuns_.begin(), comuns_.end(), norm,
        [](const EntradaComum &e, const std::string &chave) {
            return e.norm < chave;
        });

    if (it != comuns_.end() && it->norm == norm) {
        return it->exibicao;
    }
    return norm;
}

ResultadoValidacaoPalavra DicionarioPTBR::validar_tentativa_fase(
    const std::string &tentativa,
    const std::string &letras_fase,
    const std::vector<std::string> &alvos,
    const std::vector<bool> &alvos_acertados,
    const std::vector<std::string> &bonus_encontrados,
    bool usar_dicionario,
    int tam_minimo) const {
    ResultadoValidacaoPalavra res;

    std::string norm = normalizar_ptbr(tentativa);
    if (norm.empty()) {
        res.status = StatusValidacao::ErroFormato;
        return res;
    }

    res.palavra_normalizada = norm;
    res.forma_exibicao = forma_exibicao(norm);

    for (size_t i = 0; i < alvos.size(); ++i) {
        if (normalizar_ptbr(alvos[i]) == norm) {
            res.indice_alvo = static_cast<int>(i);
            if (i < alvos_acertados.size() && alvos_acertados[i]) {
                res.status = StatusValidacao::JaEncontrada;
            } else {
                res.status = StatusValidacao::ValidaAlvo;
            }
            return res;
        }
    }

    for (const std::string &b : bonus_encontrados) {
        if (normalizar_ptbr(b) == norm) {
            res.status = StatusValidacao::JaEncontrada;
            return res;
        }
    }

    std::array<int, 26> disp{};
    if (!contar_letras_fase(letras_fase, disp)) {
        res.status = StatusValidacao::LetrasInvalidas;
        return res;
    }
    for (unsigned char c : norm) {
        int idx = c - 'A';
        if (idx < 0 || idx >= 26 || --disp[idx] < 0) {
            res.status = StatusValidacao::LetrasInvalidas;
            return res;
        }
    }

    if (static_cast<int>(norm.size()) < tam_minimo) {
        res.status = StatusValidacao::MuitoCurta;
        return res;
    }

    if (usar_dicionario && existe(norm)) {
        res.status = StatusValidacao::ValidaBonus;
        return res;
    }

    res.status = StatusValidacao::NaoExisteNoDicionario;
    return res;
}

size_t DicionarioPTBR::total_palavras() const {
    return total_palavras_;
}

size_t DicionarioPTBR::total_palavras_comuns() const {
    return comuns_.size();
}

bool DicionarioPTBR::carregado_do_banco() const {
    return carregado_do_banco_;
}

const std::vector<EntradaComum> &DicionarioPTBR::palavras_comuns() const {
    return comuns_;
}

} // namespace wmletras

extern "C" {

int dict_inicializar(const char *caminho_wmdb) {
    wmletras::DicionarioPTBR &inst = wmletras::DicionarioPTBR::instancia();
    if (caminho_wmdb != nullptr && caminho_wmdb[0] != '\0') {
        return inst.carregar(caminho_wmdb) ? 1 : 0;
    }
    return inst.carregado_do_banco() ? 1 : 0;
}

int dict_existe(const char *palavra) {
    if (palavra == nullptr) {
        return 0;
    }
    return wmletras::DicionarioPTBR::instancia().existe(palavra) ? 1 : 0;
}

int dict_existe_prefixo(const char *prefixo) {
    if (prefixo == nullptr) {
        return 0;
    }
    return wmletras::DicionarioPTBR::instancia().existe_prefixo(prefixo) ? 1 : 0;
}

size_t dict_total_palavras(void) {
    return wmletras::DicionarioPTBR::instancia().total_palavras();
}

int dict_carregado_do_banco(void) {
    return wmletras::DicionarioPTBR::instancia().carregado_do_banco() ? 1 : 0;
}

void dict_normalizar(const char *entrada, char *saida, size_t tam_saida) {
    if (saida == nullptr || tam_saida == 0) {
        return;
    }
    if (entrada == nullptr) {
        saida[0] = '\0';
        return;
    }
    std::string norm = wmletras::DicionarioPTBR::normalizar_ptbr(entrada);
    size_t copiar = std::min(norm.size(), tam_saida - 1);
    std::memcpy(saida, norm.data(), copiar);
    saida[copiar] = '\0';
}

} // extern "C"
