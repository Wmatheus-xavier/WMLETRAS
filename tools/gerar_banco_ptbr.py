#!/usr/bin/env python3
"""
Gera o banco de dados binario compacto data/dicionario_ptbr.wmdb (formato WMDB v1).

Fontes coletadas (palavras minusculas puramente alfabeticas):
  1. aspell -l pt_BR dump master | aspell -l pt_BR expand
  2. /usr/share/dict/brazilian
  3. /usr/share/hunspell/pt_BR.dic (removendo sufixo apos '/')
  4. Todas as respostas validas de data/entrada.txt
"""

import os
import re
import struct
import subprocess
import sys
import unicodedata
import zlib
from collections import defaultdict

WMDB_MAGIC = b"WMDB"
WMDB_VERSAO = 1
WMDB_HEADER_BYTES = 48
WMDB_BLOCK_SIZE = 64
WMDB_TIER_NUCLEO = 1
WMDB_TIER_COMUM = 2

CAMINHO_BRAZILIAN = "/usr/share/dict/brazilian"
CAMINHO_HUNSPELL = "/usr/share/hunspell/pt_BR.dic"
CAMINHO_ENTRADA = "data/entrada.txt"
CAMINHO_SAIDA = "data/dicionario_ptbr.wmdb"

RE_ASCII_WORD = re.compile(r"^[A-Z]{2,24}$")


def normalizar_ascii(palavra: str) -> str:
    nfd = unicodedata.normalize("NFD", palavra)
    sem_acentos = "".join(c for c in nfd if unicodedata.category(c) != "Mn")
    return sem_acentos.upper()


def palavra_valida_norm(norm: str) -> bool:
    return bool(RE_ASCII_WORD.fullmatch(norm))


def coletar_aspell() -> set[str]:
    proc = subprocess.run(
        "aspell -l pt_BR dump master | aspell -l pt_BR expand",
        shell=True,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="ignore",
        check=True,
    )
    palavras: set[str] = set()
    for linha in proc.stdout.splitlines():
        for token in linha.split():
            if token.isalpha() and token.islower():
                norm = normalizar_ascii(token)
                if palavra_valida_norm(norm):
                    palavras.add(norm)
    return palavras


def coletar_brazilian() -> tuple[set[str], dict[str, set[str]]]:
    norms: set[str] = set()
    formas: dict[str, set[str]] = defaultdict(set)
    with open(CAMINHO_BRAZILIAN, "r", encoding="utf-8", errors="ignore") as f:
        for linha in f:
            w = linha.strip()
            if w.isalpha() and w.islower():
                norm = normalizar_ascii(w)
                if palavra_valida_norm(norm):
                    norms.add(norm)
                    formas[norm].add(w)
    return norms, formas


def coletar_hunspell() -> tuple[set[str], dict[str, set[str]]]:
    norms: set[str] = set()
    formas: dict[str, set[str]] = defaultdict(set)
    with open(CAMINHO_HUNSPELL, "r", encoding="utf-8-sig", errors="ignore") as f:
        primeira = True
        for linha in f:
            if primeira:
                primeira = False
                continue
            w = linha.strip().split("/")[0]
            if w.isalpha() and w.islower():
                norm = normalizar_ascii(w)
                if palavra_valida_norm(norm):
                    norms.add(norm)
                    formas[norm].add(w)
    return norms, formas


def coletar_entrada(caminho: str) -> set[str]:
    palavras: set[str] = set()
    if not os.path.exists(caminho):
        return palavras
    with open(caminho, "r", encoding="utf-8") as f:
        linhas = [l.strip() for l in f]
    i = 0
    while i < len(linhas):
        if not linhas[i] or linhas[i].startswith("#"):
            i += 1
            continue
        # letras = linhas[i]
        qtd = int(linhas[i + 1])
        respostas = linhas[i + 2 : i + 2 + qtd]
        for r in respostas:
            norm = normalizar_ascii(r)
            if palavra_valida_norm(norm):
                palavras.add(norm)
        i += 3 + qtd
    return palavras


def construir_raw1(palavras_ordenadas: list[str]) -> tuple[bytes, int]:
    buf = bytearray()
    total_blocos = 0
    n = len(palavras_ordenadas)
    for inicio in range(0, n, WMDB_BLOCK_SIZE):
        bloco = palavras_ordenadas[inicio : inicio + WMDB_BLOCK_SIZE]
        total_blocos += 1
        prev = ""
        for idx, w in enumerate(bloco):
            if idx == 0:
                lcp = 0
            else:
                lcp = 0
                limite = min(len(prev), len(w))
                while lcp < limite and prev[lcp] == w[lcp]:
                    lcp += 1
            suf = w[lcp:].encode("ascii")
            buf.append(lcp)
            buf.append(len(suf))
            buf.extend(suf)
            prev = w
    return bytes(buf), total_blocos


def escolher_display_utf8(norm: str, formas_originais: set[str]) -> bytes:
    if not formas_originais:
        return b""
    sem_acento_lower = norm.lower()
    if sem_acento_lower in formas_originais:
        return b""
    # Somente forma(s) acentuada(s) existem
    escolhida = min(formas_originais)
    disp = escolhida.upper().encode("utf-8")
    if len(disp) > 48:
        return b""
    return disp


def construir_raw2(
    tier1_set: set[str],
    tier2_set: set[str],
    formas_por_norm: dict[str, set[str]],
) -> tuple[bytes, int]:
    todas = sorted(tier1_set | tier2_set)
    buf = bytearray()
    for norm in todas:
        tier = WMDB_TIER_NUCLEO if norm in tier1_set else WMDB_TIER_COMUM
        norm_bytes = norm.encode("ascii")
        disp_bytes = escolher_display_utf8(norm, formas_por_norm.get(norm, set()))
        buf.append(len(norm_bytes))
        buf.append(len(disp_bytes))
        buf.append(tier)
        buf.extend(norm_bytes)
        if disp_bytes:
            buf.extend(disp_bytes)
    return bytes(buf), len(todas)


def main() -> int:
    print("[1/5] Coletando aspell pt_BR...")
    asp_words = coletar_aspell()
    print(f"      aspell: {len(asp_words):,} palavras")

    print("[2/5] Coletando /usr/share/dict/brazilian...")
    braz_words, braz_formas = coletar_brazilian()
    print(f"      brazilian: {len(braz_words):,} palavras")

    print("[3/5] Coletando /usr/share/hunspell/pt_BR.dic...")
    huns_words, huns_formas = coletar_hunspell()
    print(f"      hunspell: {len(huns_words):,} palavras")

    print("[4/5] Coletando data/entrada.txt...")
    entrada_words = coletar_entrada(CAMINHO_ENTRADA)
    print(f"      entrada.txt: {len(entrada_words):,} palavras")

    # Camada 1: uniao total
    camada1_ordenadas = sorted(asp_words | braz_words | huns_words | entrada_words)
    print(f"[5/5] Construindo Camada 1 ({len(camada1_ordenadas):,} palavras)...")
    raw1, total_blocos = construir_raw1(camada1_ordenadas)
    payload1 = zlib.compress(raw1, level=9)
    crc1 = zlib.crc32(raw1) & 0xFFFFFFFF

    # Camada 2: nucleo (tier 1) + comum (tier 2)
    formas_por_norm: dict[str, set[str]] = defaultdict(set)
    for k, v in braz_formas.items():
        formas_por_norm[k].update(v)
    for k, v in huns_formas.items():
        formas_por_norm[k].update(v)

    tier1_set = {w for w in (braz_words & huns_words) if 3 <= len(w) <= 9} | entrada_words
    tier2_set = {w for w in (braz_words | huns_words) if 2 <= len(w) <= 15} - tier1_set

    print(
        f"      Construindo Camada 2 (tier1={len(tier1_set):,}, "
        f"tier2={len(tier2_set):,}, total={len(tier1_set) + len(tier2_set):,})..."
    )
    raw2, total_comuns = construir_raw2(tier1_set, tier2_set, formas_por_norm)
    payload2 = zlib.compress(raw2, level=9)
    crc2 = zlib.crc32(raw2) & 0xFFFFFFFF

    header = struct.pack(
        "<4s11I",
        WMDB_MAGIC,
        WMDB_VERSAO,
        len(camada1_ordenadas),
        total_blocos,
        WMDB_BLOCK_SIZE,
        total_comuns,
        len(payload1),
        len(raw1),
        len(payload2),
        len(raw2),
        crc1,
        crc2,
    )
    assert len(header) == WMDB_HEADER_BYTES

    os.makedirs(os.path.dirname(CAMINHO_SAIDA), exist_ok=True)
    with open(CAMINHO_SAIDA, "wb") as f:
        f.write(header)
        f.write(payload1)
        f.write(payload2)

    tamanho_total = os.path.getsize(CAMINHO_SAIDA)
    print(f"\nGerado: {CAMINHO_SAIDA} ({tamanho_total:,} bytes / {tamanho_total / (1024*1024):.2f} MiB)")
    print(f"  Camada 1: {len(camada1_ordenadas):,} palavras, {total_blocos:,} blocos, "
          f"raw={len(raw1):,} B -> comp={len(payload1):,} B, crc32=0x{crc1:08X}")
    print(f"  Camada 2: {total_comuns:,} palavras (tier1={len(tier1_set):,}, tier2={len(tier2_set):,}), "
          f"raw={len(raw2):,} B -> comp={len(payload2):,} B, crc32=0x{crc2:08X}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
