#include "gui_app.hpp"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#undef None
#undef Status
#undef Bool
#undef True
#undef False
#undef Success

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sstream>

extern "C" {
#include "conceitos.h"
#include "didatico.h"
#include "fases.h"
#include "ranking.h"
}

namespace wmletras {

namespace {

constexpr int kLarguraPadrao = 1120;
constexpr int kAlturaPadrao = 740;
constexpr const char *kCaminhoBanco = "data/dicionario_ptbr.wmdb";
constexpr const char *kCaminhoEntrada = "data/entrada.txt";
constexpr const char *kCaminhoRanking = "ranking.bin";

// Paleta Dark Obsidian Matrix
constexpr uint32_t kCorFundo = 0xFF070d0au;
constexpr uint32_t kCorPainel = 0xFF0d1812u;
constexpr uint32_t kCorPainelEscuro = 0xFF09120du;
constexpr uint32_t kCorPainelHover = 0xFF13271du;
constexpr uint32_t kCorBorda = 0xFF143d29u;
constexpr uint32_t kCorEsmeralda = 0xFF00ff88u;
constexpr uint32_t kCorCiano = 0xFF00e5ffu;
constexpr uint32_t kCorDourado = 0xFFffc107u;
constexpr uint32_t kCorCoral = 0xFFff4d5au;
constexpr uint32_t kCorTexto = 0xFFe6fff2u;
constexpr uint32_t kCorTextoSuave = 0xFF7aa891u;

// IDs de botões
constexpr int kBtnEntrar = 100;
constexpr int kBtnMenuBase = 200;
constexpr int kNumItensMenu = 11;
constexpr int kIdxMenuSair = 10;
constexpr int kBtnCfgTempo = 300;
constexpr int kBtnCfgTam = 301;
constexpr int kBtnCfgDict = 302;
constexpr int kBtnCfgIniciar = 303;
constexpr int kBtnZerarRanking = 400;
constexpr int kBtnTestarCodigo = 401;
constexpr int kBtnCfgComoFunciona = 402;
constexpr int kBtnEmbaralhar = 500;
constexpr int kBtnDica = 501;
constexpr int kBtnNovaRoda = 502;
constexpr int kBtnSalvarSair = 503;
constexpr int kBtnToggleComoFunciona = 504;
constexpr int kBtnProximaFase = 600;
constexpr int kBtnMenuFinal = 601;
constexpr int kBtnConceitoBase = 700;
constexpr int kBtnConceitoAnt = 750;
constexpr int kBtnConceitoProx = 751;
constexpr int kBtnAlgoAbaBase = 800;
constexpr int kBtnAlgoAnt = 810;
constexpr int kBtnAlgoProx = 811;
constexpr int kBtnAlgoReset = 812;
constexpr int kBtnAlgoPresetBase = 820;
constexpr int kBtnVoltar = 999;

// Lista ordenada fixa para a visualização passo a passo de Busca Binária
constexpr const char *kPalavrasBusca[] = {
    "AGUA", "AMOR", "ARCO", "ATOR", "CAMA", "CARO",
    "CELA", "CRIA", "CURA", "DRAMA", "FALA", "LIMA",
    "LUPA", "NOIVA", "PIANO", "RATO", "ROTA", "VELA"
};
constexpr int kNumPalavrasBusca =
    static_cast<int>(sizeof(kPalavrasBusca) / sizeof(kPalavrasBusca[0]));

std::string formatar_milhar(size_t n) {
    std::string s = std::to_string(n);
    std::string out;
    int count = 0;
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        if (count > 0 && count % 3 == 0) {
            out.push_back('.');
        }
        out.push_back(*it);
        ++count;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string nome_dificuldade(Dificuldade d) {
    switch (d) {
        case Dificuldade::Facil: return "FÁCIL";
        case Dificuldade::Media: return "MÉDIA";
        case Dificuldade::Dificil: return "DIFÍCIL";
        case Dificuldade::Desafio: return "DESAFIO";
    }
    return "FÁCIL";
}

}  // namespace

GuiApp::GuiApp() : dict_(DicionarioPTBR::instancia()) {
    inicializar_chuva(kLarguraPadrao, kAlturaPadrao);
    relatorio_iniciar(&relatorio_apc_);
    recalcular_busca_binaria();
    recalcular_fisher_yates();
    recalcular_permutacoes();
}

GuiApp::~GuiApp() = default;

void GuiApp::garantir_banco_carregado() {
    if (dict_.total_palavras() == 0) {
        if (!dict_.carregar(kCaminhoBanco)) {
            dict_.carregar_fallback_minimo();
        }
    }
    if (!gerador_) {
        gerador_ = std::make_unique<GeradorFases>(dict_, 0u);
    }
}

void GuiApp::inicializar_chuva(int largura, int altura) {
    chuva_matrix_.clear();
    int num_colunas = std::max(16, largura / 28);
    for (int i = 0; i < num_colunas; ++i) {
        ColunaMatrix col;
        col.x = static_cast<float>(i * 28 + 10);
        col.y = static_cast<float>((i * 73) % std::max(1, altura));
        col.velocidade = 26.0f + static_cast<float>((i * 19) % 42);
        col.comprimento = 6 + (i % 7);
        col.semente = static_cast<uint32_t>(i * 2654435761u + 17u);
        chuva_matrix_.push_back(col);
    }
}

void GuiApp::atualizar_chuva(float dt, int largura, int altura) {
    if (chuva_matrix_.empty()) {
        inicializar_chuva(largura, altura);
    }
    for (auto &col : chuva_matrix_) {
        col.y += col.velocidade * dt;
        if (col.y - static_cast<float>(col.comprimento) * 18.0f > static_cast<float>(altura)) {
            col.y = -20.0f;
        }
    }
}

void GuiApp::atualizar_animacoes(float dt) {
    tempo_animacao_ += dt;
    roda_.atualizar_animacao(dt);
    if (timer_feedback_ > 0.0f) {
        timer_feedback_ -= dt;
        if (timer_feedback_ <= 0.0f) {
            timer_feedback_ = 0.0f;
            mensagem_feedback_.clear();
        }
    }
    if (tela_ == TelaGui::Jogando && modo_ == ModoJogoGui::Desafio) {
        tempo_restante_ -= dt;
        if (tempo_restante_ <= 0.0f) {
            tempo_restante_ = 0.0f;
            motivo_fim_ = "Tempo esgotado no Modo Desafio!";
            salvar_pontuacao_atual();
            tela_ = TelaGui::Vitoria;
        }
    }
}

void GuiApp::definir_feedback(const std::string &msg, uint32_t cor, float duracao) {
    mensagem_feedback_ = msg;
    cor_feedback_ = cor;
    timer_feedback_ = duracao;
}

void GuiApp::carregar_ranking_cache() {
    ranking_cache_.clear();
    ArquivoRanking arq{};
    if (!ranking_carregar(kCaminhoRanking, &arq) || arq.qtd <= 0) {
        return;
    }
    int qtd = std::min(arq.qtd, MAX_RANKING);
    ranking_cache_.reserve(static_cast<size_t>(qtd));
    for (int i = 0; i < qtd; ++i) {
        ranking_cache_.push_back(arq.entradas[i]);
    }
    std::sort(ranking_cache_.begin(), ranking_cache_.end(),
              [](const EntradaRanking &a, const EntradaRanking &b) {
                  return a.pontos > b.pontos;
              });
}

void GuiApp::salvar_pontuacao_atual() {
    if (pontos_ > 0) {
        const char *nome = nome_jogador_.empty() ? "JOGADOR" : nome_jogador_.c_str();
        ranking_salvar(kCaminhoRanking, nome, pontos_);
    }
}

void GuiApp::recalcular_busca_binaria() {
    std::string alvo = algo_input_busca_.empty() ? "PIANO" : algo_input_busca_;
    busca_qtd_passos_ = 0;
    busca_encontrado_ = didatico_busca_binaria(
        kPalavrasBusca, kNumPalavrasBusca, alvo.c_str(),
        busca_passos_, MAX_PASSOS_BUSCA, &busca_qtd_passos_);
    busca_passo_atual_ = 0;
}

void GuiApp::recalcular_fisher_yates() {
    std::string src = (algo_input_fisher_.size() >= 2) ? algo_input_fisher_ : "AMORES";
    fisher_qtd_passos_ = didatico_fisher_yates(
        src.c_str(), fisher_semente_,
        fisher_resultado_, sizeof(fisher_resultado_),
        fisher_passos_, MAX_PASSOS_EMBARALHAR);
    fisher_passo_atual_ = 0;
}

void GuiApp::recalcular_permutacoes() {
    std::string src = algo_input_perm_.empty() ? "SOL" : algo_input_perm_;
    if (src.size() > static_cast<size_t>(MAX_LEN_PERMUTACAO)) {
        src.resize(static_cast<size_t>(MAX_LEN_PERMUTACAO));
    }
    perm_total_ = didatico_gerar_permutacoes(src.c_str(), perm_saida_);
}

void GuiApp::iniciar_campanha() {
    garantir_banco_carregado();
    modo_ = ModoJogoGui::Campanha;
    pontos_ = bonus_easter_egg_;
    bonus_easter_egg_ = 0;
    relatorio_iniciar(&relatorio_apc_);
    ultima_explicacao_freq_.clear();
    campanha_ = gerador_->gerar_campanha(15);
    indice_fase_ = 0;
    preparar_fase_atual();
    tela_ = TelaGui::Jogando;
}

void GuiApp::iniciar_infinito() {
    garantir_banco_carregado();
    modo_ = ModoJogoGui::Infinito;
    pontos_ = bonus_easter_egg_;
    bonus_easter_egg_ = 0;
    relatorio_iniciar(&relatorio_apc_);
    ultima_explicacao_freq_.clear();
    campanha_.clear();
    sementes_usadas_.clear();
    indice_fase_ = 0;
    preparar_fase_atual();
    tela_ = TelaGui::Jogando;
}

void GuiApp::iniciar_desafio() {
    garantir_banco_carregado();
    modo_ = ModoJogoGui::Desafio;
    pontos_ = bonus_easter_egg_;
    bonus_easter_egg_ = 0;
    relatorio_iniciar(&relatorio_apc_);
    ultima_explicacao_freq_.clear();
    campanha_.clear();
    sementes_usadas_.clear();
    indice_fase_ = 0;
    preparar_fase_atual();
    tela_ = TelaGui::Jogando;
}

void GuiApp::iniciar_classico() {
    garantir_banco_carregado();
    modo_ = ModoJogoGui::Classico;
    pontos_ = bonus_easter_egg_;
    bonus_easter_egg_ = 0;
    relatorio_iniciar(&relatorio_apc_);
    ultima_explicacao_freq_.clear();
    campanha_.clear();
    EstadoJogo est{};
    int qtd = fases_carregar(kCaminhoEntrada, &est);
    for (int i = 0; i < qtd; ++i) {
        FaseGerada fg;
        fg.letras_roda = est.fases[i].letras;
        fg.palavra_semente = fg.letras_roda;
        fg.dificuldade = (i < 5) ? Dificuldade::Facil :
                         (i < 10) ? Dificuldade::Media : Dificuldade::Dificil;
        for (int j = 0; j < est.fases[i].total; ++j) {
            std::string resp = est.fases[i].respostas[j];
            fg.respostas.push_back(DicionarioPTBR::normalizar_ptbr(resp));
            fg.respostas_exibicao.push_back(resp);
        }
        campanha_.push_back(std::move(fg));
    }
    if (campanha_.empty()) {
        campanha_ = gerador_->gerar_campanha(5);
    }
    indice_fase_ = 0;
    preparar_fase_atual();
    tela_ = TelaGui::Jogando;
}

void GuiApp::preparar_fase_atual() {
    if (modo_ == ModoJogoGui::Infinito || modo_ == ModoJogoGui::Desafio) {
        FaseGerada nova;
        bool ok = false;
        if (modo_ == ModoJogoGui::Desafio) {
            ok = gerador_->gerar_fase_com_tamanho(config_tam_roda_, nova, sementes_usadas_);
        } else {
            Dificuldade dif = (indice_fase_ < 3) ? Dificuldade::Facil :
                              (indice_fase_ < 8) ? Dificuldade::Media : Dificuldade::Dificil;
            ok = gerador_->gerar_fase(dif, nova, sementes_usadas_);
        }
        if (!ok) {
            nova.letras_roda = "ATROPS";
            nova.palavra_semente = "PORTAS";
            nova.respostas = {"PORTA", "PORTAS", "PRATO", "PRATOS", "ROTA", "ROTAS", "SOPA"};
            nova.respostas_exibicao = nova.respostas;
        }
        if (!nova.palavra_semente.empty()) {
            sementes_usadas_.push_back(nova.palavra_semente);
        }
        fase_atual_ = std::move(nova);
    } else if (indice_fase_ >= 0 && static_cast<size_t>(indice_fase_) < campanha_.size()) {
        fase_atual_ = campanha_[static_cast<size_t>(indice_fase_)];
    }

    alvos_acertados_.assign(fase_atual_.respostas.size(), false);
    bonus_encontrados_.clear();
    roda_.definir_letras(fase_atual_.letras_roda, true);
    roda_.finalizar_animacao();
    atualizar_layout_roda(kLarguraPadrao, kAlturaPadrao);

    tempo_total_fase_ = static_cast<float>(config_tempo_desafio_);
    tempo_restante_ = tempo_total_fase_;
    mensagem_feedback_.clear();
    ultima_explicacao_freq_.clear();
    relatorio_registrar_fase(&relatorio_apc_, indice_fase_ + 1);
}

void GuiApp::atualizar_layout_roda(int largura, int altura) {
    float painel_dir_x = static_cast<float>(largura) * 0.50f;
    float painel_dir_w = static_cast<float>(largura) - painel_dir_x - 32.0f;
    float cx = painel_dir_x + painel_dir_w * 0.5f;
    float cy = 110.0f + (static_cast<float>(altura) - 210.0f) * 0.52f;
    float raio = std::min(painel_dir_w, static_cast<float>(altura) - 250.0f) * 0.34f;
    raio = std::max(90.0f, std::min(185.0f, raio));
    roda_.configurar_geometria(cx, cy, raio);
}

void GuiApp::avancar_ou_concluir() {
    size_t acertadas = 0;
    for (bool b : alvos_acertados_) {
        if (b) ++acertadas;
    }
    if (acertadas >= alvos_acertados_.size() && !alvos_acertados_.empty()) {
        pontos_ += PTS_FASE;
        if (modo_ == ModoJogoGui::Campanha || modo_ == ModoJogoGui::Classico) {
            if (static_cast<size_t>(indice_fase_ + 1) >= campanha_.size()) {
                motivo_fim_ = "Todas as fases foram concluídas!";
                salvar_pontuacao_atual();
                tela_ = TelaGui::Vitoria;
                return;
            }
        }
        tela_ = TelaGui::FaseConcluida;
    }
}

void GuiApp::submeter_palavra(const std::string &palavra) {
    if (palavra.empty()) return;

    // Atualiza explicação em tempo real do vetor freq[26] (módulo C11 fases.c)
    if (modo_como_funciona_) {
        char buf_exp[512];
        resposta_valida_verbosa(fase_atual_.letras_roda.c_str(),
                                palavra.c_str(), buf_exp, sizeof(buf_exp));
        ultima_explicacao_freq_ = buf_exp;
    }

    bool usar_dict = (modo_ == ModoJogoGui::Desafio) ? config_usar_dicionario_ : true;
    ResultadoValidacaoPalavra res = dict_.validar_tentativa_fase(
        palavra,
        fase_atual_.letras_roda,
        fase_atual_.respostas,
        alvos_acertados_,
        bonus_encontrados_,
        usar_dict,
        3);

    switch (res.status) {
        case StatusValidacao::ValidaAlvo: {
            relatorio_apc_.acertos++;
            if (res.indice_alvo >= 0 &&
                static_cast<size_t>(res.indice_alvo) < alvos_acertados_.size()) {
                alvos_acertados_[static_cast<size_t>(res.indice_alvo)] = true;
            }
            int ganho = PTS_ACERTO;
            if (modo_ == ModoJogoGui::Desafio && tempo_restante_ > 0.0f) {
                int bonus_vel = static_cast<int>((tempo_restante_ / tempo_total_fase_) * BONUS_RAPIDO_MAX);
                ganho += bonus_vel;
            }
            pontos_ += ganho;
            definir_feedback("ACERTO! +" + std::to_string(ganho) + " pts (" + res.forma_exibicao + ")",
                             kCorEsmeralda);
            avancar_ou_concluir();
            break;
        }
        case StatusValidacao::ValidaBonus:
            relatorio_apc_.acertos++;
            bonus_encontrados_.push_back(res.palavra_normalizada);
            pontos_ += 25;
            definir_feedback("PALAVRA BÔNUS! +25 pts (" + res.forma_exibicao + ")", kCorDourado);
            break;
        case StatusValidacao::JaEncontrada:
            definir_feedback("Palavra já encontrada: " + res.forma_exibicao, kCorCiano, 1.8f);
            break;
        case StatusValidacao::MuitoCurta:
            relatorio_registrar_erro(&relatorio_apc_, fase_atual_.letras_roda.c_str(),
                                     palavra.c_str(), 0);
            definir_feedback("Mínimo de 3 letras!", kCorCoral, 1.8f);
            break;
        case StatusValidacao::LetrasInvalidas:
            relatorio_registrar_erro(&relatorio_apc_, fase_atual_.letras_roda.c_str(),
                                     palavra.c_str(), 0);
            definir_feedback("Use apenas as letras da roda!", kCorCoral, 1.8f);
            break;
        case StatusValidacao::NaoExisteNoDicionario:
        case StatusValidacao::ErroFormato:
            relatorio_registrar_erro(&relatorio_apc_, fase_atual_.letras_roda.c_str(),
                                     palavra.c_str(), 1);
            pontos_ = std::max(0, pontos_ - PTS_ERRO);
            definir_feedback("Não consta no banco PT-BR (-" + std::to_string(PTS_ERRO) + " pts)",
                             kCorCoral, 2.0f);
            break;
    }
}

void GuiApp::usar_dica() {
    if (pontos_ < 15) {
        definir_feedback("Pontos insuficientes para dica (precisa 15 pts).", kCorCoral, 2.0f);
        return;
    }
    for (size_t i = 0; i < alvos_acertados_.size(); ++i) {
        if (!alvos_acertados_[i]) {
            alvos_acertados_[i] = true;
            pontos_ -= 15;
            std::string ex = (i < fase_atual_.respostas_exibicao.size())
                                 ? fase_atual_.respostas_exibicao[i]
                                 : fase_atual_.respostas[i];
            definir_feedback("DICA REVELADA (-15 pts): " + ex, kCorCiano, 2.6f);
            avancar_ou_concluir();
            return;
        }
    }
}

void GuiApp::preparar_demo_visual() {
    garantir_banco_carregado();
    nome_jogador_ = "MATRIX_DEV";
    modo_ = ModoJogoGui::Campanha;
    pontos_ = 325;

    FaseGerada demo;
    std::vector<std::string> usadas;
    if (!gerador_->gerar_fase(Dificuldade::Media, demo, usadas) || demo.respostas.size() < 4) {
        demo.palavra_semente = "CORACAO";
        demo.letras_roda = "AOCRCIA";
        demo.respostas = {"CORACAO", "CARRO", "COROA", "ARCO", "CARA", "OCAR"};
        demo.respostas_exibicao = {"CORAÇÃO", "CARRO", "COROA", "ARCO", "CARA", "OCAR"};
        demo.dificuldade = Dificuldade::Media;
    }
    fase_atual_ = std::move(demo);
    alvos_acertados_.assign(fase_atual_.respostas.size(), false);
    if (alvos_acertados_.size() >= 2) {
        alvos_acertados_[0] = true;
        alvos_acertados_[1] = true;
    }
    bonus_encontrados_.clear();
    bonus_encontrados_.push_back("ARCO");

    roda_.definir_letras(fase_atual_.letras_roda, false);
    atualizar_layout_roda(kLarguraPadrao, kAlturaPadrao);
    roda_.finalizar_animacao();

    const auto &nos = roda_.nos();
    if (nos.size() >= 3) {
        roda_.iniciar_arrasto(nos[0].x, nos[0].y);
        roda_.atualizar_arrasto(nos[1].x, nos[1].y);
        roda_.atualizar_arrasto(nos[2].x, nos[2].y);
        roda_.atualizar_arrasto(nos[2].x + 28.0f, nos[2].y - 22.0f);
    }
    definir_feedback("PALAVRA BÔNUS! +25 pts (ARCO)", kCorDourado, 5.0f);
    relatorio_iniciar(&relatorio_apc_);
    relatorio_registrar_fase(&relatorio_apc_, 1);
    relatorio_apc_.acertos = 3;
    char buf_demo[512];
    resposta_valida_verbosa(fase_atual_.letras_roda.c_str(), "ARCO", buf_demo, sizeof(buf_demo));
    ultima_explicacao_freq_ = buf_demo;
    tela_ = TelaGui::Jogando;
}

void GuiApp::renderizar_offscreen(Canvas2D &canvas) {
    garantir_banco_carregado();
    renderizar(canvas);
}

void GuiApp::definir_tela_para_teste(TelaGui tela) {
    garantir_banco_carregado();
    if (tela == TelaGui::Ranking) {
        carregar_ranking_cache();
    }
    tela_ = tela;
}

TelaGui GuiApp::tela_atual() const {
    return tela_;
}

void GuiApp::acionar_botao_menu(int idx) {
    switch (idx) {
        case 0: iniciar_campanha(); break;
        case 1: iniciar_infinito(); break;
        case 2: iniciar_desafio(); break;
        case 3: iniciar_classico(); break;
        case 4: tela_ = TelaGui::ConfigurarDesafio; break;
        case 5:
            conceito_selecionado_ = 0;
            tela_ = TelaGui::ConceitosAPC;
            break;
        case 6:
            recalcular_busca_binaria();
            recalcular_fisher_yates();
            recalcular_permutacoes();
            ptr_passo_ = 0;
            tela_ = TelaGui::AlgoritmosPassoAPasso;
            break;
        case 7:
            carregar_ranking_cache();
            tela_ = TelaGui::Ranking;
            break;
        case 8: tela_ = TelaGui::Instrucoes; break;
        case 9:
            codigo_secreto_input_.clear();
            tela_ = TelaGui::Configuracoes;
            break;
        case kIdxMenuSair:
            // Sinalizado por quem chama se necessário; em X11 fecha via flag
            break;
        default: break;
    }
}

void GuiApp::ao_pressionar_mouse(float x, float y, int botao) {
    mouse_x_ = x;
    mouse_y_ = y;
    if (botao != 1) return;

    if (tela_ == TelaGui::Jogando) {
        if (roda_.iniciar_arrasto(x, y)) {
            return;
        }
    }

    for (const auto &b : botoes_frame_) {
        if (b.contem(x, y)) {
            if (b.id == kBtnEntrar) {
                if (nome_jogador_.empty()) nome_jogador_ = "JOGADOR";
                tela_ = TelaGui::MenuPrincipal;
                return;
            }
            if (b.id >= kBtnMenuBase && b.id < kBtnMenuBase + kNumItensMenu) {
                acionar_botao_menu(b.id - kBtnMenuBase);
                return;
            }
            if (b.id == kBtnVoltar) {
                tela_ = TelaGui::MenuPrincipal;
                return;
            }
            if (b.id == kBtnCfgTempo) {
                if (config_tempo_desafio_ == 30) config_tempo_desafio_ = 45;
                else if (config_tempo_desafio_ == 45) config_tempo_desafio_ = 60;
                else if (config_tempo_desafio_ == 60) config_tempo_desafio_ = 90;
                else config_tempo_desafio_ = 30;
                return;
            }
            if (b.id == kBtnCfgTam) {
                config_tam_roda_ = (config_tam_roda_ >= 8) ? 5 : (config_tam_roda_ + 1);
                return;
            }
            if (b.id == kBtnCfgDict) {
                config_usar_dicionario_ = !config_usar_dicionario_;
                return;
            }
            if (b.id == kBtnCfgIniciar) {
                iniciar_desafio();
                return;
            }
            if (b.id == kBtnZerarRanking) {
                ranking_apagar(kCaminhoRanking);
                ranking_cache_.clear();
                definir_feedback("Ranking zerado com sucesso!", kCorEsmeralda);
                return;
            }
            if (b.id == kBtnCfgComoFunciona || b.id == kBtnToggleComoFunciona) {
                modo_como_funciona_ = !modo_como_funciona_;
                definir_feedback(
                    modo_como_funciona_
                        ? "Modo 'Como funciona' ATIVADO (explicando freq[26])"
                        : "Modo 'Como funciona' DESATIVADO",
                    kCorCiano, 2.0f);
                return;
            }
            if (b.id >= kBtnConceitoBase && b.id < kBtnConceitoBase + conceitos_total()) {
                conceito_selecionado_ = b.id - kBtnConceitoBase;
                return;
            }
            if (b.id == kBtnConceitoAnt) {
                int tot = conceitos_total();
                if (tot > 0) conceito_selecionado_ = (conceito_selecionado_ - 1 + tot) % tot;
                return;
            }
            if (b.id == kBtnConceitoProx) {
                int tot = conceitos_total();
                if (tot > 0) conceito_selecionado_ = (conceito_selecionado_ + 1) % tot;
                return;
            }
            if (b.id >= kBtnAlgoAbaBase && b.id < kBtnAlgoAbaBase + 4) {
                algo_aba_ = b.id - kBtnAlgoAbaBase;
                return;
            }
            if (b.id == kBtnAlgoAnt) {
                if (algo_aba_ == 0 && busca_passo_atual_ > 0) --busca_passo_atual_;
                else if (algo_aba_ == 1 && fisher_passo_atual_ > 0) --fisher_passo_atual_;
                else if (algo_aba_ == 3 && ptr_passo_ > 0) --ptr_passo_;
                return;
            }
            if (b.id == kBtnAlgoProx) {
                if (algo_aba_ == 0 && busca_passo_atual_ + 1 < busca_qtd_passos_) ++busca_passo_atual_;
                else if (algo_aba_ == 1 && fisher_passo_atual_ + 1 < fisher_qtd_passos_) ++fisher_passo_atual_;
                else if (algo_aba_ == 3 && ptr_passo_ < static_cast<int>(algo_input_ptr_.size())) ++ptr_passo_;
                return;
            }
            if (b.id == kBtnAlgoReset) {
                if (algo_aba_ == 0) {
                    recalcular_busca_binaria();
                } else if (algo_aba_ == 1) {
                    fisher_semente_ += 17u;
                    recalcular_fisher_yates();
                } else if (algo_aba_ == 2) {
                    recalcular_permutacoes();
                } else if (algo_aba_ == 3) {
                    ptr_passo_ = 0;
                }
                return;
            }
            if (b.id >= kBtnAlgoPresetBase && b.id < kBtnAlgoPresetBase + 3) {
                int p = b.id - kBtnAlgoPresetBase;
                if (algo_aba_ == 0) {
                    static const char *kPresetsB[3] = {"PIANO", "AGUA", "ZEBRA"};
                    algo_input_busca_ = kPresetsB[p];
                    recalcular_busca_binaria();
                } else if (algo_aba_ == 1) {
                    static const char *kPresetsF[3] = {"AMORES", "MATRIX", "LETRAS"};
                    algo_input_fisher_ = kPresetsF[p];
                    fisher_semente_ += 13u;
                    recalcular_fisher_yates();
                } else if (algo_aba_ == 2) {
                    static const char *kPresetsP[3] = {"SOL", "AMOR", "LETRA"};
                    algo_input_perm_ = kPresetsP[p];
                    recalcular_permutacoes();
                } else if (algo_aba_ == 3) {
                    static const char *kPresetsPtr[3] = {"WMLETRAS", "PONTEIRO", "CODIGO"};
                    algo_input_ptr_ = kPresetsPtr[p];
                    ptr_passo_ = 0;
                }
                return;
            }
            if (b.id == kBtnTestarCodigo) {
                if (codigo_secreto_input_ == "67") {
                    bonus_easter_egg_ = 500;
                    easter_egg_ativado_ = true;
                    tela_ = TelaGui::EasterEgg;
                } else {
                    definir_feedback("Código inválido!", kCorCoral, 2.0f);
                }
                return;
            }
            if (b.id == kBtnEmbaralhar) {
                roda_.embaralhar();
                return;
            }
            if (b.id == kBtnDica) {
                usar_dica();
                return;
            }
            if (b.id == kBtnNovaRoda) {
                ++indice_fase_;
                preparar_fase_atual();
                return;
            }
            if (b.id == kBtnSalvarSair) {
                salvar_pontuacao_atual();
                motivo_fim_ = "Partida encerrada e pontuação salva!";
                tela_ = TelaGui::Vitoria;
                return;
            }
            if (b.id == kBtnProximaFase) {
                ++indice_fase_;
                preparar_fase_atual();
                tela_ = TelaGui::Jogando;
                return;
            }
            if (b.id == kBtnMenuFinal) {
                salvar_pontuacao_atual();
                tela_ = TelaGui::MenuPrincipal;
                return;
            }
        }
    }
}

void GuiApp::ao_mover_mouse(float x, float y) {
    mouse_x_ = x;
    mouse_y_ = y;
    hover_id_ = -1;
    for (const auto &b : botoes_frame_) {
        if (b.contem(x, y)) {
            hover_id_ = b.id;
            break;
        }
    }
    if (tela_ == TelaGui::Jogando && roda_.esta_arrastando()) {
        roda_.atualizar_arrasto(x, y);
    }
}

void GuiApp::ao_soltar_mouse(float x, float y, int botao) {
    mouse_x_ = x;
    mouse_y_ = y;
    if (botao == 1 && tela_ == TelaGui::Jogando && roda_.esta_arrastando()) {
        std::string formada = roda_.finalizar_arrasto();
        submeter_palavra(formada);
    }
}

void GuiApp::ao_teclar(uint32_t keysym, char ascii_char) {
    if (tela_ == TelaGui::BoasVindas) {
        if (keysym == XK_Return || keysym == XK_KP_Enter) {
            if (nome_jogador_.empty()) nome_jogador_ = "JOGADOR";
            tela_ = TelaGui::MenuPrincipal;
        } else if (keysym == XK_BackSpace) {
            if (!nome_jogador_.empty()) nome_jogador_.pop_back();
        } else if (std::isalnum(static_cast<unsigned char>(ascii_char)) || ascii_char == '_' || ascii_char == ' ') {
            if (nome_jogador_.size() < 20) {
                nome_jogador_.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ascii_char))));
            }
        }
        return;
    }

    if (tela_ == TelaGui::MenuPrincipal) {
        if (keysym == XK_Up) {
            menu_selecionado_ = (menu_selecionado_ + kNumItensMenu - 1) % kNumItensMenu;
        } else if (keysym == XK_Down) {
            menu_selecionado_ = (menu_selecionado_ + 1) % kNumItensMenu;
        } else if (keysym == XK_Left || keysym == XK_Right) {
            if (menu_selecionado_ < 5) menu_selecionado_ += 5;
            else if (menu_selecionado_ < 10) menu_selecionado_ -= 5;
        } else if (keysym == XK_Return || keysym == XK_KP_Enter) {
            acionar_botao_menu(menu_selecionado_);
        }
        return;
    }

    if (tela_ == TelaGui::ConceitosAPC) {
        int tot = conceitos_total();
        if (keysym == XK_Escape) {
            tela_ = TelaGui::MenuPrincipal;
        } else if (tot > 0 && (keysym == XK_Up || keysym == XK_Left)) {
            conceito_selecionado_ = (conceito_selecionado_ - 1 + tot) % tot;
        } else if (tot > 0 && (keysym == XK_Down || keysym == XK_Right)) {
            conceito_selecionado_ = (conceito_selecionado_ + 1) % tot;
        }
        return;
    }

    if (tela_ == TelaGui::AlgoritmosPassoAPasso) {
        if (keysym == XK_Escape) {
            tela_ = TelaGui::MenuPrincipal;
            return;
        }
        if (keysym == XK_Tab) {
            algo_aba_ = (algo_aba_ + 1) % 4;
            return;
        }
        if (keysym == XK_Return || keysym == XK_KP_Enter || keysym == XK_Right) {
            if (algo_aba_ == 0 && busca_passo_atual_ + 1 < busca_qtd_passos_) ++busca_passo_atual_;
            else if (algo_aba_ == 1 && fisher_passo_atual_ + 1 < fisher_qtd_passos_) ++fisher_passo_atual_;
            else if (algo_aba_ == 3 && ptr_passo_ < static_cast<int>(algo_input_ptr_.size())) ++ptr_passo_;
            return;
        }
        if (keysym == XK_Left) {
            if (algo_aba_ == 0 && busca_passo_atual_ > 0) --busca_passo_atual_;
            else if (algo_aba_ == 1 && fisher_passo_atual_ > 0) --fisher_passo_atual_;
            else if (algo_aba_ == 3 && ptr_passo_ > 0) --ptr_passo_;
            return;
        }
        if (keysym == XK_BackSpace) {
            if (algo_aba_ == 0 && !algo_input_busca_.empty()) {
                algo_input_busca_.pop_back();
                recalcular_busca_binaria();
            } else if (algo_aba_ == 1 && !algo_input_fisher_.empty()) {
                algo_input_fisher_.pop_back();
                recalcular_fisher_yates();
            } else if (algo_aba_ == 2 && !algo_input_perm_.empty()) {
                algo_input_perm_.pop_back();
                recalcular_permutacoes();
            } else if (algo_aba_ == 3 && !algo_input_ptr_.empty()) {
                algo_input_ptr_.pop_back();
                ptr_passo_ = 0;
            }
            return;
        }
        if (std::isalpha(static_cast<unsigned char>(ascii_char))) {
            char up = static_cast<char>(std::toupper(static_cast<unsigned char>(ascii_char)));
            if (algo_aba_ == 0 && algo_input_busca_.size() < 12) {
                algo_input_busca_.push_back(up);
                recalcular_busca_binaria();
            } else if (algo_aba_ == 1 && algo_input_fisher_.size() < 10) {
                algo_input_fisher_.push_back(up);
                recalcular_fisher_yates();
            } else if (algo_aba_ == 2 && algo_input_perm_.size() < static_cast<size_t>(MAX_LEN_PERMUTACAO)) {
                algo_input_perm_.push_back(up);
                recalcular_permutacoes();
            } else if (algo_aba_ == 3 && algo_input_ptr_.size() < 12) {
                algo_input_ptr_.push_back(up);
                ptr_passo_ = 0;
            }
        }
        return;
    }

    if (tela_ == TelaGui::Configuracoes) {
        if (keysym == XK_BackSpace) {
            if (!codigo_secreto_input_.empty()) codigo_secreto_input_.pop_back();
        } else if (keysym == XK_Return || keysym == XK_KP_Enter) {
            if (codigo_secreto_input_ == "67") {
                bonus_easter_egg_ = 500;
                easter_egg_ativado_ = true;
                tela_ = TelaGui::EasterEgg;
            } else {
                definir_feedback("Código inválido!", kCorCoral, 2.0f);
            }
        } else if (keysym == XK_Escape) {
            tela_ = TelaGui::MenuPrincipal;
        } else if (std::isdigit(static_cast<unsigned char>(ascii_char))) {
            if (codigo_secreto_input_.size() < 8) {
                codigo_secreto_input_.push_back(ascii_char);
            }
        }
        return;
    }

    if (tela_ == TelaGui::Jogando) {
        if (keysym == XK_Escape) {
            roda_.limpar_caminho();
        } else if (keysym == XK_BackSpace) {
            roda_.remover_ultima_letra();
        } else if (keysym == XK_space) {
            roda_.embaralhar();
        } else if (keysym == XK_Return || keysym == XK_KP_Enter) {
            std::string formada = roda_.confirmar_caminho();
            submeter_palavra(formada);
        } else if (std::isalpha(static_cast<unsigned char>(ascii_char))) {
            roda_.adicionar_letra_teclado(ascii_char);
        }
        return;
    }

    if (keysym == XK_Escape) {
        tela_ = TelaGui::MenuPrincipal;
    } else if ((keysym == XK_Return || keysym == XK_KP_Enter) && tela_ == TelaGui::FaseConcluida) {
        ++indice_fase_;
        preparar_fase_atual();
        tela_ = TelaGui::Jogando;
    }
}

void GuiApp::desenhar_fundo_matrix(Canvas2D &canvas) {
    canvas.limpar(kCorFundo);
    for (const auto &col : chuva_matrix_) {
        for (int i = 0; i < col.comprimento; ++i) {
            float cy = col.y - static_cast<float>(i) * 18.0f;
            if (cy < -20.0f || cy > static_cast<float>(canvas.altura()) + 20.0f) continue;
            uint32_t bit = ((col.semente + static_cast<uint32_t>(i) * 13u) >> 1) & 1u;
            uint32_t alpha = (i == 0) ? 0x48u : static_cast<uint32_t>(std::max(8, 34 - i * 4));
            uint32_t cor = (alpha << 24) | 0x0000ff88u;
            canvas.texto(bit ? "1" : "0", col.x, cy, 13.0f, cor, i == 0, true);
        }
    }
}

void GuiApp::desenhar_botao(Canvas2D &canvas, int id, float x, float y, float w, float h,
                            const std::string &rotulo, uint32_t cor_destaque,
                            bool selecionado, bool primario) {
    botoes_frame_.push_back({x, y, w, h, id});
    bool hover = (hover_id_ == id) || selecionado;
    uint32_t fundo = primario ? (hover ? 0xFF12472du : 0xFF0e3522u)
                              : (hover ? kCorPainelHover : kCorPainel);
    uint32_t borda = hover ? cor_destaque : kCorBorda;
    float espessura = hover ? 2.2f : 1.4f;

    canvas.retangulo_arredondado(x, y, w, h, 10.0f, fundo);
    canvas.retangulo_arredondado_borda(x, y, w, h, 10.0f, espessura, borda);
    canvas.texto_centralizado(rotulo, x + w * 0.5f, y + h * 0.5f, 16.0f,
                              hover ? kCorTexto : 0xFFc8e6d5u, hover || primario, false);
}

void GuiApp::desenhar_multilinha(Canvas2D &canvas, const std::string &texto,
                                 float x, float y, float max_w, float tamanho_px,
                                 float line_h, uint32_t cor, bool negrito, bool mono,
                                 int max_linhas) {
    float cy = y;
    int linhas_desenhadas = 0;
    std::istringstream paragrafos(texto);
    std::string paragrafo;

    while (std::getline(paragrafos, paragrafo) && linhas_desenhadas < max_linhas) {
        if (paragrafo.empty()) {
            cy += line_h * 0.6f;
            ++linhas_desenhadas;
            continue;
        }
        // Em blocos de código monoespaçados, respeita indentação original por linha
        if (mono && canvas.medir_texto(paragrafo, tamanho_px, negrito, mono).largura <= max_w) {
            canvas.texto(paragrafo, x, cy, tamanho_px, cor, negrito, mono);
            cy += line_h;
            ++linhas_desenhadas;
            continue;
        }
        std::istringstream palavras(paragrafo);
        std::string palavra;
        std::string linha_atual;
        while (palavras >> palavra) {
            std::string candidata = linha_atual.empty() ? palavra : (linha_atual + " " + palavra);
            if (!linha_atual.empty() &&
                canvas.medir_texto(candidata, tamanho_px, negrito, mono).largura > max_w) {
                canvas.texto(linha_atual, x, cy, tamanho_px, cor, negrito, mono);
                cy += line_h;
                ++linhas_desenhadas;
                if (linhas_desenhadas >= max_linhas) return;
                linha_atual = palavra;
            } else {
                linha_atual = candidata;
            }
        }
        if (!linha_atual.empty() && linhas_desenhadas < max_linhas) {
            canvas.texto(linha_atual, x, cy, tamanho_px, cor, negrito, mono);
            cy += line_h;
            ++linhas_desenhadas;
        }
    }
}

void GuiApp::renderizar(Canvas2D &canvas) {
    botoes_frame_.clear();
    desenhar_fundo_matrix(canvas);

    switch (tela_) {
        case TelaGui::BoasVindas: renderizar_boas_vindas(canvas); break;
        case TelaGui::MenuPrincipal: renderizar_menu_principal(canvas); break;
        case TelaGui::ConfigurarDesafio: renderizar_config_desafio(canvas); break;
        case TelaGui::ConceitosAPC: renderizar_conceitos_apc(canvas); break;
        case TelaGui::AlgoritmosPassoAPasso: renderizar_algoritmos_passo(canvas); break;
        case TelaGui::Instrucoes: renderizar_instrucoes(canvas); break;
        case TelaGui::Ranking: renderizar_ranking(canvas); break;
        case TelaGui::Configuracoes: renderizar_configuracoes(canvas); break;
        case TelaGui::EasterEgg: renderizar_easter_egg(canvas); break;
        case TelaGui::Jogando: renderizar_jogando(canvas); break;
        case TelaGui::FaseConcluida: renderizar_fase_concluida(canvas); break;
        case TelaGui::Vitoria: renderizar_vitoria(canvas); break;
    }

    if (!mensagem_feedback_.empty()) {
        float fw = std::min(680.0f, static_cast<float>(canvas.largura()) - 80.0f);
        float fx = (static_cast<float>(canvas.largura()) - fw) * 0.5f;
        float fy = static_cast<float>(canvas.altura()) - 58.0f;
        canvas.retangulo_arredondado(fx, fy, fw, 38.0f, 10.0f, 0xEE0a1711u);
        canvas.retangulo_arredondado_borda(fx, fy, fw, 38.0f, 10.0f, 1.8f, cor_feedback_);
        canvas.texto_centralizado(mensagem_feedback_, fx + fw * 0.5f, fy + 19.0f, 15.0f,
                                  cor_feedback_, true, false);
    }
}

void GuiApp::renderizar_boas_vindas(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float card_w = std::min(640.0f, w - 80.0f);
    float card_h = 440.0f;
    float cx = (w - card_w) * 0.5f;
    float cy = (h - card_h) * 0.5f;

    canvas.circulo_brilho_radial(w * 0.5f, cy + 75.0f, 10.0f, 220.0f, 0x3300ff88u, 0x0000ff88u);
    canvas.retangulo_arredondado(cx, cy, card_w, card_h, 18.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, card_w, card_h, 18.0f, 2.0f, kCorEsmeralda);

    canvas.texto_centralizado("WMLETRAS", w * 0.5f, cy + 62.0f, 46.0f, kCorEsmeralda, true, false);
    canvas.texto_centralizado("CAÇA-PALAVRAS EM RODA • EDIÇÃO MATRIX PT-BR",
                              w * 0.5f, cy + 106.0f, 14.0f, kCorCiano, true, true);

    std::string badge = "Banco PT-BR: " + formatar_milhar(dict_.total_palavras()) + " palavras";
    float bw = 340.0f;
    canvas.retangulo_arredondado((w - bw) * 0.5f, cy + 132.0f, bw, 32.0f, 16.0f, kCorPainelEscuro);
    canvas.retangulo_arredondado_borda((w - bw) * 0.5f, cy + 132.0f, bw, 32.0f, 16.0f, 1.2f, kCorCiano);
    canvas.texto_centralizado(badge, w * 0.5f, cy + 148.0f, 13.0f, kCorCiano, true, true);

    canvas.texto("DIGITE SEU NOME DE JOGADOR:", cx + 70.0f, cy + 200.0f, 14.0f, kCorTextoSuave, true, false);
    float box_w = card_w - 140.0f;
    canvas.retangulo_arredondado(cx + 70.0f, cy + 230.0f, box_w, 48.0f, 10.0f, kCorPainelEscuro);
    canvas.retangulo_arredondado_borda(cx + 70.0f, cy + 230.0f, box_w, 48.0f, 10.0f, 1.8f, kCorEsmeralda);
    std::string texto_box = nome_jogador_ + "_";
    canvas.texto(texto_box, cx + 88.0f, cy + 242.0f, 20.0f, kCorTexto, true, true);

    desenhar_botao(canvas, kBtnEntrar, (w - 220.0f) * 0.5f, cy + 320.0f, 220.0f, 52.0f,
                   "ENTRAR", kCorEsmeralda, true, true);
    canvas.texto_centralizado("Pressione ENTER para continuar", w * 0.5f, cy + 398.0f, 13.0f,
                              kCorTextoSuave, false, false);
}

void GuiApp::renderizar_menu_principal(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());

    canvas.texto_centralizado("WMLETRAS // MENU PRINCIPAL", w * 0.5f, 48.0f, 30.0f, kCorEsmeralda, true, false);
    std::string sub = "Jogador: " + nome_jogador_ + "   |   Banco PT-BR: " +
                      formatar_milhar(dict_.total_palavras()) + " palavras   |   Modo Didático APC: " +
                      (modo_como_funciona_ ? "ON" : "OFF");
    canvas.texto_centralizado(sub, w * 0.5f, 82.0f, 13.5f, kCorCiano, false, true);

    const char *rotulos[kNumItensMenu] = {
        "Campanha (Banco PT-BR)",
        "Modo Infinito",
        "Modo Desafio (Cronômetro)",
        "Fases Clássicas (entrada.txt)",
        "Configurar Desafio",
        "Conceitos de APC (Glossário)",
        "Algoritmos Passo a Passo",
        "Ranking (Top 10)",
        "Instruções",
        "Configurações & Modo APC",
        "Sair"
    };
    const uint32_t cores[kNumItensMenu] = {
        kCorEsmeralda, kCorCiano, kCorDourado, kCorEsmeralda, kCorTextoSuave,
        kCorCiano, kCorDourado, kCorDourado, kCorTexto, kCorEsmeralda,
        kCorCoral
    };

    float gap_col = 28.0f;
    float col_w = std::min(440.0f, (w - 110.0f - gap_col) * 0.5f);
    float left_x = w * 0.5f - gap_col * 0.5f - col_w;
    float right_x = w * 0.5f + gap_col * 0.5f;
    float card_y = 114.0f;
    float card_h = 398.0f;

    // Painel esquerdo: JOGAR
    canvas.retangulo_arredondado(left_x - 16.0f, card_y, col_w + 32.0f, card_h, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(left_x - 16.0f, card_y, col_w + 32.0f, card_h, 16.0f, 1.5f, kCorBorda);
    canvas.texto_centralizado("MODOS DE JOGO", left_x + col_w * 0.5f, card_y + 28.0f, 15.0f, kCorEsmeralda, true, true);

    // Painel direito: APRENDER APC & SISTEMA
    canvas.retangulo_arredondado(right_x - 16.0f, card_y, col_w + 32.0f, card_h, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(right_x - 16.0f, card_y, col_w + 32.0f, card_h, 16.0f, 1.5f, kCorCiano);
    canvas.texto_centralizado("FERRAMENTA DIDÁTICA DE APC", right_x + col_w * 0.5f, card_y + 28.0f, 15.0f, kCorCiano, true, true);

    float btn_h = 54.0f;
    float gap_y = 14.0f;
    float start_y = card_y + 56.0f;

    for (int i = 0; i < 5; ++i) {
        desenhar_botao(canvas, kBtnMenuBase + i, left_x, start_y + static_cast<float>(i) * (btn_h + gap_y),
                       col_w, btn_h, rotulos[i], cores[i], menu_selecionado_ == i, i == 0);
    }
    for (int i = 0; i < 5; ++i) {
        int idx = 5 + i;
        desenhar_botao(canvas, kBtnMenuBase + idx, right_x, start_y + static_cast<float>(i) * (btn_h + gap_y),
                       col_w, btn_h, rotulos[idx], cores[idx], menu_selecionado_ == idx, idx == 5 || idx == 6);
    }

    // Botão Sair centralizado embaixo
    float sair_y = std::min(h - 90.0f, card_y + card_h + 26.0f);
    desenhar_botao(canvas, kBtnMenuBase + kIdxMenuSair, (w - 260.0f) * 0.5f, sair_y,
                   260.0f, 48.0f, rotulos[kIdxMenuSair], kCorCoral,
                   menu_selecionado_ == kIdxMenuSair, false);
}

void GuiApp::renderizar_conceitos_apc(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    int total = conceitos_total();
    if (total <= 0) return;
    if (conceito_selecionado_ < 0 || conceito_selecionado_ >= total) {
        conceito_selecionado_ = 0;
    }

    canvas.texto_centralizado("CONCEITOS DE APC // GLOSSÁRIO INTERATIVO", w * 0.5f, 36.0f,
                              24.0f, kCorCiano, true, false);

    // Coluna esquerda: lista de todos os 15 conceitos
    float list_x = 24.0f;
    float list_y = 66.0f;
    float list_w = 340.0f;
    float list_h = h - 146.0f;
    canvas.retangulo_arredondado(list_x, list_y, list_w, list_h, 14.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(list_x, list_y, list_w, list_h, 14.0f, 1.5f, kCorBorda);

    float item_h = (list_h - 24.0f) / static_cast<float>(total);
    item_h = std::min(36.0f, item_h);
    float iy = list_y + 12.0f;
    for (int i = 0; i < total; ++i) {
        const ConceitoAPC *c = conceitos_obter(i);
        if (!c) continue;
        int id = kBtnConceitoBase + i;
        bool sel = (i == conceito_selecionado_);
        bool hov = (hover_id_ == id) || sel;
        botoes_frame_.push_back({list_x + 10.0f, iy, list_w - 20.0f, item_h - 4.0f, id});

        uint32_t bg = sel ? 0xFF0e3522u : (hov ? kCorPainelHover : kCorPainelEscuro);
        uint32_t bd = sel ? kCorEsmeralda : (hov ? kCorCiano : kCorBorda);
        canvas.retangulo_arredondado(list_x + 10.0f, iy, list_w - 20.0f, item_h - 4.0f, 7.0f, bg);
        canvas.retangulo_arredondado_borda(list_x + 10.0f, iy, list_w - 20.0f, item_h - 4.0f,
                                           7.0f, sel ? 1.8f : 1.0f, bd);
        std::string label = std::to_string(i + 1) + ". " + c->titulo;
        canvas.texto(label, list_x + 20.0f, iy + (item_h - 18.0f) * 0.5f, 13.0f,
                     sel ? kCorEsmeralda : kCorTexto, sel, false);
        iy += item_h;
    }

    // Coluna direita: detalhes do conceito selecionado
    const ConceitoAPC *atual = conceitos_obter(conceito_selecionado_);
    float det_x = list_x + list_w + 20.0f;
    float det_y = list_y;
    float det_w = w - det_x - 24.0f;
    float det_h = list_h;
    canvas.retangulo_arredondado(det_x, det_y, det_w, det_h, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(det_x, det_y, det_w, det_h, 16.0f, 2.0f, kCorCiano);

    if (atual) {
        std::string badge = "CONCEITO " + std::to_string(conceito_selecionado_ + 1) +
                            " DE " + std::to_string(total);
        canvas.retangulo_arredondado(det_x + 24.0f, det_y + 22.0f, 180.0f, 28.0f, 14.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(det_x + 24.0f, det_y + 22.0f, 180.0f, 28.0f, 14.0f, 1.2f, kCorCiano);
        canvas.texto_centralizado(badge, det_x + 114.0f, det_y + 36.0f, 12.5f, kCorCiano, true, true);

        canvas.texto(atual->titulo, det_x + 24.0f, det_y + 66.0f, 26.0f, kCorEsmeralda, true, false);

        // Bloco: O QUE É
        canvas.texto("O QUE É:", det_x + 24.0f, det_y + 118.0f, 14.0f, kCorDourado, true, true);
        desenhar_multilinha(canvas, atual->explicacao, det_x + 24.0f, det_y + 144.0f,
                            det_w - 48.0f, 15.5f, 24.0f, kCorTexto, false, false, 6);

        // Bloco: TRECHO REAL DE CÓDIGO
        float code_y = det_y + 266.0f;
        float code_h = 156.0f;
        canvas.texto("TRECHO REAL DO PROJETO:", det_x + 24.0f, code_y - 24.0f, 14.0f, kCorEsmeralda, true, true);
        canvas.retangulo_arredondado(det_x + 24.0f, code_y, det_w - 48.0f, code_h, 10.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(det_x + 24.0f, code_y, det_w - 48.0f, code_h, 10.0f, 1.4f, kCorEsmeralda);
        desenhar_multilinha(canvas, atual->codigo, det_x + 40.0f, code_y + 20.0f,
                            det_w - 80.0f, 14.5f, 24.0f, 0xFF9dffcbU, false, true, 6);

        // Bloco: ONDE VER NO PROJETO
        float ref_y = code_y + code_h + 24.0f;
        canvas.texto("ONDE VER NO PROJETO:", det_x + 24.0f, ref_y, 14.0f, kCorCiano, true, true);
        canvas.retangulo_arredondado(det_x + 24.0f, ref_y + 26.0f, det_w - 48.0f, 44.0f, 10.0f, 0xFF0b2229u);
        canvas.retangulo_arredondado_borda(det_x + 24.0f, ref_y + 26.0f, det_w - 48.0f, 44.0f, 10.0f, 1.3f, kCorCiano);
        canvas.texto(atual->onde_ver, det_x + 40.0f, ref_y + 39.0f, 15.0f, kCorCiano, true, true);
    }

    // Rodapé de navegação
    float by = h - 64.0f;
    desenhar_botao(canvas, kBtnConceitoAnt, det_x, by, 170.0f, 44.0f, "◀ ANTERIOR", kCorCiano);
    desenhar_botao(canvas, kBtnConceitoProx, det_x + 186.0f, by, 170.0f, 44.0f, "PRÓXIMO ▶", kCorEsmeralda);
    desenhar_botao(canvas, kBtnVoltar, w - 204.0f, by, 180.0f, 44.0f, "VOLTAR (ESC)", kCorCoral);
}

void GuiApp::renderizar_algoritmos_passo(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());

    canvas.texto_centralizado("ALGORITMOS PASSO A PASSO // MODO DIDÁTICO C11", w * 0.5f, 34.0f,
                              24.0f, kCorDourado, true, false);

    // Barra superior com as 4 abas
    const char *abas[4] = {
        "1. Busca Binária",
        "2. Fisher-Yates",
        "3. Recursão (Permutações)",
        "4. Aritmética de Ponteiros"
    };
    float tab_w = (w - 84.0f) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        desenhar_botao(canvas, kBtnAlgoAbaBase + i, 24.0f + static_cast<float>(i) * (tab_w + 12.0f),
                       60.0f, tab_w, 42.0f, abas[i],
                       (algo_aba_ == i) ? kCorDourado : kCorCiano,
                       algo_aba_ == i, algo_aba_ == i);
    }

    // Card principal
    float cx = 24.0f;
    float cy = 114.0f;
    float cw = w - 48.0f;
    float ch = h - 194.0f;
    canvas.retangulo_arredondado(cx, cy, cw, ch, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 16.0f, 1.8f, kCorDourado);

    if (algo_aba_ == 0) {
        // ── ABA 0: BUSCA BINÁRIA ─────────────────────────────────────────
        canvas.texto("PALAVRA BUSCADA (digite A-Z ou escolha um preset):", cx + 26.0f, cy + 20.0f,
                     14.0f, kCorTextoSuave, true, false);
        canvas.retangulo_arredondado(cx + 26.0f, cy + 44.0f, 240.0f, 40.0f, 8.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(cx + 26.0f, cy + 44.0f, 240.0f, 40.0f, 8.0f, 1.5f, kCorEsmeralda);
        canvas.texto(algo_input_busca_ + "_", cx + 40.0f, cy + 54.0f, 18.0f, kCorEsmeralda, true, true);

        const char *presets[3] = {"PIANO", "AGUA", "ZEBRA"};
        for (int p = 0; p < 3; ++p) {
            desenhar_botao(canvas, kBtnAlgoPresetBase + p, cx + 286.0f + static_cast<float>(p) * 116.0f,
                           cy + 44.0f, 106.0f, 40.0f, presets[p], kCorCiano);
        }

        if (busca_qtd_passos_ > 0) {
            int idx_p = std::min(busca_passo_atual_, busca_qtd_passos_ - 1);
            const PassoBuscaBinaria &st = busca_passos_[idx_p];

            std::string badge = "PASSO " + std::to_string(idx_p + 1) + " / " + std::to_string(busca_qtd_passos_);
            canvas.texto(badge, cx + cw - 170.0f, cy + 54.0f, 16.0f, kCorDourado, true, true);

            // Grade 6x3 da lista ordenada destacando [inicio, fim] e meio
            float gx0 = cx + 26.0f;
            float gy0 = cy + 106.0f;
            float cell_w = (cw - 52.0f - 5.0f * 10.0f) / 6.0f;
            float cell_h = 58.0f;
            for (int i = 0; i < kNumPalavrasBusca; ++i) {
                int row = i / 6;
                int col = i % 6;
                float tx = gx0 + static_cast<float>(col) * (cell_w + 10.0f);
                float ty = gy0 + static_cast<float>(row) * (cell_h + 10.0f);

                bool eh_meio = (i == st.meio);
                bool no_interv = (i >= st.inicio && i <= st.fim);
                uint32_t bg = eh_meio ? 0xFF362808u : (no_interv ? 0xFF0e2d1eu : kCorPainelEscuro);
                uint32_t bd = eh_meio ? kCorDourado : (no_interv ? kCorEsmeralda : 0xFF14261du);
                uint32_t ct = eh_meio ? kCorDourado : (no_interv ? kCorTexto : 0xFF395948u);

                canvas.retangulo_arredondado(tx, ty, cell_w, cell_h, 8.0f, bg);
                canvas.retangulo_arredondado_borda(tx, ty, cell_w, cell_h, 8.0f, eh_meio ? 2.4f : 1.2f, bd);
                canvas.texto("[" + std::to_string(i) + "]", tx + 8.0f, ty + 6.0f, 11.5f,
                             eh_meio ? kCorDourado : kCorTextoSuave, false, true);
                canvas.texto_centralizado(kPalavrasBusca[i], tx + cell_w * 0.5f, ty + 36.0f,
                                          15.5f, ct, eh_meio || no_interv, true);
            }

            // Painel de explicação do passo atual
            float exp_y = gy0 + 3.0f * (cell_h + 10.0f) + 18.0f;
            canvas.retangulo_arredondado(cx + 26.0f, exp_y, cw - 52.0f, 138.0f, 12.0f, kCorPainelEscuro);
            canvas.retangulo_arredondado_borda(cx + 26.0f, exp_y, cw - 52.0f, 138.0f, 12.0f, 1.5f, kCorCiano);

            std::string l1 = "Intervalo ativo: [inicio=" + std::to_string(st.inicio) +
                             ", fim=" + std::to_string(st.fim) + "]  (" +
                             std::to_string(st.fim - st.inicio + 1) + " elementos restantes)";
            std::string l2 = "Meio: inicio + (fim - inicio) / 2 = " + std::to_string(st.meio) +
                             "  ->  lista[" + std::to_string(st.meio) + "] = \"" + st.palavra_meio + "\"";
            std::string l3;
            uint32_t cor_dec = kCorDourado;
            if (st.comparacao == 0) {
                l3 = "DECISÃO: \"" + std::string(st.palavra_meio) + "\" == \"" + algo_input_busca_ +
                     "\" -> ENCONTRADA no índice " + std::to_string(st.meio) + " em " +
                     std::to_string(busca_qtd_passos_) + " passo(s)!";
                cor_dec = kCorEsmeralda;
            } else if (st.comparacao < 0) {
                l3 = "DECISÃO: \"" + std::string(st.palavra_meio) + "\" < \"" + algo_input_busca_ +
                     "\" -> descarta metade esquerda (inicio = " + std::to_string(st.meio + 1) + ")";
            } else {
                l3 = "DECISÃO: \"" + std::string(st.palavra_meio) + "\" > \"" + algo_input_busca_ +
                     "\" -> descarta metade direita (fim = " + std::to_string(st.meio - 1) + ")";
            }
            std::string l4 = (idx_p + 1 == busca_qtd_passos_ && busca_encontrado_ < 0)
                                 ? "FIM: Intervalo esvaziou -> palavra NÃO existe na lista! (Busca linear testaria 18)"
                                 : "Complexidade O(log n) — pressione ENTER ou clique em PRÓXIMO PASSO.";

            canvas.texto(l1, cx + 44.0f, exp_y + 18.0f, 15.0f, kCorTexto, false, true);
            canvas.texto(l2, cx + 44.0f, exp_y + 46.0f, 15.0f, kCorCiano, true, true);
            canvas.texto(l3, cx + 44.0f, exp_y + 76.0f, 15.0f, cor_dec, true, false);
            canvas.texto(l4, cx + 44.0f, exp_y + 106.0f, 13.5f, kCorTextoSuave, false, false);
        }
    } else if (algo_aba_ == 1) {
        // ── ABA 1: FISHER-YATES ──────────────────────────────────────────
        canvas.texto("LETRAS PARA EMBARALHAR (digite A-Z ou escolha preset):", cx + 26.0f, cy + 20.0f,
                     14.0f, kCorTextoSuave, true, false);
        canvas.retangulo_arredondado(cx + 26.0f, cy + 44.0f, 240.0f, 40.0f, 8.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(cx + 26.0f, cy + 44.0f, 240.0f, 40.0f, 8.0f, 1.5f, kCorEsmeralda);
        canvas.texto(algo_input_fisher_ + "_", cx + 40.0f, cy + 54.0f, 18.0f, kCorEsmeralda, true, true);

        const char *presets[3] = {"AMORES", "MATRIX", "LETRAS"};
        for (int p = 0; p < 3; ++p) {
            desenhar_botao(canvas, kBtnAlgoPresetBase + p, cx + 286.0f + static_cast<float>(p) * 116.0f,
                           cy + 44.0f, 106.0f, 40.0f, presets[p], kCorCiano);
        }

        if (fisher_qtd_passos_ > 0) {
            int idx_p = std::min(fisher_passo_atual_, fisher_qtd_passos_ - 1);
            const PassoFisherYates &st = fisher_passos_[idx_p];

            std::string badge = "TROCA " + std::to_string(idx_p + 1) + " / " + std::to_string(fisher_qtd_passos_);
            canvas.texto(badge, cx + cw - 170.0f, cy + 54.0f, 16.0f, kCorDourado, true, true);

            auto desenhar_fileira = [&](const char *rotulo, const char *vet, float fy) {
                canvas.texto(rotulo, cx + 30.0f, fy + 22.0f, 16.0f, kCorCiano, true, true);
                size_t n = std::strlen(vet);
                float bx = cx + 160.0f;
                for (size_t k = 0; k < n; ++k) {
                    bool dest = (static_cast<int>(k) == st.i || static_cast<int>(k) == st.j);
                    uint32_t bg = dest ? 0xFF362808u : kCorPainelEscuro;
                    uint32_t bd = dest ? kCorDourado : kCorEsmeralda;
                    canvas.retangulo_arredondado(bx, fy, 68.0f, 68.0f, 10.0f, bg);
                    canvas.retangulo_arredondado_borda(bx, fy, 68.0f, 68.0f, 10.0f, dest ? 2.6f : 1.4f, bd);
                    canvas.texto_centralizado(std::string(1, vet[k]), bx + 34.0f, fy + 34.0f,
                                              26.0f, dest ? kCorDourado : kCorTexto, true, false);
                    canvas.texto_centralizado("[" + std::to_string(k) + "]", bx + 34.0f, fy + 82.0f,
                                              12.5f, dest ? kCorDourado : kCorTextoSuave, dest, true);
                    bx += 82.0f;
                }
            };

            desenhar_fileira("ANTES:", st.antes, cy + 122.0f);

            std::string troca = "i = " + std::to_string(st.i) +
                                "  |  sorteado j = " + std::to_string(st.j) +
                                " em [0.." + std::to_string(st.i) + "]   ==>   troca v[" +
                                std::to_string(st.i) + "] ('" + std::string(1, st.antes[st.i]) +
                                "')  <->  v[" + std::to_string(st.j) + "] ('" +
                                std::string(1, st.antes[st.j]) + "')";
            canvas.retangulo_arredondado(cx + 26.0f, cy + 230.0f, cw - 52.0f, 44.0f, 10.0f, 0xFF0b2229u);
            canvas.retangulo_arredondado_borda(cx + 26.0f, cy + 230.0f, cw - 52.0f, 44.0f, 10.0f, 1.4f, kCorDourado);
            canvas.texto_centralizado(troca, cx + cw * 0.5f, cy + 252.0f, 15.5f, kCorDourado, true, true);

            desenhar_fileira("DEPOIS:", st.depois, cy + 296.0f);

            std::string res = "Original: " + algo_input_fisher_ +
                              "   ->   Resultado final embaralhado: " + std::string(fisher_resultado_) +
                              "   (Complexidade O(n), sem viés)";
            canvas.texto(res, cx + 30.0f, cy + 422.0f, 15.0f, kCorEsmeralda, true, true);
        }
    } else if (algo_aba_ == 2) {
        // ── ABA 2: RECURSÃO (PERMUTAÇÕES) ────────────────────────────────
        canvas.texto("PALAVRA CURTA (1 a 5 letras, gera n! permutações por recursão):",
                     cx + 26.0f, cy + 20.0f, 14.0f, kCorTextoSuave, true, false);
        canvas.retangulo_arredondado(cx + 26.0f, cy + 44.0f, 200.0f, 40.0f, 8.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(cx + 26.0f, cy + 44.0f, 200.0f, 40.0f, 8.0f, 1.5f, kCorEsmeralda);
        canvas.texto(algo_input_perm_ + "_", cx + 40.0f, cy + 54.0f, 18.0f, kCorEsmeralda, true, true);

        const char *presets[3] = {"SOL", "AMOR", "LETRA"};
        for (int p = 0; p < 3; ++p) {
            desenhar_botao(canvas, kBtnAlgoPresetBase + p, cx + 246.0f + static_cast<float>(p) * 116.0f,
                           cy + 44.0f, 106.0f, 40.0f, presets[p], kCorCiano);
        }

        std::string info = "Total gerado: " + std::to_string(perm_total_) +
                           " permutações (" + std::to_string(algo_input_perm_.size()) + "!)";
        canvas.texto(info, cx + cw - 330.0f, cy + 54.0f, 15.5f, kCorDourado, true, true);

        int mostrar = std::min(perm_total_, 60);
        float gx0 = cx + 26.0f;
        float gy0 = cy + 106.0f;
        int cols = 10;
        float cw_box = (cw - 52.0f - static_cast<float>(cols - 1) * 8.0f) / static_cast<float>(cols);
        for (int i = 0; i < mostrar; ++i) {
            int r = i / cols;
            int col = i % cols;
            float bx = gx0 + static_cast<float>(col) * (cw_box + 8.0f);
            float by = gy0 + static_cast<float>(r) * 44.0f;
            canvas.retangulo_arredondado(bx, by, cw_box, 36.0f, 6.0f, kCorPainelEscuro);
            canvas.retangulo_arredondado_borda(bx, by, cw_box, 36.0f, 6.0f, 1.1f, kCorEsmeralda);
            canvas.texto_centralizado(perm_saida_[i], bx + cw_box * 0.5f, by + 18.0f,
                                      14.0f, kCorTexto, true, true);
        }
        if (perm_total_ > mostrar) {
            canvas.texto("... exibindo as 60 primeiras de " + std::to_string(perm_total_) + " permutações.",
                         cx + 26.0f, gy0 + 6.0f * 44.0f + 8.0f, 14.0f, kCorTextoSuave, false, true);
        }

        canvas.texto("Função recursiva: permutar_rec() em src/didatico.c — caso base (inicio == fim) + backtracking.",
                     cx + 26.0f, cy + ch - 36.0f, 14.0f, kCorCiano, false, true);
    } else {
        // ── ABA 3: ARITMÉTICA DE PONTEIROS ───────────────────────────────
        canvas.texto("STRING NA MEMÓRIA (digite A-Z ou avance p++ com ENTER):",
                     cx + 26.0f, cy + 20.0f, 14.0f, kCorTextoSuave, true, false);
        canvas.retangulo_arredondado(cx + 26.0f, cy + 44.0f, 240.0f, 40.0f, 8.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(cx + 26.0f, cy + 44.0f, 240.0f, 40.0f, 8.0f, 1.5f, kCorEsmeralda);
        canvas.texto(algo_input_ptr_ + "_", cx + 40.0f, cy + 54.0f, 18.0f, kCorEsmeralda, true, true);

        const char *presets[3] = {"WMLETRAS", "PONTEIRO", "CODIGO"};
        for (int p = 0; p < 3; ++p) {
            desenhar_botao(canvas, kBtnAlgoPresetBase + p, cx + 286.0f + static_cast<float>(p) * 124.0f,
                           cy + 44.0f, 114.0f, 40.0f, presets[p], kCorCiano);
        }

        int tam_total = 0;
        int total_vogais = didatico_contar_vogais_ponteiro(algo_input_ptr_.c_str(), &tam_total);
        int max_pos = static_cast<int>(algo_input_ptr_.size());
        if (ptr_passo_ > max_pos) ptr_passo_ = max_pos;

        float bx = cx + 26.0f;
        float by = cy + 136.0f;
        float cell = std::min(74.0f, (cw - 52.0f) / static_cast<float>(std::max(1, max_pos + 1)) - 8.0f);
        for (int k = 0; k <= max_pos; ++k) {
            bool eh_p = (k == ptr_passo_);
            bool eh_nulo = (k == max_pos);
            char c = eh_nulo ? '\0' : algo_input_ptr_[static_cast<size_t>(k)];
            char cu = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            bool vogal = (!eh_nulo && (cu == 'A' || cu == 'E' || cu == 'I' || cu == 'O' || cu == 'U'));

            uint32_t bg = eh_p ? 0xFF362808u : (vogal ? 0xFF0e3522u : kCorPainelEscuro);
            uint32_t bd = eh_p ? kCorDourado : (eh_nulo ? kCorCoral : (vogal ? kCorEsmeralda : kCorBorda));

            if (eh_p) {
                canvas.texto_centralizado("p ▼", bx + cell * 0.5f, by - 16.0f, 14.0f, kCorDourado, true, true);
            }
            canvas.retangulo_arredondado(bx, by, cell, cell, 8.0f, bg);
            canvas.retangulo_arredondado_borda(bx, by, cell, cell, 8.0f, eh_p ? 2.5f : 1.3f, bd);
            std::string sym = eh_nulo ? "\\0" : std::string(1, c);
            canvas.texto_centralizado(sym, bx + cell * 0.5f, by + cell * 0.5f,
                                      eh_nulo ? 16.0f : 22.0f,
                                      eh_p ? kCorDourado : (eh_nulo ? kCorCoral : kCorTexto), true, true);
            canvas.texto_centralizado("+" + std::to_string(k), bx + cell * 0.5f, by + cell + 16.0f,
                                      12.0f, kCorTextoSuave, false, true);
            bx += cell + 8.0f;
        }

        // Caixa explicativa da posição atual do ponteiro p
        float exp_y = by + cell + 52.0f;
        canvas.retangulo_arredondado(cx + 26.0f, exp_y, cw - 52.0f, 144.0f, 12.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(cx + 26.0f, exp_y, cw - 52.0f, 144.0f, 12.0f, 1.5f, kCorCiano);

        std::string cur_ch = (ptr_passo_ == max_pos)
                                 ? "'\\0' (terminador nulo — fim do laço while (*p != '\\0'))"
                                 : ("'" + std::string(1, algo_input_ptr_[static_cast<size_t>(ptr_passo_)]) + "'");
        canvas.texto("Posição atual: p = texto + " + std::to_string(ptr_passo_) +
                     "   |   *p = " + cur_ch,
                     cx + 44.0f, exp_y + 22.0f, 15.5f, kCorDourado, true, true);
        canvas.texto("Subtração de ponteiros: (p - texto) = " + std::to_string(ptr_passo_) +
                     " bytes   |   Tamanho total = " + std::to_string(tam_total) +
                     "   |   Vogais = " + std::to_string(total_vogais),
                     cx + 44.0f, exp_y + 58.0f, 15.0f, kCorEsmeralda, true, true);
        canvas.texto("Implementação real em C11: src/didatico.c -> didatico_contar_vogais_ponteiro()",
                     cx + 44.0f, exp_y + 96.0f, 14.0f, kCorCiano, false, true);
    }

    // Rodapé de controles passo a passo
    float by = h - 64.0f;
    if (algo_aba_ != 2) {
        desenhar_botao(canvas, kBtnAlgoAnt, 24.0f, by, 175.0f, 44.0f, "◀ PASSO ANTERIOR", kCorCiano);
        desenhar_botao(canvas, kBtnAlgoProx, 212.0f, by, 210.0f, 44.0f, "PRÓXIMO PASSO (ENTER)", kCorEsmeralda, false, true);
    }
    const char *lbl_reset = (algo_aba_ == 1) ? "NOVA SEMENTE" : "REINICIAR";
    desenhar_botao(canvas, kBtnAlgoReset, (algo_aba_ == 2) ? 24.0f : 436.0f, by, 175.0f, 44.0f,
                   lbl_reset, kCorDourado);
    desenhar_botao(canvas, kBtnVoltar, w - 204.0f, by, 180.0f, 44.0f, "VOLTAR (ESC)", kCorCoral);
}

void GuiApp::renderizar_config_desafio(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 620.0f;
    float ch = 440.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.retangulo_arredondado(cx, cy, cw, ch, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 16.0f, 2.0f, kCorCiano);
    canvas.texto_centralizado("CONFIGURAR MODO DESAFIO", w * 0.5f, cy + 44.0f, 24.0f, kCorCiano, true, false);

    desenhar_botao(canvas, kBtnCfgTempo, cx + 60.0f, cy + 96.0f, cw - 120.0f, 52.0f,
                   "Tempo por Fase: " + std::to_string(config_tempo_desafio_) + "s (clique para alternar)",
                   kCorDourado);
    desenhar_botao(canvas, kBtnCfgTam, cx + 60.0f, cy + 164.0f, cw - 120.0f, 52.0f,
                   "Tamanho da Roda: " + std::to_string(config_tam_roda_) + " letras (5 a 8)",
                   kCorEsmeralda);
    desenhar_botao(canvas, kBtnCfgDict, cx + 60.0f, cy + 232.0f, cw - 120.0f, 52.0f,
                   std::string("Validação Dicionário PT-BR: ") + (config_usar_dicionario_ ? "ON" : "OFF"),
                   kCorCiano);

    desenhar_botao(canvas, kBtnCfgIniciar, cx + 60.0f, cy + 324.0f, 240.0f, 52.0f,
                   "INICIAR DESAFIO", kCorEsmeralda, false, true);
    desenhar_botao(canvas, kBtnVoltar, cx + cw - 240.0f, cy + 324.0f, 180.0f, 52.0f,
                   "VOLTAR", kCorCoral);
}

void GuiApp::renderizar_instrucoes(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 760.0f;
    float ch = 500.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.retangulo_arredondado(cx, cy, cw, ch, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 16.0f, 2.0f, kCorEsmeralda);
    canvas.texto_centralizado("INSTRUÇÕES & PONTUAÇÃO", w * 0.5f, cy + 44.0f, 26.0f, kCorEsmeralda, true, false);

    const char *linhas[] = {
        "• MOUSE: Clique e arraste sobre as letras da roda para formar palavras.",
        "• DESFAZER: Volte ao penúltimo nó durante o arrasto para remover a última letra.",
        "• TECLADO: Digite A-Z para selecionar nós, Backspace volta, Enter envia, Espaço embaralha.",
        "• PONTUAÇÃO: +100 pts por palavra alvo, +25 pts por palavra bônus do banco PT-BR.",
        "• DICA: Revela uma palavra alvo pendente ao custo de -15 pts.",
        "• ERRO: Palavras inexistentes no dicionário descontam -10 pts.",
        "• DESAFIO: Cronômetro regressivo com bônus de velocidade por acerto rápido."
    };
    float ly = cy + 96.0f;
    for (const char *l : linhas) {
        canvas.texto(l, cx + 44.0f, ly, 16.0f, kCorTexto, false, false);
        ly += 42.0f;
    }

    desenhar_botao(canvas, kBtnVoltar, (w - 200.0f) * 0.5f, cy + ch - 76.0f, 200.0f, 48.0f,
                   "VOLTAR", kCorCiano, false, true);
}

void GuiApp::renderizar_ranking(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 680.0f;
    float ch = 540.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.retangulo_arredondado(cx, cy, cw, ch, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 16.0f, 2.0f, kCorDourado);
    canvas.texto_centralizado("RANKING TOP 10 (WMLR)", w * 0.5f, cy + 42.0f, 26.0f, kCorDourado, true, false);

    if (ranking_cache_.empty()) {
        canvas.texto_centralizado("Nenhuma pontuação registrada em ranking.bin ainda.",
                                  w * 0.5f, cy + 220.0f, 18.0f, kCorTextoSuave, false, false);
    } else {
        size_t limite = std::min<size_t>(10, ranking_cache_.size());
        float ry = cy + 88.0f;
        for (size_t i = 0; i < limite; ++i) {
            uint32_t cor_linha = (i == 0) ? kCorDourado : (i < 3 ? kCorEsmeralda : kCorTexto);
            canvas.retangulo_arredondado(cx + 40.0f, ry, cw - 80.0f, 32.0f, 6.0f,
                                         (i % 2 == 0) ? kCorPainelEscuro : 0xFF102119u);
            std::string pos = "#" + std::to_string(i + 1) + "  " + ranking_cache_[i].nome;
            std::string pts = std::to_string(ranking_cache_[i].pontos) + " pts";
            canvas.texto(pos, cx + 56.0f, ry + 6.0f, 15.0f, cor_linha, i < 3, true);
            TamanhoTexto t = canvas.medir_texto(pts, 15.0f, true, true);
            canvas.texto(pts, cx + cw - 56.0f - t.largura, ry + 6.0f, 15.0f, cor_linha, true, true);
            ry += 37.0f;
        }
    }

    desenhar_botao(canvas, kBtnVoltar, (w - 200.0f) * 0.5f, cy + ch - 68.0f, 200.0f, 46.0f,
                   "VOLTAR", kCorCiano, false, true);
}

void GuiApp::renderizar_configuracoes(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 620.0f;
    float ch = 480.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.retangulo_arredondado(cx, cy, cw, ch, 16.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 16.0f, 2.0f, kCorBorda);
    canvas.texto_centralizado("CONFIGURAÇÕES & MODO DIDÁTICO", w * 0.5f, cy + 44.0f, 24.0f, kCorEsmeralda, true, false);

    desenhar_botao(canvas, kBtnCfgComoFunciona, cx + 60.0f, cy + 88.0f, cw - 120.0f, 50.0f,
                   std::string("Modo 'Como funciona' (freq[26]): ") + (modo_como_funciona_ ? "ATIVO" : "INATIVO"),
                   kCorCiano, false, modo_como_funciona_);

    desenhar_botao(canvas, kBtnZerarRanking, cx + 60.0f, cy + 152.0f, cw - 120.0f, 48.0f,
                   "Zerar Ranking (ranking.bin)", kCorCoral);

    canvas.texto("CÓDIGO SECRETO:", cx + 60.0f, cy + 230.0f, 14.0f, kCorTextoSuave, true, false);
    canvas.retangulo_arredondado(cx + 60.0f, cy + 258.0f, cw - 260.0f, 46.0f, 8.0f, kCorPainelEscuro);
    canvas.retangulo_arredondado_borda(cx + 60.0f, cy + 258.0f, cw - 260.0f, 46.0f, 8.0f, 1.5f, kCorCiano);
    canvas.texto(codigo_secreto_input_ + "_", cx + 76.0f, cy + 269.0f, 18.0f, kCorCiano, true, true);

    desenhar_botao(canvas, kBtnTestarCodigo, cx + cw - 186.0f, cy + 258.0f, 126.0f, 46.0f,
                   "ATIVAR", kCorDourado);

    desenhar_botao(canvas, kBtnVoltar, (w - 200.0f) * 0.5f, cy + ch - 76.0f, 200.0f, 48.0f,
                   "VOLTAR", kCorEsmeralda, false, true);
}

void GuiApp::renderizar_easter_egg(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 640.0f;
    float ch = 360.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.circulo_brilho_radial(w * 0.5f, h * 0.5f, 20.0f, 260.0f, 0x44ffc107u, 0x00000000u);
    canvas.retangulo_arredondado(cx, cy, cw, ch, 18.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 18.0f, 2.4f, kCorDourado);

    canvas.texto_centralizado("CÓDIGO 67 DESBLOQUEADO!", w * 0.5f, cy + 68.0f, 28.0f, kCorDourado, true, false);
    canvas.texto_centralizado("Você encontrou o protocolo secreto da Matrix.", w * 0.5f, cy + 132.0f,
                              17.0f, kCorTexto, false, false);
    canvas.texto_centralizado("+500 PONTOS DE BÔNUS NA PRÓXIMA PARTIDA!", w * 0.5f, cy + 178.0f,
                              18.0f, kCorEsmeralda, true, true);

    desenhar_botao(canvas, kBtnVoltar, (w - 220.0f) * 0.5f, cy + 258.0f, 220.0f, 50.0f,
                   "VOLTAR AO MENU", kCorDourado, false, true);
}

void GuiApp::renderizar_jogando(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());

    // Barra HUD Superior
    canvas.retangulo_arredondado(20.0f, 16.0f, w - 40.0f, 64.0f, 12.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(20.0f, 16.0f, w - 40.0f, 64.0f, 12.0f, 1.6f, kCorBorda);

    size_t acertadas = 0;
    for (bool b : alvos_acertados_) {
        if (b) ++acertadas;
    }

    std::string hud_fase = "FASE " + std::to_string(indice_fase_ + 1) + " [" +
                           nome_dificuldade(fase_atual_.dificuldade) + "]";
    std::string hud_alvos = "ALVOS: " + std::to_string(acertadas) + "/" +
                            std::to_string(fase_atual_.respostas.size());
    std::string hud_bonus = "BÔNUS: +" + std::to_string(bonus_encontrados_.size());
    std::string hud_pts = "PONTOS: " + std::to_string(pontos_);
    std::string hud_jog = "JOGADOR: " + nome_jogador_;

    canvas.texto(hud_fase, 38.0f, 36.0f, 16.0f, kCorEsmeralda, true, true);
    canvas.texto(hud_alvos, 260.0f, 36.0f, 16.0f, kCorCiano, true, true);
    canvas.texto(hud_bonus, 420.0f, 36.0f, 16.0f, kCorDourado, true, true);
    canvas.texto(hud_pts, 570.0f, 36.0f, 16.0f, kCorTexto, true, true);
    canvas.texto(hud_jog, w - 260.0f, 36.0f, 15.0f, kCorTextoSuave, true, true);

    if (modo_ == ModoJogoGui::Desafio) {
        float frac = (tempo_total_fase_ > 0.0f) ? std::max(0.0f, tempo_restante_ / tempo_total_fase_) : 0.0f;
        uint32_t cor_t = (frac > 0.45f) ? kCorEsmeralda : (frac > 0.2f ? kCorDourado : kCorCoral);
        canvas.retangulo_arredondado(38.0f, 68.0f, w - 76.0f, 6.0f, 3.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado(38.0f, 68.0f, (w - 76.0f) * frac, 6.0f, 3.0f, cor_t);
    }

    // Painel Esquerdo: Palavras Alvo + Bônus
    float pe_x = 20.0f;
    float pe_y = 96.0f;
    float pe_w = w * 0.46f - 28.0f;
    float pe_h = h - 180.0f;
    canvas.retangulo_arredondado(pe_x, pe_y, pe_w, pe_h, 14.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(pe_x, pe_y, pe_w, pe_h, 14.0f, 1.5f, kCorBorda);

    canvas.texto("PALAVRAS ALVO", pe_x + 20.0f, pe_y + 16.0f, 15.0f, kCorEsmeralda, true, false);
    const GrupoPedagogico *grupo_apc = didatico_grupo_da_fase(indice_fase_ + 1);
    if (grupo_apc) {
        std::string tag_apc = "APC (" + std::string(grupo_apc->faixa) + "): " + grupo_apc->conceito;
        TamanhoTexto ta = canvas.medir_texto(tag_apc, 12.0f, true, true);
        canvas.texto(tag_apc, pe_x + pe_w - ta.largura - 18.0f, pe_y + 18.0f, 12.0f, kCorCiano, true, true);
    }

    float wy = pe_y + 46.0f;
    size_t max_linhas = std::min<size_t>(fase_atual_.respostas.size(), modo_como_funciona_ ? 8 : 10);
    float passo_y = modo_como_funciona_ ? 34.0f : 36.0f;
    for (size_t i = 0; i < max_linhas; ++i) {
        bool achou = (i < alvos_acertados_.size()) && alvos_acertados_[i];
        const std::string &exib = (i < fase_atual_.respostas_exibicao.size())
                                      ? fase_atual_.respostas_exibicao[i]
                                      : fase_atual_.respostas[i];
        const std::string &norm = fase_atual_.respostas[i];

        float box_sz = modo_como_funciona_ ? 28.0f : 30.0f;
        float gap_bx = 6.0f;
        float wx = pe_x + 20.0f;
        if (achou) {
            // Decodifica UTF-8 por codepoint para exibir acentos em caixas individuais
            size_t pos = 0;
            while (pos < exib.size() && wx + box_sz < pe_x + pe_w - 16.0f) {
                uint8_t b0 = static_cast<uint8_t>(exib[pos]);
                size_t len = 1;
                if ((b0 & 0xE0u) == 0xC0u) len = 2;
                else if ((b0 & 0xF0u) == 0xE0u) len = 3;
                else if ((b0 & 0xF8u) == 0xF0u) len = 4;
                if (pos + len > exib.size()) len = exib.size() - pos;
                std::string letra_utf8 = exib.substr(pos, len);
                pos += len;

                canvas.retangulo_arredondado(wx, wy, box_sz, box_sz, 6.0f, 0xFF0b2d36u);
                canvas.retangulo_arredondado_borda(wx, wy, box_sz, box_sz, 6.0f, 1.4f, kCorCiano);
                canvas.texto_centralizado(letra_utf8, wx + box_sz * 0.5f, wy + box_sz * 0.5f,
                                          15.0f, kCorCiano, true, false);
                wx += box_sz + gap_bx;
            }
        } else {
            for (size_t k = 0; k < norm.size() && wx + box_sz < pe_x + pe_w - 16.0f; ++k) {
                canvas.retangulo_arredondado(wx, wy, box_sz, box_sz, 6.0f, kCorPainelEscuro);
                canvas.retangulo_arredondado_borda(wx, wy, box_sz, box_sz, 6.0f, 1.1f, kCorBorda);
                canvas.texto_centralizado("•", wx + box_sz * 0.5f, wy + box_sz * 0.5f,
                                          14.0f, 0xFF285941u, false, true);
                wx += box_sz + gap_bx;
            }
        }
        wy += passo_y;
    }

    // Painel ao vivo do Modo "Como funciona" (vetor freq[26])
    float bonus_y = pe_y + pe_h - 82.0f;
    if (modo_como_funciona_) {
        float cf_h = 112.0f;
        float cf_y = bonus_y - cf_h - 10.0f;
        canvas.retangulo_arredondado(pe_x + 14.0f, cf_y, pe_w - 28.0f, cf_h, 10.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(pe_x + 14.0f, cf_y, pe_w - 28.0f, cf_h, 10.0f, 1.3f, kCorCiano);
        canvas.texto("COMO FUNCIONA (vetor freq[26] em fases.c):", pe_x + 24.0f, cf_y + 10.0f,
                     12.0f, kCorCiano, true, true);
        std::string texto_cf = ultima_explicacao_freq_.empty()
                                   ? (grupo_apc ? std::string(grupo_apc->mensagem)
                                                : "Forme uma palavra para ver freq[26] em tempo real.")
                                   : ultima_explicacao_freq_;
        desenhar_multilinha(canvas, texto_cf, pe_x + 24.0f, cf_y + 30.0f,
                            pe_w - 48.0f, 11.5f, 17.0f, kCorTexto, false, true, 4);
    }

    // Seção de Palavras Bônus
    canvas.texto("PALAVRAS BÔNUS (+25 pts):", pe_x + 20.0f, bonus_y, 13.0f, kCorDourado, true, false);
    float chip_x = pe_x + 20.0f;
    float chip_y = bonus_y + 24.0f;
    for (const auto &b : bonus_encontrados_) {
        std::string exib = dict_.forma_exibicao(b);
        TamanhoTexto t = canvas.medir_texto(exib, 13.0f, true, false);
        float cw = t.largura + 20.0f;
        if (chip_x + cw > pe_x + pe_w - 18.0f) {
            chip_x = pe_x + 20.0f;
            chip_y += 28.0f;
        }
        if (chip_y + 24.0f > pe_y + pe_h - 8.0f) break;
        canvas.retangulo_arredondado(chip_x, chip_y, cw, 24.0f, 12.0f, 0xFF2b2208u);
        canvas.retangulo_arredondado_borda(chip_x, chip_y, cw, 24.0f, 12.0f, 1.2f, kCorDourado);
        canvas.texto_centralizado(exib, chip_x + cw * 0.5f, chip_y + 12.0f, 12.0f, kCorDourado, true, false);
        chip_x += cw + 8.0f;
    }

    // Painel Direito: Roda de Letras
    float pd_x = w * 0.46f + 8.0f;
    float pd_y = 96.0f;
    float pd_w = w - pd_x - 20.0f;
    float pd_h = h - 180.0f;
    canvas.retangulo_arredondado(pd_x, pd_y, pd_w, pd_h, 14.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(pd_x, pd_y, pd_w, pd_h, 14.0f, 1.5f, kCorBorda);

    // Atualiza centro da roda para o painel direito atual
    float r_cx = pd_x + pd_w * 0.5f;
    float r_cy = pd_y + pd_h * 0.50f;
    float r_rad = std::min(pd_w, pd_h) * 0.31f;
    roda_.configurar_geometria(r_cx, r_cy, std::max(85.0f, r_rad));

    // Pílula de prévia ao vivo
    std::string previa = roda_.palavra_atual();
    if (!previa.empty()) {
        uint32_t cor_previa = kCorDourado;
        if (dict_.existe(previa)) {
            cor_previa = kCorEsmeralda;
        } else if (dict_.existe_prefixo(previa)) {
            cor_previa = 0xFFb8ffe0u;
        }
        float pw = std::max(150.0f, static_cast<float>(previa.size()) * 20.0f + 44.0f);
        float px = r_cx - pw * 0.5f;
        float py = pd_y + 22.0f;
        canvas.retangulo_arredondado(px, py, pw, 40.0f, 20.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(px, py, pw, 40.0f, 20.0f, 1.8f, cor_previa);
        canvas.texto_centralizado(previa, r_cx, py + 20.0f, 20.0f, cor_previa, true, true);
    } else {
        canvas.texto_centralizado("Arraste as letras ou digite A-Z", r_cx, pd_y + 42.0f,
                                  14.0f, kCorTextoSuave, false, false);
    }

    // Disco da roda com anel neon
    float raio_disco = roda_.raio_roda() + roda_.raio_no() + 18.0f;
    canvas.circulo_brilho_radial(r_cx, r_cy, roda_.raio_roda() * 0.4f, raio_disco + 26.0f,
                                 0x2200ff88u, 0x0000ff88u);
    canvas.circulo(r_cx, r_cy, raio_disco, kCorPainelEscuro);
    canvas.circulo_borda(r_cx, r_cy, raio_disco, 2.2f, kCorBorda);
    canvas.circulo_borda(r_cx, r_cy, roda_.raio_roda(), 1.2f, 0x4400e5ffu);

    // Segmentos luminosos do caminho
    for (const auto &seg : roda_.segmentos()) {
        uint32_t cor_seg = seg.ativo_cursor ? 0xAA00e5ffu : kCorEsmeralda;
        canvas.linha(seg.x1, seg.y1, seg.x2, seg.y2, 8.0f, 0x3300ff88u);
        canvas.linha(seg.x1, seg.y1, seg.x2, seg.y2, 4.0f, cor_seg);
    }

    // Nós da roda
    float r_no = roda_.raio_no();
    for (const auto &no : roda_.nos()) {
        if (no.selecionado) {
            canvas.circulo_brilho_radial(no.x, no.y, r_no * 0.6f, r_no * 1.45f,
                                         0x5500ff88u, 0x0000ff88u);
        }
        uint32_t fundo_no = no.selecionado ? 0xFF0e3b28u : 0xFF102119u;
        uint32_t borda_no = no.selecionado ? kCorEsmeralda : kCorCiano;
        canvas.circulo(no.x, no.y, r_no, fundo_no);
        canvas.circulo_borda(no.x, no.y, r_no, no.selecionado ? 2.8f : 1.8f, borda_no);
        std::string s_letra(1, no.letra);
        canvas.texto_centralizado(s_letra, no.x, no.y, r_no * 0.85f,
                                  no.selecionado ? kCorEsmeralda : kCorTexto, true, false);
    }

    // Botões de ação abaixo dos painéis
    float by = h - 72.0f;
    desenhar_botao(canvas, kBtnEmbaralhar, 20.0f, by, 185.0f, 44.0f, "Embaralhar (Espaço)", kCorCiano);
    desenhar_botao(canvas, kBtnDica, 218.0f, by, 155.0f, 44.0f, "Dica (-15 pts)", kCorDourado);
    desenhar_botao(canvas, kBtnToggleComoFunciona, 386.0f, by, 195.0f, 44.0f,
                   std::string("Como funciona: ") + (modo_como_funciona_ ? "ON" : "OFF"),
                   kCorCiano, false, modo_como_funciona_);
    if (modo_ == ModoJogoGui::Infinito) {
        desenhar_botao(canvas, kBtnNovaRoda, 594.0f, by, 145.0f, 44.0f, "Nova Roda", kCorEsmeralda);
    }
    desenhar_botao(canvas, kBtnSalvarSair, w - 190.0f, by, 170.0f, 44.0f, "Salvar e Sair", kCorCoral);
}

void GuiApp::renderizar_fase_concluida(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 640.0f;
    float ch = 390.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.retangulo_arredondado(cx, cy, cw, ch, 18.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 18.0f, 2.2f, kCorEsmeralda);
    canvas.texto_centralizado("FASE CONCLUÍDA!", w * 0.5f, cy + 54.0f, 30.0f, kCorEsmeralda, true, false);
    canvas.texto_centralizado("Bônus de fase: +" + std::to_string(PTS_FASE) + " pts   |   Total: " +
                              std::to_string(pontos_) + " pts",
                              w * 0.5f, cy + 102.0f, 17.0f, kCorDourado, true, true);

    const GrupoPedagogico *g = didatico_grupo_da_fase(indice_fase_ + 1);
    if (g) {
        canvas.retangulo_arredondado(cx + 36.0f, cy + 134.0f, cw - 72.0f, 130.0f, 12.0f, kCorPainelEscuro);
        canvas.retangulo_arredondado_borda(cx + 36.0f, cy + 134.0f, cw - 72.0f, 130.0f, 12.0f, 1.4f, kCorCiano);
        canvas.texto("CONCEITO DE APC DESTA FASE (" + std::string(g->faixa) + "): " + g->conceito,
                     cx + 54.0f, cy + 154.0f, 14.0f, kCorCiano, true, true);
        desenhar_multilinha(canvas, g->mensagem, cx + 54.0f, cy + 186.0f,
                            cw - 108.0f, 14.5f, 22.0f, kCorTexto, false, false, 3);
    }

    desenhar_botao(canvas, kBtnProximaFase, cx + 60.0f, cy + ch - 78.0f, 230.0f, 50.0f,
                   "PRÓXIMA FASE", kCorEsmeralda, false, true);
    desenhar_botao(canvas, kBtnMenuFinal, cx + cw - 260.0f, cy + ch - 78.0f, 200.0f, 50.0f,
                   "SALVAR E MENU", kCorCiano);
}

void GuiApp::renderizar_vitoria(Canvas2D &canvas) {
    float w = static_cast<float>(canvas.largura());
    float h = static_cast<float>(canvas.altura());
    float cw = 760.0f;
    float ch = 560.0f;
    float cx = (w - cw) * 0.5f;
    float cy = (h - ch) * 0.5f;

    canvas.circulo_brilho_radial(w * 0.5f, h * 0.5f, 10.0f, 280.0f, 0x3300ff88u, 0x00000000u);
    canvas.retangulo_arredondado(cx, cy, cw, ch, 18.0f, kCorPainel);
    canvas.retangulo_arredondado_borda(cx, cy, cw, ch, 18.0f, 2.2f, kCorDourado);

    canvas.texto_centralizado("RELATÓRIO FINAL // CONCEITOS DE APC", w * 0.5f, cy + 44.0f,
                              26.0f, kCorDourado, true, false);
    std::string msg = motivo_fim_.empty() ? "Pontuação salva no ranking!" : motivo_fim_;
    canvas.texto_centralizado(msg, w * 0.5f, cy + 82.0f, 15.5f, kCorTextoSuave, false, false);
    canvas.texto_centralizado("PONTUAÇÃO FINAL: " + std::to_string(pontos_) + " PTS   |   ACERTOS: " +
                              std::to_string(relatorio_apc_.acertos),
                              w * 0.5f, cy + 116.0f, 19.0f, kCorEsmeralda, true, true);

    // Conceitos vistos
    canvas.retangulo_arredondado(cx + 32.0f, cy + 148.0f, cw - 64.0f, 122.0f, 12.0f, kCorPainelEscuro);
    canvas.retangulo_arredondado_borda(cx + 32.0f, cy + 148.0f, cw - 64.0f, 122.0f, 12.0f, 1.3f, kCorBorda);
    canvas.texto("CONCEITOS VISTOS NESTA PARTIDA:", cx + 48.0f, cy + 162.0f, 13.5f, kCorCiano, true, true);

    float chip_x = cx + 48.0f;
    float chip_y = cy + 190.0f;
    bool algum = false;
    for (int i = 0; i < NUM_GRUPOS_PEDAGOGICOS; ++i) {
        if (!relatorio_apc_.grupos_vistos[i]) continue;
        const GrupoPedagogico *g = didatico_grupo_por_id(i);
        if (!g) continue;
        algum = true;
        std::string txt = std::string(g->faixa) + ": " + g->conceito;
        TamanhoTexto tt = canvas.medir_texto(txt, 12.5f, true, false);
        float bw = tt.largura + 24.0f;
        if (chip_x + bw > cx + cw - 44.0f) {
            chip_x = cx + 48.0f;
            chip_y += 34.0f;
        }
        canvas.retangulo_arredondado(chip_x, chip_y, bw, 28.0f, 14.0f, 0xFF0e3522u);
        canvas.retangulo_arredondado_borda(chip_x, chip_y, bw, 28.0f, 14.0f, 1.2f, kCorEsmeralda);
        canvas.texto_centralizado(txt, chip_x + bw * 0.5f, chip_y + 14.0f, 12.0f, kCorEsmeralda, true, false);
        chip_x += bw + 10.0f;
    }
    if (!algum) {
        canvas.texto("Inicie uma fase para registrar conceitos de APC.",
                     cx + 48.0f, cy + 198.0f, 14.0f, kCorTextoSuave, false, false);
    }

    // Erros por tipo
    canvas.retangulo_arredondado(cx + 32.0f, cy + 286.0f, cw - 64.0f, 108.0f, 12.0f, kCorPainelEscuro);
    canvas.retangulo_arredondado_borda(cx + 32.0f, cy + 286.0f, cw - 64.0f, 108.0f, 12.0f, 1.3f, kCorBorda);
    canvas.texto("ERROS POR TIPO:", cx + 48.0f, cy + 300.0f, 13.5f, kCorDourado, true, true);
    canvas.texto("Letra insuficiente: " + std::to_string(relatorio_apc_.erros_letra_insuficiente),
                 cx + 48.0f, cy + 332.0f, 14.5f, kCorTexto, false, true);
    canvas.texto("Caractere inválido: " + std::to_string(relatorio_apc_.erros_caract_invalido),
                 cx + 380.0f, cy + 332.0f, 14.5f, kCorTexto, false, true);
    canvas.texto("Fora do dicionário: " + std::to_string(relatorio_apc_.erros_fora_dicionario),
                 cx + 48.0f, cy + 362.0f, 14.5f, kCorTexto, false, true);
    canvas.texto("Fora da lista-alvo: " + std::to_string(relatorio_apc_.erros_palavra_nao_alvo),
                 cx + 380.0f, cy + 362.0f, 14.5f, kCorTexto, false, true);

    // Conceito sugerido
    canvas.retangulo_arredondado(cx + 32.0f, cy + 408.0f, cw - 64.0f, 68.0f, 12.0f, 0xFF0b2229u);
    canvas.retangulo_arredondado_borda(cx + 32.0f, cy + 408.0f, cw - 64.0f, 68.0f, 12.0f, 1.4f, kCorCiano);
    canvas.texto("CONCEITO SUGERIDO PARA REVISAR:", cx + 48.0f, cy + 420.0f, 12.5f, kCorCiano, true, true);
    canvas.texto(relatorio_conceito_sugerido(&relatorio_apc_), cx + 48.0f, cy + 444.0f,
                 14.5f, kCorTexto, true, false);

    desenhar_botao(canvas, kBtnMenuFinal, (w - 240.0f) * 0.5f, cy + ch - 68.0f, 240.0f, 48.0f,
                   "VOLTAR AO MENU", kCorEsmeralda, false, true);
}

int GuiApp::executar() {
    Display *display = XOpenDisplay(nullptr);
    if (!display) {
        std::cerr << "Erro: não foi possível abrir a conexão gráfica X11 (DISPLAY indisponível).\n"
                  << "Execute em uma sessão gráfica (X11/XWayland) ou utilize ./wmletras_cli.\n";
        return 1;
    }

    garantir_banco_carregado();

    int screen = DefaultScreen(display);
    Window root = RootWindow(display, screen);
    Visual *visual = DefaultVisual(display, screen);
    int depth = DefaultDepth(display, screen);

    int largura = kLarguraPadrao;
    int altura = kAlturaPadrao;

    Window win = XCreateSimpleWindow(
        display, root, 0, 0,
        static_cast<unsigned int>(largura), static_cast<unsigned int>(altura),
        0, BlackPixel(display, screen), BlackPixel(display, screen));

    XStoreName(display, win, "WMLETRAS — Edição Matrix PT-BR");

    Atom wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", 0);
    XSetWMProtocols(display, win, &wm_delete, 1);

    XSelectInput(display, win,
                 ExposureMask | KeyPressMask | ButtonPressMask |
                 ButtonReleaseMask | PointerMotionMask | StructureNotifyMask);
    XMapWindow(display, win);

    GC gc = XCreateGC(display, win, 0, nullptr);
    Canvas2D canvas(largura, altura);

    bool rodando = true;
    auto ultimo_frame = std::chrono::steady_clock::now();

    while (rodando) {
        while (XPending(display) > 0) {
            XEvent ev;
            XNextEvent(display, &ev);
            switch (ev.type) {
                case ClientMessage:
                    if (static_cast<Atom>(ev.xclient.data.l[0]) == wm_delete) {
                        rodando = false;
                    }
                    break;
                case ConfigureNotify:
                    if (ev.xconfigure.width > 0 && ev.xconfigure.height > 0 &&
                        (ev.xconfigure.width != largura || ev.xconfigure.height != altura)) {
                        largura = ev.xconfigure.width;
                        altura = ev.xconfigure.height;
                        canvas.redimensionar(largura, altura);
                        inicializar_chuva(largura, altura);
                        atualizar_layout_roda(largura, altura);
                    }
                    break;
                case ButtonPress:
                    ao_pressionar_mouse(static_cast<float>(ev.xbutton.x),
                                        static_cast<float>(ev.xbutton.y),
                                        static_cast<int>(ev.xbutton.button));
                    if (tela_ == TelaGui::MenuPrincipal && ev.xbutton.button == 1) {
                        for (const auto &b : botoes_frame_) {
                            if (b.id == kBtnMenuBase + kIdxMenuSair &&
                                b.contem(static_cast<float>(ev.xbutton.x),
                                         static_cast<float>(ev.xbutton.y))) {
                                rodando = false;
                            }
                        }
                    }
                    break;
                case MotionNotify:
                    ao_mover_mouse(static_cast<float>(ev.xmotion.x),
                                   static_cast<float>(ev.xmotion.y));
                    break;
                case ButtonRelease:
                    ao_soltar_mouse(static_cast<float>(ev.xbutton.x),
                                      static_cast<float>(ev.xbutton.y),
                                      static_cast<int>(ev.xbutton.button));
                    break;
                case KeyPress: {
                    char buf[8]{};
                    KeySym ks = 0;
                    int len = XLookupString(&ev.xkey, buf, sizeof(buf) - 1, &ks, nullptr);
                    char ch = (len > 0) ? buf[0] : '\0';
                    if (tela_ == TelaGui::MenuPrincipal &&
                        (ks == XK_Return || ks == XK_KP_Enter) && menu_selecionado_ == kIdxMenuSair) {
                        rodando = false;
                    } else {
                        ao_teclar(static_cast<uint32_t>(ks), ch);
                    }
                    break;
                }
                default:
                    break;
            }
        }

        auto agora = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(agora - ultimo_frame).count();
        ultimo_frame = agora;
        dt = std::min(dt, 0.05f);

        atualizar_chuva(dt, largura, altura);
        atualizar_animacoes(dt);
        renderizar(canvas);

        XImage *ximg = XCreateImage(
            display, visual, static_cast<unsigned int>(depth), ZPixmap, 0,
            reinterpret_cast<char *>(canvas.dados_mutaveis()),
            static_cast<unsigned int>(largura), static_cast<unsigned int>(altura),
            32, largura * 4);
        if (ximg) {
            XPutImage(display, win, gc, ximg, 0, 0, 0, 0,
                      static_cast<unsigned int>(largura), static_cast<unsigned int>(altura));
            ximg->data = nullptr;
            XDestroyImage(ximg);
        }
        XFlush(display);

        // ~60 FPS sem busy-wait
        struct timespec ts { 0, 16000000L };
        nanosleep(&ts, nullptr);
    }

    XFreeGC(display, gc);
    XDestroyWindow(display, win);
    XCloseDisplay(display);
    return 0;
}

}  // namespace wmletras
