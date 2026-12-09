#include "canvas2d.hpp"
#include "gui_app.hpp"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <unordered_set>

namespace {

size_t contar_cores_distintas(const std::vector<uint32_t> &pixels) {
    std::unordered_set<uint32_t> cores;
    // Amostragem esparsa + varredura para performance e cobertura
    for (size_t i = 0; i < pixels.size(); i += 7) {
        cores.insert(pixels[i]);
        if (cores.size() >= 32) {
            return cores.size();
        }
    }
    return cores.size();
}

void verificar_canvas_nao_vazio(const wmletras::Canvas2D &canvas, const char *nome_tela) {
    assert(canvas.largura() == 1120);
    assert(canvas.altura() == 740);
    const auto &px = canvas.pixels();
    assert(px.size() == static_cast<size_t>(1120 * 740));

    size_t distintas = contar_cores_distintas(px);
    if (distintas < 5) {
        std::cerr << "Falha: tela '" << nome_tela << "' com poucas cores distintas (" << distintas << ")\n";
        assert(distintas >= 5);
    }
    std::cout << "[OK] Tela " << nome_tela << " renderizada (" << distintas << "+ cores distintas)\n";
}

void testar_primitivas_canvas(bool forcar_sw) {
    wmletras::Canvas2D canvas(320, 200);
    canvas.forcar_software(forcar_sw);
    canvas.limpar(0xFF070d0au);
    canvas.retangulo_arredondado(20.0f, 20.0f, 280.0f, 160.0f, 14.0f, 0xFF0d1812u);
    canvas.retangulo_arredondado_borda(20.0f, 20.0f, 280.0f, 160.0f, 14.0f, 2.0f, 0xFF00ff88u);
    canvas.circulo_brilho_radial(160.0f, 100.0f, 10.0f, 60.0f, 0x6600e5ffu, 0x0000e5ffu);
    canvas.circulo(160.0f, 100.0f, 24.0f, 0xFF102119u);
    canvas.circulo_borda(160.0f, 100.0f, 24.0f, 2.0f, 0xFF00e5ffu);
    canvas.linha(60.0f, 100.0f, 260.0f, 100.0f, 3.0f, 0xFFffc107u);
    canvas.texto("ÁGUA CORAÇÃO INSTRUÇÕES", 36.0f, 36.0f, 16.0f, 0xFFe6fff2u, true, false);
    canvas.texto_centralizado("WMLETRAS", 160.0f, 100.0f, 14.0f, 0xFF00ff88u, true, true);

    auto t = canvas.medir_texto("PONTUAÇÃO", 16.0f, true, false);
    assert(t.largura > 10.0f && t.altura > 5.0f);
    assert(contar_cores_distintas(canvas.pixels()) >= 5);
    std::cout << "[OK] Primitivas Canvas2D (" << (forcar_sw ? "Software AA" : (canvas.usando_cairo() ? "Cairo" : "Software AA")) << ")\n";
}

}  // namespace

int main() {
    testar_primitivas_canvas(false);
    testar_primitivas_canvas(true);

    wmletras::GuiApp app;
    wmletras::Canvas2D canvas(1120, 740);

    app.definir_tela_para_teste(wmletras::TelaGui::BoasVindas);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "BoasVindas");

    app.definir_tela_para_teste(wmletras::TelaGui::MenuPrincipal);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "MenuPrincipal");

    app.preparar_demo_visual();
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "Jogando (Demo com arrasto)");

    const char *ppm_tmp = "/tmp/wmletras_test_gui_demo.ppm";
    assert(canvas.salvar_ppm(ppm_tmp));
    {
        std::ifstream f(ppm_tmp, std::ios::binary | std::ios::ate);
        assert(f.is_open());
        assert(f.tellg() > 1120 * 740 * 3);
    }
    std::remove(ppm_tmp);

    app.definir_tela_para_teste(wmletras::TelaGui::ConceitosAPC);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "ConceitosAPC");

    app.definir_tela_para_teste(wmletras::TelaGui::AlgoritmosPassoAPasso);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "AlgoritmosPassoAPasso");

    app.definir_tela_para_teste(wmletras::TelaGui::Ranking);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "Ranking");

    app.definir_tela_para_teste(wmletras::TelaGui::Instrucoes);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "Instrucoes");

    app.definir_tela_para_teste(wmletras::TelaGui::Configuracoes);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "Configuracoes");

    app.definir_tela_para_teste(wmletras::TelaGui::EasterEgg);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "EasterEgg");

    app.definir_tela_para_teste(wmletras::TelaGui::FaseConcluida);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "FaseConcluida");

    app.definir_tela_para_teste(wmletras::TelaGui::Vitoria);
    app.renderizar_offscreen(canvas);
    verificar_canvas_nao_vazio(canvas, "Vitoria");

    std::cout << "Todos os testes de renderizacao GUI passaram com sucesso!\n";
    return 0;
}
