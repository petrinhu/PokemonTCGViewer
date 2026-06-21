# Rastreio de Remediação — Auditoria 2026-06-05

[← Índice mestre](2026-06-05-indice.md)

Tabela de rastreio de todos os 66 achados. Toda remediação começa em **Aberto**. Atualizar o status (`Aberto` → `Em andamento` → `Fechado`) à medida que cada achado for tratado, e registrar o re-teste correspondente.

**Legenda de status:** `Aberto` · `Em andamento` · `Fechado`

---

## Bloqueadores de release (priorizar)

Subconjunto de maior prioridade, replicado aqui por destaque. Detalhe completo nas tabelas por capítulo abaixo.

| ID | Sev. | Por quê bloqueia |
| :--- | :--- | :--- |
| AUD-COD-1 | ✅ | **FECHADO** — UAF em `AbaCarta` corrigido (QPointer) + verificado sob ASan (T4). |
| AUD-COD-2 | ✅ | **FECHADO** — UAF em `StripCartasDeck` corrigido + ASan limpo. |
| AUD-COD-3 | ✅ | **FECHADO** — UAF em `PainelBuscaCartas` corrigido + `test_uaf_callbacks` sob ASan. |
| AUD-LEGAL-1 | ✅ | **RESOLVIDO (AGPL-3.0)**: licença trocada para GNU AGPL-3.0 (FOSS copyleft, OSI) — redistribuição permitida inclusive comercial; desbloqueia F33. |
| AUD-LEGAL-2 | ✅ | **Decisão do líder 2026-06-05: risco consciente (fan-made)** — arte mantida, apoiada no disclaimer + caráter não-comercial. Não bloqueia mais. |
| AUD-LEGAL-3 | ✅ | **Decisão do líder 2026-06-05: risco consciente (fan-made)** — símbolos mantidos. |
| AUD-A11Y-1 | 🔴 | Card da grade inalcançável por teclado (LBI art.63). |
| AUD-A11Y-2 | 🔴 | Foco visível removido globalmente (LBI art.63). |
| AUD-A11Y-3 | 🔴 | Contraste reprova em massa (LBI art.63). |
| AUD-I18N-1 | ✅ | **FECHADO** — 19 QMessageBox envolvidos em `tr()` + traduzidos nos 6 locales. |
| AUD-I18N-2 | ✅ | **FECHADO** — consolidado no I18N-1. |
| AUD-I18N-3 | ✅ | **FECHADO** — Help nativo nos 5 locales (gate: ja 100%, de 99%, es/fr 98.5–98.8%). |
| AUD-LEGAL-4 | 🔴 | Qt LGPL static exige relink (condiciona F33.3). |

---

## Capítulo 1 — Arquitetura

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-ARQ-1 | 🟠 IMPORTANTE | Aberto | Novo (relaciona F39) | Build STRICT 0/0 + revisão de tamanho de função (< 40L) |
| AUD-ARQ-2 | 🟠 IMPORTANTE | Aberto | Novo | Grep ALL_CAPS + build STRICT |
| AUD-ARQ-3 | 🟢 COSMÉTICO | Aberto | Novo (relaciona F39/F35) | Build STRICT (0 warning de membro não usado) |
| AUD-ARQ-4 | 🟢 COSMÉTICO | Aberto | Novo | Build do target infraestrutura sem `Qt6::Gui` |
| AUD-ARQ-5 | 🟢 COSMÉTICO | Aberto | Novo (padrão F25.0.4/5) | Inspeção visual + grep de hex hardcoded |
| AUD-ARQ-6 | 🟢 COSMÉTICO | Aberto | Novo | Grep de magic numbers de layout |

## Capítulo 2 — Segurança

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-SEC-1 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: AES-256-GCM; `test_gerenciador_chaves::adulteracaoEhDetectada` verde) | TODO ✅ | Teste round-trip GCM + detecção de adulteração (TAG) — **verde** |
| AUD-SEC-2 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: PBKDF2-HMAC-SHA256 600k) | TODO ✅ | KDF forte aplicado (substitui EVP_BytesToKey count=1) |
| AUD-SEC-3 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: salt aleatório por instalação em `kdf_meta`; decisão do líder: cripto local) | TODO ✅ | Salt aleatório por instalação persistido |
| AUD-SEC-4 | 🟠 IMPORTANTE | **Em andamento** (fix 2026-06-05: `redirectPermitido` em `cliente_http.cpp`; suíte verde) | TODO 🔍 | Teste dedicado: allowlist de host + recusa de downgrade https→http (mock 3xx) |
| AUD-SEC-5 | 🟢 COSMÉTICO | **Parcial** (escape feito no `lucene_builder` via AUD-COD-7; `repositorio_cartas_scrydex` busca simples ainda aberto) | Cross-ref AUD-COD-7 | Teste de escape Lucene na busca simples |
| AUD-SEC-6 | 🟢 COSMÉTICO | **Fechado** (2026-06-05: gitleaks 8.30.0 resolve; osv-scanner 2.3.8 + grype 0.112.0 instalados) | TODO ✅ | osv-scanner disponível como gate + wrapper gitleaks consertado |
| AUD-SEC-7 | 🟢 COSMÉTICO | **Fechado** (2026-06-05: paste ≤64KB + qBound(1,…,60) nos parsers) | TODO ✅ | Paste grande rejeitado + clamp de quantidade |

## Capítulo 3 — Código C++23, Robustez & Performance

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-COD-1 | 🔴 CRÍTICO | **Fechado** (2026-06-05: QPointer + `test_uaf_callbacks` sob ASan limpo) | TODO ✅ | Suíte 31/31 sob ASan (T4) + repro request-em-voo após delete — **verde, 0 erro de sanitizer** |
| AUD-COD-2 | 🔴 CRÍTICO | **Fechado** (2026-06-05: mesmo idioma QPointer em `strip_cartas_deck.cpp`; ASan limpo) | TODO ✅ | Suíte sob ASan (T4) — **verde** |
| AUD-COD-3 | 🔴 CRÍTICO | **Fechado** (2026-06-05: `painel_busca_cartas.cpp`; repro dedicado em `test_uaf_callbacks`) | TODO ✅ | Repro consultarCartas pós-destruição sob ASan — **verde** |
| AUD-COD-4 | 🟠 IMPORTANTE (menor/defensivo) | Aberto | Novo | Revisão de captura `self` em `exibir` |
| AUD-COD-5 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: `loadFromData` checado; ASan limpo) | TODO ✅ | loadFromData com dados inválidos → qWarning |
| AUD-COD-6 | 🟠 IMPORTANTE | Aberto | Novo | Suíte sob ASan + teste setGraphicsEffect no mesmo widget |
| AUD-COD-7 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: `escaparLucene` + 2 testes Ho-Oh/Type:Null verdes) | TODO ✅ | Teste busca com `-`/`:` — **verde** |
| AUD-COD-8 | 🟢 COSMÉTICO | Aberto | Novo | Grep do constexpr `MAX_COPIAS_POR_NOME` |
| AUD-COD-9 | 🟢 COSMÉTICO | Aberto | Novo | Inspeção do cache static do template |
| AUD-COD-10 | 🟢 COSMÉTICO | Aberto | Novo | Teste de cliques rápidos de troca de tema |

> Recomendação sistêmica do capítulo (não é achado individual, mas deve ser rastreada): **gate `ast-grep` no pre-commit** que barra lambda capturando `this` cru passada a `get/buscar/consultar` em classe `QWidget`. Status: **Aberto**.

## Capítulo 4 — Testes & Qualidade de Build

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-QA-1 | 🟠 IMPORTANTE | Aberto | Novo | Build limpo do zero + `build_*/` no `.gitignore` + memória atualizada |
| AUD-QA-2 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: decklist + `resultados_limitless::parsearResultado` exposto e testado) | TODO ✅ | Repos Limitless cobertos (parse). Orquestração async ainda sem teste (follow-up menor). |
| AUD-QA-3 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: `test_gerenciador_chaves`, 5 casos verdes) | TODO ✅ | Cobertura `gerenciador_chaves` (round-trip + adulteração + sem vazamento) — **verde** |
| AUD-QA-4 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: +4 casos em `test_repositorio_cartas_scrydex` — múltiplas cartas, nome/supertipo, sem-data, JSON inválido) | TODO ✅ | Cobertura scrydex (JSON real + malformado) — **verde** |
| AUD-QA-5 | 🟠 IMPORTANTE | **Em andamento** (2026-06-05: atalhos globais Ctrl+W/Shift+A/T/L testados; contextuais pendentes) | TODO 🟡 | Atalhos do F42 registrados — globais **verdes**; contextuais pendentes |
| AUD-QA-6 | 🟠 IMPORTANTE | **Em andamento** (2026-06-05: smoke F39 verde em `test_janela_principal` com DB isolado) | TODO 🟡 | Smoke F39 **verde** (menu/statusbar/stack); regressão F25.0.2 pendente |
| AUD-QA-7 | 🟢 COSMÉTICO | Aberto | Novo (relaciona F19) | Build após remoção dos repos mortos |
| AUD-QA-8 | 🟢 COSMÉTICO | Aberto | Novo | `gcovr` gerando relatório de cobertura |
| AUD-QA-9 | 🟢 COSMÉTICO | Aberto | Novo (relaciona H1/T7) | `checksec` Release com FORTIFY=Yes |

## Capítulo 5 — Acessibilidade

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-A11Y-1 | 🔴 CRÍTICO | **Em andamento** (fix 2026-06-05: focusPolicy+keyPressEvent no card; build verde) | TODO 🔍 | Teste manual Orca (Fedora KDE) + navegação só por teclado |
| AUD-A11Y-2 | 🔴 CRÍTICO | **Em andamento** (fix 2026-06-05: FocusHalo AA + bloco :focus no QSS) | TODO 🔍 | Inspeção visual de foco em todos os controles + Orca |
| AUD-A11Y-3 | 🔴 CRÍTICO | **Em andamento** (fix 2026-06-05: paleta Claro AA + tokens de texto; 15 pares recalculados ≥AA) | TODO 🔍 | OK visual do líder + Orca; contraste já recalculado e PASSA |
| AUD-A11Y-4 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: paleta Escuro AA, recalculada e verificada) | TODO ✅ | Contraste Escuro ≥4.5/≥3 — **PASSA** |
| AUD-A11Y-5 | 🟠 IMPORTANTE | **Em andamento** (fix 2026-06-05: setAccessibleName por carta nos cbPivot/cbSelecionar) | TODO 🔍 | Orca anuncia nome da carta no checkbox |
| AUD-A11Y-6 | 🟠 IMPORTANTE | **Em andamento** (fix 2026-06-05: tooltip+accessibleName nos chips subtipo/letra) | TODO 🔍 | Orca anuncia chips + tooltip presente |
| AUD-A11Y-7 | 🟠 IMPORTANTE | Aberto | Relaciona F40 (W6) | Toggle de movimento + respeito a prefers-reduced-motion |
| AUD-A11Y-8 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: chips minimumSize 36×28 / 40×32) | TODO 🔍 | Alvo de toque ≥24×28 px — feito |
| AUD-A11Y-9 | 🟠 IMPORTANTE | **Em andamento** (fix 2026-06-05: setAccessibleName em tela_inicial/painel_busca_cartas) | TODO 🔍 | Orca anuncia accessibleName dos campos |
| AUD-A11Y-10 | 🟠 IMPORTANTE | **Em andamento** (ordem de tab = ordem de criação lógica; Qt pula desabilitados; setTabOrder explícito dispensado por anti-OE) | TODO 🔍 | Navegação por Tab lógica nos diálogos (validar com Tab + Orca) |
| AUD-A11Y-11 | 🟢 COSMÉTICO | Aberto | — (resolve com A11Y-3) | Recálculo de contraste |
| AUD-A11Y-12 | 🟢 COSMÉTICO | Aberto | — | Orca lê a action da toolbar (não regredir) |
| AUD-A11Y-13 | 🟢 COSMÉTICO | Aberto | — (resolve com A11Y-3) | Recálculo do FocusHalo Claro |

## Capítulo 6 — i18n & l10n

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-I18N-1 | 🔴 CRÍTICO | **Fechado** (2026-06-05: 19 QMessageBox em tr() + traduzidos) | TODO ✅ | `lupdate` captou + 6 locales traduzidos — **verde** |
| AUD-I18N-2 | 🔴 CRÍTICO | **Fechado** (consolidado no I18N-1) | TODO ✅ | idem I18N-1 |
| AUD-I18N-3 | 🔴 CRÍTICO | **Fechado** (2026-06-05: Help nativo via 6 agentes i18n-l10n-specialist) | TODO ✅ | Divergência-da-source do Help ≥95% por locale — **verde** |
| AUD-I18N-4 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: VGC ja_JP nativo) | TODO ✅ | Strings VGC em japonês nativo |
| AUD-I18N-5 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: json+ts corrigidos, dativo aplicado, `.qm` regenerado) | TODO ✅ | de_DE usa ENTSPRICHT/ENTSPRECHEN — **feito** |
| AUD-I18N-6 | 🟠 IMPORTANTE | **Fechado** (2026-06-05: es_419/es_ES nativos 98.5–98.8%, peninsular vs LATAM distinguido) | TODO ✅ | Divergências es-ES vs es-419 aplicadas |
| AUD-I18N-7 | 🟠 IMPORTANTE | **Fechado** (verificado 2026-06-05: badge γ presente nos 6 `.ts`; audit estava desatualizado) | TODO ✅ | `<extra-human-reviewed>`/`<extra-translation-source>` presentes |
| AUD-I18N-CI | 🟠 IMPORTANTE | **Fechado** (2026-06-05: `cobertura_i18n.py` mede divergência + exclui universais; exit 0) | TODO ✅ | Gate mede divergência-da-source — **verde** |
| AUD-I18N-8 | 🟢 COSMÉTICO | Aberto | Relaciona F31 | `tr()` no checkbox Pokémon |

## Capítulo 7 — Licenças, Compliance & Privacidade

| ID | Sev. | Status remediação | Item TODO | Re-teste |
| :--- | :--- | :--- | :--- | :--- |
| AUD-LEGAL-1 | 🔴 CRÍTICO | **Fechado** (AGPL-3.0) | TODO ✅ | `LICENSE` = GNU AGPL-3.0 (FOSS copyleft, OSI); redistribuição permitida inclusive comercial; §13 rede. Desbloqueia F33; facilita Flathub. |
| AUD-LEGAL-2 | 🔴 CRÍTICO | **Fechado** (2026-06-05) | TODO 💡 | Decisão registrada do líder: risco consciente (fan-made); arte oficial mantida sob disclaimer + uso não-comercial. |
| AUD-LEGAL-3 | 🔴 CRÍTICO | **Fechado** (2026-06-05) | TODO 💡 | Decisão registrada do líder: risco consciente (fan-made). README não cita `.webp` (inexatidão só no histórico F16). |
| AUD-LEGAL-4 | 🔴 CRÍTICO | Aberto | **Condiciona F33.3** | Linkagem dinâmica (windeployqt) OU `.o`/`.a` + relink publicados |
| AUD-LEGAL-5 | 🟠 IMPORTANTE | Aberto | Relaciona F33 | `LICENSES/openssl` + `NOTICE` + `THIRD_PARTY.md` presentes |
| AUD-LEGAL-6 | 🟠 IMPORTANTE | Aberto | Relaciona F33.2/F33.3 | `LICENSES/qt-LGPL` + Qt separável no pacote |
| AUD-LEGAL-7 | 🟠 IMPORTANTE | Aberto | Relaciona F2/F33 | ToS Scrydex lido/arquivado + atribuição se exigida |
| AUD-LEGAL-8 | 🟠 IMPORTANTE | Aberto | Relaciona F27 (cross-ref AUD-SEC-4) | Rate-limit + User-Agent identificável + robots.txt respeitado |
| AUD-LEGAL-9 | 🟠 IMPORTANTE | Aberto | **Condiciona F33.2** | App-id neutro + disclaimer + screenshots sem arte oficial |
| AUD-LEGAL-10 | 🟠 IMPORTANTE | **Fechado** (AGPL-3.0, 6 locales) | TODO ✅ | Nó Créditos do Help + diálogo Sobre refletem AGPL-3.0 |
| AUD-LEGAL-11 | 🟢 COSMÉTICO | Aberto | Relaciona F40 | Seção de privacidade presente |
| AUD-LEGAL-12 | 🟢 COSMÉTICO | Aberto | Relaciona F33.1/F33.2 | MetaInfo AppStream válido (license SPDX + screenshots limpos) |

---

## Resumo de progresso

| Status | 🔴 CRÍTICO | 🟠 IMPORTANTE | 🟢 COSMÉTICO | Total |
| :--- | :---: | :---: | :---: | :---: |
| Aberto | 1 | 11 | 16 | 28 |
| Em andamento | 3 | 7 | 1 | 11 |
| Fechado | 9 | 16 | 2 | 27 |

> **Atualização licença → AGPL-3.0**: o blocker AUD-LEGAL-1 (que na auditoria era PolyForm/Strict proibindo distribuir) foi resolvido em definitivo trocando a licença para **GNU AGPL-3.0** (FOSS copyleft, OSI-approved): permite redistribuição inclusive comercial com fonte aberto + §13 de rede. Desbloqueia F33, facilita Flathub (AUD-LEGAL-9) e é compatível com Qt LGPL-3.0 (AUD-LEGAL-6). AUD-LEGAL-10 (texto de licença no Help/Sobre) fechado junto, retraduzido nos 6 locales. IP de terceiros (AUD-LEGAL-2/3) segue com decisão "risco consciente" — AGPL cobre o código, não a IP Pokémon.

> **W4 concluída 2026-06-05** (i18n): I18N-1/2 (19 QMessageBox→tr), I18N-3/4 (Help+VGC nativos nos 5 locales via 6 agentes i18n-l10n-specialist), I18N-6 (es peninsular vs LATAM), I18N-7 (badge γ já presente), I18N-CI (gate de divergência criado+corrigido, exit 0). Cobertura real: ja 100% · de 99% · es/fr 98.5–98.8%. **26 fechados. Único crítico aberto: LEGAL-4** (linkagem Qt Windows, W8). Os 3 A11Y críticos seguem "em andamento" (aguardam Orca manual).

> **W3 concluída 2026-06-05** (núcleo): SEC-1/2/3/7 (cripto AEAD + input limits), QA-3 (teste de chaves), T4 (ASan, 3 UAF fechados), QA-2/QA-4 (parsing de cartas/decks/resultados), SEC-6 (gitleaks + osv-scanner + grype). Residuais de baixo ROI deferidos: QA-5 atalhos contextuais (globais testados), QA-6 regressão F25.0.2 (smoke F39 testado), orquestração async de `resultados_limitless`. **19 achados fechados · zero UAF crítico.** Restam abertos: I18N-1/2/3 e LEGAL-4 (críticos), + cosméticos (W5) e itens de produto (W6+).

> **Atualização 2026-06-05 (pós-decisões do líder + ondas W1, W2 completa, W3-segurança + T4):**
> - **Fechados (16):** LEGAL-1/2/3, COD-7, I18N-5, A11Y-4, A11Y-8, SEC-1/2/3, SEC-7, QA-3, **e os 3 UAF COD-1/2/3 + COD-5** — verificados sob ASan (T4): suíte 31/31 com `-DSANITIZE=ON` sem nenhum erro de sanitizer; `test_uaf_callbacks` reproduz o cenário destruição-com-callback-em-vôo.
> - **Em andamento (9):** SEC-4 (allowlist); SEC-5 (parcial); W2 acessibilidade A11Y-1/2/3 (críticos — teclado/foco/paleta) + A11Y-5/6/9/10 → aguardam validação manual Orca + OK visual.
> - **4 críticos ainda abertos:** I18N-1/2/3 (QMessageBox hardcoded + Help EN) e LEGAL-4 (linkagem Qt no Windows). **Zero UAF crítico restante.** Restam em W3: AUD-QA-2 (testes infra), AUD-QA-5/6 (testes F42/F39), AUD-SEC-6 (tooling).

> **Regra de fechamento:** um achado só passa a `Fechado` após (1) a remediação implementada, (2) o re-teste da coluna correspondente verde, e (3) — para CRÍTICOS — confirmação adicional (ASan headless para UAF; Orca para acessibilidade; decisão registrada do líder para AUD-LEGAL-1/2). Nenhum 🔴 pode ir a `Fechado` sem re-teste documentado.
