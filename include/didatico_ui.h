/**
 * @file didatico_ui.h
 * @brief Telas interativas (ncurses) do modo didático de APC no CLI.
 */
#ifndef DIDATICO_UI_H
#define DIDATICO_UI_H

/**
 * @brief Abre a tela interativa do glossário "Conceitos de APC".
 *
 * Permite escolher qualquer conceito da lista e ler sua explicação,
 * o trecho real de código e o arquivo/função onde vê-lo no projeto.
 *
 * @param largura Largura atual do terminal em colunas.
 */
void didatico_ui_glossario(int largura);

/**
 * @brief Abre o menu interativo do modo passo a passo (Busca Binária e Fisher-Yates).
 *
 * O usuário avança cada passo pressionando Enter.
 *
 * @param largura Largura atual do terminal em colunas.
 */
void didatico_ui_algoritmos(int largura);

#endif /* DIDATICO_UI_H */
