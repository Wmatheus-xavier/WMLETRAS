#include "canvas2d.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <dlfcn.h>
#include <fstream>

namespace wmletras {

namespace {

constexpr double kPi = 3.14159265358979323846;

constexpr int kCairoFormatArgb32 = 0;
constexpr int kCairoOperatorSource = 1;
constexpr int kCairoOperatorOver = 2;
constexpr int kCairoFontSlantNormal = 0;
constexpr int kCairoFontWeightNormal = 0;
constexpr int kCairoFontWeightBold = 1;
constexpr int kCairoLineCapRound = 1;
constexpr int kCairoLineJoinRound = 1;

struct cairo_surface_t;
struct cairo_t;
struct cairo_pattern_t;

struct cairo_text_extents_t {
    double x_bearing;
    double y_bearing;
    double width;
    double height;
    double x_advance;
    double y_advance;
};

struct cairo_font_extents_t {
    double ascent;
    double descent;
    double height;
    double max_x_advance;
    double max_y_advance;
};

template <typename Fn>
bool carregar_simbolo(void *lib, const char *nome, Fn &out) {
    void *sym = dlsym(lib, nome);
    if (!sym) {
        return false;
    }
    std::memcpy(&out, &sym, sizeof(out));
    return true;
}

inline void extrair_rgba(uint32_t argb, double &r, double &g, double &b, double &a) {
    a = static_cast<double>((argb >> 24) & 0xFFu) / 255.0;
    r = static_cast<double>((argb >> 16) & 0xFFu) / 255.0;
    g = static_cast<double>((argb >> 8) & 0xFFu) / 255.0;
    b = static_cast<double>(argb & 0xFFu) / 255.0;
}

inline float clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

inline uint32_t interpolar_argb(uint32_t c0, uint32_t c1, float t) {
    t = clamp01(t);
    auto lerp_byte = [t](uint32_t a, uint32_t b) -> uint32_t {
        float fa = static_cast<float>(a);
        float fb = static_cast<float>(b);
        return static_cast<uint32_t>(std::lround(fa + (fb - fa) * t)) & 0xFFu;
    };
    uint32_t a = lerp_byte((c0 >> 24) & 0xFFu, (c1 >> 24) & 0xFFu);
    uint32_t r = lerp_byte((c0 >> 16) & 0xFFu, (c1 >> 16) & 0xFFu);
    uint32_t g = lerp_byte((c0 >> 8) & 0xFFu, (c1 >> 8) & 0xFFu);
    uint32_t b = lerp_byte(c0 & 0xFFu, c1 & 0xFFu);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

// Decodifica próximo codepoint UTF-8 e avança índice.
uint32_t proximo_codepoint_utf8(const std::string &s, size_t &idx) {
    if (idx >= s.size()) {
        return 0;
    }
    uint8_t b0 = static_cast<uint8_t>(s[idx++]);
    if (b0 < 0x80u) {
        return b0;
    }
    if ((b0 & 0xE0u) == 0xC0u && idx < s.size()) {
        uint8_t b1 = static_cast<uint8_t>(s[idx++]);
        return ((static_cast<uint32_t>(b0 & 0x1Fu)) << 6) | (b1 & 0x3Fu);
    }
    if ((b0 & 0xF0u) == 0xE0u && idx + 1 < s.size()) {
        uint8_t b1 = static_cast<uint8_t>(s[idx++]);
        uint8_t b2 = static_cast<uint8_t>(s[idx++]);
        return ((static_cast<uint32_t>(b0 & 0x0Fu)) << 12) |
               ((static_cast<uint32_t>(b1 & 0x3Fu)) << 6) |
               (b2 & 0x3Fu);
    }
    if ((b0 & 0xF8u) == 0xF0u && idx + 2 < s.size()) {
        uint8_t b1 = static_cast<uint8_t>(s[idx++]);
        uint8_t b2 = static_cast<uint8_t>(s[idx++]);
        uint8_t b3 = static_cast<uint8_t>(s[idx++]);
        return ((static_cast<uint32_t>(b0 & 0x07u)) << 18) |
               ((static_cast<uint32_t>(b1 & 0x3Fu)) << 12) |
               ((static_cast<uint32_t>(b2 & 0x3Fu)) << 6) |
               (b3 & 0x3Fu);
    }
    return '?';
}

// Fonte bitmap 5x7 compacta (5 colunas x 7 linhas, bit 0 = topo).
struct Glifo5x7 {
    uint8_t cols[5];
};

Glifo5x7 obter_glifo_ascii(char ch) {
    unsigned char uc = static_cast<unsigned char>(ch);
    if (uc >= 'a' && uc <= 'z') {
        uc = static_cast<unsigned char>(uc - 'a' + 'A');
    }
    switch (uc) {
        case ' ': return {{0x00, 0x00, 0x00, 0x00, 0x00}};
        case '!': return {{0x00, 0x00, 0x5F, 0x00, 0x00}};
        case '"': return {{0x00, 0x07, 0x00, 0x07, 0x00}};
        case '#': return {{0x14, 0x7F, 0x14, 0x7F, 0x14}};
        case '%': return {{0x23, 0x13, 0x08, 0x64, 0x62}};
        case '&': return {{0x36, 0x49, 0x55, 0x22, 0x50}};
        case '\'': return {{0x00, 0x05, 0x03, 0x00, 0x00}};
        case '(': return {{0x00, 0x1C, 0x22, 0x41, 0x00}};
        case ')': return {{0x00, 0x41, 0x22, 0x1C, 0x00}};
        case '*': return {{0x14, 0x08, 0x3E, 0x08, 0x14}};
        case '+': return {{0x08, 0x08, 0x3E, 0x08, 0x08}};
        case ',': return {{0x00, 0x50, 0x30, 0x00, 0x00}};
        case '-': return {{0x08, 0x08, 0x08, 0x08, 0x08}};
        case '.': return {{0x00, 0x60, 0x60, 0x00, 0x00}};
        case '/': return {{0x20, 0x10, 0x08, 0x04, 0x02}};
        case '0': return {{0x3E, 0x51, 0x49, 0x45, 0x3E}};
        case '1': return {{0x00, 0x42, 0x7F, 0x40, 0x00}};
        case '2': return {{0x42, 0x61, 0x51, 0x49, 0x46}};
        case '3': return {{0x21, 0x41, 0x45, 0x4B, 0x31}};
        case '4': return {{0x18, 0x14, 0x12, 0x7F, 0x10}};
        case '5': return {{0x27, 0x45, 0x45, 0x45, 0x39}};
        case '6': return {{0x3C, 0x4A, 0x49, 0x49, 0x30}};
        case '7': return {{0x01, 0x71, 0x09, 0x05, 0x03}};
        case '8': return {{0x36, 0x49, 0x49, 0x49, 0x36}};
        case '9': return {{0x06, 0x49, 0x49, 0x29, 0x1E}};
        case ':': return {{0x00, 0x36, 0x36, 0x00, 0x00}};
        case ';': return {{0x00, 0x56, 0x36, 0x00, 0x00}};
        case '<': return {{0x08, 0x14, 0x22, 0x41, 0x00}};
        case '=': return {{0x14, 0x14, 0x14, 0x14, 0x14}};
        case '>': return {{0x00, 0x41, 0x22, 0x14, 0x08}};
        case '?': return {{0x02, 0x01, 0x51, 0x09, 0x06}};
        case 'A': return {{0x7E, 0x11, 0x11, 0x11, 0x7E}};
        case 'B': return {{0x7F, 0x49, 0x49, 0x49, 0x36}};
        case 'C': return {{0x3E, 0x41, 0x41, 0x41, 0x22}};
        case 'D': return {{0x7F, 0x41, 0x41, 0x22, 0x1C}};
        case 'E': return {{0x7F, 0x49, 0x49, 0x49, 0x41}};
        case 'F': return {{0x7F, 0x09, 0x09, 0x09, 0x01}};
        case 'G': return {{0x3E, 0x41, 0x49, 0x49, 0x7A}};
        case 'H': return {{0x7F, 0x08, 0x08, 0x08, 0x7F}};
        case 'I': return {{0x00, 0x41, 0x7F, 0x41, 0x00}};
        case 'J': return {{0x20, 0x40, 0x41, 0x3F, 0x01}};
        case 'K': return {{0x7F, 0x08, 0x14, 0x22, 0x41}};
        case 'L': return {{0x7F, 0x40, 0x40, 0x40, 0x40}};
        case 'M': return {{0x7F, 0x02, 0x0C, 0x02, 0x7F}};
        case 'N': return {{0x7F, 0x04, 0x08, 0x10, 0x7F}};
        case 'O': return {{0x3E, 0x41, 0x41, 0x41, 0x3E}};
        case 'P': return {{0x7F, 0x09, 0x09, 0x09, 0x06}};
        case 'Q': return {{0x3E, 0x41, 0x51, 0x21, 0x5E}};
        case 'R': return {{0x7F, 0x09, 0x19, 0x29, 0x46}};
        case 'S': return {{0x46, 0x49, 0x49, 0x49, 0x31}};
        case 'T': return {{0x01, 0x01, 0x7F, 0x01, 0x01}};
        case 'U': return {{0x3F, 0x40, 0x40, 0x40, 0x3F}};
        case 'V': return {{0x1F, 0x20, 0x40, 0x20, 0x1F}};
        case 'W': return {{0x3F, 0x40, 0x38, 0x40, 0x3F}};
        case 'X': return {{0x63, 0x14, 0x08, 0x14, 0x63}};
        case 'Y': return {{0x07, 0x08, 0x70, 0x08, 0x07}};
        case 'Z': return {{0x61, 0x51, 0x49, 0x45, 0x43}};
        case '[': return {{0x00, 0x7F, 0x41, 0x41, 0x00}};
        case ']': return {{0x00, 0x41, 0x41, 0x7F, 0x00}};
        case '_': return {{0x40, 0x40, 0x40, 0x40, 0x40}};
        default: return {{0x3E, 0x45, 0x49, 0x45, 0x3E}};
    }
}

char mapear_codepoint_para_base(uint32_t cp) {
    if (cp < 0x80u) {
        return static_cast<char>(cp);
    }
    switch (cp) {
        case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x00C4:
        case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3: case 0x00E4:
            return 'A';
        case 0x00C7: case 0x00E7:
            return 'C';
        case 0x00C8: case 0x00C9: case 0x00CA: case 0x00CB:
        case 0x00E8: case 0x00E9: case 0x00EA: case 0x00EB:
            return 'E';
        case 0x00CC: case 0x00CD: case 0x00CE: case 0x00CF:
        case 0x00EC: case 0x00ED: case 0x00EE: case 0x00EF:
            return 'I';
        case 0x00D1: case 0x00F1:
            return 'N';
        case 0x00D2: case 0x00D3: case 0x00D4: case 0x00D5: case 0x00D6:
        case 0x00F2: case 0x00F3: case 0x00F4: case 0x00F5: case 0x00F6:
            return 'O';
        case 0x00D9: case 0x00DA: case 0x00DB: case 0x00DC:
        case 0x00F9: case 0x00FA: case 0x00FB: case 0x00FC:
            return 'U';
        case 0x2013: case 0x2014:
            return '-';
        case 0x2022:
            return '*';
        default:
            return '?';
    }
}

}  // namespace

struct Canvas2D::CairoImpl {
    void *lib = nullptr;
    bool disponivel = false;
    cairo_surface_t *surface = nullptr;
    cairo_t *cr = nullptr;

    cairo_surface_t *(*image_surface_create_for_data)(unsigned char *, int, int, int, int) = nullptr;
    void (*surface_destroy)(cairo_surface_t *) = nullptr;
    void (*surface_flush)(cairo_surface_t *) = nullptr;
    cairo_t *(*create)(cairo_surface_t *) = nullptr;
    void (*destroy)(cairo_t *) = nullptr;
    void (*set_source_rgba)(cairo_t *, double, double, double, double) = nullptr;
    void (*set_operator)(cairo_t *, int) = nullptr;
    void (*paint)(cairo_t *) = nullptr;
    void (*set_line_width)(cairo_t *, double) = nullptr;
    void (*set_line_cap)(cairo_t *, int) = nullptr;
    void (*set_line_join)(cairo_t *, int) = nullptr;
    void (*new_path)(cairo_t *) = nullptr;
    void (*move_to)(cairo_t *, double, double) = nullptr;
    void (*line_to)(cairo_t *, double, double) = nullptr;
    void (*arc)(cairo_t *, double, double, double, double, double) = nullptr;
    void (*close_path)(cairo_t *) = nullptr;
    void (*fill)(cairo_t *) = nullptr;
    void (*stroke)(cairo_t *) = nullptr;
    cairo_pattern_t *(*pattern_create_radial)(double, double, double, double, double, double) = nullptr;
    void (*pattern_add_color_stop_rgba)(cairo_pattern_t *, double, double, double, double, double) = nullptr;
    void (*set_source)(cairo_t *, cairo_pattern_t *) = nullptr;
    void (*pattern_destroy)(cairo_pattern_t *) = nullptr;
    void (*select_font_face)(cairo_t *, const char *, int, int) = nullptr;
    void (*set_font_size)(cairo_t *, double) = nullptr;
    void (*show_text)(cairo_t *, const char *) = nullptr;
    void (*text_extents)(cairo_t *, const char *, cairo_text_extents_t *) = nullptr;
    void (*font_extents)(cairo_t *, cairo_font_extents_t *) = nullptr;

    void definir_cor(uint32_t argb) const {
        double r = 0.0, g = 0.0, b = 0.0, a = 0.0;
        extrair_rgba(argb, r, g, b, a);
        set_source_rgba(cr, r, g, b, a);
    }

    void caminho_retangulo_arredondado(double x, double y, double w, double h, double r) const {
        double max_r = std::min(w, h) * 0.5;
        if (r > max_r) r = max_r;
        if (r < 0.0) r = 0.0;
        new_path(cr);
        arc(cr, x + w - r, y + r, r, -kPi * 0.5, 0.0);
        arc(cr, x + w - r, y + h - r, r, 0.0, kPi * 0.5);
        arc(cr, x + r, y + h - r, r, kPi * 0.5, kPi);
        arc(cr, x + r, y + r, r, kPi, kPi * 1.5);
        close_path(cr);
    }
};

Canvas2D::Canvas2D() : cairo_(new CairoImpl()) {
    inicializar_cairo();
}

Canvas2D::Canvas2D(int largura, int altura) : cairo_(new CairoImpl()) {
    inicializar_cairo();
    redimensionar(largura, altura);
}

Canvas2D::~Canvas2D() {
    liberar_cairo();
    delete cairo_;
    cairo_ = nullptr;
}

void Canvas2D::inicializar_cairo() {
    cairo_->lib = dlopen("libcairo.so.2", RTLD_LAZY);
    if (!cairo_->lib) {
        return;
    }
    bool ok = true;
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_image_surface_create_for_data",
                                cairo_->image_surface_create_for_data);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_surface_destroy", cairo_->surface_destroy);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_surface_flush", cairo_->surface_flush);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_create", cairo_->create);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_destroy", cairo_->destroy);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_source_rgba", cairo_->set_source_rgba);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_operator", cairo_->set_operator);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_paint", cairo_->paint);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_line_width", cairo_->set_line_width);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_line_cap", cairo_->set_line_cap);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_line_join", cairo_->set_line_join);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_new_path", cairo_->new_path);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_move_to", cairo_->move_to);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_line_to", cairo_->line_to);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_arc", cairo_->arc);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_close_path", cairo_->close_path);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_fill", cairo_->fill);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_stroke", cairo_->stroke);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_pattern_create_radial",
                                cairo_->pattern_create_radial);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_pattern_add_color_stop_rgba",
                                cairo_->pattern_add_color_stop_rgba);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_source", cairo_->set_source);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_pattern_destroy", cairo_->pattern_destroy);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_select_font_face", cairo_->select_font_face);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_set_font_size", cairo_->set_font_size);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_show_text", cairo_->show_text);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_text_extents", cairo_->text_extents);
    ok = ok && carregar_simbolo(cairo_->lib, "cairo_font_extents", cairo_->font_extents);

    if (!ok) {
        dlclose(cairo_->lib);
        cairo_->lib = nullptr;
        return;
    }
    cairo_->disponivel = true;
}

void Canvas2D::liberar_cairo() {
    if (!cairo_) return;
    if (cairo_->cr) {
        cairo_->destroy(cairo_->cr);
        cairo_->cr = nullptr;
    }
    if (cairo_->surface) {
        cairo_->surface_destroy(cairo_->surface);
        cairo_->surface = nullptr;
    }
    if (cairo_->lib) {
        dlclose(cairo_->lib);
        cairo_->lib = nullptr;
    }
    cairo_->disponivel = false;
}

void Canvas2D::recriar_superficie_cairo() {
    if (!cairo_->disponivel) return;
    if (cairo_->cr) {
        cairo_->destroy(cairo_->cr);
        cairo_->cr = nullptr;
    }
    if (cairo_->surface) {
        cairo_->surface_destroy(cairo_->surface);
        cairo_->surface = nullptr;
    }
    if (largura_ <= 0 || altura_ <= 0 || pixels_.empty()) {
        return;
    }
    cairo_->surface = cairo_->image_surface_create_for_data(
        reinterpret_cast<unsigned char *>(pixels_.data()),
        kCairoFormatArgb32,
        largura_,
        altura_,
        largura_ * 4);
    if (cairo_->surface) {
        cairo_->cr = cairo_->create(cairo_->surface);
        if (cairo_->cr) {
            cairo_->set_line_cap(cairo_->cr, kCairoLineCapRound);
            cairo_->set_line_join(cairo_->cr, kCairoLineJoinRound);
        }
    }
}

void Canvas2D::redimensionar(int w, int h) {
    if (w <= 0 || h <= 0) {
        largura_ = 0;
        altura_ = 0;
        pixels_.clear();
        recriar_superficie_cairo();
        return;
    }
    if (w == largura_ && h == altura_ && !pixels_.empty()) {
        return;
    }
    largura_ = w;
    altura_ = h;
    pixels_.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0xFF000000u);
    recriar_superficie_cairo();
}

void Canvas2D::forcar_software(bool ativar) {
    modo_software_forcado_ = ativar;
}

int Canvas2D::largura() const { return largura_; }
int Canvas2D::altura() const { return altura_; }
bool Canvas2D::usando_cairo() const {
    return !modo_software_forcado_ && cairo_ && cairo_->disponivel && cairo_->cr != nullptr;
}

const std::vector<uint32_t> &Canvas2D::pixels() const {
    sincronizar();
    return pixels_;
}

uint32_t *Canvas2D::dados_mutaveis() {
    sincronizar();
    return pixels_.data();
}

void Canvas2D::sincronizar() const {
    if (cairo_ && cairo_->disponivel && cairo_->surface) {
        cairo_->surface_flush(cairo_->surface);
    }
}

void Canvas2D::limpar(uint32_t argb) {
    if (largura_ <= 0 || altura_ <= 0) return;
    if (usando_cairo()) {
        cairo_->set_operator(cairo_->cr, kCairoOperatorSource);
        cairo_->definir_cor(argb);
        cairo_->paint(cairo_->cr);
        cairo_->set_operator(cairo_->cr, kCairoOperatorOver);
        return;
    }
    std::fill(pixels_.begin(), pixels_.end(), argb);
}

void Canvas2D::misturar_pixel(int x, int y, uint32_t argb, float cobertura) {
    if (x < 0 || y < 0 || x >= largura_ || y >= altura_) return;
    if (cobertura <= 0.0f) return;
    float src_a = static_cast<float>((argb >> 24) & 0xFFu) / 255.0f * clamp01(cobertura);
    if (src_a <= 0.0f) return;
    uint32_t &dst = pixels_[static_cast<size_t>(y) * static_cast<size_t>(largura_) + static_cast<size_t>(x)];
    if (src_a >= 0.999f) {
        dst = (0xFFu << 24) | (argb & 0x00FFFFFFu);
        return;
    }
    float inv_a = 1.0f - src_a;
    float sr = static_cast<float>((argb >> 16) & 0xFFu);
    float sg = static_cast<float>((argb >> 8) & 0xFFu);
    float sb = static_cast<float>(argb & 0xFFu);

    float dr = static_cast<float>((dst >> 16) & 0xFFu);
    float dg = static_cast<float>((dst >> 8) & 0xFFu);
    float db = static_cast<float>(dst & 0xFFu);

    uint32_t rr = static_cast<uint32_t>(std::lround(sr * src_a + dr * inv_a)) & 0xFFu;
    uint32_t gg = static_cast<uint32_t>(std::lround(sg * src_a + dg * inv_a)) & 0xFFu;
    uint32_t bb = static_cast<uint32_t>(std::lround(sb * src_a + db * inv_a)) & 0xFFu;
    dst = (0xFFu << 24) | (rr << 16) | (gg << 8) | bb;
}

void Canvas2D::desenhar_retangulo_arredondado_sw(float x, float y, float w, float h, float r,
                                                 float espessura, bool preenchido, uint32_t argb) {
    if (w <= 0.0f || h <= 0.0f) return;
    float max_r = std::min(w, h) * 0.5f;
    r = std::max(0.0f, std::min(r, max_r));

    float cx = x + w * 0.5f;
    float cy = y + h * 0.5f;
    float bx = w * 0.5f - r;
    float by = h * 0.5f - r;

    float margem = preenchido ? 1.5f : (espessura * 0.5f + 1.5f);
    int x0 = std::max(0, static_cast<int>(std::floor(x - margem)));
    int y0 = std::max(0, static_cast<int>(std::floor(y - margem)));
    int x1 = std::min(largura_ - 1, static_cast<int>(std::ceil(x + w + margem)));
    int y1 = std::min(altura_ - 1, static_cast<int>(std::ceil(y + h + margem)));

    float meia_esp = espessura * 0.5f;
    for (int py = y0; py <= y1; ++py) {
        float dy = std::abs(static_cast<float>(py) + 0.5f - cy) - by;
        float qy = std::max(dy, 0.0f);
        for (int px = x0; px <= x1; ++px) {
            float dx = std::abs(static_cast<float>(px) + 0.5f - cx) - bx;
            float qx = std::max(dx, 0.0f);
            float dist = std::sqrt(qx * qx + qy * qy) + std::min(std::max(dx, dy), 0.0f) - r;
            float cov = 0.0f;
            if (preenchido) {
                cov = clamp01(0.5f - dist);
            } else {
                cov = clamp01(meia_esp + 0.5f - std::abs(dist));
            }
            if (cov > 0.0f) {
                misturar_pixel(px, py, argb, cov);
            }
        }
    }
}

void Canvas2D::retangulo_arredondado(float x, float y, float w, float h, float r, uint32_t argb) {
    if (w <= 0.0f || h <= 0.0f) return;
    if (usando_cairo()) {
        cairo_->definir_cor(argb);
        cairo_->caminho_retangulo_arredondado(x, y, w, h, r);
        cairo_->fill(cairo_->cr);
        return;
    }
    desenhar_retangulo_arredondado_sw(x, y, w, h, r, 0.0f, true, argb);
}

void Canvas2D::retangulo_arredondado_borda(float x, float y, float w, float h, float r,
                                           float espessura, uint32_t argb) {
    if (w <= 0.0f || h <= 0.0f || espessura <= 0.0f) return;
    if (usando_cairo()) {
        cairo_->definir_cor(argb);
        cairo_->set_line_width(cairo_->cr, espessura);
        cairo_->caminho_retangulo_arredondado(x, y, w, h, r);
        cairo_->stroke(cairo_->cr);
        return;
    }
    desenhar_retangulo_arredondado_sw(x, y, w, h, r, espessura, false, argb);
}

void Canvas2D::circulo(float cx, float cy, float r, uint32_t argb) {
    if (r <= 0.0f) return;
    if (usando_cairo()) {
        cairo_->definir_cor(argb);
        cairo_->new_path(cairo_->cr);
        cairo_->arc(cairo_->cr, cx, cy, r, 0.0, 2.0 * kPi);
        cairo_->fill(cairo_->cr);
        return;
    }
    int x0 = std::max(0, static_cast<int>(std::floor(cx - r - 1.5f)));
    int y0 = std::max(0, static_cast<int>(std::floor(cy - r - 1.5f)));
    int x1 = std::min(largura_ - 1, static_cast<int>(std::ceil(cx + r + 1.5f)));
    int y1 = std::min(altura_ - 1, static_cast<int>(std::ceil(cy + r + 1.5f)));
    for (int py = y0; py <= y1; ++py) {
        float dy = static_cast<float>(py) + 0.5f - cy;
        for (int px = x0; px <= x1; ++px) {
            float dx = static_cast<float>(px) + 0.5f - cx;
            float dist = std::sqrt(dx * dx + dy * dy) - r;
            float cov = clamp01(0.5f - dist);
            if (cov > 0.0f) {
                misturar_pixel(px, py, argb, cov);
            }
        }
    }
}

void Canvas2D::circulo_borda(float cx, float cy, float r, float espessura, uint32_t argb) {
    if (r <= 0.0f || espessura <= 0.0f) return;
    if (usando_cairo()) {
        cairo_->definir_cor(argb);
        cairo_->set_line_width(cairo_->cr, espessura);
        cairo_->new_path(cairo_->cr);
        cairo_->arc(cairo_->cr, cx, cy, r, 0.0, 2.0 * kPi);
        cairo_->stroke(cairo_->cr);
        return;
    }
    float meia_esp = espessura * 0.5f;
    float margem = meia_esp + 1.5f;
    int x0 = std::max(0, static_cast<int>(std::floor(cx - r - margem)));
    int y0 = std::max(0, static_cast<int>(std::floor(cy - r - margem)));
    int x1 = std::min(largura_ - 1, static_cast<int>(std::ceil(cx + r + margem)));
    int y1 = std::min(altura_ - 1, static_cast<int>(std::ceil(cy + r + margem)));
    for (int py = y0; py <= y1; ++py) {
        float dy = static_cast<float>(py) + 0.5f - cy;
        for (int px = x0; px <= x1; ++px) {
            float dx = static_cast<float>(px) + 0.5f - cx;
            float dist = std::abs(std::sqrt(dx * dx + dy * dy) - r);
            float cov = clamp01(meia_esp + 0.5f - dist);
            if (cov > 0.0f) {
                misturar_pixel(px, py, argb, cov);
            }
        }
    }
}

void Canvas2D::circulo_brilho_radial(float cx, float cy, float r_interno, float r_externo,
                                     uint32_t argb_centro, uint32_t argb_borda) {
    if (r_externo <= 0.0f) return;
    if (usando_cairo()) {
        cairo_pattern_t *pat = cairo_->pattern_create_radial(
            cx, cy, std::max(0.0f, r_interno), cx, cy, r_externo);
        if (pat) {
            double r0 = 0, g0 = 0, b0 = 0, a0 = 0;
            double r1 = 0, g1 = 0, b1 = 0, a1 = 0;
            extrair_rgba(argb_centro, r0, g0, b0, a0);
            extrair_rgba(argb_borda, r1, g1, b1, a1);
            cairo_->pattern_add_color_stop_rgba(pat, 0.0, r0, g0, b0, a0);
            cairo_->pattern_add_color_stop_rgba(pat, 1.0, r1, g1, b1, a1);
            cairo_->set_source(cairo_->cr, pat);
            cairo_->new_path(cairo_->cr);
            cairo_->arc(cairo_->cr, cx, cy, r_externo, 0.0, 2.0 * kPi);
            cairo_->fill(cairo_->cr);
            cairo_->pattern_destroy(pat);
        }
        return;
    }
    float span = std::max(1.0f, r_externo - r_interno);
    int x0 = std::max(0, static_cast<int>(std::floor(cx - r_externo)));
    int y0 = std::max(0, static_cast<int>(std::floor(cy - r_externo)));
    int x1 = std::min(largura_ - 1, static_cast<int>(std::ceil(cx + r_externo)));
    int y1 = std::min(altura_ - 1, static_cast<int>(std::ceil(cy + r_externo)));
    for (int py = y0; py <= y1; ++py) {
        float dy = static_cast<float>(py) + 0.5f - cy;
        for (int px = x0; px <= x1; ++px) {
            float dx = static_cast<float>(px) + 0.5f - cx;
            float d = std::sqrt(dx * dx + dy * dy);
            if (d <= r_externo) {
                float t = clamp01((d - r_interno) / span);
                uint32_t cor = interpolar_argb(argb_centro, argb_borda, t);
                misturar_pixel(px, py, cor, 1.0f);
            }
        }
    }
}

void Canvas2D::linha(float x1, float y1, float x2, float y2, float espessura, uint32_t argb) {
    if (espessura <= 0.0f) return;
    if (usando_cairo()) {
        cairo_->definir_cor(argb);
        cairo_->set_line_width(cairo_->cr, espessura);
        cairo_->new_path(cairo_->cr);
        cairo_->move_to(cairo_->cr, x1, y1);
        cairo_->line_to(cairo_->cr, x2, y2);
        cairo_->stroke(cairo_->cr);
        return;
    }
    float raio = espessura * 0.5f;
    float margem = raio + 1.5f;
    int bx0 = std::max(0, static_cast<int>(std::floor(std::min(x1, x2) - margem)));
    int by0 = std::max(0, static_cast<int>(std::floor(std::min(y1, y2) - margem)));
    int bx1 = std::min(largura_ - 1, static_cast<int>(std::ceil(std::max(x1, x2) + margem)));
    int by1 = std::min(altura_ - 1, static_cast<int>(std::ceil(std::max(y1, y2) + margem)));

    float vx = x2 - x1;
    float vy = y2 - y1;
    float vv = vx * vx + vy * vy;

    for (int py = by0; py <= by1; ++py) {
        float fy = static_cast<float>(py) + 0.5f - y1;
        for (int px = bx0; px <= bx1; ++px) {
            float fx = static_cast<float>(px) + 0.5f - x1;
            float t = (vv > 1e-6f) ? clamp01((fx * vx + fy * vy) / vv) : 0.0f;
            float cx = fx - vx * t;
            float cy = fy - vy * t;
            float dist = std::sqrt(cx * cx + cy * cy) - raio;
            float cov = clamp01(0.5f - dist);
            if (cov > 0.0f) {
                misturar_pixel(px, py, argb, cov);
            }
        }
    }
}

void Canvas2D::desenhar_texto_sw(const std::string &txt, float x, float y, float tamanho_px,
                                 uint32_t argb, bool negrito, bool /*mono*/) {
    float escala = std::max(1.0f, tamanho_px / 8.0f);
    float avanco = 6.0f * escala;
    float cursor = x;
    size_t idx = 0;
    while (idx < txt.size()) {
        uint32_t cp = proximo_codepoint_utf8(txt, idx);
        char base = mapear_codepoint_para_base(cp);
        Glifo5x7 g = obter_glifo_ascii(base);
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = g.cols[col];
            for (int row = 0; row < 7; ++row) {
                if ((bits >> row) & 1u) {
                    float rx = cursor + static_cast<float>(col) * escala;
                    float ry = y + static_cast<float>(row) * escala;
                    float w = negrito ? escala * 1.25f : escala;
                    int px0 = static_cast<int>(std::floor(rx));
                    int py0 = static_cast<int>(std::floor(ry));
                    int px1 = static_cast<int>(std::ceil(rx + w));
                    int py1 = static_cast<int>(std::ceil(ry + escala));
                    for (int py = py0; py < py1; ++py) {
                        for (int px = px0; px < px1; ++px) {
                            misturar_pixel(px, py, argb, 1.0f);
                        }
                    }
                }
            }
        }
        cursor += avanco;
    }
}

void Canvas2D::texto(const std::string &txt, float x, float y, float tamanho_px,
                     uint32_t argb, bool negrito, bool mono) {
    if (txt.empty() || tamanho_px <= 0.0f) return;
    if (usando_cairo()) {
        const char *familia = mono ? "DejaVu Sans Mono" : "DejaVu Sans";
        int peso = negrito ? kCairoFontWeightBold : kCairoFontWeightNormal;
        cairo_->select_font_face(cairo_->cr, familia, kCairoFontSlantNormal, peso);
        cairo_->set_font_size(cairo_->cr, static_cast<double>(tamanho_px));
        cairo_font_extents_t fext{};
        cairo_->font_extents(cairo_->cr, &fext);
        cairo_->definir_cor(argb);
        cairo_->move_to(cairo_->cr, static_cast<double>(x), static_cast<double>(y) + fext.ascent);
        cairo_->show_text(cairo_->cr, txt.c_str());
        return;
    }
    desenhar_texto_sw(txt, x, y, tamanho_px, argb, negrito, mono);
}

void Canvas2D::texto_centralizado(const std::string &txt, float cx, float cy, float tamanho_px,
                                  uint32_t argb, bool negrito, bool mono) {
    if (txt.empty() || tamanho_px <= 0.0f) return;
    if (usando_cairo()) {
        const char *familia = mono ? "DejaVu Sans Mono" : "DejaVu Sans";
        int peso = negrito ? kCairoFontWeightBold : kCairoFontWeightNormal;
        cairo_->select_font_face(cairo_->cr, familia, kCairoFontSlantNormal, peso);
        cairo_->set_font_size(cairo_->cr, static_cast<double>(tamanho_px));
        cairo_text_extents_t ext{};
        cairo_->text_extents(cairo_->cr, txt.c_str(), &ext);
        double bx = static_cast<double>(cx) - (ext.x_bearing + ext.width * 0.5);
        double by = static_cast<double>(cy) - (ext.y_bearing + ext.height * 0.5);
        cairo_->definir_cor(argb);
        cairo_->move_to(cairo_->cr, bx, by);
        cairo_->show_text(cairo_->cr, txt.c_str());
        return;
    }
    TamanhoTexto t = medir_texto(txt, tamanho_px, negrito, mono);
    desenhar_texto_sw(txt, cx - t.largura * 0.5f, cy - t.altura * 0.5f,
                      tamanho_px, argb, negrito, mono);
}

TamanhoTexto Canvas2D::medir_texto(const std::string &txt, float tamanho_px,
                                   bool negrito, bool mono) const {
    if (txt.empty() || tamanho_px <= 0.0f) {
        return {0.0f, 0.0f};
    }
    if (usando_cairo()) {
        const char *familia = mono ? "DejaVu Sans Mono" : "DejaVu Sans";
        int peso = negrito ? kCairoFontWeightBold : kCairoFontWeightNormal;
        cairo_->select_font_face(cairo_->cr, familia, kCairoFontSlantNormal, peso);
        cairo_->set_font_size(cairo_->cr, static_cast<double>(tamanho_px));
        cairo_text_extents_t ext{};
        cairo_font_extents_t fext{};
        cairo_->text_extents(cairo_->cr, txt.c_str(), &ext);
        cairo_->font_extents(cairo_->cr, &fext);
        return {static_cast<float>(std::max(ext.x_advance, ext.width)),
                static_cast<float>(fext.height)};
    }
    size_t count = 0;
    size_t idx = 0;
    while (idx < txt.size()) {
        proximo_codepoint_utf8(txt, idx);
        ++count;
    }
    float escala = std::max(1.0f, tamanho_px / 8.0f);
    return {static_cast<float>(count) * 6.0f * escala, 7.0f * escala};
}

bool Canvas2D::salvar_ppm(const std::string &caminho) const {
    if (largura_ <= 0 || altura_ <= 0 || pixels_.empty()) {
        return false;
    }
    sincronizar();
    std::ofstream out(caminho, std::ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out << "P6\n" << largura_ << " " << altura_ << "\n255\n";
    std::vector<uint8_t> linha_rgb(static_cast<size_t>(largura_) * 3u);
    for (int y = 0; y < altura_; ++y) {
        const size_t base_px = static_cast<size_t>(y) * static_cast<size_t>(largura_);
        for (int x = 0; x < largura_; ++x) {
            uint32_t argb = pixels_[base_px + static_cast<size_t>(x)];
            linha_rgb[static_cast<size_t>(x) * 3u + 0u] = static_cast<uint8_t>((argb >> 16) & 0xFFu);
            linha_rgb[static_cast<size_t>(x) * 3u + 1u] = static_cast<uint8_t>((argb >> 8) & 0xFFu);
            linha_rgb[static_cast<size_t>(x) * 3u + 2u] = static_cast<uint8_t>(argb & 0xFFu);
        }
        out.write(reinterpret_cast<const char *>(linha_rgb.data()),
                  static_cast<std::streamsize>(linha_rgb.size()));
    }
    return out.good();
}

}  // namespace wmletras
