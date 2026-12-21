# check-style.ps1: looks for AI-like markers in lab code and reports
# ASCII only on purpose, so file encoding does not matter
$root = Split-Path $PSScriptRoot -Parent
$em = [string][char]0x2014
$en = [string][char]0x2013
$phrases = @(
    [regex]::Unescape('\u0422\u0430\u043a\u0438\u043c \u043e\u0431\u0440\u0430\u0437\u043e\u043c'),
    [regex]::Unescape('\u0412\u0430\u0436\u043d\u043e \u043e\u0442\u043c\u0435\u0442\u0438\u0442\u044c'),
    [regex]::Unescape('\u0421\u0442\u043e\u0438\u0442 \u043e\u0442\u043c\u0435\u0442\u0438\u0442\u044c'),
    [regex]::Unescape('\u041f\u043e\u0434\u0432\u043e\u0434\u044f \u0438\u0442\u043e\u0433'),
    [regex]::Unescape('\u0412 \u0437\u0430\u043a\u043b\u044e\u0447\u0435\u043d\u0438\u0435'),
    [regex]::Unescape('\u0414\u0430\u0432\u0430\u0439\u0442\u0435 \u0440\u0430\u0437\u0431\u0435\u0440\u0451\u043c'),
    [regex]::Unescape('\u0414\u0430\u0432\u0430\u0439\u0442\u0435 \u0440\u0430\u0437\u0431\u0435\u0440\u0435\u043c'),
    [regex]::Unescape('\u041f\u0435\u0440\u0435\u0434 \u0441\u0434\u0430\u0447\u0435\u0439'),
    [regex]::Unescape('\u044f \u043f\u0440\u043e\u0432\u0435\u0440\u044e'),
    [regex]::Unescape('\u043f\u0440\u043e\u0432\u0435\u0440\u0438\u0442 \u044d\u0442\u043e\u0442'),
    [regex]::Unescape('\u0434\u043e\u043f\u0438\u0448\u0443'),
    [regex]::Unescape('\u043f\u043e\u0442\u043e\u043c \u0434\u043e\u0431\u0430\u0432\u043b\u044e'),
    [regex]::Unescape('\u0432\u0441\u0442\u0430\u0432\u0438\u0442\u044c \u0441\u043a\u0440\u0438\u043d\u0448\u043e\u0442'),
    [regex]::Unescape('\u0414\u041e\u041f\u0418\u0421\u0410\u0422\u042c'),
    [regex]::Unescape('\u0410\u0433\u0435\u043d\u0442\u044b \u0438 \u043a\u0430\u043a \u0438\u0441\u043f\u043e\u043b\u044c\u0437\u043e\u0432\u0430\u043b'),
    'TODO',
    '<!--'
)
$files = Get-ChildItem $root -Recurse -File -Include *.md, *.cpp, *.h, *.hpp, *.txt, CMakeLists.txt |
    Where-Object { $_.FullName -notmatch '\\(materials|build|\.git|\.vs|\.opencode)\\' -and $_.Name -ne 'AGENTS.md' }
$bad = 0
foreach ($f in $files) {
    $n = 0
    foreach ($line in Get-Content $f.FullName -Encoding UTF8) {
        $n++
        $hit = $null
        if ($line.Contains($em)) { $hit = 'em dash' }
        elseif ($line.Contains($en)) { $hit = 'en dash' }
        elseif ($line -match '[\uD83C-\uDBFF][\uDC00-\uDFFF]') { $hit = 'emoji' }
        else {
            foreach ($p in $phrases) {
                if ($line.IndexOf($p, [StringComparison]::OrdinalIgnoreCase) -ge 0) { $hit = 'stop phrase' }
            }
        }
        if ($hit) { Write-Host ("{0}:{1}: {2}" -f $f.FullName, $n, $hit); $bad++ }
    }
}
if ($bad -eq 0) { Write-Host 'clean' } else { Write-Host "found: $bad"; exit 1 }
