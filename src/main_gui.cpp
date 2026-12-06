#include "canvas2d.hpp"
#include "gui_app.hpp"

#include <cstring>
#include <iostream>
#include <string>

int main(int argc, char **argv) {
    wmletras::GuiApp app;

    if (argc >= 2 && std::strcmp(argv[1], "--headless-demo") == 0) {
        if (argc < 3 || std::strlen(argv[2]) == 0) {
            std::cerr << "Uso: " << argv[0] << " --headless-demo <caminho.ppm>\n";
            return 1;
        }
        std::string caminho_ppm = argv[2];
        app.preparar_demo_visual();
        wmletras::Canvas2D canvas(1120, 740);
        app.renderizar_offscreen(canvas);
        if (!canvas.salvar_ppm(caminho_ppm)) {
            std::cerr << "Erro ao salvar PPM em: " << caminho_ppm << "\n";
            return 1;
        }
        return 0;
    }

    return app.executar();
}
