#ifndef WMLETRAS_CANVAS2D_HPP
#define WMLETRAS_CANVAS2D_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace wmletras {

struct TamanhoTexto {
    float largura = 0.0f;
    float altura = 0.0f;
};

/**
 * @brief Canvas 2D com framebuffer ARGB32, backend Cairo via dlopen e fallback software AA.
 */
class Canvas2D {
public:
    Canvas2D();
    Canvas2D(int largura, int altura);
    ~Canvas2D();

    Canvas2D(const Canvas2D &) = delete;
    Canvas2D &operator=(const Canvas2D &) = delete;

    void redimensionar(int w, int h);
    void forcar_software(bool ativar);

    int largura() const;
    int altura() const;
    bool usando_cairo() const;

    const std::vector<uint32_t> &pixels() const;
    uint32_t *dados_mutaveis();
    void sincronizar() const;

    void limpar(uint32_t argb);

    void retangulo_arredondado(float x, float y, float w, float h, float r, uint32_t argb);
    void retangulo_arredondado_borda(float x, float y, float w, float h, float r,
                                     float espessura, uint32_t argb);

    void circulo(float cx, float cy, float r, uint32_t argb);
    void circulo_borda(float cx, float cy, float r, float espessura, uint32_t argb);
    void circulo_brilho_radial(float cx, float cy, float r_interno, float r_externo,
                               uint32_t argb_centro, uint32_t argb_borda);

    void linha(float x1, float y1, float x2, float y2, float espessura, uint32_t argb);

    void texto(const std::string &txt, float x, float y, float tamanho_px,
               uint32_t argb, bool negrito = false, bool mono = false);
    void texto_centralizado(const std::string &txt, float cx, float cy, float tamanho_px,
                            uint32_t argb, bool negrito = false, bool mono = false);
    TamanhoTexto medir_texto(const std::string &txt, float tamanho_px,
                             bool negrito = false, bool mono = false) const;

    bool salvar_ppm(const std::string &caminho) const;

private:
    struct CairoImpl;

    int largura_ = 0;
    int altura_ = 0;
    bool modo_software_forcado_ = false;
    std::vector<uint32_t> pixels_;
    CairoImpl *cairo_ = nullptr;

    void inicializar_cairo();
    void liberar_cairo();
    void recriar_superficie_cairo();

    void misturar_pixel(int x, int y, uint32_t argb, float cobertura);
    void desenhar_retangulo_arredondado_sw(float x, float y, float w, float h, float r,
                                           float espessura, bool preenchido, uint32_t argb);
    void desenhar_texto_sw(const std::string &txt, float x, float y, float tamanho_px,
                           uint32_t argb, bool negrito, bool mono);
};

}  // namespace wmletras

#endif  // WMLETRAS_CANVAS2D_HPP
