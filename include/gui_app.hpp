#ifndef WMLETRAS_GUI_APP_HPP
#define WMLETRAS_GUI_APP_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "canvas2d.hpp"
#include "dicionario.hpp"
#include "gerador_fases.hpp"
#include "roda_letras.hpp"
#include "tipos.h"

extern "C" {
#include "didatico.h"
}

namespace wmletras {

enum class TelaGui {
    BoasVindas,
    MenuPrincipal,
    ConfigurarDesafio,
    ConceitosAPC,
    AlgoritmosPassoAPasso,
    Instrucoes,
    Ranking,
    Configuracoes,
    EasterEgg,
    Jogando,
    FaseConcluida,
    Vitoria
};

enum class ModoJogoGui {
    Campanha,
    Infinito,
    Desafio,
    Classico
};

struct BotaoRet {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    int id = 0;

    bool contem(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct ColunaMatrix {
    float x = 0.0f;
    float y = 0.0f;
    float velocidade = 40.0f;
    int comprimento = 10;
    uint32_t semente = 1u;
};

class GuiApp {
public:
    GuiApp();
    ~GuiApp();

    GuiApp(const GuiApp &) = delete;
    GuiApp &operator=(const GuiApp &) = delete;

    /**
     * @brief Executa o loop principal X11. Retorna 0 ao fechar, 1 se sem Display.
     */
    int executar();

    /**
     * @brief Prepara estado de demonstração offscreen (banco + fase + caminho + acertos).
     */
    void preparar_demo_visual();

    /**
     * @brief Renderiza o estado atual em um Canvas2D sem abrir janela X11.
     */
    void renderizar_offscreen(Canvas2D &canvas);

    /**
     * @brief Permite alternar a tela atual em testes automatizados offscreen.
     */
    void definir_tela_para_teste(TelaGui tela);
    TelaGui tela_atual() const;

private:
    TelaGui tela_ = TelaGui::BoasVindas;
    ModoJogoGui modo_ = ModoJogoGui::Campanha;

    DicionarioPTBR &dict_;
    std::unique_ptr<GeradorFases> gerador_;
    RodaLetras roda_;

    // Estado do jogador e configuração
    std::string nome_jogador_ = "JOGADOR";
    std::string codigo_secreto_input_;
    int pontos_ = 0;
    int bonus_easter_egg_ = 0;
    bool easter_egg_ativado_ = false;

    // Configuração de desafio e modo didático APC
    int config_tempo_desafio_ = 60;
    int config_tam_roda_ = 6;
    bool config_usar_dicionario_ = true;
    bool modo_como_funciona_ = true;
    std::string ultima_explicacao_freq_;
    RelatorioPartida relatorio_apc_{};

    // Estado da tela "Conceitos de APC"
    int conceito_selecionado_ = 0;

    // Estado da tela "Algoritmos Passo a Passo" (0=Busca, 1=Fisher, 2=Permutacoes, 3=Ponteiros)
    int algo_aba_ = 0;
    std::string algo_input_busca_ = "PIANO";
    PassoBuscaBinaria busca_passos_[MAX_PASSOS_BUSCA]{};
    int busca_qtd_passos_ = 0;
    int busca_passo_atual_ = 0;
    int busca_encontrado_ = -1;

    std::string algo_input_fisher_ = "AMORES";
    unsigned int fisher_semente_ = 42u;
    char fisher_resultado_[MAX_LETRAS]{};
    PassoFisherYates fisher_passos_[MAX_PASSOS_EMBARALHAR]{};
    int fisher_qtd_passos_ = 0;
    int fisher_passo_atual_ = 0;

    std::string algo_input_perm_ = "SOL";
    char perm_saida_[MAX_PERMUTACOES][MAX_LEN_PERMUTACAO + 1]{};
    int perm_total_ = 0;

    std::string algo_input_ptr_ = "WMLETRAS";
    int ptr_passo_ = 0;

    // Fases e progresso
    std::vector<FaseGerada> campanha_;
    std::vector<std::string> sementes_usadas_;
    int indice_fase_ = 0;
    FaseGerada fase_atual_;
    std::vector<bool> alvos_acertados_;
    std::vector<std::string> bonus_encontrados_;

    // Cronômetro (modo desafio) e feedback
    float tempo_restante_ = 60.0f;
    float tempo_total_fase_ = 60.0f;
    std::string mensagem_feedback_;
    uint32_t cor_feedback_ = 0xFF00ff88u;
    float timer_feedback_ = 0.0f;
    std::string motivo_fim_;

    // Interação UI
    float mouse_x_ = 0.0f;
    float mouse_y_ = 0.0f;
    int menu_selecionado_ = 0;
    int hover_id_ = -1;
    std::vector<BotaoRet> botoes_frame_;

    // Chuva Matrix de fundo
    std::vector<ColunaMatrix> chuva_matrix_;
    float tempo_animacao_ = 0.0f;

    // Ranking em memória para exibição
    std::vector<EntradaRanking> ranking_cache_;

    void garantir_banco_carregado();
    void inicializar_chuva(int largura, int altura);
    void atualizar_chuva(float dt, int largura, int altura);
    void atualizar_animacoes(float dt);

    void definir_feedback(const std::string &msg, uint32_t cor, float duracao = 2.6f);
    void carregar_ranking_cache();
    void salvar_pontuacao_atual();

    void recalcular_busca_binaria();
    void recalcular_fisher_yates();
    void recalcular_permutacoes();

    void iniciar_campanha();
    void iniciar_infinito();
    void iniciar_desafio();
    void iniciar_classico();
    void preparar_fase_atual();
    void avancar_ou_concluir();
    void submeter_palavra(const std::string &palavra);
    void usar_dica();

    void atualizar_layout_roda(int largura, int altura);

    // Eventos de entrada
    void ao_pressionar_mouse(float x, float y, int botao);
    void ao_mover_mouse(float x, float y);
    void ao_soltar_mouse(float x, float y, int botao);
    void ao_teclar(uint32_t keysym, char ascii_char);
    void acionar_botao_menu(int idx);

    // Renderização modular
    void renderizar(Canvas2D &canvas);
    void desenhar_fundo_matrix(Canvas2D &canvas);
    void desenhar_botao(Canvas2D &canvas, int id, float x, float y, float w, float h,
                        const std::string &rotulo, uint32_t cor_destaque,
                        bool selecionado = false, bool primario = false);
    void desenhar_multilinha(Canvas2D &canvas, const std::string &texto,
                             float x, float y, float max_w, float tamanho_px,
                             float line_h, uint32_t cor, bool negrito, bool mono,
                             int max_linhas = 20);

    void renderizar_boas_vindas(Canvas2D &canvas);
    void renderizar_menu_principal(Canvas2D &canvas);
    void renderizar_config_desafio(Canvas2D &canvas);
    void renderizar_conceitos_apc(Canvas2D &canvas);
    void renderizar_algoritmos_passo(Canvas2D &canvas);
    void renderizar_instrucoes(Canvas2D &canvas);
    void renderizar_ranking(Canvas2D &canvas);
    void renderizar_configuracoes(Canvas2D &canvas);
    void renderizar_easter_egg(Canvas2D &canvas);
    void renderizar_jogando(Canvas2D &canvas);
    void renderizar_fase_concluida(Canvas2D &canvas);
    void renderizar_vitoria(Canvas2D &canvas);
};

}  // namespace wmletras

#endif  // WMLETRAS_GUI_APP_HPP
