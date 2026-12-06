#include "roda_letras.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numeric>

namespace wmletras {

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;
constexpr float kRaioNoMin = 18.0f;
constexpr float kRaioNoMax = 34.0f;
constexpr float kFatorHitArrasto = 1.05f;
constexpr float kVelocidadeAnimacao = 14.0f;
constexpr float kSnapEpsilon = 1e-4f;

char normalizar_letra_ascii(char c) {
    if (c >= 'a' && c <= 'z') {
        return static_cast<char>(c - 'a' + 'A');
    }
    if (c >= 'A' && c <= 'Z') {
        return c;
    }
    return '\0';
}

float wrap_angle(float angulo) {
    float res = std::fmod(angulo + kPi, kTwoPi);
    if (res < 0.0f) {
        res += kTwoPi;
    }
    return res - kPi;
}

float angulo_slot(std::size_t slot, std::size_t total) {
    if (total == 0) {
        return -kPi * 0.5f;
    }
    return -kPi * 0.5f + kTwoPi * static_cast<float>(slot) / static_cast<float>(total);
}

uint32_t gerar_seed_aleatoria() {
    std::random_device rd;
    const auto tempo = static_cast<uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    return rd() ^ static_cast<uint32_t>(tempo) ^ static_cast<uint32_t>(tempo >> 32);
}

}  // namespace

RodaLetras::RodaLetras() : RodaLetras(0u) {}

RodaLetras::RodaLetras(uint32_t seed)
    : rng_(seed == 0u ? gerar_seed_aleatoria() : seed) {}

void RodaLetras::configurar_geometria(float cx, float cy, float raio_roda) {
    cx_ = cx;
    cy_ = cy;
    raio_roda_ = std::max(0.0f, raio_roda);
    recalcular_raio_no();
    atualizar_posicoes_nos();
}

void RodaLetras::definir_letras(const std::string &letras, bool embaralhar_inicial) {
    limpar_caminho();
    nos_.clear();

    std::string filtradas;
    filtradas.reserve(kMaxNos);
    for (char c : letras) {
        const char upper = normalizar_letra_ascii(c);
        if (upper != '\0') {
            filtradas.push_back(upper);
            if (filtradas.size() >= kMaxNos) {
                break;
            }
        }
    }

    if (embaralhar_inicial && filtradas.size() > 1) {
        for (std::size_t i = filtradas.size() - 1; i > 0; --i) {
            std::uniform_int_distribution<std::size_t> dist(0, i);
            std::swap(filtradas[i], filtradas[dist(rng_)]);
        }
    }

    const std::size_t n = filtradas.size();
    nos_.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        NoLetra &no = nos_[i];
        no.letra = filtradas[i];
        no.id = static_cast<int>(i);
        no.angulo_alvo = angulo_slot(i, n);
        no.angulo_atual = no.angulo_alvo;
        no.selecionado = false;
        no.ordem_selecao = -1;
    }

    recalcular_raio_no();
    atualizar_posicoes_nos();
}

void RodaLetras::embaralhar() {
    limpar_caminho();
    const std::size_t n = nos_.size();
    if (n <= 1) {
        return;
    }

    // Mapeia ordem atual de slots para garantir mudança efetiva quando N > 1
    std::vector<std::size_t> ordem_atual(n);
    std::iota(ordem_atual.begin(), ordem_atual.end(), 0);
    std::sort(ordem_atual.begin(), ordem_atual.end(), [this](std::size_t a, std::size_t b) {
        return nos_[a].angulo_alvo < nos_[b].angulo_alvo;
    });

    std::vector<std::size_t> slots_anteriores(n);
    for (std::size_t slot = 0; slot < n; ++slot) {
        slots_anteriores[ordem_atual[slot]] = slot;
    }

    std::vector<std::size_t> novos_slots = slots_anteriores;
    for (int tentativa = 0; tentativa < 8; ++tentativa) {
        for (std::size_t i = n - 1; i > 0; --i) {
            std::uniform_int_distribution<std::size_t> dist(0, i);
            std::swap(novos_slots[i], novos_slots[dist(rng_)]);
        }
        if (novos_slots != slots_anteriores) {
            break;
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        nos_[i].angulo_alvo = angulo_slot(novos_slots[i], n);
    }
}

void RodaLetras::atualizar_animacao(float dt_segundos) {
    if (dt_segundos <= 0.0f) {
        atualizar_posicoes_nos();
        return;
    }

    const float fator = 1.0f - std::exp(-kVelocidadeAnimacao * dt_segundos);
    for (NoLetra &no : nos_) {
        const float diff = wrap_angle(no.angulo_alvo - no.angulo_atual);
        if (std::abs(diff) <= kSnapEpsilon) {
            no.angulo_atual = no.angulo_alvo;
        } else {
            no.angulo_atual = wrap_angle(no.angulo_atual + diff * fator);
        }
    }
    atualizar_posicoes_nos();
}

void RodaLetras::finalizar_animacao() {
    for (NoLetra &no : nos_) {
        no.angulo_atual = no.angulo_alvo;
    }
    atualizar_posicoes_nos();
}

bool RodaLetras::iniciar_arrasto(float px, float py) {
    limpar_caminho();
    const int idx = encontrar_no_em(px, py, kFatorHitArrasto);
    if (idx < 0) {
        arrastando_ = false;
        return false;
    }

    arrastando_ = true;
    cursor_x_ = px;
    cursor_y_ = py;
    adicionar_no_ao_caminho(idx);
    return true;
}

bool RodaLetras::atualizar_arrasto(float px, float py) {
    if (!arrastando_) {
        return false;
    }

    cursor_x_ = px;
    cursor_y_ = py;

    const int idx = encontrar_no_em(px, py, kFatorHitArrasto);
    if (idx < 0) {
        return false;
    }

    if (nos_[static_cast<std::size_t>(idx)].selecionado) {
        // Backtrack: retornar ao penúltimo nó desfaz o último passo
        if (caminho_.size() >= 2 && idx == caminho_[caminho_.size() - 2]) {
            const int ultimo = caminho_.back();
            caminho_.pop_back();
            nos_[static_cast<std::size_t>(ultimo)].selecionado = false;
            nos_[static_cast<std::size_t>(ultimo)].ordem_selecao = -1;
            return true;
        }
        return false;
    }

    adicionar_no_ao_caminho(idx);
    return true;
}

std::string RodaLetras::finalizar_arrasto() {
    std::string palavra = palavra_atual();
    limpar_caminho();
    return palavra;
}

bool RodaLetras::esta_arrastando() const {
    return arrastando_;
}

bool RodaLetras::adicionar_letra_teclado(char c) {
    const char upper = normalizar_letra_ascii(c);
    if (upper == '\0') {
        return false;
    }

    for (std::size_t i = 0; i < nos_.size(); ++i) {
        if (!nos_[i].selecionado && nos_[i].letra == upper) {
            adicionar_no_ao_caminho(static_cast<int>(i));
            return true;
        }
    }
    return false;
}

bool RodaLetras::remover_ultima_letra() {
    if (caminho_.empty()) {
        return false;
    }
    const int ultimo = caminho_.back();
    caminho_.pop_back();
    nos_[static_cast<std::size_t>(ultimo)].selecionado = false;
    nos_[static_cast<std::size_t>(ultimo)].ordem_selecao = -1;
    return true;
}

std::string RodaLetras::confirmar_caminho() {
    std::string palavra = palavra_atual();
    limpar_caminho();
    return palavra;
}

void RodaLetras::limpar_caminho() {
    caminho_.clear();
    arrastando_ = false;
    for (NoLetra &no : nos_) {
        no.selecionado = false;
        no.ordem_selecao = -1;
    }
}

std::string RodaLetras::palavra_atual() const {
    std::string palavra;
    palavra.reserve(caminho_.size());
    for (int idx : caminho_) {
        palavra.push_back(nos_[static_cast<std::size_t>(idx)].letra);
    }
    return palavra;
}

const std::vector<NoLetra> &RodaLetras::nos() const {
    return nos_;
}

const std::vector<int> &RodaLetras::caminho_indices() const {
    return caminho_;
}

std::vector<SegmentoCaminho> RodaLetras::segmentos() const {
    std::vector<SegmentoCaminho> resultado;
    if (caminho_.empty()) {
        return resultado;
    }

    for (std::size_t i = 0; i + 1 < caminho_.size(); ++i) {
        const NoLetra &origem = nos_[static_cast<std::size_t>(caminho_[i])];
        const NoLetra &destino = nos_[static_cast<std::size_t>(caminho_[i + 1])];
        resultado.push_back({origem.x, origem.y, destino.x, destino.y, false});
    }

    if (arrastando_) {
        const NoLetra &ultimo = nos_[static_cast<std::size_t>(caminho_.back())];
        resultado.push_back({ultimo.x, ultimo.y, cursor_x_, cursor_y_, true});
    }

    return resultado;
}

int RodaLetras::encontrar_no_em(float px, float py, float fator_raio) const {
    const float raio_efetivo = raio_no_ * fator_raio;
    const float raio_sq = raio_efetivo * raio_efetivo;

    int melhor_idx = -1;
    float melhor_dist_sq = raio_sq;

    for (std::size_t i = 0; i < nos_.size(); ++i) {
        const float dx = px - nos_[i].x;
        const float dy = py - nos_[i].y;
        const float dist_sq = dx * dx + dy * dy;
        if (dist_sq <= melhor_dist_sq) {
            melhor_dist_sq = dist_sq;
            melhor_idx = static_cast<int>(i);
        }
    }
    return melhor_idx;
}

float RodaLetras::centro_x() const {
    return cx_;
}

float RodaLetras::centro_y() const {
    return cy_;
}

float RodaLetras::raio_roda() const {
    return raio_roda_;
}

float RodaLetras::raio_no() const {
    return raio_no_;
}

float RodaLetras::cursor_x() const {
    return cursor_x_;
}

float RodaLetras::cursor_y() const {
    return cursor_y_;
}

std::string RodaLetras::letras_atuais() const {
    std::vector<std::size_t> ordem(nos_.size());
    std::iota(ordem.begin(), ordem.end(), 0);
    std::sort(ordem.begin(), ordem.end(), [this](std::size_t a, std::size_t b) {
        return nos_[a].angulo_alvo < nos_[b].angulo_alvo;
    });

    std::string resultado;
    resultado.reserve(nos_.size());
    for (std::size_t idx : ordem) {
        resultado.push_back(nos_[idx].letra);
    }
    return resultado;
}

bool RodaLetras::palavra_formavel(const std::string &letras_roda, const std::string &palavra) {
    if (palavra.empty()) {
        return false;
    }

    std::array<int, 26> contagem{};
    for (char c : letras_roda) {
        const char upper = normalizar_letra_ascii(c);
        if (upper != '\0') {
            ++contagem[static_cast<std::size_t>(upper - 'A')];
        }
    }

    for (char c : palavra) {
        const char upper = normalizar_letra_ascii(c);
        if (upper == '\0') {
            return false;
        }
        const auto idx = static_cast<std::size_t>(upper - 'A');
        --contagem[idx];
        if (contagem[idx] < 0) {
            return false;
        }
    }

    return true;
}

void RodaLetras::recalcular_raio_no() {
    const std::size_t n = nos_.size();
    const float corda = (n >= 2)
        ? 2.0f * raio_roda_ * std::sin(kPi / static_cast<float>(n))
        : 2.0f * raio_roda_;
    raio_no_ = std::clamp(corda * 0.36f, kRaioNoMin, kRaioNoMax);
}

void RodaLetras::atualizar_posicoes_nos() {
    for (NoLetra &no : nos_) {
        no.x = cx_ + raio_roda_ * std::cos(no.angulo_atual);
        no.y = cy_ + raio_roda_ * std::sin(no.angulo_atual);
    }
}

void RodaLetras::adicionar_no_ao_caminho(int idx) {
    NoLetra &no = nos_[static_cast<std::size_t>(idx)];
    no.selecionado = true;
    no.ordem_selecao = static_cast<int>(caminho_.size());
    caminho_.push_back(idx);
}

}  // namespace wmletras
