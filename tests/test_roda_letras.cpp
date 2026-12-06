#include "roda_letras.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr float kPi = 3.14159265358979323846f;

bool approx_equal(float a, float b, float eps = 1e-3f) {
    return std::abs(a - b) <= eps;
}

float distancia(float x1, float y1, float x2, float y2) {
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    return std::sqrt(dx * dx + dy * dy);
}

void test_geometria_equidistante_e_sem_sobreposicao() {
    wmletras::RodaLetras roda(42u);
    const float cx = 400.0f;
    const float cy = 300.0f;
    const float raio_roda = 140.0f;
    roda.configurar_geometria(cx, cy, raio_roda);

    assert(approx_equal(roda.centro_x(), cx));
    assert(approx_equal(roda.centro_y(), cy));
    assert(approx_equal(roda.raio_roda(), raio_roda));

    // Testa de 3 a 12 letras
    const std::string alfabeto = "ABCDEFGHIJKL";
    for (std::size_t n = 3; n <= 12; ++n) {
        const std::string letras = alfabeto.substr(0, n);
        roda.definir_letras(letras, false);
        const auto &nos = roda.nos();
        assert(nos.size() == n);
        assert(roda.letras_atuais() == letras);
        assert(roda.raio_no() >= 18.0f && roda.raio_no() <= 34.0f);

        // Verifica ângulo inicial no topo (-pi/2) e distância ao centro
        assert(approx_equal(nos[0].angulo_atual, -kPi * 0.5f));
        assert(approx_equal(nos[0].x, cx));
        assert(approx_equal(nos[0].y, cy - raio_roda));

        const float dist_adjacente_esperada =
            2.0f * raio_roda * std::sin(kPi / static_cast<float>(n));

        for (std::size_t i = 0; i < n; ++i) {
            assert(nos[i].id == static_cast<int>(i));
            assert(!nos[i].selecionado);
            assert(nos[i].ordem_selecao == -1);
            assert(approx_equal(distancia(nos[i].x, nos[i].y, cx, cy), raio_roda));

            const std::size_t prox = (i + 1) % n;
            const float dist_adj = distancia(nos[i].x, nos[i].y, nos[prox].x, nos[prox].y);
            assert(approx_equal(dist_adj, dist_adjacente_esperada, 1e-2f));
            // Sem sobreposição entre nós adjacentes
            assert(dist_adj >= 2.0f * roda.raio_no() - 1e-3f);
        }
    }

    // Filtra não-letras, converte para maiúsculas e limita a 12 nós
    roda.definir_letras("a1b2c3d4e5f6g7h8i9j0klmnop", false);
    assert(roda.nos().size() == 12);
    assert(roda.letras_atuais() == "ABCDEFGHIJKL");
}

void test_embaralhar_e_animacao_suave() {
    wmletras::RodaLetras roda(123u);
    roda.configurar_geometria(200.0f, 200.0f, 120.0f);
    roda.definir_letras("ABCDE", false);

    assert(roda.letras_atuais() == "ABCDE");
    const std::string antes = roda.letras_atuais();

    // Inicia um caminho parcial para confirmar que embaralhar limpa o caminho
    assert(roda.adicionar_letra_teclado('A'));
    assert(roda.palavra_atual() == "A");

    roda.embaralhar();
    assert(roda.palavra_atual().empty());
    const std::string depois = roda.letras_atuais();
    assert(depois != antes);
    assert(wmletras::RodaLetras::palavra_formavel(depois, antes));

    // Deve haver pelo menos um nó com angulo_atual != angulo_alvo para animar
    bool algum_diferente = false;
    for (const auto &no : roda.nos()) {
        if (!approx_equal(no.angulo_atual, no.angulo_alvo, 1e-3f)) {
            algum_diferente = true;
            break;
        }
    }
    assert(algum_diferente);

    // Animação suave aproxima do alvo
    roda.atualizar_animacao(0.05f);
    for (const auto &no : roda.nos()) {
        assert(approx_equal(distancia(no.x, no.y, 200.0f, 200.0f), 120.0f));
    }

    for (int i = 0; i < 60; ++i) {
        roda.atualizar_animacao(1.0f / 60.0f);
    }
    for (const auto &no : roda.nos()) {
        assert(approx_equal(no.angulo_atual, no.angulo_alvo, 1e-2f));
    }

    // Snap imediato
    roda.embaralhar();
    roda.finalizar_animacao();
    for (const auto &no : roda.nos()) {
        assert(approx_equal(no.angulo_atual, no.angulo_alvo, 1e-6f));
        assert(approx_equal(no.x, 200.0f + 120.0f * std::cos(no.angulo_alvo)));
        assert(approx_equal(no.y, 200.0f + 120.0f * std::sin(no.angulo_alvo)));
    }
}

void test_arrasto_sequencial_bloqueio_reuso_e_repetidas() {
    wmletras::RodaLetras roda(77u);
    roda.configurar_geometria(300.0f, 300.0f, 130.0f);
    // RAAUG -> AGUA (letras repetidas em nós distintos)
    roda.definir_letras("RAAUG", false);
    const auto &nos = roda.nos();
    assert(nos.size() == 5);

    // Arrasto fora de qualquer nó falha
    assert(!roda.iniciar_arrasto(300.0f, 300.0f));
    assert(!roda.esta_arrastando());

    // Índices: 0='R', 1='A', 2='A', 3='U', 4='G'
    // Formar "AGUA" usando nó 1 ('A'), nó 4 ('G'), nó 3 ('U'), nó 2 ('A')
    assert(roda.iniciar_arrasto(nos[1].x, nos[1].y));
    assert(roda.esta_arrastando());
    assert(roda.palavra_atual() == "A");

    // Tentar reutilizar o próprio nó 1 não altera caminho
    assert(!roda.atualizar_arrasto(nos[1].x + 2.0f, nos[1].y));
    assert(roda.palavra_atual() == "A");

    // Nó 4 ('G')
    assert(roda.atualizar_arrasto(nos[4].x, nos[4].y));
    assert(roda.palavra_atual() == "AG");

    // Nó 3 ('U')
    assert(roda.atualizar_arrasto(nos[3].x, nos[3].y));
    assert(roda.palavra_atual() == "AGU");

    // Tentar reutilizar nó 1 (já visitado e não é o penúltimo) deve ser bloqueado
    assert(!roda.atualizar_arrasto(nos[1].x, nos[1].y));
    assert(roda.palavra_atual() == "AGU");

    // Nó 2 (outro 'A') é permitido
    assert(roda.atualizar_arrasto(nos[2].x, nos[2].y));
    assert(roda.palavra_atual() == "AGUA");
    assert(nos[1].ordem_selecao == 0);
    assert(nos[4].ordem_selecao == 1);
    assert(nos[3].ordem_selecao == 2);
    assert(nos[2].ordem_selecao == 3);

    const std::string formada = roda.finalizar_arrasto();
    assert(formada == "AGUA");
    assert(!roda.esta_arrastando());
    assert(roda.palavra_atual().empty());
    assert(roda.caminho_indices().empty());
    for (const auto &no : nos) {
        assert(!no.selecionado);
        assert(no.ordem_selecao == -1);
    }
}

void test_backtrack_e_segmentos_cursor() {
    wmletras::RodaLetras roda(99u);
    roda.configurar_geometria(250.0f, 250.0f, 120.0f);
    roda.definir_letras("CASA", false);
    const auto &nos = roda.nos();

    // 0='C', 1='A', 2='S', 3='A'
    assert(roda.iniciar_arrasto(nos[0].x, nos[0].y));
    assert(roda.atualizar_arrasto(nos[1].x, nos[1].y));
    assert(roda.atualizar_arrasto(nos[2].x, nos[2].y));
    assert(roda.palavra_atual() == "CAS");

    // Move o cursor para um ponto vazio para verificar segmento elástico
    assert(!roda.atualizar_arrasto(250.0f, 250.0f));
    assert(approx_equal(roda.cursor_x(), 250.0f));
    assert(approx_equal(roda.cursor_y(), 250.0f));

    auto segs = roda.segmentos();
    assert(segs.size() == 3);
    assert(!segs[0].ativo_cursor);
    assert(approx_equal(segs[0].x1, nos[0].x) && approx_equal(segs[0].y1, nos[0].y));
    assert(approx_equal(segs[0].x2, nos[1].x) && approx_equal(segs[0].y2, nos[1].y));

    assert(!segs[1].ativo_cursor);
    assert(approx_equal(segs[1].x1, nos[1].x) && approx_equal(segs[1].y1, nos[1].y));
    assert(approx_equal(segs[1].x2, nos[2].x) && approx_equal(segs[1].y2, nos[2].y));

    assert(segs[2].ativo_cursor);
    assert(approx_equal(segs[2].x1, nos[2].x) && approx_equal(segs[2].y1, nos[2].y));
    assert(approx_equal(segs[2].x2, 250.0f) && approx_equal(segs[2].y2, 250.0f));

    // Backtrack ao retornar ao penúltimo nó (nos[1])
    assert(roda.atualizar_arrasto(nos[1].x, nos[1].y));
    assert(roda.palavra_atual() == "CA");
    assert(!nos[2].selecionado);
    assert(nos[2].ordem_selecao == -1);
    assert(roda.caminho_indices().size() == 2);

    // Avança agora para o nó 3 ('A')
    assert(roda.atualizar_arrasto(nos[3].x, nos[3].y));
    assert(roda.palavra_atual() == "CAA");
    assert(roda.finalizar_arrasto() == "CAA");
}

void test_teclado_e_palavra_formavel() {
    wmletras::RodaLetras roda(11u);
    roda.configurar_geometria(100.0f, 100.0f, 100.0f);
    roda.definir_letras("RAAUG", false);

    assert(roda.adicionar_letra_teclado('a'));
    assert(roda.adicionar_letra_teclado('g'));
    assert(roda.adicionar_letra_teclado('u'));
    assert(roda.adicionar_letra_teclado('a'));
    // Não há um terceiro 'A'
    assert(!roda.adicionar_letra_teclado('a'));
    // Caractere inválido
    assert(!roda.adicionar_letra_teclado('1'));
    assert(roda.palavra_atual() == "AGUA");

    // Segmentos no modo teclado não têm cursor ativo
    const auto segs = roda.segmentos();
    assert(segs.size() == 3);
    for (const auto &seg : segs) {
        assert(!seg.ativo_cursor);
    }

    // Backspace
    assert(roda.remover_ultima_letra());
    assert(roda.palavra_atual() == "AGU");
    assert(roda.adicionar_letra_teclado('R'));
    assert(roda.palavra_atual() == "AGUR");

    assert(roda.confirmar_caminho() == "AGUR");
    assert(roda.palavra_atual().empty());
    assert(!roda.remover_ultima_letra());

    // palavra_formavel
    assert(wmletras::RodaLetras::palavra_formavel("RAAUG", "AGUA"));
    assert(wmletras::RodaLetras::palavra_formavel("raaug", "agua"));
    assert(wmletras::RodaLetras::palavra_formavel("RAAUG", "RUA"));
    assert(!wmletras::RodaLetras::palavra_formavel("RAAUG", "AGUAA"));
    assert(!wmletras::RodaLetras::palavra_formavel("RAAUG", "CASA"));
    assert(!wmletras::RodaLetras::palavra_formavel("RAAUG", ""));
    assert(!wmletras::RodaLetras::palavra_formavel("RAAUG", "AG1"));
}

}  // namespace

int main() {
    test_geometria_equidistante_e_sem_sobreposicao();
    test_embaralhar_e_animacao_suave();
    test_arrasto_sequencial_bloqueio_reuso_e_repetidas();
    test_backtrack_e_segmentos_cursor();
    test_teclado_e_palavra_formavel();

    std::cout << "Todos os testes de RodaLetras passaram com sucesso!\n";
    return 0;
}
