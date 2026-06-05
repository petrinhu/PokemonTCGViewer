# Capítulo 2 — Segurança / AppSec

**Auditoria 2026-06-05 · Especialista: security-engineer**

[← Índice mestre](2026-06-05-indice.md)

---

## Resumo

O app é **single-user com superfície de ataque estreita**. O modelo de ameaças relevante:

- **Endpoint/MITM malicioso** forjando HTML/JSON das APIs externas.
- **Payload colado** pelo usuário (*deck poisoning* via paste PTCGL / URL Limitless).

**Ativos protegidos:** a chave de API do Limitless (em SQLite cifrado) e a integridade do banco local.

A postura de **segurança remota é sólida**: nenhum RCE, nenhum vazamento remoto, *hardening* completo, zero concatenação SQL, dependências sem CVE. Os achados novos concentram-se em **crypto local frágil** (que exige acesso físico/local à máquina para ser explorada) e **validação de input fraca**. Nenhum achado deste capítulo expõe vazamento remoto.

## Método

Revisão de `gerenciador_chaves.cpp` (crypto), `cliente_http.cpp` (rede/redirects), parsers de deck, `checksec` no binário, `gitleaks` no repositório, e inspeção das *queries* SQL e dependências.

## Veredito sobre itens anteriores

| Item | Estado | Evidência |
| :--- | :---: | :--- |
| N4 (retornos EVP checados) | ✅ | `gerenciador_chaves.cpp:94-123,166-178`. |
| T7 / H1 (*hardening*) | ✅ | `checksec`: Full RELRO · Canary · NX · PIE. |
| T8 (*secrets*) | ✅ | `gitleaks` limpo; único *hit* é falso-positivo didático em `CONTRACT.md:506`. |
| T10 (SQL parametrizado) | ✅ | 46 `bindValue()`, 0 concatenação. |
| T12 (CVE em deps) | ✅ | OpenSSL 3.5.5 / Qt 6.11.1 / SQLite 3.51.2 sem CVE. |

## Achados

| ID | Sev. | Arquivo:linha | Descrição | Recomendação | TODO |
| :--- | :--- | :--- | :--- | :--- | :--- |
| AUD-SEC-1 | 🟠 IMPORTANTE | `gerenciador_chaves.cpp:98-104,149-155` | AES-256-CBC **sem autenticação** (não-AEAD), viola §8.1 (A02). Sem MAC → cifra maleável, sem detecção de adulteração. | Migrar para AES-256-GCM com layout `SALT‖IV12‖TAG16‖CT`. | Novo |
| AUD-SEC-2 | 🟠 IMPORTANTE | `gerenciador_chaves.cpp:98-104` | KDF fraco: `EVP_BytesToKey` com SHA-256 e `count=1`. | Trocar por PBKDF2-HMAC-SHA256 com ≥ 600 000 iterações. | Novo |
| AUD-SEC-3 | 🟠 IMPORTANTE | `gerenciador_chaves.cpp:80-83` | Chave-mestra derivada só de `machineUniqueId + productType + salt fixo "ptcgviewer_salt_v1"`. É ofuscação, não confidencialidade. | Keyring do SO (libsecret / QtKeychain) ou passphrase; no mínimo, salt aleatório por instalação. | Novo |
| AUD-SEC-4 | 🟠 IMPORTANTE | `cliente_http.cpp:40-43` | Redirects aprovados incondicionalmente, sem allowlist (A10 — SSRF). Pode reenviar `X-Access-Key` cross-host ou sofrer downgrade `https→http`. | Allowlist de host + recusar downgrade + não reenviar a chave fora do host original. | Novo (relaciona F2/F27) |
| AUD-SEC-5 | 🟢 COSMÉTICO | `repositorio_cartas_scrydex.cpp:38-45`; `lucene_builder.cpp:11-47` | Termo do usuário concatenado na *query* Lucene sem escape (*injection* na DSL da API externa; sem impacto real local). | Escapar caracteres especiais do Lucene. *(Cross-ref AUD-COD-7, que captura o impacto funcional.)* | Novo |
| AUD-SEC-6 | 🟢 COSMÉTICO | toolchain | `osv-scanner` ausente; *wrapper* `/usr/local/bin/gitleaks` quebrado (texto "Not Found" mascara o binário real). | Instalar `osv-scanner` como *gate* T12; consertar o *wrapper*. | Novo (relaciona T12) |
| AUD-SEC-7 | 🟢 COSMÉTICO | `serializador_ptcgl.cpp:80`; `parsear_decklist_limitless.cpp:51`; `aba_decks.cpp:163-167` | Parsers sem limite de tamanho nem *clamp* de quantidade (*deck poisoning* com `-5` / `999999`). | Limitar paste a ≤ 64 KB; *clamp* de quantidade ao intervalo `[1, 60]`. | Novo (relaciona N15) |

## Conclusão

A camada de **rede e SQL está madura** e os controles da auditoria anterior seguem válidos. O débito de segurança real é a **crypto local** (AUD-SEC-1/2/3): hoje protege contra um observador casual, mas não contra um atacante com acesso local, e a falta de AEAD viola um MUST de §8.1 — por isso são IMPORTANTE, não COSMÉTICO. O SSRF de redirects (AUD-SEC-4) é o único vetor com componente remoto e deve ser fechado antes de qualquer release que amplie a superfície de rede. Nenhum achado é CRÍTICO porque nenhum produz vazamento remoto ou RCE.
