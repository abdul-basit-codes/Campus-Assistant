# Builds and runs every test program with g++ (MinGW or MSYS2). Usage:  powershell -File run_tests.ps1
# With Visual Studio, build and run the test_* projects in SmartCampusAssistant.sln instead.
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$work = Join-Path ([System.IO.Path]::GetTempPath()) ("campus_tests_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null
$status = 0
foreach ($t in "custom_ds", "student_sorting", "undo_service", "search_hash", "bst", "graph", "huffman", "database") {
    $exe = Join-Path $work "test_$t.exe"
    & g++ -std=c++17 -Wall -Wextra -o $exe (Join-Path $dir "test_$t.cpp")
    if ($LASTEXITCODE -ne 0) { Write-Host "test_${t}: DID NOT COMPILE"; $status = 1; continue }
    $out = & $exe
    if ($LASTEXITCODE -ne 0) { $status = 1 }
    Write-Host ("test_${t}: " + ($out | Select-String "^Passed:"))
}
Remove-Item -Recurse -Force $work
if ($status -eq 0) { Write-Host "ALL TEST PROGRAMS PASSED" } else { Write-Host "SOME TESTS FAILED" }
exit $status
