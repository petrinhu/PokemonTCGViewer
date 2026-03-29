# Changelog

🇧🇷 [Português](#português) | 🇬🇧 [English](#english)

Formato: [Keep a Changelog](https://keepachangelog.com/pt-BR/1.0.0/)

---

## Português

### [0.1.0] - 2026-03-29

#### Adicionado
- Arquitetura 4 camadas (domínio, infraestrutura, serviço, apresentação)
- Integração com APIs TCGdex e Scrydex para busca de cartas
- Integração com Limitless TCG para resultados de torneios
- Cache local SQLite com criptografia AES-256 para chaves de API
- Interface dark/light com sistema de tema Breeze (Light/Dark/Auto)
- Botão de alternância de tema com ícones (sol/lua/ambos)
- Suporte a múltiplas abas com abertura/fechamento
- Tela de detalhes da carta: HP, tipo (com ícones webp), habilidades, ataques
- Separação visual de Habilidades, VSTAR Power e GX Attack
- Filtros de subtipo por chips/pills toggleáveis (EX/ex, Mega, GX, V/VMAX, Single Prizer)
- Filtro aplicado em tempo real ao grid já carregado
- Botão de reload para repetir a última busca
- Fallback de imagem: webp → jpg → png
- Status bar com progresso de carregamento e avisos

---

## English

### [0.1.0] - 2026-03-29

#### Added
- 4-layer architecture (domain, infrastructure, service, presentation)
- TCGdex and Scrydex API integration for card search
- Limitless TCG integration for tournament results
- Local SQLite cache with AES-256 encryption for API keys
- Dark/light UI with Breeze theme system (Light/Dark/Auto)
- Theme toggle button with icons (sun/moon/both)
- Multi-tab support with open/close
- Card detail view: HP, type (with webp icons), abilities, attacks
- Visual separation of Abilities, VSTAR Power, and GX Attacks
- Subtype filter chips (EX/ex, Mega, GX, V/VMAX, Single Prizer)
- Real-time filter applied to already-loaded grid
- Reload button to repeat last search
- Image fallback: webp → jpg → png
- Status bar with loading progress and error/success notices
