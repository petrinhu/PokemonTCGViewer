# Complete Testing, Quality and Audit Guide

> Instructional document for any AI coder or engineer to execute the full
> verification suite on **any C++/Qt/CMake project**.
> Adapt paths and module names to match the target project.

---

## Table of Contents

1. [Prerequisites and Installation](#1-prerequisites-and-installation)
2. [T1 — Unit Tests](#t1--unit-tests)
3. [T2 — Static Analysis](#t2--static-analysis)
4. [T3 — Input Fuzzing](#t3--input-fuzzing)
5. [T4 — Dynamic Memory Analysis](#t4--dynamic-memory-analysis)
6. [T5 — Dependency Scanning](#t5--dependency-scanning)
7. [T6 — API Testing](#t6--api-testing)
8. [T7 — Binary Scanning](#t7--binary-scanning)
9. [T8 — Secrets Verification](#t8--secrets-verification)
10. [T9 — Network Testing](#t9--network-testing)
11. [T10 — SQL Injection](#t10--sql-injection)
12. [T11 — Network Protocol Fuzzing](#t11--network-protocol-fuzzing)
13. [T12 — CVE Search in Dependencies](#t12--cve-search-in-dependencies)
14. [A1 — Discovery and Modeling](#a1--discovery-and-modeling)
15. [A2 — Architecture and Layer Audit](#a2--architecture-and-layer-audit)
16. [A3 — UI/UX and Accessibility](#a3--uiux-and-accessibility)
17. [A4 — General C++ QA](#a4--general-c-qa)
18. [A5 — Static and Dynamic C/C++ Analysis](#a5--static-and-dynamic-cc-analysis)
19. [A6 — Test Coverage](#a6--test-coverage)
20. [A7 — Dependencies and Coupling](#a7--dependencies-and-coupling)
21. [A8 — .h vs .cpp Consistency](#a8--h-vs-cpp-consistency)
22. [A9 — General Architectural Analysis](#a9--general-architectural-analysis)
23. [A10 — Final Audit Report](#a10--final-audit-report)
24. [Issue Classification](#issue-classification)
25. [Patch Format](#patch-format)

---

## 1. Prerequisites and Installation

Install all tools before executing any step.
Equivalent commands for the three main distributions:

```bash
# Fedora (dnf)
sudo dnf install -y cppcheck clang-tools-extra gcc g++ cmake \
    afl++ libFuzzer valgrind gdb lcov gcovr \
    trivy grype gitleaks nmap sqlmap \
    hurl ffuf radare2 python3-pip

# Debian/Ubuntu (apt)
sudo apt install -y cppcheck clang clang-tidy g++ cmake \
    afl++ valgrind lcov gcovr \
    nmap sqlmap python3-pip
# trivy, grype, gitleaks, hurl, ffuf via binary or snap

# Arch (pacman)
sudo pacman -S --noconfirm cppcheck clang gcc cmake \
    afl++ valgrind lcov gcovr nmap sqlmap
# trivy, grype, gitleaks via AUR: yay -S trivy-bin grype-bin gitleaks
```

Create the reports directory before any run:

```bash
mkdir -p reports
```

---

## T1 — Unit Tests

**Goal:** verify that each module behaves as specified in isolation.

**Tool:** QtTest (bundled with Qt6) or Google Test.

```bash
# Configure build with tests enabled
cmake -B build_test -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build_test -j$(nproc)

# Run all tests
cd build_test && ctest --output-on-failure -j$(nproc)

# Run a specific module
./build_test/tests/test_servico_consulta_cartas
```

**Pass criteria:** 0 failures. Minimum 70% coverage on critical modules.

**Why it's critical:** unit tests catch regressions before they reach integration.

---

## T2 — Static Analysis

**Goal:** detect bugs, bad practices and security issues without running the code.

**Tools:** `cppcheck` + `clang-tidy`.

```bash
# cppcheck — full analysis with XML output
cppcheck --enable=all \
         --enable=security \
         --inconclusive \
         --suppress=missingIncludeSystem \
         --xml \
         --xml-version=2 \
         src/ 2> reports/cppcheck.xml

# Convert XML to readable HTML
cppcheck-htmlreport --file=reports/cppcheck.xml \
                    --report-dir=reports/cppcheck_html \
                    --source-dir=.

# clang-tidy — modernization, performance and security checks
find src -name "*.cpp" | xargs clang-tidy \
    --checks="modernize-*,performance-*,readability-*,bugprone-*,security-*" \
    --warnings-as-errors="bugprone-*,security-*" \
    -- -std=c++20 -I src \
    2>&1 | tee reports/clang_tidy.txt
```

**Pass criteria:** zero `bugprone-*` and `security-*` errors. Warnings documented.

**Why it's critical:** detects buffer overflows, use-after-free and injections before runtime.

---

## T3 — Input Fuzzing

**Goal:** find crashes and unexpected behavior when receiving malformed inputs.

**Tool:** `afl++` or `libFuzzer`.

```bash
# Compile target for fuzzing with afl++
AFL_USE_ASAN=1 afl-g++ -std=c++20 -o fuzz_target \
    src/infraestrutura/repositorios/repositorio_cartas_tcgdex.cpp \
    -I src -lQt6Core -lQt6Network

# Create initial corpus
mkdir -p fuzz/corpus fuzz/findings
echo '{"name":"pikachu"}' > fuzz/corpus/seed1.json
echo '{"name":""}' > fuzz/corpus/seed2.json
echo '{"name":"A"}' > fuzz/corpus/seed3.json

# Run fuzzer (Ctrl+C to stop)
afl-fuzz -i fuzz/corpus -o fuzz/findings -- ./fuzz_target @@

# Check found crashes
ls fuzz/findings/crashes/
```

**With libFuzzer** (alternative):

```bash
clang++ -std=c++20 -fsanitize=fuzzer,address \
    -o fuzz_libfuzzer fuzz_target.cpp -I src
./fuzz_libfuzzer -max_total_time=300 fuzz/corpus/
```

**Pass criteria:** no crashes after 5 minutes of execution with varied corpus.

**Why it's critical:** external inputs (APIs, user) are the primary attack vectors.

---

## T4 — Dynamic Memory Analysis

**Goal:** detect memory leaks, invalid accesses and undefined behavior at runtime.

**Tools:** AddressSanitizer (ASan) + UndefinedBehaviorSanitizer (UBSan).

```bash
# Build with sanitizers
cmake -B build_asan \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
    -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build_asan -j$(nproc)

# Run with sanitizer environment variables
ASAN_OPTIONS="detect_leaks=1:halt_on_error=0:log_path=reports/asan" \
UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=0:log_path=reports/ubsan" \
./build_asan/PokemonTCGViewer 2>&1 | tee reports/sanitizers.txt

# Check generated reports
ls reports/asan.* reports/ubsan.*
```

**With Valgrind** (slower alternative, no recompilation needed):

```bash
valgrind --leak-check=full \
         --show-leak-kinds=all \
         --track-origins=yes \
         --xml=yes \
         --xml-file=reports/valgrind.xml \
         ./build/PokemonTCGViewer
```

**Pass criteria:** zero `ERROR SUMMARY` from ASan. Zero `definitely lost` in Valgrind.

**Why it's critical:** memory leaks cause performance degradation and crashes in production.

---

## T5 — Dependency Scanning

**Goal:** identify vulnerable or outdated dependencies in the project.

**Tools:** `trivy` + `dependency-check`.

```bash
# trivy — filesystem and image scan
trivy fs . \
    --severity HIGH,CRITICAL \
    --format json \
    --output reports/trivy_fs.json

trivy fs . \
    --severity HIGH,CRITICAL \
    --format table \
    2>&1 | tee reports/trivy_table.txt

# dependency-check (OWASP)
dependency-check \
    --project "PokemonTCGViewer" \
    --scan . \
    --format HTML \
    --out reports/dependency_check/
```

**Pass criteria:** zero CRITICAL vulnerabilities. HIGH ones documented and justified.

**Why it's critical:** Qt6, OpenSSL and SQLite have a history of remotely exploitable CVEs.

---

## T6 — API Testing

**Goal:** verify that external APIs respond correctly and that the client consumes them without errors.

**Tools:** `hurl` + `ffuf`.

```bash
# hurl — declarative endpoint testing
# Create test file
cat > tests/api_tcgdex.hurl << 'EOF'
GET https://api.tcgdex.net/v2/en/cards?name=pikachu
HTTP 200
[Asserts]
header "Content-Type" contains "application/json"
jsonpath "$[0].name" exists
jsonpath "$[0].id" exists
EOF

hurl --test tests/api_tcgdex.hurl \
     --report-html reports/hurl_html/ \
     --report-json reports/hurl.json

# ffuf — API endpoint fuzzing (invalid parameters)
ffuf -u "https://api.tcgdex.net/v2/en/cards?name=FUZZ" \
     -w /usr/share/wordlists/dirb/common.txt \
     -mc 200,400,500 \
     -o reports/ffuf_api.json \
     -of json
```

**Pass criteria:** endpoints return 200 with valid JSON for normal inputs.
Malformed inputs must not return 500 or expose stack traces.

**Why it's critical:** API failures cause cascading crashes if the client does not handle errors.

---

## T7 — Binary Scanning

**Goal:** inspect the compiled binary for dangerous functions, sensitive strings and missing protections.

**Tools:** `radare2` + `ghidra` (headless).

```bash
# radare2 — quick binary analysis
r2 -A -q -c "afl~sym; iz~password; iz~token; iz~key; iI" \
    build/PokemonTCGViewer 2>&1 | tee reports/r2_analysis.txt

# Check binary protections (NX, PIE, RELRO, stack canary)
r2 -q -c "iI" build/PokemonTCGViewer | grep -E "nx|pic|relro|canary"

# checksec (quick alternative)
checksec --file=build/PokemonTCGViewer 2>/dev/null || \
    python3 -c "
import subprocess, json
r = subprocess.run(['readelf','-l','build/PokemonTCGViewer'], capture_output=True, text=True)
print('GNU_STACK' in r.stdout and 'RWE' not in r.stdout and 'NX: enabled' or 'NX: DISABLED')
"

# ghidra headless (requires ghidra installed)
ghidra_headless /tmp/ghidra_proj PokemonTCGViewer \
    -import build/PokemonTCGViewer \
    -postScript HeadlessAnalyzer.java \
    -scriptLog reports/ghidra.log 2>/dev/null || \
    echo "ghidra not installed — use r2 as fallback"
```

**Pass criteria:** binary with NX enabled, PIE active, full RELRO, no password/token strings in plain text.

**Why it's critical:** binary protections are the last line of defense against exploits.

---

## T8 — Secrets Verification

**Goal:** ensure no credentials, tokens or private keys were committed to the repository.

**Tools:** `gitleaks` + `trufflehog`.

```bash
# gitleaks — scans entire git history
gitleaks detect \
    --source . \
    --report-format json \
    --report-path reports/gitleaks.json \
    --verbose 2>&1 | tee reports/gitleaks_output.txt

# trufflehog — scan with credential validity verification
trufflehog filesystem . \
    --json 2>&1 | tee reports/trufflehog.json

# Check results
python3 -c "
import json, sys
with open('reports/gitleaks.json') as f:
    data = json.load(f)
if data:
    print(f'ALERT: {len(data)} secrets found!')
    sys.exit(1)
else:
    print('OK: no secrets detected')
" 2>/dev/null || echo "Check reports/gitleaks.json manually"
```

**Pass criteria:** zero secrets detected in any commit of the history.

**Why it's critical:** committed tokens are exploited within minutes by repository scanning bots.

---

## T9 — Network Testing

**Goal:** verify the network attack surface of the running application.

**Tool:** `nmap`.

```bash
# Check ports opened by the application process
APP_PID=$(pgrep -f PokemonTCGViewer) && echo "PID: $APP_PID"

# List network connections opened by the process
ss -tupn | grep "$APP_PID" | tee reports/network_connections.txt

# nmap on localhost (check if the app opens any server)
nmap -sV -p 1-65535 localhost \
    --open \
    -oN reports/nmap_localhost.txt

# Check external hosts the app connects to
strace -f -e trace=network -p "$APP_PID" 2>&1 | \
    grep -E "connect|sendto" | tee reports/strace_network.txt
```

**Pass criteria:** application must not open listening ports. Connections only to known APIs (tcgdex.net, scrydex.com, limitlesstcg.com).

**Why it's critical:** unexpected open ports indicate a backdoor or misconfiguration.

---

## T10 — SQL Injection

**Goal:** verify that SQLite queries are safe against SQL injection.

**Tool:** `sqlmap` + manual review of prepared statements.

```bash
# Identify the SQLite database file
find . -name "*.db" -o -name "*.sqlite" 2>/dev/null

# sqlmap against local database (if the app exposes any HTTP interface)
# Adapt the URL and parameter to match the project
sqlmap -u "http://localhost:PORT/api?query=pikachu" \
       --dbms=sqlite \
       --level=5 \
       --risk=3 \
       --batch \
       --output-dir=reports/sqlmap/ 2>/dev/null || \
    echo "No HTTP interface — verify manually"

# Manual review: find queries without prepared statements
grep -rn "exec\|query\|prepare" src/ | \
    grep -v "bindValue\|addBindValue\|:param\|?" | \
    grep -v "^Binary" | tee reports/sql_review.txt

# Verify correct use of QSqlQuery with bind
echo "--- Prepared statements found ---"
grep -rn "bindValue\|addBindValue" src/ | wc -l
echo "--- Queries with string concatenation (risk) ---"
grep -rn "\.exec(.*+\|query.*+\|QString.*sql" src/ | tee -a reports/sql_review.txt
```

**Pass criteria:** all queries use prepared statements (`bindValue`). Zero concatenation of user input in SQL.

**Why it's critical:** SQL injection in SQLite allows arbitrary read/write of the local database.

---

## T11 — Network Protocol Fuzzing

**Goal:** verify robustness of the HTTP client when receiving malformed or unexpected API responses.

**Tools:** `afl++` or `libFuzzer` adapted for HTTP responses.

```bash
# Create mock server that returns malformed responses
cat > /tmp/mock_server.py << 'EOF'
#!/usr/bin/env python3
"""Mock server that responds with malformed payloads to test client robustness."""
import http.server, random, string

PAYLOADS = [
    b'',                          # empty response
    b'null',                      # null JSON
    b'{"name": ' + b'A'*100000,  # truncated giant JSON
    b'<html>error 500</html>',    # HTML where JSON expected
    b'\x00\xFF\xFE' * 100,       # invalid bytes
    b'[]',                        # empty array
    b'[{"id": null, "name": null}]',  # null fields
]

class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.end_headers()
        self.wfile.write(random.choice(PAYLOADS))
    def log_message(self, *args): pass

http.server.HTTPServer(('localhost', 18080), Handler).serve_forever()
EOF
python3 /tmp/mock_server.py &
MOCK_PID=$!

# Run application pointing to the mock (adjust env var or config)
# Observe whether it crashes or handles errors gracefully
timeout 30 ./build/PokemonTCGViewer --api-url=http://localhost:18080 2>&1 | \
    tee reports/fuzzing_network.txt || true

kill $MOCK_PID 2>/dev/null
```

**Pass criteria:** application does not crash. Displays an error message to the user for any invalid response.

**Why it's critical:** external APIs can return unexpected responses due to failure, maintenance or MITM attack.

---

## T12 — CVE Search in Dependencies

**Goal:** identify known vulnerabilities (CVE) in the libraries used by the project.

**Tools:** `trivy` + `grype` + NVD/OSV query.

```bash
# trivy — CVE scan on the filesystem
trivy fs . \
    --severity CRITICAL,HIGH,MEDIUM \
    --vuln-type library \
    --format table \
    2>&1 | tee reports/cve_trivy.txt

trivy fs . \
    --severity CRITICAL,HIGH,MEDIUM \
    --format json \
    --output reports/cve_trivy.json

# grype — alternative scan with Grype database
grype dir:. \
    --scope all-layers \
    -o table 2>&1 | tee reports/cve_grype.txt

grype dir:. \
    -o json > reports/cve_grype.json

# Check main dependency versions manually
echo "=== Installed versions ===" | tee reports/dep_versions.txt
pkg-config --modversion Qt6Core 2>/dev/null   | xargs echo "Qt6Core:"  | tee -a reports/dep_versions.txt
openssl version                                                           | tee -a reports/dep_versions.txt
sqlite3 --version                                                         | tee -a reports/dep_versions.txt

# Query OSV (Open Source Vulnerabilities) via API
python3 << 'EOF'
import urllib.request, json

deps = [
    {"package": {"name": "openssl",  "ecosystem": "Linux"}},
    {"package": {"name": "sqlite",   "ecosystem": "Linux"}},
]
for dep in deps:
    req = urllib.request.Request(
        "https://api.osv.dev/v1/query",
        data=json.dumps(dep).encode(),
        headers={"Content-Type": "application/json"},
        method="POST"
    )
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            data = json.load(r)
            vulns = data.get("vulns", [])
            name = dep["package"]["name"]
            print(f"{name}: {len(vulns)} vuln(s) found")
    except Exception as e:
        print(f"Error querying OSV for {dep['package']['name']}: {e}")
EOF
```

**Pass criteria:** zero CRITICAL CVEs without available patch. HIGH ones documented with remediation deadline.

**Why it's critical:** Qt6 and OpenSSL have historical CVEs with CVSS ≥ 9.0 (remote code execution).

---

## T13 — Smoke test do tema Breeze (F32)

Roteiro:

1. Abrir o app em distro Linux **não-KDE** (Fedora GNOME / Ubuntu padrão):
   conferir que o QSS Breeze está aplicado e a identidade visual mudou
   claramente em relação ao Fusion puro.
2. Trocar para modo **Escuro** pelo `#themeBtn` do header → abrir
   `Configurações` → o radio "Escuro" no grupo Aparência deve estar marcado.
3. Trocar para **Claro** pelo radio do diálogo → fechar diálogo → o ícone do
   `#themeBtn` no header deve estar com o sol.
4. Setar **Automático**, mudar o tema do SO (alternar light/dark nas settings
   do desktop) → as cores do app acompanham sem precisar reabrir.
5. Fechar app, reabrir → último modo escolhido persiste (validação do
   `QSettings`).
6. Conferir todos os widgets críticos com indicators novos:
   - Chips de filtro na `AbaPesquisa` (EX/Mega/GX/V/Single)
   - Radios em popovers de quantidade no `AbaDeckbuilder`
   - Scrollbars em `GridCartas` e `AbaDecks`
   - Tabela e cabeçalho do `AbaDecks` (alternate-row e ::section)
   - Dropdowns do Deckbuilder (Combobox de tamanho-alvo)
   - Splash de busca (preserva look semi-transparente)
   - Menu "Exportar ▾" do PDF do deck
7. Validar contraste mínimo WCAG AA nos pares texto/fundo nos modos Claro e
   Escuro com extensão "Color Contrast Analyzer" sobre screenshots.

Aprovado se: todos os passos visualmente corretos, sem warnings em stderr,
QSettings `~/.config/ptcgviewer/PokemonTCGViewer.conf` contém
`[Aparencia] modo=auto|claro|escuro`.

---

## A1 — Discovery and Modeling

**Goal:** build a complete mental map of the project before any analysis.

```bash
# Directory structure
find src -type f | sort | tee reports/file_structure.txt

# Line count by language
cloc src/ --by-file --csv --out=reports/cloc.csv
cloc src/ | tee reports/cloc_summary.txt

# Modules and their include dependencies
grep -rn "#include" src/ | \
    grep -v "/usr\|Qt" | \
    sed 's|.*#include.*"\(.*\)".*|\1|' | \
    sort | uniq -c | sort -rn | tee reports/internal_includes.txt

# Identify binaries generated by CMake
find build -type f -executable -not -name "*.so" -not -name "*.cmake" \
    2>/dev/null | tee reports/binaries.txt

# Test file presence
find . -name "test_*.cpp" -o -name "*_test.cpp" -o -name "CMakeLists.txt" \
    -path "*/tests/*" | tee reports/test_files.txt
```

**Deliverable:** module map with responsibilities, binary list, test coverage status.

---

## A2 — Architecture and Layer Audit

**Goal:** validate that no layer violates the architecture's dependency rules.

```bash
# Detect direct API calls in the presentation layer (violation)
echo "=== Violations: HTTP calls in widgets ===" | tee reports/arch_violations.txt
grep -rn "QNetworkAccessManager\|ClienteHttp\|GET\|POST" \
    src/apresentacao/ | tee -a reports/arch_violations.txt

# Detect database access in the domain layer (violation)
echo "=== Violations: SQL in domain ===" | tee -a reports/arch_violations.txt
grep -rn "QSqlQuery\|sqlite\|QSqlDatabase" \
    src/dominio/ | tee -a reports/arch_violations.txt

# Detect Qt includes in pure domain (minor violation)
echo "=== Warnings: Qt in domain ===" | tee -a reports/arch_violations.txt
grep -rn "#include <Q" src/dominio/entidades/ | \
    grep -v "QString\|QVector\|QStringList" | tee -a reports/arch_violations.txt

# Validate that service does not import presentation
echo "=== Violations: service imports presentation ===" | tee -a reports/arch_violations.txt
grep -rn "#include.*apresentacao" src/servico/ | tee -a reports/arch_violations.txt
```

**Pass criteria:** zero critical violations (API in widget, SQL in domain).

---

## A3 — UI/UX and Accessibility

**Goal:** verify visual quality, contrast, keyboard navigation and conformance to best practices.

```bash
# Check color contrast (via Python with wcag-contrast)
pip3 install wcag-contrast-ratio 2>/dev/null
python3 << 'EOF'
import wcag_contrast_ratio as contrast

# Breeze theme color pairs (text/background) — adapt to the project
pairs = [
    ("Dark text / dark background",    "#EFF0F1", "#31363B"),
    ("Light text / light background",  "#232629", "#EFF0F1"),
    ("Accent / dark background",       "#3DAEE9", "#31363B"),
    ("Negative / light background",    "#DA4453", "#EFF0F1"),
]
for name, fg, bg in pairs:
    fg_rgb = tuple(int(fg[i:i+2], 16)/255 for i in (1,3,5))
    bg_rgb = tuple(int(bg[i:i+2], 16)/255 for i in (1,3,5))
    ratio = contrast.rgb(fg_rgb, bg_rgb)
    aa = "✅ AA" if ratio >= 4.5 else "❌ AA fail"
    print(f"{name}: {ratio:.2f}:1 {aa}")
EOF

# Check tooltip usage on buttons (accessibility)
grep -rn "setToolTip\|setAccessibleName\|setWhatsThis" \
    src/apresentacao/ | tee reports/accessibility.txt

# Check keyboard navigation (Tab order)
grep -rn "setTabOrder\|setFocusPolicy\|Qt::NoFocus\|Qt::TabFocus" \
    src/apresentacao/ | tee -a reports/accessibility.txt
```

**Pass criteria:** all color pairs with ratio ≥ 4.5:1 (WCAG AA). All buttons with tooltip.

---

## A4 — General C++ QA

**Goal:** strict build without warnings + basic static analysis.

```bash
# Build with strict flags
cmake -B build_strict \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="-std=c++20 -Wall -Wextra -Wpedantic -Wshadow \
        -Wnull-dereference -Wdouble-promotion -Wformat=2 \
        -Wimplicit-fallthrough -Wno-unused-parameter"
cmake --build build_strict -j$(nproc) 2>&1 | tee reports/build_strict.txt

# Count warnings
WARNINGS=$(grep -c "warning:" reports/build_strict.txt || true)
echo "Total warnings: $WARNINGS"
[ "$WARNINGS" -eq 0 ] && echo "✅ Zero warnings" || echo "❌ $WARNINGS warnings found"

# Run tests if they exist
cd build_strict && ctest --output-on-failure 2>&1 | tee ../reports/ctest.txt && cd ..
```

**Pass criteria:** zero compilation errors. Warnings documented and justified.

---

## A5 — Static and Dynamic C/C++ Analysis

**Goal:** deep scan across all `.cpp` files for undefined behavior and memory issues.

```bash
# Full cppcheck with structured output
cppcheck \
    --enable=all \
    --inconclusive \
    --suppress=missingIncludeSystem \
    --suppress=unmatchedSuppression \
    --error-exitcode=1 \
    --xml --xml-version=2 \
    --std=c++20 \
    src/ 2> reports/cppcheck_full.xml

cppcheck-htmlreport \
    --file=reports/cppcheck_full.xml \
    --report-dir=reports/cppcheck_full_html \
    --source-dir=.

# clang-tidy with all checks
find src -name "*.cpp" | xargs -P$(nproc) -I{} \
    clang-tidy {} \
    --checks="-*,clang-analyzer-*,bugprone-*,performance-*,portability-*" \
    -- -std=c++20 -I src \
    2>&1 | tee reports/clang_tidy_full.txt

# Issue summary
echo "--- cppcheck errors ---"
grep -c "<error " reports/cppcheck_full.xml || echo "0"
echo "--- clang-tidy warnings ---"
grep -c "warning:" reports/clang_tidy_full.txt || echo "0"
```

---

## A6 — Test Coverage

**Goal:** measure what percentage of the code is exercised by the tests.

```bash
# Build with coverage instrumentation
cmake -B build_cov \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="--coverage -fprofile-arcs -ftest-coverage" \
    -DCMAKE_EXE_LINKER_FLAGS="--coverage" \
    -DBUILD_TESTING=ON
cmake --build build_cov -j$(nproc)

# Run tests to generate coverage data
cd build_cov && ctest --output-on-failure && cd ..

# Collect data with lcov
lcov --capture \
     --directory build_cov \
     --output-file reports/coverage.info \
     --no-external

# Remove third-party and auto-generated files
lcov --remove reports/coverage.info \
     "*/moc_*" "*/qrc_*" "*/ui_*" "/usr/*" \
     --output-file reports/coverage_filtered.info

# Generate HTML report
genhtml reports/coverage_filtered.info \
        --output-directory reports/coverage_html \
        --title "PokemonTCGViewer — Test Coverage"

# Display summary
lcov --summary reports/coverage_filtered.info 2>&1 | grep -E "lines|functions|branches"
```

**Pass criteria:** line coverage ≥ 70% in `dominio/` and `servico/` modules.

---

## A7 — Dependencies and Coupling

**Goal:** detect dependency cycles and over-coupled modules.

```bash
# Generate include dependency graph
python3 << 'EOF'
import os, re
from pathlib import Path

includes = {}
for cpp in Path("src").rglob("*.cpp"):
    deps = []
    for line in cpp.read_text(errors='ignore').splitlines():
        m = re.match(r'\s*#include\s+"([^"]+)"', line)
        if m:
            deps.append(m.group(1))
    includes[str(cpp)] = deps

# Detect most-included headers
from collections import Counter
all_deps = [d for deps in includes.values() for d in deps]
print("=== Top 10 most included headers ===")
for dep, count in Counter(all_deps).most_common(10):
    print(f"  {count:3d}x  {dep}")

# Detect simple cycles (A includes B, B includes A)
print("\n=== Possible dependency cycles ===")
for file, deps in includes.items():
    for dep in deps:
        dep_full = f"src/{dep}"
        if dep_full in includes:
            if any(file.endswith(d) for d in includes.get(dep_full, [])):
                print(f"  CYCLE: {file} ↔ {dep_full}")
EOF

# Generate visual graph with graphviz (optional)
which dot 2>/dev/null && python3 << 'GVEOF'
import os, re
from pathlib import Path

lines = ["digraph includes {", "  rankdir=LR;", "  node [shape=box];"]
for cpp in Path("src").rglob("*.cpp"):
    src_name = cpp.stem
    for line in cpp.read_text(errors='ignore').splitlines():
        m = re.match(r'\s*#include\s+"([^"]+)"', line)
        if m:
            dep = Path(m.group(1)).stem
            lines.append(f'  "{src_name}" -> "{dep}";')
lines.append("}")
Path("reports/dep_graph.dot").write_text("\n".join(lines))
os.system("dot -Tsvg reports/dep_graph.dot -o reports/dep_graph.svg")
print("Graph generated: reports/dep_graph.svg")
GVEOF
```

**Pass criteria:** zero dependency cycles. No header included in more than 15 files without justification.

---

## A8 — .h vs .cpp Consistency

**Goal:** ensure declarations and implementations are aligned.

```bash
python3 << 'EOF'
import re
from pathlib import Path

issues = []
for h in Path("src").rglob("*.h"):
    cpp = h.with_suffix(".cpp")
    if not cpp.exists():
        continue

    h_text   = h.read_text(errors='ignore')
    cpp_text = cpp.read_text(errors='ignore')

    # Functions declared in .h
    decls = re.findall(r'^\s+(?:virtual\s+)?[\w:<>*&]+\s+(\w+)\s*\([^)]*\)\s*(?:const\s*)?(?:override\s*)?;',
                        h_text, re.MULTILINE)
    # Functions implemented in .cpp
    impls = re.findall(r'\w+::\s*(\w+)\s*\(', cpp_text)

    for d in decls:
        if d not in impls and d not in ('~'+h.stem, h.stem):
            issues.append(f"DECLARED WITHOUT IMPL: {h.name}::{d}")

if issues:
    print(f"❌ {len(issues)} inconsistencies found:")
    for p in issues: print(f"  {p}")
else:
    print("✅ No .h/.cpp inconsistencies detected")
EOF | tee reports/hcpp_consistency.txt

# Check basic const-correctness
grep -rn "void.*get\|QString.*get\|int.*get" src/ | \
    grep -v "const$\|const ;" | tee reports/const_correctness.txt
```

---

## A9 — General Architectural Analysis

**Goal:** classify the architectural health of the project (cohesion, coupling, SOLID).

```bash
python3 << 'EOF'
from pathlib import Path
import re

print("=== Complexity and Cohesion Analysis ===\n")
for cpp in sorted(Path("src").rglob("*.cpp")):
    text = cpp.read_text(errors='ignore')
    lines       = len(text.splitlines())
    methods     = len(re.findall(r'::\w+\s*\(', text))
    classes     = len(re.findall(r'\bclass\b', text))
    todos       = len(re.findall(r'TODO|FIXME|HACK|XXX', text))
    long_method = max((len(b) for b in re.split(r'\{', text)), default=0)

    issues = []
    if lines > 400:          issues.append(f"large file ({lines} lines)")
    if methods > 20:         issues.append(f"too many methods ({methods})")
    if classes > 3:          issues.append(f"multiple classes ({classes}) — SRP?")
    if todos > 0:            issues.append(f"{todos} TODO(s)")

    if issues:
        print(f"⚠  {cpp.relative_to('src')}: {' | '.join(issues)}")
    else:
        print(f"✅ {cpp.relative_to('src')}: ok ({lines} lines, {methods} methods)")
EOF | tee reports/arch_analysis.txt
```

---

## A10 — Final Audit Report

**Goal:** consolidate all results into a single document with score, issues and patches.

```bash
python3 << 'REPORT'
import json, os
from pathlib import Path
from datetime import date

r = "reports"
scores = {}

# T2 — Static analysis
try:
    cppcheck_errors = sum(1 for line in Path(f"{r}/cppcheck_full.xml").read_text().splitlines()
                         if "<error " in line)
    scores["T2_cppcheck"] = max(0, 100 - cppcheck_errors * 10)
except: scores["T2_cppcheck"] = "N/A"

# T8 — Secrets
try:
    secrets = json.loads(Path(f"{r}/gitleaks.json").read_text())
    scores["T8_secrets"] = 100 if not secrets else 0
except: scores["T8_secrets"] = "N/A"

# T12 — CVEs
try:
    cve_data = json.loads(Path(f"{r}/cve_trivy.json").read_text())
    crits = sum(1 for v in cve_data.get("Results", [])
                for vuln in v.get("Vulnerabilities", [])
                if vuln.get("Severity") == "CRITICAL")
    scores["T12_cve"] = 100 if crits == 0 else max(0, 100 - crits * 25)
except: scores["T12_cve"] = "N/A"

print(f"""
╔══════════════════════════════════════════════════════════════╗
║             FINAL AUDIT REPORT — {date.today()}               ║
╠══════════════════════════════════════════════════════════════╣
║  PARTIAL SCORES                                              ║
║  T2  Static analysis (cppcheck):   {scores.get('T2_cppcheck'):>5}                   ║
║  T8  Secrets in repository:        {scores.get('T8_secrets'):>5}                   ║
║  T12 CVEs in dependencies:         {scores.get('T12_cve'):>5}                   ║
╠══════════════════════════════════════════════════════════════╣
║  Reports generated in: reports/                             ║
║  - cppcheck_full.xml / cppcheck_full_html/                  ║
║  - clang_tidy_full.txt                                      ║
║  - coverage_html/                                           ║
║  - gitleaks.json / trufflehog.json                          ║
║  - cve_trivy.json / cve_grype.json                          ║
║  - dep_graph.svg                                            ║
║  - arch_violations.txt                                      ║
║  - arch_analysis.txt                                        ║
╚══════════════════════════════════════════════════════════════╝
""")
REPORT
```

**Required deliverable:** document with:
1. Global score per area (UX, QA, C/C++, Architecture) — 0 to 100
2. Test coverage percentage per module
3. Issue summary: `CRITICAL / MEDIUM / LOW`
4. Top 5 highest-impact issues with file + line number
5. Dependency cycle analysis
6. Patches in unified diff format (`--- a/file +++ b/file`)

---

## Issue Classification

| Severity | Criteria | Action |
|----------|----------|--------|
| **CRITICAL** | Crash, exploitable CVE, dependency cycle, exposed secret, zero coverage on critical module, layer violation | Block release. Fix immediately. |
| **MEDIUM** | Compilation warning, high coupling, coverage < 50%, performance degradation | Fix before next release. |
| **LOW** | Style, organization, open TODO, unnecessary inline | Fix in backlog. |

---

## Patch Format

Every issue with a fix must include a unified diff patch:

```diff
--- a/src/infraestrutura/repositorios/repositorio_cartas_tcgdex.cpp
+++ b/src/infraestrutura/repositorios/repositorio_cartas_tcgdex.cpp
@@ -45,7 +45,7 @@
-    void processar(DadosCarta d);
+    void processar(const DadosCarta& d);
```

---

*Document generated for the PokemonTCGViewer project — adapt paths, modules and tools to the target project.*
*Tools: cppcheck · clang-tidy · afl++ · ASan/UBSan · trivy · grype · gitleaks · nmap · sqlmap · hurl · ffuf · radare2 · lcov · gcovr*
