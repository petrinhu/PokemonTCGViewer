#!/bin/bash
# F31 — auditoria de strings literais sem tr() em src/apresentacao/
# Gera relatório markdown com candidatos a marcar como traduzíveis.
set -e

ROOT=$(git rev-parse --show-toplevel)
OUT="$ROOT/tools/i18n/relatorio_audit.md"

{
    echo "# Auditoria F31 — strings hardcoded sem tr()"
    echo ""
    echo "Gerado em: $(date -Iseconds)"
    echo ""
    echo "Critério: literais \`\"...\"\` com letras (incluindo acentuadas) que NÃO"
    echo "estão envoltos em \`tr()\`, \`QStringLiteral()\`, \`setObjectName()\`,"
    echo "\`QString::fromUtf8()\`, ou em linhas de \`#include\` ou \`qDebug()\`."
    echo ""
} > "$OUT"

total=0
arquivos_com_match=0

for arq in $(find "$ROOT/src/apresentacao" -name "*.cpp" -o -name "*.h" | sort); do
    rel="${arq#$ROOT/}"
    matches=$(LC_ALL=C grep -nE '"[A-Za-z][A-Za-z0-9 ,.!?:;()/%@_-]{3,}"' "$arq" \
        | grep -v 'tr(' \
        | grep -v 'QStringLiteral' \
        | grep -v 'setObjectName' \
        | grep -v 'qDebug\|qWarning\|qCritical\|qInfo' \
        | grep -v '#include' \
        | grep -v 'QString::fromUtf8' \
        | grep -v 'connect(' \
        | grep -v 'Q_OBJECT' \
        | grep -v 'setStyleSheet' \
        | grep -v 'setProperty' \
        | grep -v 'inline constexpr auto' \
        | grep -v 'recuperarChave\|salvarChave\|limparChave' \
        | grep -v 'QSettings' \
        | grep -v 'PROP_' \
        | grep -v 'cfg::' \
        | grep -v 'http://\|https://\|mailto:' \
        | grep -v 'set\.ptcgoCode\|number:' \
        | grep -v '^.*\b"Energy"\|"Basic"\|"Trainer"\|"Pokemon"' \
        | grep -v '"opacity"\|"font-' \
        | grep -v '^[^:]*:\s*//' \
        || true)

    if [ -n "$matches" ]; then
        echo "## $rel" >> "$OUT"
        echo '```' >> "$OUT"
        echo "$matches" >> "$OUT"
        echo '```' >> "$OUT"
        echo "" >> "$OUT"
        count=$(echo "$matches" | wc -l)
        total=$((total + count))
        arquivos_com_match=$((arquivos_com_match + 1))
    fi
done

{
    echo "---"
    echo ""
    echo "**Total: $total candidatos em $arquivos_com_match arquivos**"
} >> "$OUT"

echo "Audit gerado em $OUT"
echo "Total: $total candidatos em $arquivos_com_match arquivos"
